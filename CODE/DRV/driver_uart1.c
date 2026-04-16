#include "driver_uart1.h"
#include "AES_Encrypt.h"
#include "Log.h"

//蓝牙功能
static uint8_t gt_uart1_databuf[UART1_RX_SIZE];
ts_uart1_data gt_uart1_rcv_data;

QueueHandle_t uart1_message_queue;

void uart1_message_queue_create(void)
{
	uart1_message_queue = xQueueCreate(4, 4);
}

BaseType_t uart1_message_queue_put(uint32_t pvBuffer, TickType_t xTicksToWait)
{
	static BaseType_t xHigherPriorityTaskWoken = pdFALSE;

	return xQueueSendFromISR(uart1_message_queue, &pvBuffer, &xHigherPriorityTaskWoken);
}

BaseType_t  uart1_message_queue_get(uint32_t *pvBuffer, TickType_t xTicksToWait)
{
	return xQueueReceive(uart1_message_queue, pvBuffer, xTicksToWait);
}

void driver_uart1_init(unsigned int baudrate)
{
    //打开GPIOB和USART2，AF的时钟
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_USART1, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
	RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_DMA1, ENABLE);

	GPIO_ConfigPinRemap(GPIO_RMP_USART1, ENABLE);

    //GPIO初始化，PB6(TX)复用推挽输出,PB7(RX)上拉输入,
    GPIO_InitType GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_6;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);
    
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IN_FLOATING; // GPIO_Mode_IPU
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_7;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);

    //usart初始化，使能TX和RX，波特率由函数参数给，无硬件流控制，无奇偶，停止位1，字长8位
    USART_InitType USART_InitStruct;
    USART_InitStruct.Mode=USART_MODE_TX | USART_MODE_RX;
    USART_InitStruct.BaudRate=baudrate;
    USART_InitStruct.HardwareFlowControl=USART_HFCTRL_NONE;
    USART_InitStruct.Parity=USART_PE_NO;
    USART_InitStruct.StopBits=USART_STPB_1;
    USART_InitStruct.WordLength=USART_WL_8B;
    USART_Init(USART1, &USART_InitStruct);

    //初始化中断，使能usart1的中断，抢占和响应优先级都给1
    NVIC_InitType NV_InitStruct;
    NV_InitStruct.NVIC_IRQChannel=USART1_IRQn;
    NV_InitStruct.NVIC_IRQChannelPreemptionPriority=3;
    NV_InitStruct.NVIC_IRQChannelSubPriority=0;
	NV_InitStruct.NVIC_IRQChannelCmd=ENABLE;
    NVIC_Init(&NV_InitStruct);
	
	
	
    DMA_InitType DMA_InitStructure;

    /* USARTy_Tx_DMA_Channel (triggered by USARTy Tx event) Config */
    DMA_DeInit(DMA1_CH5);
    DMA_InitStructure.PeriphAddr     = (USART1_BASE + 0x04);
    DMA_InitStructure.MemAddr        = (uint32_t)gt_uart1_databuf;
    DMA_InitStructure.Direction      = DMA_DIR_PERIPH_SRC;
    DMA_InitStructure.BufSize        = UART1_RX_SIZE;
    DMA_InitStructure.PeriphInc      = DMA_PERIPH_INC_DISABLE;
    DMA_InitStructure.DMA_MemoryInc  = DMA_MEM_INC_ENABLE;
    DMA_InitStructure.PeriphDataSize = DMA_PERIPH_DATA_SIZE_BYTE;
    DMA_InitStructure.MemDataSize    = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.CircularMode   = DMA_MODE_NORMAL;
    DMA_InitStructure.Priority       = DMA_PRIORITY_HIGH;
    DMA_InitStructure.Mem2Mem        = DMA_M2M_DISABLE;
    DMA_Init(DMA1_CH5, &DMA_InitStructure);
	
	DMA_RequestRemap(DMA1_REMAP_USART1_RX, DMA1, DMA1_CH5, ENABLE);
	
	DMA_EnableChannel(DMA1_CH5, ENABLE);
	USART_EnableDMA(USART1, USART_DMAREQ_RX, ENABLE);
	USART_ConfigInt(USART1, USART_INT_IDLEF, ENABLE);

	USART_Enable(USART1,ENABLE);
	
	uart1_message_queue_create();
}


void driver_uart1_write(uint8_t *data, uint8_t length)
{
	// 关闭中断
    __disable_irq();
	for(int i = 0; i < length; i++)
	{
		USART_SendData(USART1, data[i]);
		while(RESET == USART_GetFlagStatus(USART1, USART_FLAG_TXDE));
	}
	 // 重新开启中断
    __enable_irq();
}


void USART1_IRQHandler(void)
{
	if(USART_GetIntStatus(USART1, USART_INT_IDLEF) != RESET)
	{	
		USART_ClrIntPendingBit(USART1, USART_INT_IDLEF);
		USART_ReceiveData(USART1);	
		
		DMA_EnableChannel(DMA1_CH5, DISABLE);
			
		gt_uart1_rcv_data.length = UART1_RX_SIZE - DMA_GetCurrDataCounter(DMA1_CH5); //计算数据长度
		memcpy(gt_uart1_rcv_data.data, gt_uart1_databuf, gt_uart1_rcv_data.length);
		memset(gt_uart1_databuf, 0, sizeof(gt_uart1_databuf));
		gt_uart1_rcv_data.flag = 1;	

		uart1_message_queue_put((uint32_t)&gt_uart1_rcv_data, 0);
		DMA_SetCurrDataCounter(DMA1_CH5, UART1_RX_SIZE);
		DMA_EnableChannel(DMA1_CH5, ENABLE);	
	}
}



