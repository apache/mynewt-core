/*
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements.  See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership.  The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License.  You may obtain a copy of the License at
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied.  See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */

#include <assert.h>
#include <string.h>
#include <os/mynewt.h>
#include <hal/hal_gpio.h>
#include <mcu/mcu.h>
#include <mcu/stm32_hal.h>
#include <lvgl.h>
#include <lv_glue.h>
#include <stm32_ltdc/stm32_ltdc.h>

#ifndef HAL_LTDC_MODULE_ENABLED
#error "STM32_LTDC requires HAL_LTDC_MODULE_ENABLED in BSP stm32xxxx_hal_conf.h"
#endif

#define LTDC_HOR_RES MYNEWT_VAL(LVGL_DISPLAY_HORIZONTAL_RESOLUTION)
#define LTDC_VER_RES MYNEWT_VAL(LVGL_DISPLAY_VERTICAL_RESOLUTION)

#if LV_COLOR_DEPTH == 16
#define LTDC_PIXEL_FORMAT LTDC_PIXEL_FORMAT_RGB565
#elif LV_COLOR_DEPTH == 32
#define LTDC_PIXEL_FORMAT LTDC_PIXEL_FORMAT_ARGB8888
#else
#error "STM32_LTDC supports LV_COLOR_DEPTH 16 and 32 only"
#endif

#if LV_COLOR_16_SWAP
#error "STM32_LTDC requires LV_COLOR_16_SWAP 0"
#endif

#if MYNEWT_VAL(STM32_LTDC_FB_SDRAM)
#define LTDC_FB_SECTION __attribute__((section(".sdram"), aligned(64)))
#else
#define LTDC_FB_SECTION __attribute__((aligned(64)))
#endif

/* Two full screen frame buffers, LVGL renders to one while other is shown */
static lv_color_t ltdc_fb[2][LTDC_HOR_RES * LTDC_VER_RES] LTDC_FB_SECTION;

static lv_disp_draw_buf_t ltdc_draw_buf;
static LTDC_HandleTypeDef ltdc_handle;
static lv_disp_drv_t *ltdc_disp_drv;

void
HAL_LTDC_ReloadEventCallback(LTDC_HandleTypeDef *hltdc)
{
    /* New frame buffer is shown, the old one can be drawn to */
    lv_disp_flush_ready(ltdc_disp_drv);
}

static void
ltdc_irq_handler(void)
{
    os_trace_isr_enter();
    HAL_LTDC_IRQHandler(&ltdc_handle);
    os_trace_isr_exit();
}

/* full_refresh: color_p is a whole frame, show it from next vertical blanking */
static void
ltdc_flush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    if (!lv_disp_flush_is_last(drv)) {
        lv_disp_flush_ready(drv);
        return;
    }
    /* Frame buffer is write-through or non-cacheable, wait for writes only */
    __DSB();
    HAL_LTDC_SetAddress_NoReload(&ltdc_handle, (uint32_t)color_p, LTDC_LAYER_1);
    HAL_LTDC_Reload(&ltdc_handle, LTDC_RELOAD_VERTICAL_BLANKING);
}

static void
ltdc_hw_init(const struct stm32_ltdc_cfg *cfg)
{
    LTDC_LayerCfgTypeDef layer = { 0 };
    LTDC_InitTypeDef *init = &ltdc_handle.Init;
    int rc;
    int i;

    for (i = 0; i < cfg->pin_cnt; ++i) {
        rc = hal_gpio_init_fun(cfg->pins[i]);
        assert(rc == 0);
    }
    if (cfg->clk_cfg) {
        rc = HAL_RCCEx_PeriphCLKConfig((RCC_PeriphCLKInitTypeDef *)cfg->clk_cfg);
        assert(rc == HAL_OK);
    }
    __HAL_RCC_LTDC_CLK_ENABLE();

    ltdc_handle.Instance = LTDC;
    init->HSPolarity = cfg->hs_polarity;
    init->VSPolarity = cfg->vs_polarity;
    init->DEPolarity = cfg->de_polarity;
    init->PCPolarity = cfg->pc_polarity;
    init->HorizontalSync = cfg->hsync - 1;
    init->VerticalSync = cfg->vsync - 1;
    init->AccumulatedHBP = cfg->hsync + cfg->hbp - 1;
    init->AccumulatedVBP = cfg->vsync + cfg->vbp - 1;
    init->AccumulatedActiveW = cfg->hsync + cfg->hbp + cfg->width - 1;
    init->AccumulatedActiveH = cfg->vsync + cfg->vbp + cfg->height - 1;
    init->TotalWidth = cfg->hsync + cfg->hbp + cfg->width + cfg->hfp - 1;
    init->TotalHeigh = cfg->vsync + cfg->vbp + cfg->height + cfg->vfp - 1;
    rc = HAL_LTDC_Init(&ltdc_handle);
    assert(rc == HAL_OK);

    layer.WindowX1 = cfg->width;
    layer.WindowY1 = cfg->height;
    layer.PixelFormat = LTDC_PIXEL_FORMAT;
    layer.Alpha = 255;
    layer.BlendingFactor1 = LTDC_BLENDING_FACTOR1_CA;
    layer.BlendingFactor2 = LTDC_BLENDING_FACTOR2_CA;
    layer.FBStartAdress = (uint32_t)ltdc_fb[0];
    layer.ImageWidth = cfg->width;
    layer.ImageHeight = cfg->height;
    rc = HAL_LTDC_ConfigLayer(&ltdc_handle, &layer, LTDC_LAYER_1);
    assert(rc == HAL_OK);

    NVIC_SetVector(LTDC_IRQn, (uint32_t)ltdc_irq_handler);
    NVIC_EnableIRQ(LTDC_IRQn);

    if (cfg->disp_pin >= 0) {
        hal_gpio_init_out(cfg->disp_pin, 1);
    }
    if (cfg->bl_pin >= 0) {
        hal_gpio_init_out(cfg->bl_pin, 1);
    }
}

void
mynewt_lv_drv_init(lv_disp_drv_t *driver)
{
    const struct stm32_ltdc_cfg *cfg = &os_bsp_ltdc_cfg;

    /* Frame buffers are sized from LVGL resolution settings */
    assert(cfg->width == LTDC_HOR_RES && cfg->height == LTDC_VER_RES);

    memset(ltdc_fb, 0, sizeof(ltdc_fb));
    ltdc_hw_init(cfg);

    ltdc_disp_drv = driver;
    lv_disp_draw_buf_init(&ltdc_draw_buf, ltdc_fb[0], ltdc_fb[1],
                          LTDC_HOR_RES * LTDC_VER_RES);
    driver->draw_buf = &ltdc_draw_buf;
    driver->hor_res = LTDC_HOR_RES;
    driver->ver_res = LTDC_VER_RES;
    driver->full_refresh = 1;
    driver->flush_cb = ltdc_flush;
}
