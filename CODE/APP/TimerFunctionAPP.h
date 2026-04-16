#ifndef __TIMERFUNCTIONAPP_H
#define __TIMERFUNCTIONAPP_H

#include "FreeRTOS.h"
#include "timers.h"

extern int8_t norflash_init_flag;

void set_toltalele(float toltalele);
void TimerFunctionAppInit(void);

#endif

