#ifndef __CHARGER_DATA_STRUCT_H
#define __CHARGER_DATA_STRUCT_H

#include <stdint.h>
#include "server_common.h"

typedef struct
{
	uint8_t is_insert;			//是否插枪
	uint16_t voltage;           //充电电压
	uint16_t current;           //充电电流
	uint16_t charge_time;       //充电时间
	uint32_t charge_energy;     //充电电量
	uint32_t charge_money;      //充电金额
	
	uint32_t card_id;           //物理卡号
	uint8_t start_mode;         //启动类型
	
	uint32_t charge_start_time; //启动时间
	uint32_t type_energy[4];    //分时电量
	FEE_MODEL *fee_model;       //计费模型
}CHARGING_GUN_CTRL;

CHARGING_GUN_CTRL *get_charge_ctrl(uint8_t gun_index);
uint8_t get_gun_status(uint8_t gun_index);

/* 外部添加 */
#define GUN_OFFLINE   0
#define GUN_FAULT     1
#define GUN_IDLE      2
#define GUN_CHARGING  3
#define GUN_CHARGING_STOP 4
#define GUN_MAINTENANCE 5
#define GUN_BOOK      6

//启动方式
#define CHARGE_START_MODE_CARD 1          // 刷卡启动
#define CHARGE_START_MODE_BLUE_NO_SENSE 2 // 蓝牙无感启动
#define CHARGE_START_MODE_APP 3           // APP启动
#define CHARGE_START_MODE_PNP 4           // 即插即充启动
#define CHARGE_START_MODE_BLUE_COMMAND 5  // 蓝牙命令启动

//停止原因
#define STOP_CHARGE_AS_APP 0x40       //APP停止
#define STOP_CGARGE_AS_SOC 0x41       //充满停止
#define STOP_CGARGE_AS_ELE 0x42       //达到充电电量停止
#define STOP_CGARGE_AS_AMO 0x43       //达到充电金额停止
#define STOP_CGARGE_AS_TIME 0x44      //达到充电时间停止
#define STOP_CGARGE_AS_HAND 0x45      //手动停止

#define STOP_CGARGE_AS_LOW_MONEY 0x6E //余额不足
#define STOP_CGARGE_AS_LOW_ELE 0x8A   //电量不足

//
extern uint8_t clean_meter_info_flag;

typedef union {
    uint16_t faulterr_code;  // 16位故障代码
    
    struct {
        uint16_t stop_err : 1;                    // Bit1：急停故障
        uint16_t no_rectifier_module : 1;         // Bit2：无可用整流模块
        uint16_t outlet_over_temp : 1;            // Bit3：出风口温度过高
        uint16_t ac_lightning_fault : 1;          // Bit4：交流防雷故障
        uint16_t ac_dc_module_comm_fail : 1;      // Bit5：交直流模块DC20通信中断
        uint16_t insulation_module_comm_fail : 1; // Bit6：绝缘检测模块FC08通信中断
        uint16_t ammeter_comm_fail : 1;           // Bit7：电度表通信中断
        uint16_t card_reader_comm_fail : 1;       // Bit8：读卡器通信中断
        uint16_t rc10_comm_fail : 1;              // Bit9：RC10通信中断
        uint16_t fan_control_fault : 1;           // Bit10：风扇调速板故障
        uint16_t dc_fuse_fault : 1;               // Bit11：直流熔断器故障
        uint16_t high_voltage_contactor_fault : 1;// Bit12：高压接触器故障
        uint16_t door_open : 1;                   // Bit13：门打开
        uint16_t pe_err : 1;                      // Bit14：接地故障
        uint16_t cp_no_diode_err : 1;             // Bit15：无二极管
        uint16_t reserved : 1;                    // Bit16：保留位
    } bits;
} HardwareFault, *pHardwareFault;
extern HardwareFault gt_hardwarefault;

uint8_t get_devprot_curr_sta(uint8_t idx);
uint16_t get_devprot_curr_err(uint8_t idx);
uint8_t get_user_current_action(uint8_t gun_index);
uint8_t is_gun_fault_occur(uint8_t gun_index);
uint8_t get_gun_curr_status(uint8_t gun_index);
uint16_t get_curr_voltage(void);
uint16_t get_curr_current(void);
uint32_t get_charge_gun_temp(void);
uint16_t get_charge_time(void);
uint32_t get_charge_ele(void);
uint32_t get_charge_amount(void);
uint8_t get_curr_temp(void);

uint8_t gun_sta_updata(uint8_t gun_index);
void set_charge_start_mode(uint8_t gun_index, uint8_t star_mode);
void set_charge_stop_mode(uint8_t gun_index, uint8_t stop_reason);
void set_charge_mode(uint8_t star_mode);


#endif

