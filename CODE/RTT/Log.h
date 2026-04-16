#ifndef __LOG_H
#define __LOG_H

#include "SEGGER_RTT.h"
#include <stdio.h>
#include <time.h>
#include "GlobalDataStruct.h"

#define LOG_PRINT_DEBUG 1  // 0:关闭 1:打开

#ifndef LOG_PRINT_DEBUG
#define LOG_PRINT_DEBUG 0  // 默认关闭
#endif

static unsigned int log_counter = 0;

// 获取时间戳并格式化为字符串，包含毫秒
#define GET_TIMESTAMP(timestamp_str) \
	{ \
		struct tm t; \
		t.tm_year = gt_sys_rtc_time.rtc_time.year + 100; \
		t.tm_mon = gt_sys_rtc_time.rtc_time.mon - 1; \
		t.tm_mday = gt_sys_rtc_time.rtc_time.day; \
		t.tm_hour = gt_sys_rtc_time.rtc_time.hour; \
		t.tm_min = gt_sys_rtc_time.rtc_time.min; \
		t.tm_sec = gt_sys_rtc_time.rtc_time.sec; \
        strftime(timestamp_str, 100, "%Y-%m-%d %H:%M:%S", &t); \
        char ms[5]; \
        snprintf(ms, sizeof(ms), ".%03d", gt_sys_rtc_time.rtc_time.ms); \
        strcat(timestamp_str, ms); \
	}

// 16进制数组打印宏
#define PRINT_HEX_ARRAY(array, length) \
    do { \
        for(int i = 0; i < length; i++) \
        {\
            SEGGER_RTT_printf(0, "%02X ", array[i]);\
        }\
    } while(0)



// #define PRINT_HEX_ARRAY(array, length)                                    \
//     do {                                                                  \
//         /* 每个字节最多3个字符（2个十六进制+1个空格），加结尾'\0' */       \
//         const int max_str_len = (length) * 3 + 1;                         \
//         char buf[max_str_len];                                            \
//         int pos = 0;                                                      \
//         for (int i = 0; i < (length); i++) {                              \
//             pos += snprintf(buf + pos, max_str_len - pos, "%02X ", (array)[i]); \
//         }                                                                 \
//         SEGGER_RTT_WriteString(0, buf);                                   \
//     } while(0)


// #if LOG_PRINT_DEBUG
// // 定义日志宏，格式为：[2025-02-13 16:21:34.153] [00000060]<INFO> 11 22 33 44 FF
// #define LOG_PRINT(level, fmt, ...) \
//     do { \
//         char timestamp[100]; \
//         GET_TIMESTAMP(timestamp); \
//         char log_message[256]; \
//         snprintf(log_message, sizeof(log_message), "[%s] [%06d]<%s> " fmt, timestamp, log_counter++, level, ##__VA_ARGS__); \
//         SEGGER_RTT_WriteString(0, log_message); \
//     } while(0)
// #else
// #define LOG_PRINT(level, fmt, ...)
// #endif	

