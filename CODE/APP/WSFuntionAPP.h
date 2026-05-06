/**
 * @file ProtocolHandler.h
 * @brief 上海万胜miniPCIE与AC主板通信
 * @author Generated
 * @date 2026-04-16
 */

#ifndef __WSFUNTION_H
#define __WSFUNTION_H

#include <stdint.h>
#include "FreeRTOS.h"
// 协议帧定义
#define PROTOCOL_FRAME_HEAD1    0xFA  // 帧头第一个字节
#define PROTOCOL_FRAME_HEAD2    0xF5  // 帧头第二个字节
#define PROTOCOL_MAX_FRAME_LEN  256

// 命令码定义（根据协议文档，仅4条指令）
typedef enum
{
    CMD_CONTROL_REQUEST    = 0x11,   // 控制请求 (Client→Server) - 充电桩发送控制请求给服务器
    CMD_CONTROL_RESPONSE   = 0x01,   // 控制应答 (Server→Client) - 服务器响应控制请求
    CMD_HEARTBEAT_REQUEST  = 0x02,   // 心跳请求 (Server→Client) - 服务器请求心跳
    CMD_HEARTBEAT_RESPONSE = 0x12,   // 心跳应答 (Client→Server) - 充电桩发送状态信息
} te_protocol_cmd;

// 控制请求 (0x11) - Client→Server 的数据格式
typedef struct
{
    uint8_t action;         // 动作：1=限功率启动充电、2=限电流启动充电、3=桩复位、0=停止充电

    uint8_t param_h;         // 参数：功率启动单位1W、电流启动单位1A
    uint8_t param_l;
} ts_control_request_data;

// 控制应答 (0x01) - Server→Client 的数据格式
typedef struct
{
    uint8_t action;         // 动作类型：1=限功率启动充电、2=限电流启动充电、0=停止充电
    uint8_t response;       // 应答：1=执行成功、2=执行失败、0=拒绝指令
    uint8_t error_code;     // 错误码：0=无故障
} ts_control_response_data;

// 心跳请求 (0x02) - Server→Client 的数据格式
typedef struct
{
    uint8_t status_code;    // 状态码：0=未准备充电、1=启动充电中、2=充电中
    uint8_t error_code;     // 错误码：0=无故障
} ts_heartbeat_request_data;

// 心跳应答 (0x12) - Client→Server 的数据格式
typedef struct
{
    uint16_t real_current;  // 实时电流，单位1A
    uint16_t real_voltage;  // 实时电压，单位1V
    uint16_t max_power;     // 桩最大可输出功率，单位1W
    uint16_t max_current;   // 桩最大可输出电流，单位1V
    uint8_t relay_status;   // 继电器输出状态：0=断开、1=闭合
    uint8_t error_code;     // 错误码：0=无故障
} ts_heartbeat_response_data;

// 协议帧结构
typedef struct
{
    uint8_t head1;          // 帧头 0xFA
    uint8_t head2;          // 帧头 0xF5
    uint16_t length;        // 数据长度（包括类型域和数据域）
    uint8_t type;           // 类型域（命令码）
    uint8_t data[PROTOCOL_MAX_FRAME_LEN]; // 数据内容
    uint8_t checksum;       // 和校验
} ts_protocol_frame;

// 控制请求状态管理
static struct
{
    uint8_t pending;                    // 是否有待发送的控制请求
    uint8_t action;                     // 控制动作
    uint16_t param;                     // 控制参数
    TickType_t last_send_time;          // 最后发送时间
    uint8_t retry_count;                // 重试次数
    uint8_t response_received;          // 是否收到应答
    uint8_t response_result;            // 应答结果
} control_request_state = {0};
// status定义
typedef enum
{
    WS_STATUS_IDLE    = 0x00,   // 空闲状态
    WS_STATUS_READY   = 0x01,   // 准备充电
    WS_STATUS_CHARG   = 0x02,   // 充电中
} te_ws_status;
// errcode定义
typedef enum
{
    WS_ERR_IDLE     = 0x00,   // 无故障
    WS_ERR_CP       = 0x01,   // 接触不良或cp错
    WS_STOP_CHARG   = 0x02,   // 停止充电
    WS_ERR_TIMEOUT  = 0x03,   // 应答超时
} te_ws_errcode;

//函数声明
void ProtocolHandler_Init(void);
int8_t Protocol_SendFrame(uint8_t type, uint8_t *data, uint16_t data_len);
int8_t Protocol_ReceiveFrame(void *frame, TickType_t timeout);
uint8_t Protocol_GetConnectStatus(void);
void Protocol_Reset(void);
void Protocol_SelfTest(void);

// 控制请求API
int8_t Protocol_SendControlRequest(uint8_t action, uint16_t param);
uint8_t Protocol_GetControlRequestStatus(void);

extern uint8_t self_check_done;
extern te_ws_status ws_heart_status;
extern te_ws_errcode ws_err_code;
#endif