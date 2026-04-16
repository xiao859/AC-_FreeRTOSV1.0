#include "driver_uart4.h"

#define UART4_RX_SIZE 100
uint8_t gt_uart4_buf[UART4_RX_SIZE];
uint8_t gt_uart4_buf_len;

volatile uint32_t last_ecc_update_time = 0; // 每次成功更新ecc_data时更新这个时间


void driver_uart4_init(unsigned int baudrate)
{
    //打开GPIOB和USART2，AF的时钟
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_UART4, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOC, ENABLE);

//	GPIO_ConfigPinRemap(GPIO_RMP3_USART2, ENABLE);

    //GPIO初始化，PB4(TX)复用推挽输出,PB5(RX)上拉输入,
    GPIO_InitType GPIO_InitStruct;

    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IN_FLOATING; // GPIO_Mode_IPU
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_11;
    GPIO_InitPeripheral(GPIOC, &GPIO_InitStruct);

    //usart初始化，使能TX和RX，波特率由函数参数给，无硬件流控制，无奇偶，停止位1，字长8位
    USART_InitType USART_InitStruct;
    USART_InitStruct.Mode=USART_MODE_TX | USART_MODE_RX;
    USART_InitStruct.BaudRate=baudrate;
    USART_InitStruct.HardwareFlowControl=USART_HFCTRL_NONE;
    USART_InitStruct.Parity=USART_PE_NO;
    USART_InitStruct.StopBits=USART_STPB_1;
    USART_InitStruct.WordLength=USART_WL_8B;
    USART_Init(UART4, &USART_InitStruct);

    //初始化中断，使能usart2的中断，抢占和响应优先级都给1
    NVIC_InitType NV_InitStruct;
    NV_InitStruct.NVIC_IRQChannel=UART4_IRQn;
    NV_InitStruct.NVIC_IRQChannelPreemptionPriority=3;
    NV_InitStruct.NVIC_IRQChannelSubPriority=0;
	NV_InitStruct.NVIC_IRQChannelCmd=ENABLE;
    NVIC_Init(&NV_InitStruct);
	    
	USART_Enable(UART4,ENABLE);
	
	USART_ConfigInt(UART4,USART_INT_RXDNE,ENABLE);
	USART_ConfigInt(UART4, USART_INT_IDLEF, ENABLE);
}

static void MyMemcpy(uint8_t* buf1, uint8_t* buf2, uint16_t length)
{
    while(length--)
    {
        *(buf1++) = *(buf2++);
    }
}

static int8_t ecc_check(uint8_t * data, uint8_t len)
{
	uint8_t sum=0;
	uint8_t j;
	for(j=2;j<23;j++)
	{
		sum+=data[j];
	}
	if(sum==data[23]) 
		return 0;
	else
		return -1;
}

uint8_t ecc_data[21];

void UART4_IRQHandler(void)
{
	if (USART_GetIntStatus(UART4, USART_INT_RXDNE) != RESET)
    {		
		USART_ClrIntPendingBit(UART4,USART_FLAG_RXDNE);
		gt_uart4_buf[gt_uart4_buf_len++] = USART_ReceiveData(UART4);
    }
	
    // 判断是否是接收空闲中断
    else if (USART_GetIntStatus(UART4, USART_INT_IDLEF) != RESET)
    {
		gt_uart4_buf_len = 0;
		
		int8_t ecc_ret = ecc_check(gt_uart4_buf, gt_uart4_buf_len);
		if((ecc_ret == 0) && (gt_uart4_buf[0] != 0xaa))
		{
			MyMemcpy(ecc_data, gt_uart4_buf+2, sizeof(ecc_data));
            last_ecc_update_time = xTaskGetTickCount();
		} 
		
		USART_ClrIntPendingBit(UART4, USART_INT_IDLEF);
		USART_ReceiveData(UART4);
    }
}
