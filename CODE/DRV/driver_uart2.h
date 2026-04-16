#ifndef __DRIVER_UART2_H
#define __DRIVER_UART2_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "n32g45x.h"  

#define UART2_RX_SIZE 500
typedef struct {
	uint8_t data[UART2_RX_SIZE];
	uint16_t length;
	uint8_t flag;
}ts_uart2_data;
extern ts_uart2_data gt_uart2_rcv_data;

void uart2_message_queue_create(void);
BaseType_t uart2_message_queue_put(uint32_t pvBuffer, TickType_t xTicksToWait);
BaseType_t  uart2_message_queue_get(uint32_t *pvBuffer, TickType_t xTicksToWait);

void driver_uart2_init(unsigned int baudrate);
void driver_uart2_write(uint8_t *data, uint16_t length);


#endif

