/**
 * @file WSFunctionAPP.c
 * @brief 上海万胜新能源miniPCIE与能通串口通信协议处理
 * @author Generated
 * @date 2026-04-16
 */

#include "WSFuntionAPP.h"
#include "driver_uart2.h"
#include "GlobalDataStruct.h"
#include "SEGGER_RTT.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "string.h"
#include "EVSFunctionAPP.h"
#include "PlaftormProtocol_yun/charger_data_struct.h"

// 全局变量
static QueueHandle_t protocol_rx_queue = NULL;
static TaskHandle_t protocol_send_task_handle = NULL;
static TaskHandle_t protocol_recv_task_handle = NULL;
uint8_t self_check_done = 0;
static TickType_t self_check_start_tick = 0;
te_ws_status ws_heart_status = {WS_STATUS_IDLE};
te_ws_errcode ws_err_code = {WS_ERR_IDLE};

// 函数声明
static uint8_t calculate_checksum(uint8_t *data, uint16_t length);
static int8_t pack_protocol_frame(uint8_t type, uint8_t *data, uint16_t data_len, uint8_t *frame_buf,
                                  uint16_t *frame_len);
static int8_t parse_protocol_frame(uint8_t *recv_buf, uint16_t recv_len, ts_protocol_frame *frame);
static void protocol_send_task(void *pvParameters);
static void protocol_recv_task(void *pvParameters);

/**
 * @brief 初始化协议处理器
 */
void ProtocolHandler_Init(void)
{
    // 创建接收队列
    protocol_rx_queue = xQueueCreate(10, sizeof(ts_protocol_frame));

    if (protocol_rx_queue == NULL)
    {
        SEGGER_RTT_printf(0, "Protocol RX Queue create failed!\r\n");
        return;
    }

    // 创建发送任务
    xTaskCreate(protocol_send_task, "ProtocolSend", 512, NULL, 2, &protocol_send_task_handle);
    // 创建接收任务
    xTaskCreate(protocol_recv_task, "ProtocolRecv", 512, NULL, 3, &protocol_recv_task_handle);

    SEGGER_RTT_printf(0, "Protocol Handler initialized\r\n");
}

/**
 * @brief 和校验计算
 */
static uint8_t calculate_checksum(uint8_t *data, uint16_t length)
{
    uint8_t checksum = 0;

    for (uint16_t i = 0; i < length; i++)
    {
        checksum += data[i];
    }

    return checksum;
}

/**
 * @brief 打包协议帧
 * 帧格式：帧头(2) | 长度(2) | 类型(1) | 数据(N) | 校验(1)
 */
static int8_t pack_protocol_frame(uint8_t type, uint8_t *data, uint16_t data_len, uint8_t *frame_buf,
                                  uint16_t *frame_len)
{
    if (data_len > PROTOCOL_MAX_FRAME_LEN - 6)   // 6 = head(2) + length(2) + type(1) + checksum(1)
    {
        return -1; // 数据过长
    }

    uint16_t offset = 0;
    uint8_t checksum_data[256];
    uint16_t checksum_len = 0;
    // 帧头
    frame_buf[offset++] = PROTOCOL_FRAME_HEAD1;
    frame_buf[offset++] = PROTOCOL_FRAME_HEAD2;
    // 长度 = 类型(1) + 数据(N)
    uint16_t total_len = 1 + data_len;
    frame_buf[offset++] = (total_len >> 8) & 0xFF;
    frame_buf[offset++] = total_len & 0xFF;
    // 类型域
    frame_buf[offset++] = type;
    checksum_data[checksum_len++] = type;

    // 数据内容
    if (data_len > 0)
    {
        memcpy(&frame_buf[offset], data, data_len);
        memcpy(&checksum_data[checksum_len], data, data_len);
        offset += data_len;
        checksum_len += data_len;
    }

    // 和校验（对类型和数据求和）
    uint8_t checksum = calculate_checksum(checksum_data, checksum_len);
    frame_buf[offset++] = checksum;
    *frame_len = offset;
    return 0;
}

/**
 * @brief 解析协议帧
 * 帧格式：帧头(2) | 长度(2) | 类型(1) | 数据(N) | 校验(1)
 */
