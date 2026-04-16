#include "driver_uart3.h"

uint8_t gt_uart3_buf[UART3_RX_SIZE];
uint8_t gt_uart3_buf_len;

ts_uart3_data gt_uart3_rcv_data;


void driver_uart3_init(unsigned int baudrate)
{
    //打开GPIOB和USART3，AF的时钟
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_USART3, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);

    //GPIO初始化，PB10(TX)复用推挽输出,PB11(RX)上拉输入,
    GPIO_InitType GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_10;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);
    
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IN_FLOATING; // GPIO_Mode_IPU
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_11;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStruct);

    //usart初始化，使能TX和RX，波特率由函数参数给，无硬件流控制，无奇偶，停止位1，字长8位
    USART_InitType USART_InitStruct;
    USART_InitStruct.Mode=USART_MODE_TX | USART_MODE_RX;
    USART_InitStruct.BaudRate=baudrate;
    USART_InitStruct.HardwareFlowControl=USART_HFCTRL_NONE;
    USART_InitStruct.Parity=USART_PE_NO;
    USART_InitStruct.StopBits=USART_STPB_1;
    USART_InitStruct.WordLength=USART_WL_8B;
    USART_Init(USART3, &USART_InitStruct);

    //初始化中断，使能usart2的中断，抢占和响应优先级都给1
    NVIC_InitType NV_InitStruct;
    NV_InitStruct.NVIC_IRQChannel=USART3_IRQn;
    NV_InitStruct.NVIC_IRQChannelPreemptionPriority=3;
    NV_InitStruct.NVIC_IRQChannelSubPriority=0;
	NV_InitStruct.NVIC_IRQChannelCmd=ENABLE;
    NVIC_Init(&NV_InitStruct);
	
	USART_Enable(USART3,ENABLE);
	
	USART_ConfigInt(USART3,USART_INT_RXDNE,ENABLE);
	USART_ConfigInt(USART3, USART_INT_IDLEF, ENABLE);
}

void driver_uart3_write(uint8_t *data, uint8_t length)
{
	for(int i = 0; i < length; i++)
	{
		USART_SendData(USART3, data[i]);
		while(RESET == USART_GetFlagStatus(USART3, USART_FLAG_TXDE));
	}
}

void USART3_IRQHandler(void)
{
	if (USART_GetIntStatus(USART3, USART_INT_RXDNE) != RESET)
    {		
		USART_ClrIntPendingBit(USART3,USART_FLAG_RXDNE);
		gt_uart3_buf[gt_uart3_buf_len++] = USART_ReceiveData(USART3);
		
		if(gt_uart3_buf_len >= sizeof(gt_uart3_buf))
			gt_uart3_buf_len = 0;
    }	
	
    // 判断是否是接收空闲中断
    else if (USART_GetIntStatus(USART3, USART_INT_IDLEF) != RESET)
    {
		gt_uart3_rcv_data.length = gt_uart3_buf_len;
		memcpy(gt_uart3_rcv_data.data, gt_uart3_buf, UART3_RX_SIZE);
		gt_uart3_rcv_data.flag = 1;
		
		memset(gt_uart3_buf, 0, UART3_RX_SIZE);
		gt_uart3_buf_len = 0;
		
		USART_ClrIntPendingBit(USART3, USART_INT_IDLEF);
		USART_ReceiveData(USART3);	
    }
}


