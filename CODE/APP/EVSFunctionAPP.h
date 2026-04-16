#ifndef __EVSFUNCTIONAPP_H
#define __EVSFUNCTIONAPP_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

extern TaskHandle_t EVSTask_handler;

#define _NET_CONNET

// typedef enum {
// 	STANDBY_MODE,   //待机模式
// 	HANDSHAKE_MODE, //握手模式
// 	SATRT_CHARGE_MODE,//启动充电模式
	
// 	CHARGE_MODE,    //充电模式
// 	STOP_MODE,      //停止模式
// 	ORDER_MARK,     //上传订单
// 	END_MODE,       //结束模式
// }evs_state;

typedef enum
{
	EVS_STEP_DVICEIDLE = 1,  	//空闲
	EVS_STEP_INSERTGUN = 2,		//插枪状态,是否插枪
	EVS_STEP_RELAYTEST = 3,		//检测是否有继电器粘连
	EVS_STEP_SHORTTEST = 4,		//检测是否有短路故障
	EVS_STEP_DIODETEST = 5,		//检测车端是否有二极管
	EVS_STEP_STARTING  = 6,		//启动中状态（车端未闭合S2开关）
	EVS_STEP_CHARGING  = 7, 	//充电中状态（车端闭合S2开关）
	EVS_STEP_CHARGSTOP = 8,		//车端停止充电并上报数据
	EVS_STEP_TAKEGUN   = 9, 	//是否拔枪
}evs_state;


typedef struct {
	uint8_t flag;  //事件标志
	uint8_t event; //事件
	uint8_t type;  //事件类型
	uint8_t event_ctrl_flag; //1：启动充电 3：结束充电 4：预约充电 5：取消预约
	uint8_t event_start_type; //启动类型：1.刷卡启动 2.蓝牙启动 3.平台启动
	uint8_t event_stop_reason; //1.刷卡 2.车辆主动 3.4G远程停止 4.故障停止 5.拔枪停止 6.蓝牙停止 7.预约时间到停止 8.预约停止
    uint8_t event_yun_flag; //1.发送给平台 0.
}ctrl_type;

// 定义状态变量
typedef struct {
    uint8_t is_checking;
    uint16_t counter;
    TickType_t last_check_time;
} chargeStopState_type;


typedef struct {
	ctrl_type evs_event;
}evs_ctrl;

uint8_t get_cp_state(void);

extern evs_ctrl gt_evs_ctrl;
extern uint8_t charge_cnt_flag;

void EVSFunctionAppInit(void);

uint16_t get_pwm_value(uint16_t value);
void set_recovery_flag(uint8_t flag);


#endif

