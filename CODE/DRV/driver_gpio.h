#ifndef __DRIVER_GPIO_H
#define __DRIVER_GPIO_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "n32g45x.h"  

void driver_gpio_init(void);
int8_t driver_gpio_write(uint16_t *data);
int8_t driver_gpio_read(uint16_t *data);

#endif

