#ifndef __LEAKFUNCTIONAPP_H
#define __LEAKFUNCTIONAPP_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#include <stdint.h>


extern TaskHandle_t LeakTask_handler;


void LeakFunctionAppInit(void);

#endif

