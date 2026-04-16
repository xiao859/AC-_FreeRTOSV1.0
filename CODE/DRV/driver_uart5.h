#ifndef __DRIVER_UART5_H
#define __DRIVER_UART5_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "n32g45x.h" 

#define UART5_RX_SIZE 50
typedef struct {
	uint8_t data[UART5_RX_SIZE];
	uint8_t length;
	uint8_t flag;
}ts_uart5_data;
extern ts_uart5_data gt_uart5_rcv_data;

void driver_uart5_init(unsigned int baudrate);
void driver_uart5_write(uint8_t *data, uint8_t length);


#endif

