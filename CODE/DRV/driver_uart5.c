#include "driver_uart5.h"
#include "ring_buffer.h"
#include "at_command.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "SEGGER_RTT.h"

uint8_t gt_uart5_databuf[UART5_RX_SIZE];
uint8_t gt_uart5_buf_len;

ts_uart5_data gt_uart5_rcv_data;



SemaphoreHandle_t xUart5Mutex;

QueueHandle_t uart5_message_queue;


void uart5_message_queue_create(void)
{
	// 创建队列，存放指向ts_uart5_data的指针
	uart5_message_queue = xQueueCreate(4, sizeof(ts_uart5_data *));//
}

// 从UART5中断中发送数据指针到队列
BaseType_t uart5_message_queue_put(ts_uart5_data *pvBuffer, TickType_t xTicksToWait)
{
    // ISR中发送队列消息，需要返回是否唤醒高优先级任务标志
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    (void)xTicksToWait;
	return xQueueSendFromISR(uart5_message_queue, &pvBuffer, &xHigherPriorityTaskWoken);
}

// 从队列接收UART5数据指针
BaseType_t uart5_message_queue_get(ts_uart5_data **pvBuffer, TickType_t xTicksToWait)
{
	return xQueueReceive(uart5_message_queue, pvBuffer, xTicksToWait);
}


void driver_uart5_init(unsigned int baudrate)
{
    // 使能GPIOB、UART5和DMA1时钟
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_UART5, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
    RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_DMA1, ENABLE);

	GPIO_ConfigPinRemap(GPIO_RMP3_UART5, ENABLE);

    // GPIO初始化：PB8(TX)推挽输出，PB9(RX)浮空输入
    GPIO_InitType GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_8;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IN_FLOATING; // GPIO_Mode_IPU
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_9;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);

    // UART5串口初始化：115200波特率，8位数据，1停止位，无校验
    USART_InitType USART_InitStruct;
    USART_InitStruct.Mode=USART_MODE_TX | USART_MODE_RX;
    USART_InitStruct.BaudRate=baudrate;
    USART_InitStruct.HardwareFlowControl=USART_HFCTRL_NONE;
    USART_InitStruct.Parity=USART_PE_NO;
    USART_InitStruct.StopBits=USART_STPB_1;
    USART_InitStruct.WordLength=USART_WL_8B;
    USART_Init(UART5, &USART_InitStruct);

    //初始化中断，使能usart2的中断，抢占和响应优先级都给1
    NVIC_InitType NV_InitStruct;
    NV_InitStruct.NVIC_IRQChannel=UART5_IRQn;
    NV_InitStruct.NVIC_IRQChannelPreemptionPriority=3;
    NV_InitStruct.NVIC_IRQChannelSubPriority=0;
	NV_InitStruct.NVIC_IRQChannelCmd=ENABLE;
    NVIC_Init(&NV_InitStruct);

    DMA_InitType DMA_InitStructure;

    // DMA1通道6配置，用于UART5接收（从UART5串口寄存器读入内存）
    DMA_DeInit(DMA1_CH6);
    DMA_InitStructure.PeriphAddr     = (uint32_t)&UART5->DAT;
    DMA_InitStructure.MemAddr        = (uint32_t)gt_uart5_databuf;
    DMA_InitStructure.Direction      = DMA_DIR_PERIPH_SRC;
    DMA_InitStructure.BufSize        = UART5_RX_SIZE;
    DMA_InitStructure.PeriphInc      = DMA_PERIPH_INC_DISABLE;
    DMA_InitStructure.DMA_MemoryInc  = DMA_MEM_INC_ENABLE;
    DMA_InitStructure.PeriphDataSize = DMA_PERIPH_DATA_SIZE_BYTE;
    DMA_InitStructure.MemDataSize    = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.CircularMode   = DMA_MODE_NORMAL;
    DMA_InitStructure.Priority       = DMA_PRIORITY_HIGH;
    DMA_InitStructure.Mem2Mem        = DMA_M2M_DISABLE;
    DMA_Init(DMA1_CH6, &DMA_InitStructure);

	DMA_RequestRemap(DMA1_REMAP_UART5_RX, DMA1, DMA1_CH6, ENABLE);

	DMA_EnableChannel(DMA1_CH6, ENABLE);
	// 使能UART5的DMA接收和IDLE帧中断
	USART_EnableDMA(UART5, USART_DMAREQ_RX, ENABLE);

	USART_ConfigInt(UART5, USART_INT_IDLEF, ENABLE);
//开启串口中断 
USART_ConfigInt(UART5,USART_INT_RXDNE,ENABLE);//输入寄存器非空

	USART_Enable(UART5, ENABLE);

    uart5_message_queue_create();
    if (uart5_message_queue == NULL) {
        // 创建消息队列失败
        while(1);
    }

    xUart5Mutex = xSemaphoreCreateMutex();
    if (xUart5Mutex == NULL) {
        // 创建互斥信号量失败
        while(1);
    }
		//NVIC_SetPendingIRQ(UART5_IRQn);
}


void driver_uart5_write(uint8_t *data, uint16_t length)
{
    // 获取互斥信号量，保证发送线程安全
    if (xSemaphoreTake(xUart5Mutex, portMAX_DELAY) == pdTRUE)
    {
        for(int i = 0; i < length; i++)
        {
            USART_SendData(UART5, data[i]);
            while(RESET == USART_GetFlagStatus(UART5, USART_FLAG_TXDE));
        }
        // 释放互斥信号量
        xSemaphoreGive(xUart5Mutex);
    }
}


void UART5_IRQHandler(void)
{
	// 调试：标记进入中断
	SEGGER_RTT_printf(0, "UART5_IRQHandler entered\r\n");

	// 检测UART5 IDLE中断（标志帧接收完成）
	if(USART_GetIntStatus(UART5, USART_INT_IDLEF) != RESET)
	{
		SEGGER_RTT_printf(0, "IDLE interrupt detected\r\n");
		// 先读取数据清除IDLE标志（这个顺序很关键）
		USART_ReceiveData(UART5);
		// 然后清除中断标志
		USART_ClrIntPendingBit(UART5, USART_INT_IDLEF);

		// 调试：打印DMA接收到的原始数据前10字节
		for(int i=0;i<10;i++)
		{
		    SEGGER_RTT_printf(0,"DMA%02X\r\n ", gt_uart5_databuf[i]);
		}

		// 禁用DMA通道，防止继续接收
		DMA_EnableChannel(DMA1_CH6, DISABLE);

		// 延时保证DMA完全停止
		for(volatile int i = 0; i < 50; i++);

		// 计算实际接收数据长度并复制到结构体
		gt_uart5_rcv_data.length = UART5_RX_SIZE - DMA_GetCurrDataCounter(DMA1_CH6);
		memcpy(gt_uart5_rcv_data.data, gt_uart5_databuf, gt_uart5_rcv_data.length);
		memset(gt_uart5_databuf, 0, sizeof(gt_uart5_databuf));
		gt_uart5_rcv_data.flag = 1;

        // 向队列发送接收数据结构体的地址
        uart5_message_queue_put(&gt_uart5_rcv_data, 0);
		// 重新设置DMA计数器并重新启动DMA接收
		DMA_SetCurrDataCounter(DMA1_CH6, UART5_RX_SIZE);
		DMA_EnableChannel(DMA1_CH6, ENABLE);
	}
}

