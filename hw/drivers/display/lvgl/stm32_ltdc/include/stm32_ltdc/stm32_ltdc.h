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

#ifndef __STM32_LTDC_H__
#define __STM32_LTDC_H__

#include <stdint.h>
#include <mcu/stm32_hal.h>

#ifdef __cplusplus
extern "C" {
#endif

/* RGB panel description, provided by BSP as os_bsp_ltdc_cfg */
struct stm32_ltdc_cfg {
    /* Active area in pixels */
    uint16_t width;
    uint16_t height;
    /* Sync pulse width and porches in pixel clocks / lines */
    uint16_t hsync;
    uint16_t hbp;
    uint16_t hfp;
    uint16_t vsync;
    uint16_t vbp;
    uint16_t vfp;
    /* LTDC_HSPOLARITY_xx, LTDC_VSPOLARITY_xx, LTDC_DEPOLARITY_xx */
    uint32_t hs_polarity;
    uint32_t vs_polarity;
    uint32_t de_polarity;
    /* LTDC_PCPOLARITY_IPC or LTDC_PCPOLARITY_IIPC */
    uint32_t pc_polarity;
    /*
     * Pixel clock configuration passed to HAL_RCCEx_PeriphCLKConfig()
     * (F7: PLLSAI). NULL when clock is set up elsewhere (H7: PLL3R from
     * STM32_CLOCK_PLL3_* settings).
     */
    const RCC_PeriphCLKInitTypeDef *clk_cfg;
    /* Display enable/reset pin driven high at init, -1 if not used */
    int16_t disp_pin;
    /* Backlight enable pin driven high at init, -1 if not used */
    int16_t bl_pin;
    /* LTDC pins (MCU_AFIO_GPIO) */
    const uint32_t *pins;
    uint8_t pin_cnt;
};

extern const struct stm32_ltdc_cfg os_bsp_ltdc_cfg;

#ifdef __cplusplus
}
#endif

#endif /* __STM32_LTDC_H__ */
