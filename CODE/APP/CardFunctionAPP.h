#ifndef __CARDFUNCTIONAPP_H
#define __CARDFUNCTIONAPP_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include <stdbool.h>
#include <string.h>

extern TaskHandle_t CardTask_handler;

// 刷卡有效标志 (1=有效)
extern volatile uint8_t g_card_valid_flag;
// 刷卡无效标志 (1=无效)
extern volatile uint8_t g_card_invalid_flag;

typedef struct {
	uint8_t card_num[4];
	uint32_t card_num_dec;
	char card_num_char[20];
	uint8_t card_num_md5[16];
}ts_card_data;

extern ts_card_data card_data;

void CardFunctionAppInit(void);

#endif

