#ifndef __MONITORFUNCTIONAPP_H
#define __MONITORFUNCTIONAPP_H

#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// 充电条件监控结构体
typedef struct {    
    float account_balance;          // 账户余额
    uint32_t max_charging_amount;   // 最大充电金额
    uint16_t max_charging_energy;   // 最大充电电量
    uint16_t max_charging_time;     // 最长充电时间(分钟)
    uint8_t scheduled_end_time[6];  // 定时结束时间
    uint8_t stop_on_disconnect;     // 断连停充标志
} ChargingMonitor;

#endif

