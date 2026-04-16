#ifndef __DRIVER_ADC_H
#define __DRIVER_ADC_H

#include "n32g45x.h" 


 #define MIN6V	 		5100u	//对应5V
 #define MAX6V			6900u	//对应7V
 #define MIN9V	 		8000u	//对应8V
 #define MAX9V			9900u 	//对应10V
 #define MIN12V	 		11050u	//寄存器取值2717	  对应未插枪的最小取值范围
 #define MAX12V			12900u	//寄存器取值3211	  对应未插枪的最大取值范围

extern uint8_t cperr_relay_flag;

typedef struct {
    uint8_t recorded;   // 保存状态
    uint8_t cp_control; // 控制cp拟合函数
    int32_t cp_fix;     // 保存的补偿值
}cp_fix_save_t;
extern cp_fix_save_t cp_fix_save;


void driver_adc_init(void);

uint16_t get_adc_value_temp(void);
// uint16_t get_adc_value_pe(void);
uint16_t get_adc_value_guntemp(void);
uint32_t get_cp_value(uint16_t set_pwm);
uint16_t get_fit_cp_value(uint16_t x);


#endif

