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

/* 全局变量 */
static QueueHandle_t protocol_rx_queue = NULL;
static TaskHandle_t protocol_send_task_handle = NULL;
static TaskHandle_t protocol_recv_task_handle = NULL;

uint8_t self_check_done = 0;
static TickType_t self_check_start_tick = 0;
te_ws_status ws_heart_status = {WS_STATUS_IDLE};
te_ws_errcode ws_err_code = {WS_ERR_IDLE};

/* 静态函数 */
static uint8_t calculate_checksum(uint8_t *data, uint16_t length);
static int8_t pack_protocol_frame(uint8_t type, uint8_t *data, uint16_t data_len,
                                  uint8_t *frame_buf, uint16_t *frame_len);
static int8_t parse_protocol_frame(uint8_t *recv_buf, uint16_t recv_len,
                                   ts_protocol_frame *frame);
static void protocol_send_task(void *pvParameters);
static void protocol_recv_task(void *pvParameters);

/* 初始化协议处理模块 */
void ProtocolHandler_Init(void)
{
    SEGGER_RTT_printf(0, "[ProtocolHandler_Init] Starting initialization...\r\n");
    protocol_rx_queue = xQueueCreate(10, sizeof(ts_protocol_frame));

    if (protocol_rx_queue == NULL)
    {
        SEGGER_RTT_printf(0, "[ProtocolHandler_Init] Protocol RX Queue create FAILED!\r\n");
        return;
    }

    SEGGER_RTT_printf(0, "[ProtocolHandler_Init] Protocol RX Queue created OK\r\n");
    BaseType_t ret1 = xTaskCreate(protocol_send_task, "ProtocolSend", 512, NULL, 2, &protocol_send_task_handle);
    BaseType_t ret2 = xTaskCreate(protocol_recv_task, "ProtocolRecv", 512, NULL, 1, &protocol_recv_task_handle);

    if (ret1 == pdPASS)
    {
        SEGGER_RTT_printf(0, "[ProtocolHandler_Init] Send task created OK (priority=2)\r\n");
    }
    else
    {
        SEGGER_RTT_printf(0, "[ProtocolHandler_Init] Send task create FAILED!\r\n");
    }

    if (ret2 == pdPASS)
    {
        SEGGER_RTT_printf(0, "[ProtocolHandler_Init] Recv task created OK (priority=1)\r\n");
    }
    else
    {
        SEGGER_RTT_printf(0, "[ProtocolHandler_Init] Recv task create FAILED!\r\n");
    }

    SEGGER_RTT_printf(0, "[ProtocolHandler_Init] Protocol Handler initialization complete!\r\n");
		static uint16_t arr =0;
//		if(arr == 0)
//		{
//			Protocol_SendControlRequest(2, 15);
//			arr=1;
//		}
}

/* 计算校验和 */
static uint8_t calculate_checksum(uint8_t *data, uint16_t length)
{
    uint8_t checksum = 0;

    for (uint16_t i = 0; i < length; i++)
    {
        checksum += data[i];
    }

    return checksum;
}

