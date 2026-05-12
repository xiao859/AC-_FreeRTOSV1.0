#include "driver_uart5.h"

uint8_t gt_uart5_buf[UART5_RX_SIZE];
uint8_t gt_uart5_buf_len;

ts_uart5_data gt_uart5_rcv_data;

#if 0
void driver_uart5_init(unsigned int baudrate)
{
    //打开GPIOB和USART2，AF的时钟
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_UART5, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
	RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_DMA1, ENABLE);

	GPIO_ConfigPinRemap(GPIO_RMP3_UART5, ENABLE);

    //GPIO初始化，PB4(TX)复用推挽输出,PB5(RX)上拉输入,
    GPIO_InitType GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_8;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);
    
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IN_FLOATING; // GPIO_Mode_IPU
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_9;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);

    //usart初始化，使能TX和RX，波特率由函数参数给，无硬件流控制，无奇偶，停止位1，字长8位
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

    /* USARTy_Tx_DMA_Channel (triggered by USARTy Tx event) Config */
    DMA_DeInit(DMA1_CH8);
    DMA_InitStructure.PeriphAddr     = (UART5_BASE + 0x04);
    DMA_InitStructure.MemAddr        = (uint32_t)g_rcvDataBuf;
    DMA_InitStructure.Direction      = DMA_DIR_PERIPH_SRC;
    DMA_InitStructure.BufSize        = UART5_RX_SIZE;
    DMA_InitStructure.PeriphInc      = DMA_PERIPH_INC_DISABLE;
    DMA_InitStructure.DMA_MemoryInc  = DMA_MEM_INC_ENABLE;
    DMA_InitStructure.PeriphDataSize = DMA_PERIPH_DATA_SIZE_BYTE;
    DMA_InitStructure.MemDataSize    = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.CircularMode   = DMA_MODE_NORMAL;
    DMA_InitStructure.Priority       = DMA_PRIORITY_HIGH;
    DMA_InitStructure.Mem2Mem        = DMA_M2M_DISABLE;
    DMA_Init(DMA1_CH8, &DMA_InitStructure);
	
	DMA_EnableChannel(DMA1_CH8, ENABLE);
	USART_EnableDMA(UART5, USART_DMAREQ_RX, ENABLE);
	USART_ConfigInt(UART5, USART_INT_IDLEF, ENABLE);

	USART_Enable(UART5,ENABLE);
}

void UART5_IRQHandler(void)
{	
	if(USART_GetIntStatus(UART5, USART_INT_IDLEF) != RESET)
	{
//		UART5->STS;
//		UART5->DAT;	
		
		USART_ClrIntPendingBit(UART5, USART_INT_IDLEF);
		USART_ReceiveData(UART5);	
		
		DMA_EnableChannel(DMA1_CH8, DISABLE);
			
		gt_uart5_rcv_data.length = UART5_RX_SIZE - DMA_GetCurrDataCounter(DMA1_CH8);
		memcpy(gt_uart5_rcv_data.data, g_rcvDataBuf, gt_uart5_rcv_data.length);
		memset(g_rcvDataBuf, 0, sizeof(g_rcvDataBuf));
		gt_uart5_rcv_data.flag = 1;	

		DMA_SetCurrDataCounter(DMA1_CH8, UART5_RX_SIZE);
		DMA_EnableChannel(DMA1_CH8, ENABLE);	
	}
}

void driver_uart5_write(uint8_t *data, uint8_t length)
{
	for(int i = 0; i < length; i++)
	{
		USART_SendData(UART5, data[i]);
		while(RESET == USART_GetFlagStatus(UART5, USART_FLAG_TXDE));
	}
}
#endif


void driver_uart5_init(unsigned int baudrate)
{
    //打开GPIOB和USART2，AF的时钟
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_UART5, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
	RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_DMA1, ENABLE);

	GPIO_ConfigPinRemap(GPIO_RMP3_UART5, ENABLE);

    //GPIO初始化，PB4(TX)复用推挽输出,PB5(RX)上拉输入,
    GPIO_InitType GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_8;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);
    
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IN_FLOATING; // GPIO_Mode_IPU
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_9;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);

    //usart初始化，使能TX和RX，波特率由函数参数给，无硬件流控制，无奇偶，停止位1，字长8位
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
	
	USART_Enable(UART5,ENABLE);
	
	USART_ConfigInt(UART5,USART_INT_RXDNE,ENABLE);
	USART_ConfigInt(UART5, USART_INT_IDLEF, ENABLE);
}

void driver_uart5_write(uint8_t *data, uint8_t length)
{
	for(int i = 0; i < length; i++)
	{
		USART_SendData(UART5, data[i]);
		while(RESET == USART_GetFlagStatus(UART5, USART_FLAG_TXDE));
	}
}

void UART5_IRQHandler(void)
{
	if (USART_GetIntStatus(UART5, USART_INT_RXDNE) != RESET)
    {		
		USART_ClrIntPendingBit(UART5,USART_FLAG_RXDNE);
		gt_uart5_buf[gt_uart5_buf_len++] = USART_ReceiveData(UART5);
		
		if(gt_uart5_buf_len >= sizeof(gt_uart5_buf))
			gt_uart5_buf_len = 0;
    }	
	
    // 判断是否是接收空闲中断
    else if (USART_GetIntStatus(UART5, USART_INT_IDLEF) != RESET)
    {
		gt_uart5_rcv_data.length = gt_uart5_buf_len;
		memcpy(gt_uart5_rcv_data.data, gt_uart5_buf, UART5_RX_SIZE);
		gt_uart5_rcv_data.flag = 1;
		
		memset(gt_uart5_buf, 0, UART5_RX_SIZE);
		gt_uart5_buf_len = 0;
		
		USART_ClrIntPendingBit(UART5, USART_INT_IDLEF);
		USART_ReceiveData(UART5);	
    }
}

