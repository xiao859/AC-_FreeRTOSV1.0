#include "MainApp.h"
#include "MiscCtrlApp.h"
#include "NetFunctionAPP.h"
#include "CardFunctionAPP.h"
#include "MeterFunctionAPP.h"
#include "EVSFunctionAPP.h"
#include "TimerFunctionAPP.h"
#include "LCDFunctionAPP.h"
#include "LEDFunctionAPP.h"
#include "LeakFunctionAPP.h"
#include "ERRFunctionAPP.h"
#include "BlueFunctionAPP.h"
#include "WSFuntionAPP.h"

//硬件头文件
#include "driver_gpio.h"
#include "driver_uart2.h"
#include "driver_uart4.h"
#include "driver_uart5.h"
#include "driver_uart7.h"
#include "driver_adc.h"
#include "driver_pwm.h"
#include "driver_extflash.h"
#include "driver_wdg.h"
#include "driver_rtc.h"
#include "driver_uart3.h"
#include "driver_capture.h"
#include "driver_uart1.h"
#include "HDL_WS2812B.h"
#include "SEGGER_RTT.h"
#include "delay.h"

void bluetooth_read_flash_data(void);

static void MainAPPHardwareInit(void)
{
	driver_gpio_init();
	//driver_uart2_init(115200);  //网络
	driver_uart3_init(115200);  //漏电
	driver_uart4_init(4800);    //电表
	driver_uart5_init(115200);	//屏幕
	driver_uart7_init(9600);    //刷卡
	driver_adc_init();
	driver_pwm_init();
	driver_flash_init_extfalsh();
	driver_capture_init();
//	driver_uart1_init(115200);  //蓝牙
    PWM_WS2812B_Init(WS2812B_ARR);
//	driver_wdg_init();
	delay_init();
	
	//SegPrintf("app start\r\n");
	SEGGER_RTT_printf(0,"\r\n\r\n############################## app start ############################## \r\n");
	bluetooth_read_flash_data();
}


void MainAppInit(void)
{
	
//	taskENTER_CRITICAL();
	
	//硬件初始化
	MainAPPHardwareInit();
	
//	taskEXIT_CRITICAL();
	
	//软件定时器初始化
	
	//队列初始化
	
	
	//任务初始化
	MiscCtrlAppInit();	
	//NetFunctionAppTaskInit();
	MeterFunctionAppInit();
	EVSFunctionAppInit();
	CardFunctionAppInit();
  LEDFunctionAppInit();
	TimerFunctionAppInit();
	//LCDFunctionAppInit();
	LeakFunctionAppInit();
	ErrFunctionAppInit();
	//BlueFunctionAppInit();
	ProtocolHandler_Init();
	/* 启动任务调度 */
	vTaskStartScheduler();
	
	//程序不会到达此处
}
