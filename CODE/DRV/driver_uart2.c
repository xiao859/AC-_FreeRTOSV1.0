#include "driver_uart2.h"
#include "ring_buffer.h"
#include "at_command.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "SEGGER_RTT.h"

/* 全局变量 */
ts_uart2_rx_state uart2_rx_state = {0};        // UART2接收状态机状态
ts_uart2_data gt_uart2_rcv_data = {0};         // 接收数据结构体（兼容旧代码）
SemaphoreHandle_t xUart2Mutex = NULL;          // UART2互斥信号量
QueueHandle_t uart2_message_queue = NULL;      // UART2消息队列

/* ISR执行进度追踪（防卡死调试） */
volatile static uint32_t uart2_isr_entry_count = 0;  // ISR进入次数
volatile static uint32_t uart2_queue_send_count = 0;  // xQueueSendFromISR调用次数
volatile static uint32_t uart2_queue_send_success = 0;  // xQueueSendFromISR成功次数
volatile static uint32_t uart2_frame_complete = 0;   // 完整帧接收次数

/* 校验和计算函数 */
static uint8_t calculate_checksum(uint8_t *data, uint16_t length)
{
    uint8_t checksum = 0;

    for (uint16_t i = 0; i < length; i++)
    {
        checksum += data[i];
    }

    return checksum;
}

/* 消息队列操作 */
void uart2_message_queue_create(void)
{
    // 创建队列，直接存储完整的ts_uart2_data结构体（不是指针）
    // 这样可以避免ISR中全局变量被覆盖导致的数据丢失问题
    uart2_message_queue = xQueueCreate(UART2_FRAME_QUEUE_SIZE, sizeof(ts_uart2_data));
}

// 从UART2中断中发送完整数据到队列（直接复制结构体，不是传指针）
// 注意：这样做的目的是让队列中存储的是完整的数据副本
// 避免ISR多次覆盖全局变量gt_uart2_rcv_data导致数据丢失
BaseType_t uart2_message_queue_put(const ts_uart2_data *pData, TickType_t xTicksToWait)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    (void)xTicksToWait;

    if (pData == NULL)
    {
        SEGGER_RTT_printf(0, "[UART2] ERROR: uart2_message_queue_put pData is NULL\r\n");
        return pdFAIL;
    }

    if (uart2_message_queue == NULL)
    {
        SEGGER_RTT_printf(0, "[UART2] ERROR: uart2_message_queue is NULL!\r\n");
        return pdFAIL;
    }

    //	SEGGER_RTT_printf(0, "[UART2] Before xQueueSendFromISR, queue at 0x%p\r\n", uart2_message_queue);
    BaseType_t result = xQueueSendFromISR(uart2_message_queue, (void *)pData, &xHigherPriorityTaskWoken);

    //	SEGGER_RTT_printf(0, "[UART2] After xQueueSendFromISR, result=%d\r\n", result);
    if (result != pdPASS)
    {
        SEGGER_RTT_printf(0, "[UART2] ERROR: xQueueSendFromISR failed, result=%d (queue full?)\r\n", result);
    }

    return result;
}

// 从队列接收UART2完整数据（接收结构体本身，而不是指针）
// 参数：pData - 指向ts_uart2_data的指针，用于接收队列中的数据
BaseType_t uart2_message_queue_get(ts_uart2_data *pData, TickType_t xTicksToWait)
{
    if (pData == NULL || uart2_message_queue == NULL)
    {
        return pdFAIL;
    }

    return xQueueReceive(uart2_message_queue, pData, xTicksToWait);
}

/* ISR状态调试函数 */
void uart2_debug_isr_stats(void)
{
    //	SEGGER_RTT_printf(0, "[UART2] ISR Statistics:\r\n");
    //	SEGGER_RTT_printf(0, "  - ISR entry count: %lu\r\n", uart2_isr_entry_count);
    //	SEGGER_RTT_printf(0, "  - Frame complete count: %lu\r\n", uart2_frame_complete);
    //	SEGGER_RTT_printf(0, "  - Queue send attempts: %lu\r\n", uart2_queue_send_count);
    //	SEGGER_RTT_printf(0, "  - Queue send success: %lu\r\n", uart2_queue_send_success);
    //	if (uart2_queue_send_count > 0) {
    //		SEGGER_RTT_printf(0, "  - Success rate: %d%%\r\n",
    //						  (uart2_queue_send_success * 100) / uart2_queue_send_count);
    //	}
    //	SEGGER_RTT_printf(0, "  - Queue handle: 0x%p\r\n", uart2_message_queue);
    //	SEGGER_RTT_printf(0, "  - Mutex handle: 0x%p\r\n\r\n", xUart2Mutex);
}

