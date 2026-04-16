#include "GlobalDataStruct.h"

/* gpio硬件控制 */
tsGPIOOutputData GPIOOutputData;
ptsGPIOOutputData GetGPIOOutputData(void)
{
	return &GPIOOutputData;
}

/* gpio硬件读取 */
tsGPIOInputData GPIOInputData;
PtsGPIOInputData GetGPIOInputData(void)
{
	return &GPIOInputData;
}

collect_value gt_collect_value;
p_collect_value get_collect_value(void)
{
	return &gt_collect_value;
}

/* 故障数据获取 */
err_code_data gt_err_code_data;
p_err_code_data get_err_code_data(void)
{
	return &gt_err_code_data;
}

net_err_code_data gt_net_err_code_data;
p_net_err_code_data get_net_err_code_data(void)
{
	return &gt_net_err_code_data;
}


sys_rtc_time gt_sys_rtc_time;
p_sys_rtc_time get_sys_rtc_time(void)
{
	return &gt_sys_rtc_time;
}

//升级参数
ts_bootload_para bootload_para;
pts_bootload_para get_bootload_para(void)
{
	return &bootload_para;
}

//外部参数存储数据
ts_exitflash_para exitflash_para;

firmware_pile_para gt_firmware_pile_para;

// ts_exitflash_err exitflash_err[1024];

/* 充电管理控制 */
charge_manger gt_charge_manger;
p_charge_manger get_charge_manger(void)
{
	return &gt_charge_manger;
}


uint8_t leak_init_flag = 0;
uint8_t pe_init_flag = 0;

//车辆蓝牙连接参数
ts_ble_data_info ble_data_info;

ts_charge_data_info charge_data_info;	//桩端数据

ts_ble_save_data ble_save_data; 		//蓝牙保存数据

ts_power_state_info power_state;

