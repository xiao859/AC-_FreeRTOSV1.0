#ifndef __DRIVER_UART1_H
#define __DRIVER_UART1_H

#include <stdint.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "n32g45x.h" 

#define UART1_RX_SIZE 500
typedef struct {
	uint8_t data[UART1_RX_SIZE];
	uint8_t length;
	uint8_t flag;
}ts_uart1_data;
extern ts_uart1_data gt_uart1_rcv_data;

BaseType_t  uart1_message_queue_get(uint32_t *pvBuffer, TickType_t xTicksToWait);
void driver_uart1_init(unsigned int baudrate);
void driver_uart1_write(uint8_t *data, uint8_t length);
void uart1_message_queue_create(void);

#endif

