#include "driver_gpio.h"

/* 
 * 板载心跳灯	PA15
 * 网络4G复位   PB3
 * 继电器L      PA8
 * 继电器N      PC9
 * 灯板电源灯	PC0
 * 灯板充电灯   PC1
 * 灯板故障灯   PC2
 * 信号继电器   PA9
 * 主板蜂鸣器
 * 急停输入		PB14
 * 二极管连续性检测输入	PB15
 * 枪座S3开关检测输入 	PB12
 * 短路保护输出  PB0
 */
void driver_gpio_init(void)
{
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOC, ENABLE);
	
	//复用功能
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO,ENABLE);
	GPIO_ConfigPinRemap(GPIO_RMP_SW_JTAG_SW_ENABLE, ENABLE);

	//初始化
	GPIO_InitType GPIO_InitStructure;
	
	//输出
	GPIO_InitStructure.Pin        = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 |  GPIO_PIN_3 | GPIO_PIN_9 | GPIO_PIN_12;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitPeripheral(GPIOC, &GPIO_InitStructure);

	GPIO_InitStructure.Pin        = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_15;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);	

	GPIO_InitStructure.Pin        = GPIO_PIN_3;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
	
	//输入
	GPIO_InitStructure.Pin        = GPIO_PIN_0 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);

    //添加PB0检测短路保护
	GPIO_InitStructure.Pin        = GPIO_PIN_0;
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
	
	GPIO_ResetBits(GPIOC, GPIO_PIN_3);
	GPIO_SetBits(GPIOC, GPIO_PIN_12);

    // GPIO_SetBits(GPIOA, GPIO_PIN_9);	
	// GPIO_ResetBits(GPIOA, GPIO_PIN_10);


}

int8_t driver_gpio_write(uint16_t *data)
{
	if(data == NULL)
		return -1;
	
	/* 板载运行指示灯 */
	if((*data >> 0) & 0x01)
		GPIO_SetBits(GPIOA, GPIO_PIN_15);
	else
		GPIO_ResetBits(GPIOA, GPIO_PIN_15);

	/* 4G复位脚 */
	if((*data >> 1) & 0x01)
		GPIO_SetBits(GPIOB, GPIO_PIN_3);
	else
		GPIO_ResetBits(GPIOB, GPIO_PIN_3);	

	/* 继电器L */
	if((*data >> 2) & 0x01)
		GPIO_SetBits(GPIOA, GPIO_PIN_8);
	else
		GPIO_ResetBits(GPIOA, GPIO_PIN_8);
	
	/* 继电器N */
	if((*data >> 3) & 0x01)
		GPIO_SetBits(GPIOC, GPIO_PIN_9);
	else
		GPIO_ResetBits(GPIOC, GPIO_PIN_9);
		
	/* 灯板ERR */
	if((*data >> 4) & 0x01)
		GPIO_SetBits(GPIOC, GPIO_PIN_3);
	else
		GPIO_ResetBits(GPIOC, GPIO_PIN_3);	
		
	/* 信号继电器 */
	if((*data >> 5) & 0x01)
		GPIO_SetBits(GPIOA, GPIO_PIN_9);
	else
		GPIO_ResetBits(GPIOA, GPIO_PIN_9);	

	/*  蓝牙复位 */
	if((*data >> 6) & 0x01)
		GPIO_SetBits(GPIOC, GPIO_PIN_12);
	else
		GPIO_ResetBits(GPIOC, GPIO_PIN_12);	

    /* 短路保护 */
    if((*data >> 7) & 0x01)
		GPIO_SetBits(GPIOA, GPIO_PIN_10);
	else
		GPIO_ResetBits(GPIOA, GPIO_PIN_10);	

	
	return 0;
}

/* 
 * 急停输入
 * 二极管连续性检测
 * 枪座S3开关检测
 * 漏电保护检测
 * 短路保护检测
 */

int8_t driver_gpio_read(uint16_t *data)
{
	uint16_t temp = 0;

	temp = GPIO_ReadInputDataBit(GPIOB, GPIO_PIN_14) ? temp|(1<<0) : temp&~(1<<0);
	temp = GPIO_ReadInputDataBit(GPIOB, GPIO_PIN_15) ? temp|(1<<1) : temp&~(1<<1);
	temp = GPIO_ReadInputDataBit(GPIOB, GPIO_PIN_12) ? temp|(1<<2) : temp&~(1<<2);
	temp = GPIO_ReadInputDataBit(GPIOB, GPIO_PIN_13) ? temp|(1<<3) : temp&~(1<<3);
	temp = GPIO_ReadInputDataBit(GPIOB, GPIO_PIN_0)  ? temp|(1<<4) : temp&~(1<<4);

	*data = temp;
	
	return 0;
}