/* UART2初始化 - 单字节中断接收 */
void driver_uart2_init(unsigned int baudrate)
{
    // 使能GPIOB、UART5时钟
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_USART2, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
    GPIO_ConfigPinRemap(GPIO_RMP3_USART2, ENABLE);
    // GPIO初始化：PB8(TX)推挽输出，PB9(RX)浮空输入
    GPIO_InitType GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);
    // UART2串口初始化
    USART_InitType USART_InitStruct;
    USART_InitStruct.Mode = USART_MODE_TX | USART_MODE_RX;
    USART_InitStruct.BaudRate = baudrate;
    USART_InitStruct.HardwareFlowControl = USART_HFCTRL_NONE;
    USART_InitStruct.Parity = USART_PE_NO;
    USART_InitStruct.StopBits = USART_STPB_1;
    USART_InitStruct.WordLength = USART_WL_8B;
    USART_Init(USART2, &USART_InitStruct);
    // 配置UART2中断：优先级应该大于 configMAX_SYSCALL_INTERRUPT_PRIORITY（通常是6）
    // 使用优先级 6 以确保可以从ISR中调用FreeRTOS函数
    // ※关键：NVIC配置必须在USART_Enable前
    NVIC_InitType NV_InitStruct;
    NV_InitStruct.NVIC_IRQChannel = USART2_IRQn;
    NV_InitStruct.NVIC_IRQChannelPreemptionPriority = 6;  // ← 改为 6（之前0导致卡死）
    NV_InitStruct.NVIC_IRQChannelSubPriority = 0;
    NV_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NV_InitStruct);
    SEGGER_RTT_printf(0, "[UART2] ISR priority set to 6 (safe for FreeRTOS ISR calls)\r\n");
    // ※关键：只启用RXDNE中断（接收数据非空中断），用于单字节接收
    USART_ConfigInt(USART2, USART_INT_RXDNE, ENABLE);
    // ※关键：最后才使能UART2
    USART_Enable(USART2, ENABLE);
    // 初始化接收状态机
    uart2_rx_state.state = UART2_RX_STATE_IDLE;
    uart2_rx_state.frame_len = 0;
    uart2_rx_state.data_len = 0;
    uart2_rx_state.data_idx = 0;
    // 创建消息队列
    uart2_message_queue_create();

    if (uart2_message_queue == NULL)
    {
        // 创建消息队列失败
        while (1);
    }

    //	// 诊断信息
    //	SEGGER_RTT_printf(0, "[UART5] sizeof(ts_uart5_data)=%d bytes, UART5_FRAME_QUEUE_SIZE=%d\r\n",
    //					  sizeof(ts_uart5_data), UART5_FRAME_QUEUE_SIZE);
    // 创建互斥信号量
    xUart2Mutex = xSemaphoreCreateMutex();

    if (xUart2Mutex == NULL)
    {
        // 创建互斥信号量失败
        while (1);
    }
}

/* UART2发送数据 */
void driver_uart2_write(uint8_t *data, uint16_t length)
{
    // 获取互斥信号量，保证发送线程安全（10ms超时）
    if (xSemaphoreTake(xUart2Mutex, pdMS_TO_TICKS(10)) == pdTRUE)
    {
        for (int i = 0; i < length; i++)
        {
            uint32_t timeout = 0xFFFF;
            USART_SendData(USART2, data[i]);

            // 等待发送完成，带超时保护（避免无限等待）
            while ((RESET == USART_GetFlagStatus(USART2, USART_FLAG_TXDE)) && (timeout-- > 0));

            if (timeout == 0)
            {
                SEGGER_RTT_printf(0, "[UART2] Tx timeout at byte %d\r\n", i);
                break;
            }
        }

        // 释放互斥信号量
        xSemaphoreGive(xUart2Mutex);
    }
    else
    {
        SEGGER_RTT_printf(0, "[UART2] Mutex take timeout\r\n");
    }
}