#if LOG_PRINT_DEBUG
// 定义日志宏，格式为：[2025-02-13 16:21:34.153] [00000060]<INFO> 11 22 33 44 FF
#define LOG_PRINT(terminal, level, fmt, ...) \
    do { \
        SEGGER_RTT_LOCK(); \
        do{\
        char timestamp[100]; \
        GET_TIMESTAMP(timestamp); \
        char log_message[256]; \
        SEGGER_RTT_SetTerminal(terminal); \
        SEGGER_RTT_WriteString(0, RTT_CTRL_TEXT_BRIGHT_GREEN); \
        snprintf(log_message, sizeof(log_message), "[%s] ", timestamp); \
        SEGGER_RTT_WriteString(0, log_message); \
        if (strcmp(level, "ERROR") == 0) \
        { \
            SEGGER_RTT_WriteString(0, RTT_CTRL_TEXT_BRIGHT_RED); \
        } \
        snprintf(log_message, sizeof(log_message), "<%s> ", level); \
        SEGGER_RTT_WriteString(0, log_message); \
        SEGGER_RTT_WriteString(0, RTT_CTRL_RESET); \
        snprintf(log_message, sizeof(log_message), fmt, ##__VA_ARGS__); \
        SEGGER_RTT_WriteString(0, log_message); \
        SEGGER_RTT_SetTerminal(0); \
        } while(0); \
        SEGGER_RTT_UNLOCK(); \
    } while(0)
#else
#define LOG_PRINT(terminal, level, fmt, ...)
#endif	


#if LOG_PRINT_DEBUG
// 定义带16进制数组输出的日志宏
#define LOG_PRINT_HEX(terminal, level, array, length) \
    do { \
        SEGGER_RTT_LOCK(); \
        do{\
        char timestamp[100]; \
        GET_TIMESTAMP(timestamp); \
        char log_message[256]; \
        SEGGER_RTT_SetTerminal(terminal); \
        SEGGER_RTT_WriteString(0, RTT_CTRL_TEXT_BRIGHT_GREEN); \
        snprintf(log_message, sizeof(log_message), "[%s] ", timestamp); \
        SEGGER_RTT_WriteString(0, log_message); \
        snprintf(log_message, sizeof(log_message), "<%s> ", level); \
        SEGGER_RTT_WriteString(0, log_message); \
        SEGGER_RTT_WriteString(0, RTT_CTRL_TEXT_BRIGHT_WHITE); \
        PRINT_HEX_ARRAY(array, length); \
		SEGGER_RTT_WriteString(0, "\r\n"); /* 强制换行 */ \
        SEGGER_RTT_WriteString(0, RTT_CTRL_RESET); \
        SEGGER_RTT_SetTerminal(0); \
        } while(0); \
        SEGGER_RTT_UNLOCK(); \
    } while(0)
#else
#define LOG_PRINT_HEX(terminal, level, array, length)
#endif


// #if LOG_PRINT_DEBUG
// // 定义带16进制数组输出的日志宏（绿色显示）
// #define LOG_PRINT_HEX_GREEN(level, array, length) \
//     do { \
//         char timestamp[100]; \
//         GET_TIMESTAMP(timestamp); \
//         char log_message[256]; \
//         /* 输出绿色开始控制码 */ \
//         SEGGER_RTT_WriteString(0, RTT_CTRL_TEXT_BRIGHT_GREEN); \
//         snprintf(log_message, sizeof(log_message), "[%s] [%06d]<%s> ", timestamp, log_counter++, level); \
//         SEGGER_RTT_WriteString(0, log_message); \
//         PRINT_HEX_ARRAY(array, length); \
//         char length_str[50]; \
//         snprintf(length_str, sizeof(length_str), " (Length: %d)", length); \
//         SEGGER_RTT_WriteString(0, length_str); \
//         /* 输出重置控制码并换行 */ \
//         SEGGER_RTT_WriteString(0, RTT_CTRL_RESET); \
//         SEGGER_RTT_WriteString(0, "\n"); \
//     } while(0)
// #else
// #define LOG_PRINT_HEX(level, array, length)
// #endif

// #if LOG_PRINT_DEBUG
// // 定义带16进制数组输出的日志宏（黄色显示）
// #define LOG_PRINT_HEX_YELLOW(level, array, length) \
//     do { \
//         char timestamp[100]; \
//         GET_TIMESTAMP(timestamp); \
//         char log_message[256]; \
//         /* 输出黄色开始控制码 */ \
//         SEGGER_RTT_WriteString(0, RTT_CTRL_TEXT_BRIGHT_YELLOW); \
//         snprintf(log_message, sizeof(log_message), "[%s] [%06d]<%s> ", timestamp, log_counter++, level); \
//         SEGGER_RTT_WriteString(0, log_message); \
//         PRINT_HEX_ARRAY(array, length); \
//         char length_str[50]; \
//         snprintf(length_str, sizeof(length_str), " (Length: %d)", length); \
//         SEGGER_RTT_WriteString(0, length_str); \
//         /* 输出重置控制码并换行 */ \
//         SEGGER_RTT_WriteString(0, RTT_CTRL_RESET); \
//         SEGGER_RTT_WriteString(0, "\n"); \
//     } while(0)
// #else
// #define LOG_PRINT_HEX(level, array, length)
// #endif


#endif