static int8_t parse_protocol_frame(uint8_t *recv_buf, uint16_t recv_len, ts_protocol_frame *frame)
{
    if (recv_len < 6)   // 最小帧长度：头(2) + 长度(2) + 类型(1) + 校验(1)
    {
        return -1; // 数据太短
    }

    // 检查帧头
    if (recv_buf[0] != PROTOCOL_FRAME_HEAD1 || recv_buf[1] != PROTOCOL_FRAME_HEAD2)
    {
        return -1; // 帧头错误
    }

    frame->head1 = recv_buf[0];
    frame->head2 = recv_buf[1];
    // 获取长度
    frame->length = (recv_buf[2] << 8) | recv_buf[3];

    // 验证总长度：头(2) + 长度(2) + 长度值 + 校验(1)
    if (frame->length + 5 != recv_len)
    {
        return -1; // 长度不匹配
    }

    // 获取类型和数据
    frame->type = recv_buf[4];
    uint16_t data_len = frame->length - 1; // 长度包括类型，所以数据长度 = 长度 - 1

    if (data_len > 0)
    {
        memcpy(frame->data, &recv_buf[5], data_len);
    }

    // 和校验验证
    frame->checksum = recv_buf[recv_len - 1];
    // 计算校验和（类型 + 数据）
    uint8_t checksum_data[256];
    checksum_data[0] = frame->type;

    if (data_len > 0)
    {
        memcpy(&checksum_data[1], frame->data, data_len);
    }

    uint8_t calc_checksum = calculate_checksum(checksum_data, 1 + data_len);

    if (calc_checksum != frame->checksum)
    {
        SEGGER_RTT_printf(0, "Checksum failed: calc=0x%02X, recv=0x%02X\r\n", calc_checksum, frame->checksum);
        return -1; // 校验失败
    }

    return 0;
}

/**
 * @brief 发送协议帧
 */
int8_t Protocol_SendFrame(uint8_t type, uint8_t *data, uint16_t data_len)
{
    uint8_t frame_buf[PROTOCOL_MAX_FRAME_LEN];
    uint16_t frame_len = 0;

    if (pack_protocol_frame(type, data, data_len, frame_buf, &frame_len) != 0)
    {
        SEGGER_RTT_printf(0, "Pack protocol frame failed\r\n");
        return -1;
    }

    // 发送到UART2
    driver_uart2_write(frame_buf, frame_len);
    SEGGER_RTT_printf(0, "Send protocol frame: type=0x%02X, len=%d\r\n", type, frame_len);
    return 0;
}

/**
 * @brief 发起控制请求
 * @param action 控制动作
 * @param param 参数值
 * @return 0=成功, -1=失败（已有请求待处理）
 */
int8_t Protocol_SendControlRequest(uint8_t action, uint16_t param)
{
    if (control_request_state.pending)
    {
        SEGGER_RTT_printf(0, "Control request already pending\r\n");
        return -1; // 已有请求待处理
    }

    control_request_state.pending = 1;
    control_request_state.action = action;
    control_request_state.param = param;
    control_request_state.last_send_time = 0; // 立即发送
    control_request_state.retry_count = 0;
    control_request_state.response_received = 0;
    control_request_state.response_result = 0;
    SEGGER_RTT_printf(0, "Control request initiated: action=%d, param=%d\r\n", action, param);
    return 0;
}

/**
 * @brief 获取控制请求状态
 * @return 0=无请求, 1=发送中, 2=成功, 3=失败, 4=超时
 */
uint8_t Protocol_GetControlRequestStatus(void)
{
    if (!control_request_state.pending)
    {
        return 0; // 无请求
    }

    if (control_request_state.response_received)
    {
        return (control_request_state.response_result == 1) ? 2 : 3; // 成功或失败
    }

    // 检查是否超时 (1秒)
    if ((xTaskGetTickCount() - control_request_state.last_send_time) >= pdMS_TO_TICKS(1000))
    {
        control_request_state.pending = 0; // 清除请求
        SEGGER_RTT_printf(0, "Control request timeout\r\n");
        return 4; // 超时
    }

    return 1; // 发送中
}

/**
 * @brief 协议接收任务
 * 接收控制应答、心跳请求
 */