/* 打包协议帧 */
/* 帧格式: 帧头(2B) | 长度(2B) | 类型(1B) | 数据(NB) | 校验(1B) */
static int8_t pack_protocol_frame(uint8_t type, uint8_t *data, uint16_t data_len,
                                  uint8_t *frame_buf, uint16_t *frame_len)
{
    if (data_len > PROTOCOL_MAX_FRAME_LEN - 6)
    {
        return -1;
    }

    uint16_t offset = 0;
    uint8_t checksum_data[256];
    uint16_t checksum_len = 0;
    
    // 打包协议帧（新协议）
    // 帧格式: Head(2B) | Length(2B) | Type(1B) | Data(NB) | Checksum(1B)
    // Length字段 = Head(2) + Length(2) + Type(1) + Data(N)
    
    frame_buf[offset++] = PROTOCOL_FRAME_HEAD1;
    frame_buf[offset++] = PROTOCOL_FRAME_HEAD2;
    // 新协议：长度字段 = Head(2) + Length(2) + Type(1) + Data(N)
    uint16_t total_len = 5 + data_len;
    // 小端序：低字节在前，高字节在后
    frame_buf[offset++] = total_len & 0xFF;           // 低字节
    frame_buf[offset++] = (total_len >> 8) & 0xFF;    // 高字节
    frame_buf[offset++] = type;
    checksum_data[checksum_len++] = type;

    if (data_len > 0)
    {
        memcpy(&frame_buf[offset], data, data_len);
        memcpy(&checksum_data[checksum_len], data, data_len);
        offset += data_len;
        checksum_len += data_len;
    }

    // 校验和 = 累加 Type + Data（不包括Head、Length、Checksum）
    uint8_t checksum = calculate_checksum(checksum_data, checksum_len);
    frame_buf[offset++] = checksum;
    *frame_len = offset;
    return 0;
}

/* 解析协议帧 */
/* 帧格式: 帧头(2B) | 长度(2B) | 类型(1B) | 数据(NB) | 校验(1B) */
static int8_t parse_protocol_frame(uint8_t *recv_buf, uint16_t recv_len,
                                   ts_protocol_frame *frame)
{
    if (recv_len < 6)
    {
        return -1;
    }

    if (recv_buf[0] != PROTOCOL_FRAME_HEAD1 || recv_buf[1] != PROTOCOL_FRAME_HEAD2)
    {
        return -1;
    }

    frame->head1 = recv_buf[0];
    frame->head2 = recv_buf[1];
    // 小端序：recv_buf[2]是低字节，recv_buf[3]是高字节
    frame->length = recv_buf[2] | ((uint16_t)recv_buf[3] << 8);

    // 新协议验证：frame->length 已包括 Head(2) + Length(2) + Type(1) + Data(N)
    // 所以：frame->length + Checksum(1) = recv_len
    if (frame->length + 1 != recv_len)
    {
        return -1;
    }

    frame->type = recv_buf[4];
    // 新协议：length = Head(2) + Length(2) + Type(1) + Data(N)
    // 所以 data_len = length - 5
    uint16_t data_len = frame->length - 5;

    if (data_len > 0)
    {
        memcpy(frame->data, &recv_buf[5], data_len);
    }

    frame->checksum = recv_buf[recv_len - 1];
    uint8_t checksum_data[256];
    checksum_data[0] = frame->type;

    if (data_len > 0)
    {
        memcpy(&checksum_data[1], frame->data, data_len);
    }

    // 校验和 = 累加 Type(1B) + Data(NB)，总长度 = 1 + data_len
    uint8_t calc_checksum = calculate_checksum(checksum_data, 1 + data_len);

    if (calc_checksum != frame->checksum)
    {
        SEGGER_RTT_printf(0, "Checksum failed: calc=0x%02X, recv=0x%02X\r\n",
                          calc_checksum, frame->checksum);
        return -1;
    }

    return 0;
}

/* 发送协议帧 */
int8_t Protocol_SendFrame(uint8_t type, uint8_t *data, uint16_t data_len)
{
    uint8_t frame_buf[PROTOCOL_MAX_FRAME_LEN];
    uint16_t frame_len = 0;

    if (pack_protocol_frame(type, data, data_len, frame_buf, &frame_len) != 0)
    {
        SEGGER_RTT_printf(0, "Pack protocol frame failed\r\n");
        return -1;
    }

//    // 根据新协议，解析并打印发送帧的详细信息
//    // 帧格式：Head(2) + Length(2) + Type(1) + Data(N) + Checksum(1)
//    uint16_t frame_length = frame_buf[2] | ((uint16_t)frame_buf[3] << 8);
//    SEGGER_RTT_printf(0, "[TX Protocol] Send frame: type=0x%02X, protocol_length=%d, total_len=%d bytes\r\n", 
//                     type, frame_length, frame_len);
//    SEGGER_RTT_printf(0, "[TX Protocol] Frame data: ");
//    for (int i = 0; i < frame_len && i < 50; i++) {
//        SEGGER_RTT_printf(0, "%02X ", frame_buf[i]);
//    }
//    SEGGER_RTT_printf(0, "\r\n");

    driver_uart2_write(frame_buf, frame_len);
    return 0;
}

