#include "driver_capture.h"


void driver_capture_timer8_init(void);
void driver_peInputExtiInit(void);

void driver_capture_init(void)
{
	driver_capture_timer8_init();
	driver_peInputExtiInit();
}

/**
 * @brief  Configures key port.
 * @param GPIOx x can be A to G to select the GPIO port.
 * @param Pin This parameter can be GPIO_PIN_0~GPIO_PIN_15.
 */
void driver_peInputExtiInit(void)
{
    GPIO_InitType GPIO_InitStructure;
    EXTI_InitType EXTI_InitStructure;
    NVIC_InitType NVIC_InitStructure;

    /* Check the parameters */
    assert_param(IS_GPIO_ALL_PERIPH(GPIOB));

    /* Enable the GPIO Clock */
		RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
	
//    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);
    /*Configure the GPIO pin as input floating*/
		GPIO_InitStructure.Pin        = GPIO_PIN_1;
		GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
		GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
    
    /*Configure key EXTI Line to key input Pin*/
    GPIO_ConfigEXTILine(GPIOB_PORT_SOURCE, GPIO_PIN_SOURCE1);

    /*Configure key EXTI line*/
    EXTI_InitStructure.EXTI_Line    = EXTI_LINE1;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising; // EXTI_Trigger_Rising;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_InitPeripheral(&EXTI_InitStructure);

    /*Set key input interrupt priority*/
    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x05;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x0F;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

uint16_t pe_ln_err_cnt;
void EXTI1_IRQHandler(void)
{
    if (RESET != EXTI_GetITStatus(EXTI_LINE1))
    {
        EXTI_ClrITPendBit(EXTI_LINE1);
				pe_ln_err_cnt++;
    }
}

void driver_capture_timer8_init(void)
{
	TIM_ICInitType TIM_ICInitStructure;
	GPIO_InitType GPIO_InitStructure;
	NVIC_InitType NVIC_InitStructure;
	
    /* GPIOA and GPIOB clock enable */
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOC | RCC_APB2_PERIPH_TIM8, ENABLE);

    /* Enable the TIM3 global Interrupt */
    NVIC_InitStructure.NVIC_IRQChannel                   = TIM8_CC_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 4;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
	
    /* TIM3 channel 2 pin (PA.07) configuration */
    GPIO_InitStruct(&GPIO_InitStructure);
    GPIO_InitStructure.Pin        = GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_InitPeripheral(GPIOC, &GPIO_InitStructure);

		/* TIM3 channel 2 pin (PA.07) configuration */
		
    TIM_InitIcStruct(&TIM_ICInitStructure);
    TIM_ICInitStructure.Channel     =  TIM_CH_1;
    TIM_ICInitStructure.IcPolarity  = TIM_IC_POLARITY_RISING;
    TIM_ICInitStructure.IcSelection = TIM_IC_SELECTION_DIRECTTI;
    TIM_ICInitStructure.IcPrescaler = TIM_IC_PSC_DIV1;
    TIM_ICInitStructure.IcFilter    = 0x0;
	TIM_ICInit(TIM8, &TIM_ICInitStructure);
		
	TIM_InitIcStruct(&TIM_ICInitStructure);
    TIM_ICInitStructure.Channel     = TIM_CH_2;
    TIM_ICInitStructure.IcPolarity  = TIM_IC_POLARITY_RISING;
    TIM_ICInitStructure.IcSelection = TIM_IC_SELECTION_DIRECTTI;
    TIM_ICInitStructure.IcPrescaler = TIM_IC_PSC_DIV1;
    TIM_ICInitStructure.IcFilter    = 0x0;

    TIM_ICInit(TIM8, &TIM_ICInitStructure);

    /* TIM enable counter */
    TIM_Enable(TIM8, ENABLE);

    /* Enable the CC2 Interrupt Request */
    TIM_ConfigInt(TIM8,  TIM_INT_CC1 |TIM_INT_CC2, ENABLE);
}

volatile static uint16_t DutyCycle1;
volatile static uint16_t DutyCycle2;

void TIM8_CC_IRQHandler(void)
{
	if (TIM_GetIntStatus(TIM8, TIM_INT_CC1) == SET)
    {
		TIM_ClrIntPendingBit(TIM8, TIM_INT_CC1);
		uint16_t IC1Value = TIM_GetCap1(TIM8);
		if (IC1Value != 0)
		{
			/* Duty cycle computation */
			DutyCycle1 = (TIM_GetCap1(TIM8) * 50) / IC1Value;
		}		
	}
		
	if (TIM_GetIntStatus(TIM8, TIM_INT_CC2) == SET)
    {      
		/* Clear TIM3 Capture compare interrupt pending bit */
		TIM_ClrIntPendingBit(TIM8, TIM_INT_CC2);

		uint16_t IC2Value = TIM_GetCap2(TIM8);

		if (IC2Value != 0)
		{
			/* Duty cycle computation */
			DutyCycle2 = (TIM_GetCap2(TIM8) * 50) / IC2Value;
		}
    }
}

void get_capture_value(uint16_t *value1, uint16_t *value2)
{
	*value1 = DutyCycle1; 
	*value2 = DutyCycle2;
}


void clear_capture_value(void)
{
	DutyCycle1 = 0;
	DutyCycle2 = 0;	
}

