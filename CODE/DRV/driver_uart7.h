#ifndef __DRIVER_UART7_H
#define __DRIVER_UART7_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "n32g45x.h" 

#define UART7_RX_SIZE 50

typedef struct {
	uint8_t data[UART7_RX_SIZE];
	uint8_t length;
	uint8_t flag;
}ts_uart7_data;

extern ts_uart7_data uart7_data;

void driver_uart7_init(unsigned int baudrate);
void driver_uart7_write(uint8_t *data, uint8_t length);

#endif

