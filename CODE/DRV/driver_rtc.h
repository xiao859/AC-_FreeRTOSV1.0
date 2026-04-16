#ifndef __DRIVER_RTC_H
#define __DRIVER_RTC_H

#include <time.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "n32g45x.h" 

typedef struct {
    uint16_t year;    // 年
    uint8_t mon;      // 月
    uint8_t day;      // 日
    uint8_t week;     // 星期
    uint8_t hour;     // 时
    uint8_t min;      // 分
    uint8_t sec;      // 秒
    uint16_t ms;      // 毫秒（新增）
} ts_rtc_time;

void driver_rtc_init(void);
void set_rtc_time(ts_rtc_time *time);
void get_rtc_time(ts_rtc_time *time);
uint32_t get_rtc_time_s(ts_rtc_time *time);
uint32_t time_to_s(ts_rtc_time *time);
uint32_t get_current_day_id(void);
uint32_t get_today_time_seconds(uint8_t hour, uint8_t min, uint8_t sec);
void s_to_time(uint32_t seconds, ts_rtc_time *time);





#endif

