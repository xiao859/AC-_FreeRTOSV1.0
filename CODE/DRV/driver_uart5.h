#ifndef __DRIVER_UART5_H
#define __DRIVER_UART5_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "n32g45x.h" 

#define UART5_RX_SIZE 50 // UART5接收缓冲区大小
// UART5接收数据结构体
typedef struct {
	uint8_t data[UART5_RX_SIZE]; // 数据缓冲区
	uint8_t length;              // 数据长度
	uint8_t flag;                // 数据有效标志
}ts_uart5_data;
extern ts_uart5_data gt_uart5_rcv_data; // UART5全局接收数据

// 创建UART5消息队列
void uart5_message_queue_create(void);
// 向UART5队列发送数据指针
BaseType_t uart5_message_queue_put(ts_uart5_data *pvBuffer, TickType_t xTicksToWait);
// 从UART5队列接收数据指针
BaseType_t uart5_message_queue_get(ts_uart5_data **pvBuffer, TickType_t xTicksToWait);

// UART5初始化
void driver_uart5_init(unsigned int baudrate);
// UART5发送数据
void driver_uart5_write(uint8_t *data, uint16_t length);
#endif