/* 接收协议帧 */
int8_t Protocol_ReceiveFrame(void *frame, TickType_t timeout)
{
    ts_protocol_frame *recv_frame = (ts_protocol_frame *)frame;

    if (xQueueReceive(protocol_rx_queue, recv_frame, timeout) == pdPASS)
    {
        return 0;
    }

    return -1;
}

/* 发送控制请求 */
int8_t Protocol_SendControlRequest(uint8_t action, uint16_t param)
{
    if (control_request_state.pending)
    {
        SEGGER_RTT_printf(0, "Control request already pending\r\n");
        return -1;
    }

    control_request_state.pending = 1;
    control_request_state.action = action;
    control_request_state.param = param;
    control_request_state.last_send_time = 0;
    control_request_state.retry_count = 0;
    control_request_state.response_received = 0;
    control_request_state.response_result = 0;
    SEGGER_RTT_printf(0, "Control request: action=%d, param=%d\r\n", action, param);
    return 0;
}

/* 获取控制请求状态 */
uint8_t Protocol_GetControlRequestStatus(void)
{
    if (!control_request_state.pending)
    {
        return 0;
    }

    if (control_request_state.response_received)
    {
        return (control_request_state.response_result == 1) ? 2 : 3;
    }

    if ((xTaskGetTickCount() - control_request_state.last_send_time) >= pdMS_TO_TICKS(1000))
    {
        control_request_state.pending = 0;
        SEGGER_RTT_printf(0, "Control request timeout\r\n");
        return 4;
    }

    return 1;
}

/* 获取连接状态 */
uint8_t Protocol_GetConnectStatus(void)
{
    return charge_data_info.connect_flag;
}

/* 重置协议状态 */
void Protocol_Reset(void)
{
    charge_data_info.connect_flag = 0;
}

/* 自检函数 */
void Protocol_SelfTest(void)
{
    SEGGER_RTT_printf(0, "Self test started\r\n");
}

