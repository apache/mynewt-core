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

#include "bsp/bsp.h"
#include "os/mynewt.h"
#include "mynewt_cm.h"

#include <hal/hal_bsp.h>
#include <hal/hal_flash_int.h>
#include <hal/hal_system.h>

#include <stm32f746xx.h>
#include <stm32_common/stm32_hal.h>

#if MYNEWT_PKG_apache_mynewt_core__hw_drivers_flash_stm32_qspi
#include <stm32_qspi.h>
#endif

#if MYNEWT_VAL(ETH_0)
#include <stm32_eth/stm32_eth.h>
#include <stm32_eth/stm32_eth_cfg.h>
#endif

#if MYNEWT_VAL(PWM_0) || MYNEWT_VAL(PWM_1) || MYNEWT_VAL(PWM_2)
#include <pwm_stm32/pwm_stm32.h>
#endif

#if MYNEWT_VAL(PWM_0)
struct stm32_pwm_conf os_bsp_pwm0_cfg = {
    .tim = TIM3,
    .irq = TIM3_IRQn,
};
#endif
#if MYNEWT_VAL(PWM_1)
struct stm32_pwm_conf os_bsp_pwm1_cfg = {
    .tim = TIM4,
    .irq = TIM4_IRQn,
};
#endif
#if MYNEWT_VAL(PWM_2)
struct stm32_pwm_conf os_bsp_pwm2_cfg = {
    .tim = TIM11,
    .irq = TIM1_TRG_COM_TIM11_IRQn,
};
#endif

const uint32_t stm32_flash_sectors[] = {
    0x08000000,     /* 32kB  */
    0x08008000,     /* 32kB  */
    0x08010000,     /* 32kB  */
    0x08018000,     /* 32kB  */
    0x08020000,     /* 128kB */
    0x08040000,     /* 256kB */
    0x08080000,     /* 256kB */
    0x080c0000,     /* 256kB */
    0x08100000,     /* End of flash */
};

#if MYNEWT_VAL(BSP_SDRAM)
#include <stm32_sdram/stm32_sdram.h>

/* MT48LC4M32B2-6A, DQ0-DQ15 wired (16-bit), FMC bank 1 (SDNE0 PH3) */
static const uint32_t sdram_pins[] = {
    /* D0-D15 */
    MCU_AFIO_PORTD(14, GPIO_AF12_FMC),
    MCU_AFIO_PORTD(15, GPIO_AF12_FMC),
    MCU_AFIO_PORTD(0, GPIO_AF12_FMC),
    MCU_AFIO_PORTD(1, GPIO_AF12_FMC),
    MCU_AFIO_PORTE(7, GPIO_AF12_FMC),
    MCU_AFIO_PORTE(8, GPIO_AF12_FMC),
    MCU_AFIO_PORTE(9, GPIO_AF12_FMC),
    MCU_AFIO_PORTE(10, GPIO_AF12_FMC),
    MCU_AFIO_PORTE(11, GPIO_AF12_FMC),
    MCU_AFIO_PORTE(12, GPIO_AF12_FMC),
    MCU_AFIO_PORTE(13, GPIO_AF12_FMC),
    MCU_AFIO_PORTE(14, GPIO_AF12_FMC),
    MCU_AFIO_PORTE(15, GPIO_AF12_FMC),
    MCU_AFIO_PORTD(8, GPIO_AF12_FMC),
    MCU_AFIO_PORTD(9, GPIO_AF12_FMC),
    MCU_AFIO_PORTD(10, GPIO_AF12_FMC),
    /* A0-A11 */
    MCU_AFIO_PORTF(0, GPIO_AF12_FMC),
    MCU_AFIO_PORTF(1, GPIO_AF12_FMC),
    MCU_AFIO_PORTF(2, GPIO_AF12_FMC),
    MCU_AFIO_PORTF(3, GPIO_AF12_FMC),
    MCU_AFIO_PORTF(4, GPIO_AF12_FMC),
    MCU_AFIO_PORTF(5, GPIO_AF12_FMC),
    MCU_AFIO_PORTF(12, GPIO_AF12_FMC),
    MCU_AFIO_PORTF(13, GPIO_AF12_FMC),
    MCU_AFIO_PORTF(14, GPIO_AF12_FMC),
    MCU_AFIO_PORTF(15, GPIO_AF12_FMC),
    MCU_AFIO_PORTG(0, GPIO_AF12_FMC),
    MCU_AFIO_PORTG(1, GPIO_AF12_FMC),
    /* BA0, BA1, NBL0, NBL1 */
    MCU_AFIO_PORTG(4, GPIO_AF12_FMC),
    MCU_AFIO_PORTG(5, GPIO_AF12_FMC),
    MCU_AFIO_PORTE(0, GPIO_AF12_FMC),
    MCU_AFIO_PORTE(1, GPIO_AF12_FMC),
    /* SDCLK, SDNWE, SDNRAS, SDNCAS, SDNE0, SDCKE0 */
    MCU_AFIO_PORTG(8, GPIO_AF12_FMC),
    MCU_AFIO_PORTH(5, GPIO_AF12_FMC),
    MCU_AFIO_PORTF(11, GPIO_AF12_FMC),
    MCU_AFIO_PORTG(15, GPIO_AF12_FMC),
    MCU_AFIO_PORTH(3, GPIO_AF12_FMC),
    MCU_AFIO_PORTC(3, GPIO_AF12_FMC),
};

