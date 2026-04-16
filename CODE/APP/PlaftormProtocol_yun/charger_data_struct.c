#include "charger_data_struct.h"
#include "GlobalDataStruct.h"
#include "EVSFunctionAPP.h"
#include "MeterFunctionAPP.h"
#include "ERRFunctionAPP.h"
#include "LEDFunctionAPP.h"
#include "LOG.h"

#include "SEGGER_RTT.h"

#define EXCLUDED_FAULTS_MASK ((1 << 0) | (1 << 1) | (1 << 2))  // 对应 vol_out_err, vol_low_err, cur_out_err
                                                               // 用于刨除过压欠压过流的bit


uint8_t clean_meter_info_flag;

CHARGING_GUN_CTRL gt_CHARGING_GUN_CTRL[2];

CHARGING_GUN_CTRL *get_charge_ctrl(uint8_t gun_index)
{
	if(gun_index < 2)
		return  &gt_CHARGING_GUN_CTRL[gun_index];
	else
		return  &gt_CHARGING_GUN_CTRL[0];
}

uint8_t get_gun_status(uint8_t gun_index)
{
	if(gun_index < 2)
		return gt_CHARGING_GUN_CTRL[gun_index].is_insert;
	else
		return gt_CHARGING_GUN_CTRL[0].is_insert;	 
}

//获取当前桩状态
uint8_t get_devprot_curr_sta(uint8_t idx)
{
    pcharge_stat_t charge_sta = gt_charge_state();
	if (idx == 1)
	{
		if((gt_err_code_data.err_code_byte & ~EXCLUDED_FAULTS_MASK) != 0)
		{		
            led_flag_info.book_flag = 0; // 预约灯语关
            return GUN_FAULT;
		}
        else if(charge_sta->out_current_reason == 1 || charge_sta->low_voltage_reason == 1 || charge_sta->over_voltage_reason == 1)
        {
            led_flag_info.book_flag = 0; // 预约灯语关
            return GUN_FAULT;
        }
        else if (power_state.upgrading)
        {
            led_flag_info.book_flag = 0; // 预约灯语关
            return GUN_MAINTENANCE;
        }
		else if(charge_data_info.dev_port_status == DEV_CHARGE || charge_data_info.dev_port_status == DEV_START)
		{
            led_flag_info.book_flag = 0; // 预约灯语关
			return GUN_CHARGING;
		}
		else if(charge_data_info.dev_port_status == DEV_IDLE)
		{
            led_flag_info.book_flag = 0; // 预约灯语关
			return GUN_IDLE;
		}
        else if (charge_data_info.dev_port_status == DEV_PAUSE)
        {
            led_flag_info.book_flag = 0; // 预约灯语关
            return GUN_CHARGING_STOP;
        }
        else if(charge_data_info.dev_port_status == DEV_BOOK && gt_evs_ctrl.evs_event.event_start_type != 0)
        {
            led_flag_info.book_flag = 1; // 预约灯语开
            return GUN_BOOK;
        }
	}
    return GUN_IDLE;
}

HardwareFault gt_hardwarefault;

//获取当前桩状态
uint16_t get_devprot_curr_err(uint8_t idx)
{
    p_err_code_data p_err = get_err_code_data();
    gt_hardwarefault.faulterr_code = 0;
	if(idx == 1)
	{
        if (p_err->err_code_bit.stop_err)
        {
            gt_hardwarefault.bits.stop_err = 1;
        }
        if (p_err->err_code_bit.pe_err)
        {
            gt_hardwarefault.bits.pe_err = 1;
        }
        if (p_err->err_code_bit.cp_no_diode_err)
        {
            gt_hardwarefault.bits.cp_no_diode_err = 1;
        }    
    }       
    return gt_hardwarefault.faulterr_code;

}


//得到当前枪的充电状态
uint8_t get_user_current_action(uint8_t gun_index)
{
    if (charge_data_info.dev_port_status == DEV_STOP)
    {
        return 1;
    }
	return 0;
}

//得到当前枪的故障信息
uint8_t is_gun_fault_occur(uint8_t gun_index)
{
	if(gt_err_code_data.err_code_byte == 0)
		return 0;
	else
		return 1;
}

//得到当前枪的插枪状态
uint8_t get_gun_curr_status(uint8_t gun_index)
{
	return charge_data_info.is_insert;
}

//获取电压
uint16_t get_curr_voltage(void)
{
	return gt_meter_data.ecc_v * 0.01;
}

//获取电流
uint16_t get_curr_current(void)
{
	return gt_meter_data.ecc_i * 0.01;
}

//获取枪温
uint32_t get_charge_gun_temp(void)
{
    p_collect_value p = get_collect_value();
	return p->gun_temp_value;
}

//累计充电时长
uint16_t get_charge_time(void)
{
	return charge_data_info.duration / 60;
}

//充电度数
uint32_t get_charge_ele(void)
{
	return charge_data_info.current_power -  charge_data_info.start_power;
}

//充电金额
uint32_t get_charge_amount(void)
{
	return gt_meter_info.amt * 10000;
}

uint8_t get_curr_temp(void)
{
	return gt_collect_value.temp_value + 50;
}

//状态更新 变化上报
uint8_t gun_sta_updata(uint8_t gun_index)
{
	static uint8_t old_gun_sta = 0;
	static uint8_t old_is_insert = 0;
	if((old_gun_sta != get_devprot_curr_sta(gun_index)) ||
	   (old_is_insert != get_gun_curr_status(gun_index)))
	{
        old_gun_sta = get_devprot_curr_sta(gun_index);
		old_is_insert = get_gun_curr_status(gun_index);
        
		return 1;
	}
	
	return 0;
}

void set_charge_start_mode(uint8_t gun_index, uint8_t star_mode)
{
	gt_evs_ctrl.evs_event.event_ctrl_flag = 1; //启动事件
	gt_evs_ctrl.evs_event.event_start_type = star_mode; //启动方式为4G	
    uint32_t timeaaa = xTaskGetTickCount();
    SEGGER_RTT_printf(0, "TIME: %d|Error: start charging type gordon:%d\r\n", timeaaa, star_mode);
}

void set_charge_stop_mode(uint8_t gun_index, uint8_t stop_reason)
{
	gt_evs_ctrl.evs_event.event_ctrl_flag = 3; //停止事件
	gt_evs_ctrl.evs_event.event_stop_reason = stop_reason; //启动方式为4G	
}

void set_charge_mode(uint8_t star_mode)
{
	gt_evs_ctrl.evs_event.event_start_type = star_mode; //启动方式为4G	
}
