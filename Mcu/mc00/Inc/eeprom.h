/*
 * eeprom.h - Flash/EEPROM interface for AM32 Bootloader on PIC32CM1216MC00032
 */
#ifndef EEPROM_H_
#define EEPROM_H_

#include <stdint.h>
#include <stdbool.h>
#include "main.h"

bool save_flash_nolib(const uint8_t *data, uint32_t length, uint32_t add);
void read_flash_bin(uint8_t *data, uint32_t add, int out_buff_len);

#endif /* EEPROM_H_ */
