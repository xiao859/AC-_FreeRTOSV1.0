#ifndef __LEDFUNCTIONAPP_H
#define __LEDFUNCTIONAPP_H

#include "FreeRTOS.h"
#include "task.h"

#define CHARGER_SERIAL_LENGTH 7

void LEDFunctionAppInit(void);
static void LEDAppFunction(void);
static void LEDFunctionAppTask(void * pvParameters);

typedef struct {
	uint8_t cur_out;// 过流灯语
    uint8_t compatibility_start_mode;// 刷卡切换兼容模式灯语
    uint8_t pe_mode;                 // 刷卡切换接地灯语
    uint8_t book_flag;               // 预约灯语
}ts_led_flag;
extern ts_led_flag led_flag_info;



#endif

