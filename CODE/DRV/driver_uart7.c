#include "driver_uart7.h"

uint8_t gt_uart7_buf[UART7_RX_SIZE];
uint8_t gt_uart7_buf_len;

ts_uart7_data uart7_data;

void driver_uart7_init(unsigned int baudrate)
{
    //打开GPIOB和USART2，AF的时钟
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_UART7, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOC, ENABLE);
    //GPIO初始化，PB4(TX)复用推挽输出,PB5(RX)上拉输入,
    GPIO_InitType GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitPeripheral(GPIOC, &GPIO_InitStruct);
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING; // GPIO_Mode_IPU
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    GPIO_InitPeripheral(GPIOC, &GPIO_InitStruct);
    //usart初始化，使能TX和RX，波特率由函数参数给，无硬件流控制，无奇偶，停止位1，字长8位
    USART_InitType USART_InitStruct;
    USART_InitStruct.Mode = USART_MODE_TX | USART_MODE_RX;
    USART_InitStruct.BaudRate = baudrate;
    USART_InitStruct.HardwareFlowControl = USART_HFCTRL_NONE;
    USART_InitStruct.Parity = USART_PE_NO;
    USART_InitStruct.StopBits = USART_STPB_1;
    USART_InitStruct.WordLength = USART_WL_8B;
    USART_Init(UART7, &USART_InitStruct);
    //初始化中断，使能usart2的中断，抢占和响应优先级都给1
    NVIC_InitType NV_InitStruct;
    NV_InitStruct.NVIC_IRQChannel = UART7_IRQn;
    NV_InitStruct.NVIC_IRQChannelPreemptionPriority = 3;
    NV_InitStruct.NVIC_IRQChannelSubPriority = 0;
    NV_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NV_InitStruct);
    USART_Enable(UART7, ENABLE);
    USART_ConfigInt(UART7, USART_INT_RXDNE, ENABLE);
    USART_ConfigInt(UART7, USART_INT_IDLEF, ENABLE);
}

void driver_uart7_write(uint8_t *data, uint8_t length)
{
    for (int i = 0; i < length; i++)
    {
        USART_SendData(UART7, data[i]);

        while (RESET == USART_GetFlagStatus(UART7, USART_FLAG_TXDE));
    }
}

static void MyMemcpy(uint8_t* buf1, uint8_t* buf2, uint16_t length)
{
    while (length--)
    {
        *(buf1++) = *(buf2++);
    }
}

static void MyMemset(uint8_t* buf, uint8_t value, uint16_t length)
{
    while (length--)
    {
        *(buf++) = value;
    }
}

void UART7_IRQHandler(void)
{
    if (USART_GetIntStatus(UART7, USART_INT_RXDNE) != RESET)
    {
        USART_ClrIntPendingBit(UART7, USART_FLAG_RXDNE);
        gt_uart7_buf[gt_uart7_buf_len++] = USART_ReceiveData(UART7);

        if (gt_uart7_buf_len >= sizeof(gt_uart7_buf))
        {
            gt_uart7_buf_len = 0;
        }
    }
    // 判断是否是接收空闲中断
    else if (USART_GetIntStatus(UART7, USART_INT_IDLEF) != RESET)
    {
        uart7_data.length = gt_uart7_buf_len;

        if (uart7_data.length > 10)
        {
            MyMemcpy(uart7_data.data, gt_uart7_buf, UART7_RX_SIZE);
            uart7_data.flag = 1;
        }

        MyMemset(gt_uart7_buf, 0, UART7_RX_SIZE);
        gt_uart7_buf_len = 0;
        USART_ClrIntPendingBit(UART7, USART_INT_IDLEF);
        USART_ReceiveData(UART7);
    }
}

