#ifndef __DRIVER_UART4_H
#define __DRIVER_UART4_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "n32g45x.h" 
#include "FreeRTOS.h"
#include "task.h"

void driver_uart4_init(unsigned int baudrate);
extern uint8_t ecc_data[21];

extern volatile uint32_t last_ecc_update_time; // 每次成功更新ecc_data时更新这个时间


#endif

