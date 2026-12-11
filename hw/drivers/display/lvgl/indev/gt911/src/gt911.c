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
#include <stddef.h>
#include <os/mynewt.h>
#include <hal/hal_gpio.h>
#include <bus/drivers/i2c_common.h>
#include <bsp/bsp.h>

#include <hal/lv_hal_indev.h>
#include <core/lv_disp.h>
#include <modlog/modlog.h>

/* Registers, 16 bit big endian address, multi-byte values little endian */
#define GT911_REG_X_MAX      0x8048
#define GT911_REG_PRODUCT_ID 0x8140
#define GT911_REG_STATUS     0x814E
#define GT911_REG_POINT1     0x814F

#define GT911_STATUS_READY  0x80
#define GT911_STATUS_POINTS 0x0F

#define GT911_HOR_RES MYNEWT_VAL(LVGL_DISPLAY_HORIZONTAL_RESOLUTION)
#define GT911_VER_RES MYNEWT_VAL(LVGL_DISPLAY_VERTICAL_RESOLUTION)

static struct bus_i2c_node touch;
static struct bus_i2c_node_cfg touch_i2c_cfg = {
    .node_cfg.bus_name = MYNEWT_VAL(GT911_I2C_DEV_NAME),
    .addr = MYNEWT_VAL(GT911_I2C_ADDR),
    .freq = MYNEWT_VAL(GT911_I2C_FREQ),
};

static struct os_dev *touch_dev;
static lv_indev_drv_t gt911_drv;
/* Touch panel resolution from GT911 configuration */
static uint16_t gt911_x_max;
static uint16_t gt911_y_max;
static lv_indev_state_t gt911_state;
static lv_point_t gt911_point;

static int
gt911_read(struct os_dev *dev, uint16_t reg, uint8_t *buf, size_t len)
{
    uint8_t addr[2] = { reg >> 8, reg };

    return bus_node_simple_write_read_transact(dev, addr, 2, buf, len);
}

static int
gt911_write_reg(struct os_dev *dev, uint16_t reg, uint8_t val)
{
    uint8_t buf[3] = { reg >> 8, reg, val };

    return bus_node_simple_write(dev, buf, 3);
}

static void
gt911_lv_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
    struct os_dev *dev = indev_drv->user_data;
    /* Status followed by first point: id, x, y, size */
    uint8_t buf[8];
    uint32_t x;
    uint32_t y;

    /* Status is ready when new data is available, until then keep last state */
    if (gt911_read(dev, GT911_REG_STATUS, buf, sizeof(buf)) == 0 &&
        (buf[0] & GT911_STATUS_READY)) {
        if (buf[0] & GT911_STATUS_POINTS) {
            x = buf[2] | (buf[3] << 8);
            y = buf[4] | (buf[5] << 8);
            /* Scale if touch panel is configured for different resolution */
            if (gt911_x_max != GT911_HOR_RES) {
                x = x * GT911_HOR_RES / gt911_x_max;
            }
            if (gt911_y_max != GT911_VER_RES) {
                y = y * GT911_VER_RES / gt911_y_max;
            }
            gt911_point.x = min(x, GT911_HOR_RES - 1);
            gt911_point.y = min(y, GT911_VER_RES - 1);
            gt911_state = LV_INDEV_STATE_PRESSED;
        } else {
            gt911_state = LV_INDEV_STATE_RELEASED;
        }
        /* Clear status so controller can report next data */
        gt911_write_reg(dev, GT911_REG_STATUS, 0);
    }
    data->point = gt911_point;
    data->state = gt911_state;
}

static void
gt911_reset(void)
{
    if (MYNEWT_VAL(GT911_RESET_PIN) < 0) {
        return;
    }
    hal_gpio_init_out(MYNEWT_VAL(GT911_RESET_PIN), 0);
    /* INT level at reset release selects address: low 0x5D, high 0x14 */
    if (MYNEWT_VAL(GT911_INT_PIN) >= 0) {
        hal_gpio_init_out(MYNEWT_VAL(GT911_INT_PIN),
                          MYNEWT_VAL(GT911_I2C_ADDR) == 0x14);
    }
    os_time_delay(os_time_ms_to_ticks32(11));
    hal_gpio_write(MYNEWT_VAL(GT911_RESET_PIN), 1);
    os_time_delay(os_time_ms_to_ticks32(6));
    if (MYNEWT_VAL(GT911_INT_PIN) >= 0) {
        hal_gpio_write(MYNEWT_VAL(GT911_INT_PIN), 0);
        os_time_delay(os_time_ms_to_ticks32(50));
        hal_gpio_init_in(MYNEWT_VAL(GT911_INT_PIN), HAL_GPIO_PULL_NONE);
    }
    /* Controller needs some time before it accepts commands */
    os_time_delay(os_time_ms_to_ticks32(50));
}

void
gt911_register_lv_indev(void)
{
    uint8_t id[4];
    uint8_t res[4];

    gt911_reset();

    if (gt911_read(touch_dev, GT911_REG_PRODUCT_ID, id, sizeof(id)) ||
        gt911_read(touch_dev, GT911_REG_X_MAX, res, sizeof(res))) {
        GT911_LOG_ERROR("Touchscreen not detected\n");
        return;
    }
    gt911_x_max = res[0] | (res[1] << 8);
    gt911_y_max = res[2] | (res[3] << 8);
    if (gt911_x_max == 0 || gt911_y_max == 0) {
        gt911_x_max = GT911_HOR_RES;
        gt911_y_max = GT911_VER_RES;
    }
    GT911_LOG_INFO("GT%.4s %ux%u\n", (char *)id, gt911_x_max, gt911_y_max);
    gt911_write_reg(touch_dev, GT911_REG_STATUS, 0);

    lv_indev_drv_init(&gt911_drv);
    gt911_drv.type = LV_INDEV_TYPE_POINTER;
    gt911_drv.read_cb = gt911_lv_read;
    gt911_drv.user_data = touch_dev;
    lv_indev_drv_register(&gt911_drv);
}

void
gt911_os_dev_create(void)
{
    struct bus_node_callbacks cbs = { 0 };
    int rc;

    bus_node_set_callbacks((struct os_dev *)&touch, &cbs);

    rc = bus_i2c_node_create("touch", &touch, &touch_i2c_cfg, NULL);
    assert(rc == 0);
    touch_dev = os_dev_open("touch", 0, NULL);
}