/* 接收任务 */
static void protocol_recv_task(void *pvParameters)
{
    ts_protocol_frame recv_frame;
    ts_uart2_data uart2_frame;  // 直接接收完整的帧数据结构体
    SEGGER_RTT_printf(0, "[recv_task] Task created and running\r\n");

    while (1)
    {
//        SEGGER_RTT_printf(0, "[recv_task] Waiting for UART2 queue...\r\n");
        // 从队列接收完整的帧数据（不是指针）
        // 使用 5000ms 超时而不是 portMAX_DELAY，便于诊断问题
        BaseType_t queue_result = uart2_message_queue_get(&uart2_frame, pdMS_TO_TICKS(50));

        if (queue_result != pdPASS)
        {
//            SEGGER_RTT_printf(0, "[recv_task] Queue timeout (no data received in 5000ms)\r\n");
            continue;
        }

        SEGGER_RTT_printf(0, "[recv_task] Queue received! data len=%d\r\n", uart2_frame.length);
        
        // 诊断：打印接收到的数据
        SEGGER_RTT_printf(0, "[recv_task] Received frame: length=%d, flag=%d, data[0]=0x%02X, data[1]=0x%02X\r\n",
                          uart2_frame.length, uart2_frame.flag, 
                          uart2_frame.length > 0 ? uart2_frame.data[0] : 0,
                          uart2_frame.length > 1 ? uart2_frame.data[1] : 0);

        // 解析协议帧：uart2_frame包含完整的帧数据
        if (parse_protocol_frame(uart2_frame.data, uart2_frame.length, &recv_frame) == 0)
        {
            if (xQueueSend(protocol_rx_queue, &recv_frame, 0) != pdPASS)
            {
                SEGGER_RTT_printf(0, "RX queue full\r\n");
            }

            switch (recv_frame.type)
            {
            case CMD_CONTROL_RESPONSE:
            {
                if (recv_frame.length >= 3)
                {
                    ts_control_response_data *resp =
                        (ts_control_response_data *)recv_frame.data;
                    SEGGER_RTT_printf(0, "Ctrl resp: action=0x%02X res=0x%02X\r\n",
                                      resp->action, resp->response);

                    if (control_request_state.pending &&
                            control_request_state.action == resp->action)
                    {
                        control_request_state.response_received = 1;
                        control_request_state.response_result = resp->response;

                        if (control_request_state.response_result != 1)
                        {
                            ws_err_code = resp->error_code;
                        }

                        control_request_state.pending = 0;
                    }
                }

                break;
            }

            case CMD_HEARTBEAT_REQUEST:
            {
                if (recv_frame.length >= 2)
                {
                    ts_heartbeat_request_data *req =
                        (ts_heartbeat_request_data *)recv_frame.data;
                    SEGGER_RTT_printf(0, "HB req: status=0x%02X\r\n",
                                      req->status_code);
                    ws_heart_status = req->status_code;
                    ws_err_code = req->error_code;

                    if (ws_heart_status == WS_STATUS_CHARG)
                    {
                        if (!self_check_done)
                        {
                            self_check_done = 1;
                            self_check_start_tick = xTaskGetTickCount();
                            SEGGER_RTT_printf(0, "Self-check started\r\n");
                        }
                    }
                    else
                    {
                        self_check_done = 0;
                    }
                }

                ts_heartbeat_response_data hb_resp;
                hb_resp.real_current = charge_data_info.output_cur;
                hb_resp.real_voltage = charge_data_info.output_vol;
                hb_resp.max_power = 0;
                hb_resp.max_current = 32;
                ptsGPIOOutputData gpio_out = GetGPIOOutputData();
                hb_resp.relay_status =
                    (gpio_out->GPIOOutDataBit.KA_L ||
                     gpio_out->GPIOOutDataBit.KA_N) ? 1 : 0;
                hb_resp.error_code = charge_data_info.fault_code;
                Protocol_SendFrame(CMD_HEARTBEAT_RESPONSE,
                                   (uint8_t *)&hb_resp, sizeof(hb_resp));
                break;
            }

            default:
                SEGGER_RTT_printf(0, "Unknown type: 0x%02X\r\n", recv_frame.type);
                break;
            }
        }
        else
        {
            SEGGER_RTT_printf(0, "Parse frame error\r\n");
        }
    }
}


/* 发送任务 */
static void protocol_send_task(void *pvParameters)
{
    while (1)
    {
        TickType_t current_time = xTaskGetTickCount();

        if (control_request_state.pending && !control_request_state.response_received)
        {
            if ((current_time - control_request_state.last_send_time) >= pdMS_TO_TICKS(400))
            {
                ts_control_request_data ctrl_req;
                ctrl_req.action = control_request_state.action;
                ctrl_req.param_l = (control_request_state.param>>8)&0xff;
								ctrl_req.param_h = control_request_state.param&0xff;
                if (Protocol_SendFrame(CMD_CONTROL_REQUEST,
                                       (uint8_t *)&ctrl_req, sizeof(ctrl_req)) == 0)
                {
                    control_request_state.last_send_time = current_time;
                    control_request_state.retry_count++;
                    SEGGER_RTT_printf(0, "Send ctrl: action=0x%02X retry=%d ctrl_req.param_l=0x%02X ctrl_req.param_h=0x%02X\r\n",
                                      ctrl_req.action, control_request_state.retry_count,ctrl_req.param_l,ctrl_req.param_h);
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