/*
 * HCLK 216 MHz, SDCLK = 216 / 2 = 108 MHz. -6A grade needs CAS 3 above
 * 100 MHz.
 */
const struct stm32_sdram_cfg os_bsp_sdram_cfg = {
    .timing = &stm32_sdram_timing_mt48lc4m32b2_6a,
    .col_bits = 8,
    .row_bits = 12,
    .internal_banks = 4,
    .bus_width = 16,
    .cas_latency = 3,
    .sdclk_div = 2,
    .read_pipe_delay = 1,
    .read_burst = 1,
    .pins = sdram_pins,
    .pin_cnt = ARRAY_SIZE(sdram_pins),
};
#endif

#if defined(MYNEWT_VAL_LVGL_STM32_LTDC) && MYNEWT_VAL(LVGL_STM32_LTDC)
#include <stm32_ltdc/stm32_ltdc.h>

static const uint32_t ltdc_pins[] = {
    LTDC_CLK_PIN, LTDC_R0_PIN,    LTDC_R1_PIN,    LTDC_R2_PIN, LTDC_R3_PIN,
    LTDC_R4_PIN,  LTDC_R5_PIN,    LTDC_R6_PIN,    LTDC_R7_PIN, LTDC_G0_PIN,
    LTDC_G1_PIN,  LTDC_G2_PIN,    LTDC_G3_PIN,    LTDC_G4_PIN, LTDC_G5_PIN,
    LTDC_G6_PIN,  LTDC_G7_PIN,    LTDC_B0_PIN,    LTDC_B1_PIN, LTDC_B2_PIN,
    LTDC_B3_PIN,  LTDC_B4_PIN,    LTDC_B5_PIN,    LTDC_B6_PIN, LTDC_B7_PIN,
    LTDC_DE_PIN,  LTDC_HSYNC_PIN, LTDC_VSYNC_PIN,
};

/* PLLSAI: 1 MHz * 192 / 5 / 4 = 9.6 MHz pixel clock */
static const RCC_PeriphCLKInitTypeDef ltdc_clk_cfg = {
    .PeriphClockSelection = RCC_PERIPHCLK_LTDC,
    .PLLSAI.PLLSAIN = 192,
    .PLLSAI.PLLSAIR = 5,
    .PLLSAIDivR = RCC_PLLSAIDIVR_4,
};

/* RK043FN48H 480x272 */
const struct stm32_ltdc_cfg os_bsp_ltdc_cfg = {
    .width = 480,
    .height = 272,
    .hsync = 41,
    .hbp = 13,
    .hfp = 32,
    .vsync = 10,
    .vbp = 2,
    .vfp = 2,
    .hs_polarity = LTDC_HSPOLARITY_AL,
    .vs_polarity = LTDC_VSPOLARITY_AL,
    .de_polarity = LTDC_DEPOLARITY_AL,
    .pc_polarity = LTDC_PCPOLARITY_IPC,
    .clk_cfg = &ltdc_clk_cfg,
    .disp_pin = MCU_GPIO_PORTI(12),
    .bl_pin = LCD_BL_CTRL_PIN,
    .pins = ltdc_pins,
    .pin_cnt = ARRAY_SIZE(ltdc_pins),
};
#endif

#define SZ (sizeof(stm32_flash_sectors) / sizeof(stm32_flash_sectors[0]))
static_assert(MYNEWT_VAL(STM32_FLASH_NUM_AREAS) + 1 == SZ,
        "STM32_FLASH_NUM_AREAS does not match flash sectors");

#if MYNEWT_VAL(UART_0)
const struct stm32_uart_cfg os_bsp_uart0_cfg = {
    .suc_uart = USART1,
    .suc_rcc_reg = &RCC->APB2ENR,
    .suc_rcc_dev = RCC_APB2ENR_USART1EN,
    .suc_pin_tx = MYNEWT_VAL(UART_0_PIN_TX),
    .suc_pin_rx = MYNEWT_VAL(UART_0_PIN_RX),
    .suc_pin_rts = MYNEWT_VAL(UART_0_PIN_RTS),
    .suc_pin_cts = MYNEWT_VAL(UART_0_PIN_CTS),
    .suc_pin_rts = -1,
    .suc_pin_cts = -1,
    .suc_pin_af = GPIO_AF7_USART1,
    .suc_irqn = USART1_IRQn,
};
#endif

