#ifndef __SWITCHFUNCTIONMODULE_H
#define __SWITCHFUNCTIONMODULE_H

#include <stdint.h>
#include <stdbool.h>

typedef union {
	uint16_t ByteSwitchSetData;
	struct 
	{
		uint16_t RunLED_Set:      1;		//板载运行指示灯	
		uint16_t StandbyLED_Set:  1;		//运行指示灯
		uint16_t ErrLED_Set:      1;		//故障指示灯
		uint16_t NetReset:        1;		//网络复位		
		uint16_t L1_Set:          1;		//用户继电器输出L1
		uint16_t L2_Set:          1;		//用户继电器输出L2	
  
	}BitSwitchSetData;
}SwitchOutputData;

typedef union {
	uint16_t ByteSwitchStaData;
	struct
	{
		uint16_t ES_Sta: 1;		    //急停开关状态反馈
		uint16_t KA_Sta: 1;		    //接触器状态反馈A
		uint16_t KB_Sta: 1;		    //接触器状态反馈B
		uint16_t KAB_Sta: 1;			//桥接接触器状态反馈AB
		
		uint16_t EA_Sta: 1;				//电子锁状态反馈A
		uint16_t EB_Sta: 1;				//电子锁状态反馈B
		uint16_t DR_Sta: 1;		    //柜门状态反馈
		uint16_t JL_Sta: 1;		    //交流接触器状态反馈
	}BitSwitchStaData;
}SwitchInputData;

/* 初始化底层驱动 */
void InitDriverModule(void);

/* 更新写入底层驱动数据 */
void UpdataWriteDriverData(void);

/* 更新读取底层驱动数据 */
void UpdataReadDriverData(void);

/* 设置所有设置数据打开 */
void SetAllSetDataOn(void);

/* 设置所有设置数据关闭 */
void SetAllSetDataOff(void);

void RunLEDControlOn(void);
void RunLEDControlOff(void);
void StandbyLEDControlOn(void);	
void StandbyLEDControlOff(void);
void ErrLedControlOn(void);	
void ErrLedControlOff(void);

SwitchOutputData *GetSwitchOutputData(void);

#endif

