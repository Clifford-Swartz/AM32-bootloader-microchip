/*
 * blutil.h - Bootloader MCU HAL for Microchip PIC32CM1216MC00032
 */
#pragma once

#ifndef BLUTIL_H_
#define BLUTIL_H_

#include "main.h"

#define MICROCHIP
#define BOARD_FLASH_SIZE 128

#define GPIO_PULL_NONE 2
#define GPIO_PULL_UP   1
#define GPIO_PULL_DOWN 0
#define GPIO_OUTPUT_PUSH_PULL 0

#define GPIO_PIN(n) (n)
#define GPIOA       (&PORT_REGS->GROUP[0])
#define GPIOB       (&PORT_REGS->GROUP[0])

static inline void gpio_mode_set_input(uint32_t pin, uint32_t pull_up_down)
{
    PORT_REGS->GROUP[0].PORT_DIRCLR = (1UL << pin);
    if (pull_up_down == GPIO_PULL_UP) {
        PORT_REGS->GROUP[0].PORT_OUTSET = (1UL << pin);
        PORT_REGS->GROUP[0].PORT_PINCFG[pin] = (uint8_t)(PORT_PINCFG_INEN_Msk | PORT_PINCFG_PULLEN_Msk);
    } else if (pull_up_down == GPIO_PULL_DOWN) {
        PORT_REGS->GROUP[0].PORT_OUTCLR = (1UL << pin);
        PORT_REGS->GROUP[0].PORT_PINCFG[pin] = (uint8_t)(PORT_PINCFG_INEN_Msk | PORT_PINCFG_PULLEN_Msk);
    } else {
        PORT_REGS->GROUP[0].PORT_PINCFG[pin] = (uint8_t)PORT_PINCFG_INEN_Msk;
    }
}

static inline void gpio_mode_set_output(uint32_t pin, uint32_t output_mode)
{
    (void)output_mode;
    PORT_REGS->GROUP[0].PORT_DIRSET = (1UL << pin);
    PORT_REGS->GROUP[0].PORT_PINCFG[pin] = 0U;
}

static inline void gpio_set(uint32_t pin)
{
    PORT_REGS->GROUP[0].PORT_OUTSET = (1UL << pin);
}

static inline void gpio_clear(uint32_t pin)
{
    PORT_REGS->GROUP[0].PORT_OUTCLR = (1UL << pin);
}

static inline bool gpio_read(uint32_t pin)
{
    return ((PORT_REGS->GROUP[0].PORT_IN & (1UL << pin)) != 0U);
}

static inline void bl_clock_config(void)
{
    /* 2 wait states for 48 MHz + manual flash write mode */
    NVMCTRL_REGS->NVMCTRL_CTRLB = NVMCTRL_CTRLB_RWS(2U) | NVMCTRL_CTRLB_MANW_Msk;

    /* OSC48M -> 48 MHz (DIV = 0) */
    OSCCTRL_REGS->OSCCTRL_OSC48MDIV = OSCCTRL_OSC48MDIV_DIV(0U);
    while ((OSCCTRL_REGS->OSCCTRL_OSC48MSYNCBUSY & OSCCTRL_OSC48MSYNCBUSY_OSC48MDIV_Msk) != 0U) {
    }
    OSCCTRL_REGS->OSCCTRL_OSC48MCTRL = OSCCTRL_OSC48MCTRL_ENABLE_Msk;
    while ((OSCCTRL_REGS->OSCCTRL_STATUS & OSCCTRL_STATUS_OSC48MRDY_Msk) == 0U) {
    }

    /* GCLK0 = 48 MHz (CPU), GCLK3 = 1 MHz (TC2 1 us bootloader timer) */
    GCLK_REGS->GCLK_GENCTRL[0] = GCLK_GENCTRL_SRC_OSC48M | GCLK_GENCTRL_DIV(1U) | GCLK_GENCTRL_GENEN_Msk;
    while ((GCLK_REGS->GCLK_SYNCBUSY & GCLK_SYNCBUSY_GENCTRL0_Msk) != 0U) {
    }
    GCLK_REGS->GCLK_GENCTRL[3] = GCLK_GENCTRL_SRC_OSC48M | GCLK_GENCTRL_DIV(48U) | GCLK_GENCTRL_GENEN_Msk;
    while ((GCLK_REGS->GCLK_SYNCBUSY & GCLK_SYNCBUSY_GENCTRL3_Msk) != 0U) {
    }

    MCLK_REGS->MCLK_CPUDIV = MCLK_CPUDIV_CPUDIV_DIV1;
    MCLK_REGS->MCLK_AHBMASK  |= MCLK_AHBMASK_NVMCTRL_Msk;
    MCLK_REGS->MCLK_APBBMASK |= MCLK_APBBMASK_PORT_Msk | MCLK_APBBMASK_NVMCTRL_Msk;
    MCLK_REGS->MCLK_APBCMASK |= MCLK_APBCMASK_TC2_Msk;
}

