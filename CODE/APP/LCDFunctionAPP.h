#ifndef __LCDFUNCTIONAPP_H
#define __LCDFUNCTIONAPP_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#include <stdbool.h>

#define PACKHEAD1 				0x5a
#define PACKHEAD2	  			0xa5
#define WRITE_VAR_CMD     		0x82

extern TaskHandle_t LCDTask_handler;


typedef struct {
	uint8_t DevStatus;					//桩状态
	uint8_t NetStatus;					//4G状态
	uint8_t StartType;					//启动状态
	uint8_t BluetoothStatus;			//蓝牙状态
	uint8_t ErrorStatus;				//故障状态
	uint16_t ErrCode; 			  		//故障状态
	uint8_t BcdDatatime[6];		  		//屏幕显示时间BCD
	uint8_t  PileNum[20];				//显示桩编码
	uint64_t ToltalPower;       		//总电量
	uint32_t ChgPower;          		//充电电量
	uint32_t ElmGetVolA;        		//显示电压值
	uint32_t ElmGetCurA;				//显示电流值
	
	uint8_t ChgTimeH;
	uint8_t ChgTimeM;
	uint8_t ChgTimeS;
	uint32_t ChgTimeSec;			  	//显示充电时长
	
	uint8_t  Temp1;						//显示当前温度
	uint32_t GetRowAdcValue;			//显示当前CP值
	uint32_t CurrentCash;	    		//显示当前金额
	
}screeninfo;
extern screeninfo s_screeninfo;

typedef struct {
	bool key_code_flag;  //密码输入标志
	bool set_back_flag;  //设置参数返回标志
}page_step;

void LCDFunctionAppInit(void);

#endif