/* UART2中断处理程序 - 单字节接收状态机 */
void USART2_IRQHandler(void)
{
    // 记录ISR进入次数
    uart2_isr_entry_count++;
    
    // 【硬件诊断】检查中断源
    uint32_t int_status = USART_GetIntStatus(USART2, USART_INT_RXDNE);
    uint32_t flag_status = USART_GetFlagStatus(USART2, USART_FLAG_RXDNE);
    
    // 如果进入ISR但没有RXDNE标志，说明是其他中断或误触发
    if (int_status == RESET && flag_status == RESET) {
        SEGGER_RTT_printf(0, "[UART2_ISR_DEBUG] ISR entered but NO RXDNE flag! Check other interrupt sources\r\n");
//        // 清除所有可能的中断标志
//        USART_ClearFlag(USART2, USART_FLAG_TXDE | USART_FLAG_RXDNE | USART_FLAG_CTS | USART_FLAG_DMA);
        return;
    }

    // 检测RXD非空中断
    if (int_status != RESET)
    {
        uint8_t rx_byte = (uint8_t)(USART_ReceiveData(USART2) & 0xFF);
//        // 显式清除RXDNE中断标志
//        USART_ClearIntPendingBit(USART2, USART_INT_RXDNE);
        // 首次进入中断时打印诊断信息
        //		static uint8_t first_irq = 1;
        //		if (first_irq) {
        //			SEGGER_RTT_printf(0, "[UART2] IRQHandler triggered! First byte: 0x%02X\r\n", rx_byte);
        //			first_irq = 0;
        //		}

        // 状态机处理
        switch (uart2_rx_state.state)
        {
        case UART2_RX_STATE_IDLE:

            // 等待帧头1（0xFA）
            if (rx_byte == PROTOCOL_FRAME_HEAD1)
            {
                uart2_rx_state.frame_buf[0] = rx_byte;
                uart2_rx_state.frame_len = 1;
                uart2_rx_state.state = UART2_RX_STATE_HEAD1;
                uart2_rx_state.checksum_calc = 0;
                SEGGER_RTT_printf(0, "[UART2] Head1 (0xFA) received\r\n");
            }

            break;

        case UART2_RX_STATE_HEAD1:

            // 等待帧头2（0xF5）
            if (rx_byte == PROTOCOL_FRAME_HEAD2)
            {
                uart2_rx_state.frame_buf[1] = rx_byte;
                uart2_rx_state.frame_len = 2;
                uart2_rx_state.state = UART2_RX_STATE_HEAD2;
                //				SEGGER_RTT_printf(0, "[UART5] Head2 (0xF5) received\r\n");
            }
            else
            {
                // 帧头错误，回到IDLE等待0xFA
                uart2_rx_state.state = UART2_RX_STATE_IDLE;

                if (rx_byte == PROTOCOL_FRAME_HEAD1)
                {
                    uart2_rx_state.frame_buf[0] = rx_byte;
                    uart2_rx_state.frame_len = 1;
                    uart2_rx_state.state = UART2_RX_STATE_HEAD1;
                }

                SEGGER_RTT_printf(0, "[UART2] Invalid head2, expected 0xF5, got 0x%02X\r\n", rx_byte);
            }

            break;

        case UART2_RX_STATE_HEAD2:
            // 接收长度高字节
            uart2_rx_state.frame_buf[2] = rx_byte;
            uart2_rx_state.frame_len = 3;
            uart2_rx_state.state = UART2_RX_STATE_LEN_HIGH;
            //			SEGGER_RTT_printf(0, "[UART5] Length high byte: 0x%02X\r\n", rx_byte);
            break;

        case UART2_RX_STATE_LEN_HIGH:
            // 接收长度低字节
            uart2_rx_state.frame_buf[3] = rx_byte;
            uart2_rx_state.frame_len = 4;
            // 计算数据长度（小端序：frame_buf[2]是低字节，frame_buf[3]是高字节）
            // 新协议：长度字段 = Head(2) + Length(2) + Type(1) + Data(N) 的总长度
            uint16_t total_len = uart2_rx_state.frame_buf[2] | ((uint16_t)uart2_rx_state.frame_buf[3] << 8);
            // 转换为内部使用的 data_len = Type(1) + Data(N) + Checksum(1)
            uart2_rx_state.data_len = total_len - 3;

            if (uart2_rx_state.data_len < 2 || uart2_rx_state.data_len > PROTOCOL_MAX_DATA_LEN + 2)
            {
                // 长度无效
                uart2_rx_state.state = UART2_RX_STATE_IDLE;
                SEGGER_RTT_printf(0, "[UART2] Invalid length: total=%d (after convert: %d)\r\n", total_len, uart2_rx_state.data_len);
                break;
            }

            uart2_rx_state.state = UART2_RX_STATE_LEN_LOW;
            SEGGER_RTT_printf(0, "[UART2] Total length: %d bytes, data_len: %d (type+data+checksum)\r\n", total_len,
                              uart2_rx_state.data_len);
            break;

        case UART2_RX_STATE_LEN_LOW:
            // 接收类型字节
            uart2_rx_state.frame_buf[4] = rx_byte;
            uart2_rx_state.frame_len = 5;
            uart2_rx_state.data_idx = 0;
            // 初始化校验和计算：从类型字节开始
            uart2_rx_state.checksum_calc = rx_byte;
            uart2_rx_state.state = UART2_RX_STATE_TYPE;
            //			SEGGER_RTT_printf(0, "[UART5] Type: 0x%02X\r\n", rx_byte);
            break;

        case UART2_RX_STATE_TYPE:

            // 接收数据字节，然后接收校验字节
            // data_len = Type(1) + Data(N) + Checksum(1)
            // 需要接收 data_len - 1 个字节，前 data_len - 2 个是数据（需累加），最后1个是校验和（不累加）
            if (uart2_rx_state.data_idx < uart2_rx_state.data_len - 2)
            {
                // 还在接收数据字节（需要累加到校验）
                uart2_rx_state.frame_buf[5 + uart2_rx_state.data_idx] = rx_byte;
                uart2_rx_state.checksum_calc += rx_byte;
                uart2_rx_state.data_idx++;
                uart2_rx_state.frame_len++;
                //				SEGGER_RTT_printf(0, "[UART5] Data[%d]=0x%02X, checksum_calc=0x%02X\r\n",
                //								  uart5_rx_state.data_idx - 1, rx_byte, uart5_rx_state.checksum_calc);
            }
            else if (uart2_rx_state.data_idx == uart2_rx_state.data_len - 2)
            {
                // 接收最后一个字节（校验和字节）
                uint8_t received_checksum = rx_byte;
                uart2_rx_state.frame_buf[5 + uart2_rx_state.data_idx] = rx_byte;
                uart2_rx_state.frame_len++;

                //				SEGGER_RTT_printf(0, "[UART5] Checksum received: 0x%02X, calculated: 0x%02X\r\n",
                //								  received_checksum, uart5_rx_state.checksum_calc);

                // 进行校验比较
                if (received_checksum == uart2_rx_state.checksum_calc)
                {
                    // 校验通过！完整帧已接收
                    uart2_frame_complete++;
                    gt_uart2_rcv_data.length = uart2_rx_state.frame_len;
                    memcpy(gt_uart2_rcv_data.data, uart2_rx_state.frame_buf, uart2_rx_state.frame_len);
                    gt_uart2_rcv_data.flag = 1;
                    // 放入队列前的诊断
                    SEGGER_RTT_printf(0, "[UART2] Before queue: gt_uart2_rcv_data.length=%d, data[0]=0x%02X, flag=%d\r\n",
                                      gt_uart2_rcv_data.length, gt_uart2_rcv_data.data[0], gt_uart2_rcv_data.flag);
                    // 记录队列发送尝试
                    uart2_queue_send_count++;
                    SEGGER_RTT_printf(0, "[UART2] About to call xQueueSendFromISR (attempt #%d)\r\n", uart2_queue_send_count);
                    // 放入队列并检查结果
                    BaseType_t put_result = uart2_message_queue_put(&gt_uart2_rcv_data, 0);

                    if (put_result == pdPASS)
                    {
                        uart2_queue_send_success++;
                        SEGGER_RTT_printf(0, "[UART2] ✓ Frame OK and queued! Length: %d bytes, Type: 0x%02X (success #%d)\r\n",
                                          uart2_rx_state.frame_len, uart2_rx_state.frame_buf[4], uart2_queue_send_success);
                    }
                    else
                    {
                        SEGGER_RTT_printf(0, "[UART2] ✗ Frame OK but queue put failed! result=%d\r\n", put_result);
                    }
                }
                else
                {
                    // 校验失败
                    SEGGER_RTT_printf(0, "[UART2] ✗ Checksum Error! Rx: 0x%02X, Calc: 0x%02X\r\n",
                                      received_checksum, uart2_rx_state.checksum_calc);
                }

                // 回到IDLE等待下一帧 - 完全重置所有状态变量
                uart2_rx_state.state = UART2_RX_STATE_IDLE;
                uart2_rx_state.frame_len = 0;
                uart2_rx_state.data_idx = 0;
                uart2_rx_state.data_len = 0;
                uart2_rx_state.checksum_calc = 0;
            }

            break;

        case UART2_RX_STATE_DATA:
            // 该状态不应该在新设计中被触发（校验已在TYPE中完成）
            uart2_rx_state.state = UART2_RX_STATE_IDLE;
            SEGGER_RTT_printf(0, "[UART2] Warning: Unexpected DATA state reached\r\n");
            break;

        default:
            // 异常状态，回到IDLE
            uart2_rx_state.state = UART2_RX_STATE_IDLE;
            SEGGER_RTT_printf(0, "[UART2] Abnormal state, reset to IDLE\r\n");
            break;
        }
    }
}
