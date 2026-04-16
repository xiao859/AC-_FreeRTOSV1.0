#ifndef __DRIVER_UART3_H
#define __DRIVER_UART3_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "n32g45x.h" 


#define UART3_RX_SIZE 50
typedef struct {
	uint8_t data[UART3_RX_SIZE];
	uint8_t length;
	uint8_t flag;
}ts_uart3_data;
extern ts_uart3_data gt_uart3_rcv_data;

void driver_uart3_init(unsigned int baudrate);
void driver_uart3_write(uint8_t *data, uint8_t length);



#endif