#if MYNEWT_VAL(I2C_1)
/*
 * NOTE: The PB8 and PB9 pins are connected through jumpers in the board to
 * both AIN and I2C pins. To enable I2C functionality SB51/SB56 need to
 * be removed (they are the default connections) and SB46/SB52 need to
 * be added.
 */
const struct stm32_hal_i2c_cfg os_bsp_i2c1_cfg = {
    .hic_i2c = I2C1,
    .hic_rcc_reg = &RCC->APB1ENR,
    .hic_rcc_dev = RCC_APB1ENR_I2C1EN,
    .hic_pin_sda = MYNEWT_VAL(I2C_1_PIN_SDA),
    .hic_pin_scl = MYNEWT_VAL(I2C_1_PIN_SCL),
    .hic_pin_af = GPIO_AF4_I2C1,
    .hic_10bit = 0,
    .hic_speed = 100000,
};
#endif

#if MYNEWT_VAL(I2C_2)
const struct stm32_hal_i2c_cfg os_bsp_i2c2_cfg = {
    .hic_i2c = I2C2,
    .hic_rcc_reg = &RCC->APB1ENR,
    .hic_rcc_dev = RCC_APB1ENR_I2C2EN,
    .hic_pin_sda = MYNEWT_VAL(I2C_2_PIN_SDA),
    .hic_pin_scl = MYNEWT_VAL(I2C_2_PIN_SCL),
    .hic_pin_af = GPIO_AF4_I2C2,
    .hic_10bit = 0,
    .hic_speed = 100000,
};
#endif

#if MYNEWT_VAL(I2C_3)
const struct stm32_hal_i2c_cfg os_bsp_i2c3_cfg = {
    .hic_i2c = I2C3,
    .hic_rcc_reg = &RCC->APB1ENR,
    .hic_rcc_dev = RCC_APB1ENR_I2C3EN,
    .hic_pin_sda = MYNEWT_VAL(I2C_3_PIN_SDA),
    .hic_pin_scl = MYNEWT_VAL(I2C_3_PIN_SCL),
    .hic_pin_af = GPIO_AF4_I2C3,
    .hic_10bit = 0,
    .hic_speed = 100000,
};
#endif

#if MYNEWT_VAL(ETH_0)
const struct stm32_eth_cfg os_bsp_eth0_cfg = {
    /*
     * PORTA
     *   PA1 - ETH_RMII_REF_CLK
     *   PA2 - ETH_RMII_MDIO
     *   PA7 - ETH_RMII_CRS_DV
     */
    .sec_port_mask[0] = (1 << 1) | (1 << 2) | (1 << 7),

    /*
     * PORTC
     *   PC1 - ETH_RMII_MDC
     *   PC4 - ETH_RMII_RXD0
     *   PC5 - ETH_RMII_RXD1
     */
    .sec_port_mask[2] = (1 << 1) | (1 << 4) | (1 << 5),

    /*
     * PORTG
     *   PG11 - ETH_RMII_TXEN
     *   PG13 - ETH_RMII_TXD0
     *   PG14 - ETH_RMII_TXD1
     */
    .sec_port_mask[6] = (1 << 11) | (1 << 13) | (1 << 14),
    .sec_phy_type = LAN_8742_RMII,
    .sec_phy_irq = -1
};
#endif

/* FIXME */
static const struct hal_bsp_mem_dump dump_cfg[] = {
    [0] = {
        .hbmd_start = _ram_start,
        .hbmd_size = RAM_SIZE,
    },
    [1] = {
        .hbmd_start = _dtcm_start,
        .hbmd_size = DTCM_SIZE,
    },
    [2] = {
        .hbmd_start = _itcm_start,
        .hbmd_size = ITCM_SIZE,
    },
};

const struct hal_bsp_mem_dump *
hal_bsp_core_dump(int *area_cnt)
{
    *area_cnt = sizeof(dump_cfg) / sizeof(dump_cfg[0]);
    return dump_cfg;
}

void
hal_bsp_init(void)
{
    /* Turn off LCD back light */
    hal_gpio_init_out(LCD_BL_CTRL_PIN, 0);

    stm32_periph_create();
}

void
hal_bsp_deinit(void)
{
    Cortex_DisableAll();
}

/**
 * Returns the configured priority for the given interrupt. If no priority
 * configured, return the priority passed in
 *
 * @param irq_num
 * @param pri
 *
 * @return uint32_t
 */
uint32_t
hal_bsp_get_nvic_priority(int irq_num, uint32_t pri)
{
    /* Add any interrupt priorities configured by the bsp here */
    return pri;
}
