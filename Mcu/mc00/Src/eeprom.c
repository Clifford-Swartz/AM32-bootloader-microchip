/*
 * eeprom.c - Bootloader Flash programming (256-byte row erase, 64-byte page write)
 *            for Microchip PIC32CM1216MC00032
 */
#include "eeprom.h"
#include <string.h>

#define NVM_PAGE_SIZE 64U
#define NVM_ROW_SIZE  256U

static inline void nvm_wait_ready(void)
{
    while ((NVMCTRL_REGS->NVMCTRL_INTFLAG & NVMCTRL_INTFLAG_READY_Msk) == 0U) {
    }
}

static bool nvm_exec_cmd(uint16_t cmd, uint32_t byte_addr)
{
    nvm_wait_ready();
    NVMCTRL_REGS->NVMCTRL_STATUS =
        NVMCTRL_STATUS_PROGE_Msk | NVMCTRL_STATUS_LOCKE_Msk | NVMCTRL_STATUS_NVME_Msk;
    NVMCTRL_REGS->NVMCTRL_ADDR = byte_addr >> 1;
    NVMCTRL_REGS->NVMCTRL_CTRLA = (uint16_t)(NVMCTRL_CTRLA_CMDEX_KEY | cmd);
    nvm_wait_ready();
    return ((NVMCTRL_REGS->NVMCTRL_STATUS &
            (NVMCTRL_STATUS_PROGE_Msk | NVMCTRL_STATUS_LOCKE_Msk | NVMCTRL_STATUS_NVME_Msk)) == 0U);
}

bool save_flash_nolib(const uint8_t *data, uint32_t length, uint32_t add)
{
    /* Protect the 4 KB bootloader region (0x00000000 - 0x00000FFF) */
    if (length == 0U || add < 0x1000U || (add + length) > FLASH_SIZE) {
        return false;
    }

    __disable_irq();
    NVMCTRL_REGS->NVMCTRL_CTRLB |= NVMCTRL_CTRLB_MANW_Msk;

    /* Erase 256-byte rows covered by this write (only when starting on a row boundary or first write) */
    uint32_t offset = 0U;
    while (offset < length) {
        uint32_t addr = add + offset;
        if ((addr & (NVM_ROW_SIZE - 1U)) == 0U) {
            if (!nvm_exec_cmd(NVMCTRL_CTRLA_CMD_ER, addr)) {
                __enable_irq();
                return false;
            }
        }

        uint32_t page_addr = addr & ~(NVM_PAGE_SIZE - 1U);
        uint32_t page_buf[NVM_PAGE_SIZE / 4U];
        memset(page_buf, 0xFF, sizeof(page_buf));

        uint32_t chunk = length - offset;
        if (chunk > NVM_PAGE_SIZE) {
            chunk = NVM_PAGE_SIZE;
        }
        memcpy(page_buf, data + offset, chunk);

        if (!nvm_exec_cmd(NVMCTRL_CTRLA_CMD_PBC, page_addr)) {
            __enable_irq();
            return false;
        }

        volatile uint32_t *dst = (volatile uint32_t *)page_addr;
        for (uint32_t i = 0U; i < (NVM_PAGE_SIZE / 4U); i++) {
            dst[i] = page_buf[i];
        }

        if (!nvm_exec_cmd(NVMCTRL_CTRLA_CMD_WP, page_addr)) {
            __enable_irq();
            return false;
        }
        offset += chunk;
    }

    __enable_irq();
    return (memcmp((const void *)add, data, length) == 0);
}

void read_flash_bin(uint8_t *data, uint32_t add, int out_buff_len)
{
    if (out_buff_len <= 0) {
        return;
    }
    memcpy(data, (const void *)add, (size_t)out_buff_len);
}
