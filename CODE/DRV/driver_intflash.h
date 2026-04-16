#ifndef __DRIVER_INTFLASH_H
#define __DRIVER_INTFLASH_H

#include "n32g45x.h" 

void internal_flash_erase_page(uint32_t addr);
void internal_flash_read(uint32_t addr, uint32_t *data, uint32_t length);
void internal_flash_write(uint32_t addr, uint32_t *data, uint32_t length);

#endif