static inline void bl_gpio_init(void)
{
    /* PORT bus clock already enabled in bl_clock_config() */
}

static inline void bl_timer_init(void)
{
    GCLK_REGS->GCLK_PCHCTRL[TC2_GCLK_ID] = GCLK_PCHCTRL_GEN(3U) | GCLK_PCHCTRL_CHEN_Msk;
    while ((GCLK_REGS->GCLK_PCHCTRL[TC2_GCLK_ID] & GCLK_PCHCTRL_CHEN_Msk) == 0U) {
    }

    TC2_REGS->COUNT16.TC_CTRLA = TC_CTRLA_SWRST_Msk;
    while ((TC2_REGS->COUNT16.TC_SYNCBUSY & TC_SYNCBUSY_SWRST_Msk) != 0U) {
    }
    TC2_REGS->COUNT16.TC_CTRLA = TC_CTRLA_MODE_COUNT16 | TC_CTRLA_PRESCALER_DIV1;
    TC2_REGS->COUNT16.TC_WAVE  = TC_WAVE_WAVEGEN_NFRQ;
    TC2_REGS->COUNT16.TC_CTRLA |= TC_CTRLA_ENABLE_Msk;
    while ((TC2_REGS->COUNT16.TC_SYNCBUSY & TC_SYNCBUSY_ENABLE_Msk) != 0U) {
    }
}

static inline void bl_timer_disable(void)
{
    TC2_REGS->COUNT16.TC_CTRLA &= ~TC_CTRLA_ENABLE_Msk;
    while ((TC2_REGS->COUNT16.TC_SYNCBUSY & TC_SYNCBUSY_ENABLE_Msk) != 0U) {
    }
}

static inline uint16_t bl_timer_us(void)
{
    TC2_REGS->COUNT16.TC_CTRLBSET = (uint8_t)TC_CTRLBSET_CMD_READSYNC;
    while ((TC2_REGS->COUNT16.TC_SYNCBUSY & (TC_SYNCBUSY_COUNT_Msk | TC_SYNCBUSY_CTRLB_Msk)) != 0U) {
    }
    return TC2_REGS->COUNT16.TC_COUNT;
}

static inline bool bl_was_software_reset(void)
{
    return ((RSTC_REGS->RSTC_RCAUSE & RSTC_RCAUSE_SYST_Msk) != 0U);
}

static inline void jump_to_application(void)
{
    __disable_irq();
    bl_timer_disable();

    const uint32_t app_address = MCU_FLASH_START + FIRMWARE_RELATIVE_START;
    const uint32_t *app_data   = (const uint32_t *)app_address;
    const uint32_t stack_top   = app_data[0];
    const uint32_t jump_addr   = app_data[1];

    SCB->VTOR = app_address & SCB_VTOR_TBLOFF_Msk;

    __asm volatile(
        "mov sp, %0 \n"
        "msr msp, %0 \n"
        "bx  %1 \n"
        : : "r"(stack_top), "r"(jump_addr) :
    );
}

#endif /* BLUTIL_H_ */
