#include "MonitorFunctionAPP.h"
#include "GlobalDataStruct.h"
#include "CheryFunctionAPP.h"
#include "driver_intflash.h"
#include "server_common.h"
#include "charger_data_struct.h"

void MonitorFunctionAppTaskInit(void)
{
	xTaskCreate(MonitorFunctionAppSendTask, "MonitorFunctionAppSendTask", 512, NULL, 2, NULL);
}

void MonitorFunction(void)
{
	charging_monitor_init_process();
	vTaskDelay(10);	
}

static void MonitorFunctionAppSendTask(void * pvParameters)
{
    while(1)
	{
		MonitorFunction();
		vTaskDelay(10);
	}	
}

ChargingMonitor monitor = {0};
uint8_t time_temp = 0;
static void charging_monitor_init_process(void)
{
    monitor.account_balance = charge_data_info.start_Account_balance;
    monitor.max_charging_amount = charge_data_info.charging_amount;
    monitor.max_charging_energy = charge_data_info.charging_energy;
    monitor.max_charging_time = charge_data_info.charging_duration; 
    monitor.stop_on_disconnect = charge_data_info.stop_on_disconnect;
    memcpy(&monitor.scheduled_end_time, &charge_data_info.end_timenum, 7);

    time_temp++;
    // 1. 检查账户余额（最高优先级）
    if (monitor.account_balance > 0 && charge_data_info.payment_amount >= monitor.account_balance) 
    {
        uint8_t stop_reason = 4;
        set_charge_stop_mode(1, stop_reason);
    }
    // 2. 检查充电金额
    else if (monitor.max_charging_amount > 0 && charge_data_info.payment_amount >= monitor.max_charging_amount) 
    {
        uint8_t stop_reason = 4;
        set_charge_stop_mode(1, stop_reason);
    }
    // 3. 检查充电电量
    else if (monitor.max_charging_energy > 0 && charge_data_info.current_power >= monitor.max_charging_energy) 
    {
        uint8_t stop_reason = 4;
        set_charge_stop_mode(1, stop_reason);
    }
    // 4. 检查是否到达充电时长
    else if (monitor.max_charging_time > 0 && monitor.max_charging_time - time_temp == 0) 
    {
        time_temp = 0;
        uint8_t stop_reason = 4;
        set_charge_stop_mode(1, stop_reason);
    }
    // 5. 检查是否断连停充
    else if (monitor.stop_on_disconnect == 1 && charge_data_info.connect_flag != 1)
    {
        uint8_t stop_reason = 4;
        set_charge_stop_mode(1, stop_reason);
    }
    // 6. 检查定时结束时间
    else if (monitor.scheduled_end_time > 0 && current_time >= monitor.scheduled_end_time) 
    {
        monitor.stop_charging = true;
        printf("停止原因: 到达定时结束时间\n");
    }
    
}

