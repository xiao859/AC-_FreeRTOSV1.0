#include "TimerFunctionAPP.h"
#include "GlobalDataStruct.h"
#include "MeterFunctionAPP.h"
#include "EVSFunctionAPP.h"
#include "WSFuntionAPP.h"

TimerHandle_t timer1_handle = 0;

static void timer1Callback(TimerHandle_t xTimer);


void TimerFunctionAppInit(void)
{
	timer1_handle = xTimerCreate("time",1000,pdTRUE,(void *)1,timer1Callback);
    xTimerStart(timer1_handle , 1000);
}

int8_t norflash_init_flag = 0;
float get_totalele(float current_ele);

static void timer1Callback(TimerHandle_t xTimer)
{
	//norflash初始化完成后开始使用参数
	if(norflash_init_flag == 0)
		return;
	
	//累计运行时间
	exitflash_para.cnt_runtime ++;

	if(charge_data_info.dev_port_status == DEV_CHARGE)
	{
		//累计充电时间
		exitflash_para.cnt_ctime++;
		gt_meter_info.c_time++;
	}	
	
	//累计充电电量
	exitflash_para.cnt_energy = get_totalele(gt_meter_data.ecc_e * 0.001);
	
	//累计充电次数
	if(charge_cnt_flag == 1)
	{
		charge_cnt_flag = 0;
		exitflash_para.c_count++;
	}
	
//	Protocol_SendFrame(1,10000);
}


float toltalele = 0;

void set_toltalele(float temp)
{
	toltalele = temp;
}

float get_totalele(float current_ele)
{
	
	static float beforele = 0;    //老电量             
	static float lastele = 0;     //新电量
	
	float tmpele = 0;              //变化电量

	lastele = current_ele;            //最新电量赋值
	
	if(current_ele == 0)
		beforele = 0;
	
	if(lastele != 0)
	{
	
		if(lastele != beforele)
		{
			tmpele = lastele - beforele;
			beforele = lastele;
		}
		
		toltalele += tmpele;
	}
	
	return toltalele;
}

