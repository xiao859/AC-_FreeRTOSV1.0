#include "sys_delay.h"
#include "systick.h"


#if 0
/* 定时器初始化, 用作周期性任务 */
void TIM2_IntInit(void)
{
	rcu_periph_clock_enable(RCU_TIMER2);						/* 使能定时器2时钟 */

	timer_deinit(TIMER2);										/* 定时器2去初始化配置 */

	timer_parameter_struct timer_initpara;
	timer_struct_para_init(&timer_initpara);					/* 初始化TIMER相关结构体默认值参数 */
									      
	timer_initpara.period            = 1000 - 1;				/* 自动重装载寄存器周期的值(计数值) */
	/* 
		定时周期 = 系统主频  / 预分频系数 / 周期值 / 采样分频
		例如：120MHz (120000000) / 120 / 1000 / 1 = 1Hz = 1s
	*/
	timer_initpara.alignedmode 	     = TIMER_COUNTER_EDGE;		/* 对齐模式 */
	timer_initpara.prescaler         = (120 - 1);				/* 时钟预分频数 */
	timer_initpara.clockdivision     = TIMER_CKDIV_DIV1;		/* 采样分频 */
	timer_initpara.counterdirection  = TIMER_COUNTER_UP;		/* 向上计数模式 */
	timer_init(TIMER2,&timer_initpara);

	timer_enable(TIMER2);										/* 使能定时器2 */

	nvic_irq_enable(TIMER2_IRQn, 3, 3);			    			/* TIMER中断设置，抢占优先级0，子优先级3 */
	timer_interrupt_enable(TIMER2,TIMER_INT_UP);				/* 使能更新中断 */ 
}

/* 定时器中断，处理周期任务 */
void TIMER2_IRQHandler(void)
{
	if(timer_interrupt_flag_get(TIMER2, TIMER_INT_FLAG_UP)!=RESET)
	{
		timer_interrupt_flag_clear(TIMER2, TIMER_INT_FLAG_UP);
		delay_decrement();
//		ccclk = rcu_clock_freq_get(CK_SYS);
	}
}

#endif


//volatile  static uint32_t delay;

///*!
//    \brief      delay a time in milliseconds
//    \param[in]  count: count in milliseconds
//    \param[out] none
//    \retval     none
//*/
//void delay_ms(uint32_t count)
//{
//    delay = count;

//    while(0U != delay){
//    }
//}

///*!
//    \brief      delay decrement
//    \param[in]  none
//    \param[out] none
//    \retval     none
//*/
//void delay_decrement(void)
//{
//    if (0U != delay){
//        delay--;
//    }
//}

