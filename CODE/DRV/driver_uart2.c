#include "driver_uart2.h"
#include "ring_buffer.h"
#include "at_command.h"
#include "FreeRTOS.h"
#include "semphr.h"

SemaphoreHandle_t xUart2Mutex;
static uint8_t gt_uart2_databuf[UART2_RX_SIZE];
ts_uart2_data gt_uart2_rcv_data;

QueueHandle_t uart2_message_queue;

void uart2_message_queue_create(void)
{
	uart2_message_queue = xQueueCreate(4, 4);
}

BaseType_t uart2_message_queue_put(uint32_t pvBuffer, TickType_t xTicksToWait)
{
	static BaseType_t xHigherPriorityTaskWoken = pdFALSE;

	return xQueueSendFromISR(uart2_message_queue, &pvBuffer, &xHigherPriorityTaskWoken);
}

BaseType_t  uart2_message_queue_get(uint32_t *pvBuffer, TickType_t xTicksToWait)
{
	return xQueueReceive(uart2_message_queue, pvBuffer, xTicksToWait);
}


void driver_uart2_init(unsigned int baudrate)
{
    //打开GPIOB和USART2，AF的时钟
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_USART2, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
    RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_DMA1, ENABLE);

	GPIO_ConfigPinRemap(GPIO_RMP3_USART2, ENABLE);

    //GPIO初始化，PB4(TX)复用推挽输出,PB5(RX)上拉输入,
    GPIO_InitType GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_4;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);
    
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IN_FLOATING; // GPIO_Mode_IPU
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_5;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);

    //usart初始化，使能TX和RX，波特率由函数参数给，无硬件流控制，无奇偶，停止位1，字长8位
    USART_InitType USART_InitStruct;
    USART_InitStruct.Mode=USART_MODE_TX | USART_MODE_RX;
    USART_InitStruct.BaudRate=baudrate;
    USART_InitStruct.HardwareFlowControl=USART_HFCTRL_NONE;
    USART_InitStruct.Parity=USART_PE_NO;
    USART_InitStruct.StopBits=USART_STPB_1;
    USART_InitStruct.WordLength=USART_WL_8B;
    USART_Init(USART2, &USART_InitStruct);

    //初始化中断，使能usart2的中断，抢占和响应优先级都给1
    NVIC_InitType NV_InitStruct;
    NV_InitStruct.NVIC_IRQChannel=USART2_IRQn;
    NV_InitStruct.NVIC_IRQChannelPreemptionPriority=3;
    NV_InitStruct.NVIC_IRQChannelSubPriority=0;
	NV_InitStruct.NVIC_IRQChannelCmd=ENABLE;
    NVIC_Init(&NV_InitStruct);

    DMA_InitType DMA_InitStructure;

    /* USARTy_Tx_DMA_Channel (triggered by USARTy Tx event) Config */
    DMA_DeInit(DMA1_CH6);
    DMA_InitStructure.PeriphAddr     = (USART2_BASE + 0x04);
    DMA_InitStructure.MemAddr        = (uint32_t)gt_uart2_databuf;
    DMA_InitStructure.Direction      = DMA_DIR_PERIPH_SRC;
    DMA_InitStructure.BufSize        = UART2_RX_SIZE;
    DMA_InitStructure.PeriphInc      = DMA_PERIPH_INC_DISABLE;
    DMA_InitStructure.DMA_MemoryInc  = DMA_MEM_INC_ENABLE;
    DMA_InitStructure.PeriphDataSize = DMA_PERIPH_DATA_SIZE_BYTE;
    DMA_InitStructure.MemDataSize    = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.CircularMode   = DMA_MODE_NORMAL;
    DMA_InitStructure.Priority       = DMA_PRIORITY_HIGH;
    DMA_InitStructure.Mem2Mem        = DMA_M2M_DISABLE;
    DMA_Init(DMA1_CH6, &DMA_InitStructure);
	
	DMA_RequestRemap(DMA1_REMAP_USART2_RX, DMA1, DMA1_CH6, ENABLE);
	
	DMA_EnableChannel(DMA1_CH6, ENABLE);
	USART_EnableDMA(USART2, USART_DMAREQ_RX, ENABLE);
	USART_ConfigInt(USART2, USART_INT_IDLEF, ENABLE);
	    
    //开启串口中断
    USART_ConfigInt(USART2,USART_INT_RXDNE,ENABLE);//输入寄存器非空
		
	USART_Enable(USART2,ENABLE);

    uart2_message_queue_create();
    if (uart2_message_queue == NULL) {
        // 输出错误信息或处理
        while(1); // 暂停以观察
    }

    xUart2Mutex = xSemaphoreCreateMutex();
    if (xUart2Mutex == NULL) {
        // 错误处理
        while(1);
    }

	// ring_buffer_init(&test_buffer);
}
	
int fputc(int ch, FILE *f)
{
	USART_SendData(USART2, (uint8_t)ch);
	while (RESET == USART_GetFlagStatus(USART2, USART_FLAG_TXDE));
	return ch;
}

// void driver_uart2_write(uint8_t *data, uint16_t length)
// {
// 	for(int i = 0; i < length; i++)
// 	{
// 		USART_SendData(USART2, data[i]);
// 		while(RESET == USART_GetFlagStatus(USART2, USART_FLAG_TXDE));
// 	}
// }

void driver_uart2_write(uint8_t *data, uint16_t length)
{
    // 等待获取互斥量（阻塞直到获取成功）
    if (xSemaphoreTake(xUart2Mutex, portMAX_DELAY) == pdTRUE) 
    {
        for(int i = 0; i < length; i++) 
        {
            USART_SendData(USART2, data[i]);
            while(RESET == USART_GetFlagStatus(USART2, USART_FLAG_TXDE));
        }
        // 释放互斥量
        xSemaphoreGive(xUart2Mutex);
    }
}

// void USART2_IRQHandler(void) 
// {
// 	char c;
	
// 	if (USART_GetIntStatus(USART2, USART_INT_RXDNE) != RESET)
//     {		
// 		USART_ClrIntPendingBit(USART2,USART_FLAG_RXDNE);
// 		c = USART_ReceiveData(USART2);
// 		ring_buffer_write(c, &test_buffer); // 将数据保存到环形缓冲区中
//     }
// }

void USART2_IRQHandler(void)
{
	if(USART_GetIntStatus(USART2, USART_INT_IDLEF) != RESET)
	{	
		USART_ClrIntPendingBit(USART2, USART_INT_IDLEF);
		USART_ReceiveData(USART2);	
		
		DMA_EnableChannel(DMA1_CH6, DISABLE);
			
		gt_uart2_rcv_data.length = UART2_RX_SIZE - DMA_GetCurrDataCounter(DMA1_CH6); //计算数据长度
		memcpy(gt_uart2_rcv_data.data, gt_uart2_databuf, gt_uart2_rcv_data.length);
		memset(gt_uart2_databuf, 0, sizeof(gt_uart2_databuf));
		gt_uart2_rcv_data.flag = 1;	

		uart2_message_queue_put((uint32_t)&gt_uart2_rcv_data, 0);
		DMA_SetCurrDataCounter(DMA1_CH6, UART2_RX_SIZE);
		DMA_EnableChannel(DMA1_CH6, ENABLE);	
	}
}