static void protocol_recv_task(void *pvParameters)
{
    ts_protocol_frame recv_frame;

    while (1)
    {
        // 从UART2接收数据
        if (uart2_message_queue_get((uint32_t *)&gt_uart2_rcv_data, portMAX_DELAY) == pdPASS)
        {
            if (parse_protocol_frame(gt_uart2_rcv_data.data, gt_uart2_rcv_data.length, &recv_frame) == 0)
            {
                // 解析成功、放入队列
                if (xQueueSend(protocol_rx_queue, &recv_frame, 0) != pdPASS)
                {
                    SEGGER_RTT_printf(0, "Protocol RX queue full\r\n");
                }

                // 处理不同类型的帧
                switch (recv_frame.type)
                {
                case CMD_CONTROL_RESPONSE:
                {
                    // 控制应答 (0x01) - 服务器响应控制请求
                    if (recv_frame.length >= 3)
                    {
                        ts_control_response_data *resp = (ts_control_response_data *)recv_frame.data;
                        SEGGER_RTT_printf(0, "Control response received: action=0x%02X, response=0x%02X, error=0x%02X\r\n",
                                          resp->action, resp->response, resp->error_code);

                        // 检查是否匹配当前待处理的请求
                        if (control_request_state.pending && control_request_state.action == resp->action)
                        {
                            control_request_state.response_received = 1;
                            control_request_state.response_result = resp->response;
                            control_request_state.action = resp->action;

                            if (control_request_state.response_result != 1)
                            {
                                ws_err_code = resp->error_code;
                            }

                            control_request_state.pending = 0; // 清除请求
                            SEGGER_RTT_printf(0, "Control request completed: result=%d\r\n", resp->response);
                        }
                    }

                    break;
                }

                case CMD_HEARTBEAT_REQUEST:
                {
                    // 心跳请求 (0x02) - 服务器请求
                    if (recv_frame.length >= 2)
                    {
                        ts_heartbeat_request_data *req = (ts_heartbeat_request_data *)recv_frame.data;
                        SEGGER_RTT_printf(0, "Heartbeat request: status=0x%02X, error=0x%02X\r\n", req->status_code, req->error_code);
                        ws_heart_status = req->status_code;
                        ws_err_code = req->error_code;

                        if (ws_heart_status == WS_STATUS_CHARG)
                        {
                            if (!self_check_done)
                            {
                                self_check_done = 1;
                                self_check_start_tick = xTaskGetTickCount();
                                SEGGER_RTT_printf(0, "自检启动...\r\n");
                            }
                        }
                        else
                        {
                            // 不是充电中，清除自检标志
                            self_check_done = 0;
                        }
                    }

                    // 准备心跳应答数据 - 使用实际系统变量
                    ts_heartbeat_response_data hb_resp;
                    // 实时电流（从输出电流获取，单位1A）
                    hb_resp.real_current = charge_data_info.output_cur;
                    // 实时电压（从输出电压获取，单位1V）
                    hb_resp.real_voltage = charge_data_info.output_vol;
                    // 最大功率（从默认配置获取，单位1W）
                    hb_resp.max_power = charge_data_info.default_demand_pow;
                    // 最大电流（从默认配置获取，单位1A）
                    hb_resp.max_current = charge_data_info.default_demand_cur;
                    // 继电器状态（0=断开，1=闭合）- 从GPIO输出状态获取
                    // KA_L或KA_N任一闭合表示充电继电器闭合
                    ptsGPIOOutputData gpio_out = GetGPIOOutputData();
                    hb_resp.relay_status = (gpio_out->GPIOOutDataBit.KA_L || gpio_out->GPIOOutDataBit.KA_N) ? 1 : 0;
                    // 错误码（从系统故障代码获取，0=无故障）
                    hb_resp.error_code = charge_data_info.fault_code;
                    SEGGER_RTT_printf(0, "Sending heartbeat response: I=%dA, U=%dV, P=%dW, Status=%d\r\n",
                                      hb_resp.real_current, hb_resp.real_voltage,
                                      hb_resp.max_power, hb_resp.relay_status);
                    Protocol_SendFrame(CMD_HEARTBEAT_RESPONSE, (uint8_t *)&hb_resp, sizeof(hb_resp));
                    break;
                }

                default:
                    SEGGER_RTT_printf(0, "Unknown frame type: 0x%02X, data_len=%d\r\n", recv_frame.type, recv_frame.length - 1);
                    break;
                }
            }
            else
            {
                SEGGER_RTT_printf(0, "Protocol frame parse error\r\n");
            }
        }
    }
}

/**
 * @brief 获取连接状态
 */
uint8_t Protocol_GetConnectStatus(void)
{
    return charge_data_info.connect_flag;
}

/**
 * @brief 重置协议状态
 */
void Protocol_Reset(void)
{
    charge_data_info.connect_flag = 0;
    // 重置其他状态...
}

/**
 * @brief 协议发送任务
 * 发送心跳请求和控制请求（带重发机制）
 */
static void protocol_send_task(void *pvParameters)
{
    TickType_t last_heartbeat_time = xTaskGetTickCount();

    while (1)
    {
        TickType_t current_time = xTaskGetTickCount();

        // 处理控制请求发送和重发
        if (control_request_state.pending && !control_request_state.response_received)
        {
            // 检查是否需要发送或重发 (200ms间隔)
            if ((current_time - control_request_state.last_send_time) >= pdMS_TO_TICKS(200))
            {
                // 准备控制请求数据
                ts_control_request_data ctrl_req;
                ctrl_req.action = control_request_state.action;
                ctrl_req.param = control_request_state.param;

                // 发送控制请求
                if (Protocol_SendFrame(CMD_CONTROL_REQUEST, (uint8_t *)&ctrl_req, sizeof(ctrl_req)) == 0)
                {
                    control_request_state.last_send_time = current_time;
                    control_request_state.retry_count++;
                    SEGGER_RTT_printf(0, "Send control request: action=0x%02X, param=%d, retry=%d\r\n",
                                      ctrl_req.action, ctrl_req.param, control_request_state.retry_count);
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100)); // 100ms检查一次，提高响应速度
    }
}

