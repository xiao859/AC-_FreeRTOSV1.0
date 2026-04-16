#include "driver_pwm.h"


void driver_pwm_init(void)
{
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_TIM1, ENABLE);
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);
    TIM_ConfigInternalClk(TIM1);
   
	
    //GPIO初始化，复用推挽
    GPIO_InitType GPIO_InitStruct;
    GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
    GPIO_InitStruct.Pin=GPIO_PIN_11;
    GPIO_InitPeripheral(GPIOA, &GPIO_InitStruct);
	
    //时基单元初始化
    TIM_TimeBaseInitType TIM_TimeBaseInitStruct;
    TIM_TimeBaseInitStruct.CntMode=TIM_CNT_MODE_UP;
    TIM_TimeBaseInitStruct.Prescaler=125-1;
    TIM_TimeBaseInitStruct.Period=1000-1;   //频率=125MHZ/（psc+1）/（arr+1） =1KHZ       T=1ms
    TIM_TimeBaseInitStruct.ClkDiv=TIM_CLK_DIV1;
    TIM_InitTimeBase(TIM1, &TIM_TimeBaseInitStruct);    
    
	OCInitType TIM_OCInitStruct;
    TIM_InitOcStruct(&TIM_OCInitStruct);
    TIM_OCInitStruct.OcMode=TIM_OCMODE_PWM2;//向上计数时，cnt小于crr，为高电平
    TIM_OCInitStruct.OcPolarity=TIM_OC_POLARITY_HIGH;
    TIM_OCInitStruct.OutputState=TIM_OUTPUT_STATE_ENABLE;
    TIM_InitOc4(TIM1,&TIM_OCInitStruct);
    
    //使能定时器和pwm
    TIM_EnableCtrlPwmOutputs(TIM1,ENABLE);
    TIM_Enable(TIM1, ENABLE);	
}

/* value 大于1  小于 500 */
void driver_pwm_value(uint16_t value)
{
	TIM_SetCmp4(TIM1,value);
}
