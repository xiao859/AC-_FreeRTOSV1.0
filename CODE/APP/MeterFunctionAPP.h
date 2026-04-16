#ifndef __METERFUNCTIONAPP_H
#define __METERFUNCTIONAPP_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>


#define DEVICE_CAL_ADR 0x0803D000
#define DEVICE_CAL_VOL 220
#define DEVICE_CAL_CUR 10
#define DEVICE_CAL_POW (DEVICE_CAL_VOL * DEVICE_CAL_CUR)
extern uint32_t cal_para_buf[5];

#define NUM_PERIODS 48              //时段总数

extern TaskHandle_t MeterTask_handler;


typedef struct{
	uint32_t ecc_v;								//计量芯片电压
	uint32_t ecc_i;								//计量芯片电流
	uint32_t ecc_p;								//计量芯片功率
	uint32_t ecc_e;								//计量芯片度数
}meter_data;
extern meter_data gt_meter_data;


typedef struct {
	double ele;       				//电量
	double cell_price;  			//不分时段时的电费
	double ser_price;				//不分时段时的服务费
}t_period_info;

typedef struct {
	uint8_t g_flag;					//时段存在标志
	uint8_t flag;         			//时段标志
	uint8_t sn;          			//时段序号
	uint8_t num;                    //所属的时段号
    uint8_t rate_type;   // 费率类型 (尖峰平谷)
	double ele;       				//电量
	double cell_price;   			//电价
	double ser_price;     			//服务价
	double ele_price;     			//电费
	double serer_price;   			//服务费
	uint16_t begin;		  			//某时段开始时间
	uint16_t end;					//某时段结束时间
}ts_period_info;

typedef struct {
	ts_period_info period_info[NUM_PERIODS];  	//分时段时充电电量
	t_period_info g_period_info;  				//不分时段时充电电量
	uint8_t num; 								//时段数
	uint8_t typeRule;							//计费类型
	double pq;                      			//累计充电电量
	double elec_amt;              		  		//累计电费
	double ser_amt;               		  		//累计服务费
	double amt;                        			//累计总费用
	uint32_t c_time;                   			//累计充电时长
	uint32_t start_time;               			//启动时间
	uint32_t end_time;                 			//结束时间
	float start_pq;                 			//启动电表读数
	float end_pq;                 				//启动电表读数
	uint8_t cal_start_flag;					 // 校准开始
	uint8_t cal_finish_flag;				 // 校准完成
	uint8_t cal_success_flag;				 // 校准成功
	uint8_t cal_realyopen_flag;			//校准打开继电器标志位	
	
}meter_info;
extern meter_info gt_meter_info;


void clean_metedata(void);

void MeterFunctionAppInit(void);
uint8_t get_acc_time(void);


#endif

