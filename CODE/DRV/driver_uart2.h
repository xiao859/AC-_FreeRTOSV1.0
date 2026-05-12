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

/* 协议帧定义 */
#define PROTOCOL_FRAME_HEAD1    0xFA           // 帧头字节1
#define PROTOCOL_FRAME_HEAD2    0xF5           // 帧头字节2
#define PROTOCOL_MAX_DATA_LEN   256            // 最大数据长度
#define UART2_RX_FRAME_BUF_SIZE (2 + 2 + 1 + PROTOCOL_MAX_DATA_LEN + 1)  // 完整帧缓冲区大小

/* 接收状态机状态 */
typedef enum {
	UART2_RX_STATE_IDLE = 0,           // 等待帧头
	UART2_RX_STATE_HEAD1,              // 已收到帧头1
	UART2_RX_STATE_HEAD2,              // 已收到帧头2
	UART2_RX_STATE_LEN_HIGH,           // 已收到长度高字节
	UART2_RX_STATE_LEN_LOW,            // 已收到长度低字节
	UART2_RX_STATE_TYPE,               // 已收到类型
	UART2_RX_STATE_DATA,               // 接收数据中
	UART2_RX_STATE_CHECKSUM,           // 已收到校验和，等待验证
} te_uart2_rx_state;

/* UART2单字节接收缓冲结构体 */
typedef struct {
	te_uart2_rx_state state;           // 状态机状态
	uint8_t frame_buf[UART2_RX_FRAME_BUF_SIZE];  // 帧缓冲区
	uint16_t frame_len;                // 帧长度
	uint16_t data_len;                 // 协议帧中的数据长度（长度域-1）
	uint16_t data_idx;                 // 数据接收索引
	uint8_t checksum_calc;             // 计算的校验和
	uint32_t timeout_cnt;              // 超时计数器
} ts_uart2_rx_state;

extern ts_uart2_rx_state uart2_rx_state;  // UART2接收状态机状态

/* 环形缓冲区定义 */
#define UART2_FRAME_QUEUE_SIZE 10              // 收完整帧缓冲队列大小
#define UART2_RX_SIZE UART2_RX_FRAME_BUF_SIZE  // 保持兼容性

/* UART2完整帧结构体（放入队列） */
typedef struct {
	uint8_t data[UART2_RX_FRAME_BUF_SIZE];  // 完整帧数据
	uint16_t length;                       // 帧长度
	uint8_t flag;                          // 有效标志
}ts_uart2_data;

extern ts_uart2_data gt_uart2_rcv_data;  // UART2接收数据（兼容旧代码）

/* 函数声明 */
// 创建UART2消息队列
void uart2_message_queue_create(void);

// 向UART2队列发送完整数据（直接复制结构体）
// 参数：pData - 指向ts_uart2_data的指针（包含完整帧数据）
//       xTicksToWait - 等待超时时间（ISR中通常为0）
// 返回值：pdPASS成功，pdFAIL失败
BaseType_t uart2_message_queue_put(const ts_uart2_data *pData, TickType_t xTicksToWait);

// 从UART2队列接收完整数据（接收结构体本身）
// 参数：pData - 指向ts_uart2_data的指针，用于接收队列中的数据副本
//       xTicksToWait - 等待超时时间
// 返回值：pdPASS成功接收，pdFAIL失败或参数无效
BaseType_t uart2_message_queue_get(ts_uart2_data *pData, TickType_t xTicksToWait);

// UART2初始化
void driver_uart2_init(unsigned int baudrate);
// UART2发送数据
void driver_uart2_write(uint8_t *data, uint16_t length);

/* ISR调试函数 */
void uart2_debug_isr_stats(void);


#endif

