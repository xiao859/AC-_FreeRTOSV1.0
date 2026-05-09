#include <stdlib.h>

#include "MiscCtrlApp.h"
#include "GlobalDataStruct.h"
#include "ERRFunctionAPP.h"
#include "LEDFunctionAPP.h"
#include "EVSFunctionAPP.h"
#include "MeterFunctionAPP.h"
#include "CardFunctionAPP.h"
#include "BlueFunctionAPP.h"
#include "charger_to_server.h"
#include "server_common.h"
#include "blue_common.h"

#include "driver_gpio.h"
#include "driver_adc.h"
#include "sys_config.h"
#include "driver_pwm.h"
#include "driver_extflash.h"
#include "driver_intflash.h"
#include "driver_wdg.h"
#include "driver_rtc.h"
#include "Log.h"

TaskHandle_t MiscTask_handler;

/* 定义任务功能体函数 */
static void MiscCtrlAppTask(void * pvParameters);
static void MiscCtrlAppFunction(void);

static void RunningLED_Task(void);
static void temp_value_task(void);  //温度采集
static void rtc_get_task(void);
static void trickle_cha_task(void);// 涓流充电
static void power_state_get_task(void);
static void segger_read_task(void);



/* 初始化任务 */
static void MiscCtrlAppTaskInit(void)
{
	xTaskCreate(MiscCtrlAppTask, "MiscCtrlAppTask", 384, NULL, 1, &MiscTask_handler);
}

void MiscCtrlAppInit(void)
{
	MiscCtrlAppTaskInit();
}

static unsigned char hex_to_bcd(unsigned char hex)
{
    return ((hex / 10) << 4) | (hex % 10);
}

static void MiscCtrlAppTask(void * pvParameters)
{		
	driver_rtc_init();
	vTaskDelay(500);
	driver_wdg_feed();
	driver_pwm_value(1000);

    // ptsGPIOOutputData pOutput = GetGPIOOutputData();
    // pOutput->GPIOOutDataBit.SING_REL = 1;
	// driver_gpio_write(&pOutput->GPIOOutDataByte);


    // GPIOOutputData.GPIOOutDataBit.SING_REL = 1;

	while(1)
	{
		MiscCtrlAppFunction();   
		vTaskDelay(10);
	}
}


static void MiscCtrlAppFunction(void)
{
	ptsGPIOOutputData pOutput = GetGPIOOutputData();
	driver_gpio_write(&pOutput->GPIOOutDataByte);
	
	PtsGPIOInputData pInput = GetGPIOInputData();
	driver_gpio_read(&pInput->GPIOInputDataByte);	

	RunningLED_Task();
	temp_value_task();
    power_state_get_task();
    trickle_cha_task();
	rtc_get_task();
	driver_wdg_feed();
    segger_read_task();
}

/* 板载心跳灯 */
uint8_t rtt_test[] = {0x01, 0x02, 0x03, 0x04};
static void RunningLED_Task(void)
{
	static uint8_t cnt = 0;
	
	if(cnt % 30 == 0)
	{
		cnt = 0;
		
		ptsGPIOOutputData pOutput = GetGPIOOutputData();
		pOutput->GPIOOutDataBit.RunLED = ! pOutput->GPIOOutDataBit.RunLED;
	}
	cnt++;
}

static float vres_drv_test_gun(uint16_t value)
{
    float Rt = 0;
    float Rp = 10000;
    float T2 = 273.15 + 25;
    float Bx = 3950;
    float Ka = 273.15;
    float Temp;
    float Voltage = (float)value / 4095 * 3.3f;
    static uint16_t cnt = 0;

    if (Voltage <= 0.15f || (Voltage > 3.20f && Voltage < 3.40f)) //如果NTC短路或开路则将故障标志置1
    {
        cnt++;
        if (cnt > 100)
        {
            cnt = 100;
            charge_data_info.temp_err_flag_gun = 1;
        }
    }
    else
    {
        cnt = 0;
        charge_data_info.temp_err_flag_gun = 0;
    }

    Rt = (Voltage * 10000.0f) / (3.3f - Voltage);

    Temp = 1 / (1 / T2 + log(Rt / Rp) / Bx) - Ka;

    if (Temp > 83)
    {
        Temp = Temp - 1.283f;
    }
    // Temp = 1/(1/T2-log(Rt/Rp)/Bx)-Ka;

    return Temp;
}

static float vres_drv_test_board(uint16_t value)
{
    float Rt = 0;
    float Rp = 10000;
    float T2 = 273.15 + 25;
    float Bx = 3950;
    float Ka = 273.15;
    float Temp;
    float Voltage = (float)value / 4095 * 3.3f;
    static uint16_t cnt = 0;

    if (Voltage <= 0.15f || (Voltage > 3.20f && Voltage < 3.40f)) //如果NTC短路或开路则将故障标志置1
    {
        cnt++;
        if (cnt > 100)
        {
            cnt = 100;
            charge_data_info.temp_err_flag_board = 1;
        }
    }
    else
    {
        cnt = 0;
        charge_data_info.temp_err_flag_board = 0;
    }


    Rt = (Voltage * 10000.0f) / (3.3f - Voltage);

    Temp = 1 / (1 / T2 + log(Rt / Rp) / Bx) - Ka;

    if (Temp > 83)
    {
        Temp = Temp - 2.783f;
    }

    return Temp;
}


static void temp_value_task(void)
{
	p_collect_value p = get_collect_value();
	uint16_t temp = get_adc_value_temp();
    uint16_t guntemp = get_adc_value_guntemp();

	p->temp_value = vres_drv_test_board(temp);

  //  p->gun_temp_value = vres_drv_test_gun(guntemp);

	// p->pe_value = get_adc_value_pe();
}

// static float initial_gun_temp = 0.0f;    // 启动充电时的初始枪温
// static uint8_t charging_start_flag = 0;  // 充电启动标志，用于记录初始温度

//涓流充电方案，每次跳变需经过5分钟的缓冲时间
static void trickle_cha_task(void)
{
	if((charge_data_info.default_power_flag != 1))
	{
		p_collect_value p = get_collect_value();
		
		static uint32_t cnt = 0;
        // static uint32_t cha_timer = 0;

        p_err_code_data p_err_code = get_err_code_data();

        // if (charge_data_info.dev_port_status == DEV_CHARGE)
        // {
        //     // 如果是刚开始充电，记录初始枪温
        //     if (charging_start_flag == 0) 
        //     {
        //         initial_gun_temp = p->gun_temp_value;
        //         charging_start_flag = 1;
        //         cha_timer = xTaskGetTickCount();
        //     }


        //     if (xTaskGetTickCount() - cha_timer >= 1000)//在一秒内升温
        //     {        
        //         float current_gun_temp = p->gun_temp_value;

        //         // 温升超过20℃，立即停止充电
        //         if ((current_gun_temp - initial_gun_temp) >= 20.0f) 
        //         {
        //             p_err_code->err_code_bit.guntemp_err = 1;
        //             charging_start_flag = 0; // 重置充电启动标志
		// 			cha_timer = 0;
        //             return;
        //         }
        //     }
        // }

		if(p->temp_value <= 80 || p->gun_temp_value <= 65) 
		{
			charge_data_info.demand_cur = 32;	
		}
		// else if((p->temp_value > 80) && (p->temp_value <= 90))
		// {
		// 	cnt++;
		// 	if(cnt > 30000)  //30000
		// 	{
		// 		cnt = 0;
		// 		charge_data_info.demand_cur = 22;
		// 	}	
		// }
		else if(((p->temp_value > 90) && (p->temp_value <= 100)) || (p->gun_temp_value > 75) && (p->gun_temp_value < 85))
		{
			cnt++;
			if(cnt > 30000)
			{
				cnt = 0;
				charge_data_info.demand_cur = 16;
			}	
		}	
	}
}



static void power_state_get_task(void)
{
    // 充电中判断是否有电流
    if (charge_data_info.dev_port_status == DEV_CHARGE && gt_charge_manger.crtl == 1)
    {
        if (charge_data_info.output_cur > 1)
        {
            power_state.charging_with_current = 1;
            power_state.charging_without_current = 0;
        }
        else
        {
            power_state.charging_with_current = 0;
            power_state.charging_without_current = 1;
        }
    }
    else
    {
        power_state.charging_without_current = 0;   //充电中（无电流输出）
        power_state.charging_with_current = 0;      //充电中（有电流输出）
    }

    // 检测是否断开S2
    if (get_cp_state() == 1)// 断开S2
    {
        power_state.gun_connected = 1;
        power_state.gun_connected_s2 = 0;
    }
    else if (get_cp_state() == 2)
    {
        power_state.gun_connected_s2 = 1;
        power_state.gun_connected = 0;
    }
    else
    {
        power_state.gun_connected = 0;              //插枪断开S2
        power_state.gun_connected_s2 = 0;           //插枪连接S2
    }

    //检测刷卡是否有效
    if (g_card_valid_flag == 1)
    {
        power_state.card_valid = 1; //刷卡有效
        // g_card_valid_flag = 0;
    }
    else if (g_card_invalid_flag == 1)
    {
        power_state.card_invalid = 1;
        // g_card_invalid_flag = 0;
    }
    else
    {
        power_state.card_invalid = 0;               //无效卡
        power_state.card_valid = 0;                 //刷卡有效
    }
   
    uint32_t flash_flag = 0;
    flash_flag = (bootload_para.load_flag[0] << 24) | (bootload_para.load_flag[1] << 16) 
        |        (bootload_para.load_flag[2] << 8)  | (bootload_para.load_flag[3]);

    // OTA下载进度
    if (flash_flag == 0xAA55AA55)
    {
        power_state.upgrading = 1;                  
    }
    else 
    {
        power_state.upgrading = 0;
    }
}

static void rtc_get_task(void)
{
    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
	static uint8_t cnt = 0;

	if(cnt >= 40)
	{
		cnt = 0;
		get_rtc_time(&gt_sys_rtc_time.rtc_time);
		gt_sys_rtc_time.rtc_s = get_rtc_time_s(&gt_sys_rtc_time.rtc_time);
		charge_data_info.current_time[0] = gt_sys_rtc_time.rtc_time.year;
		charge_data_info.current_time[1] = gt_sys_rtc_time.rtc_time.mon;
		charge_data_info.current_time[2] = gt_sys_rtc_time.rtc_time.day;
		charge_data_info.current_time[3] = gt_sys_rtc_time.rtc_time.hour;
		charge_data_info.current_time[4] = gt_sys_rtc_time.rtc_time.min;
		charge_data_info.current_time[5] = gt_sys_rtc_time.rtc_time.sec;
		
//		charge_data_info.current_time[0] = hex_to_bcd(gt_sys_rtc_time.rtc_time.year);
//		charge_data_info.current_time[1] = hex_to_bcd(gt_sys_rtc_time.rtc_time.mon);
//		charge_data_info.current_time[2] = hex_to_bcd(gt_sys_rtc_time.rtc_time.day);
//		charge_data_info.current_time[3] = hex_to_bcd(gt_sys_rtc_time.rtc_time.hour);
//		charge_data_info.current_time[4] = hex_to_bcd(gt_sys_rtc_time.rtc_time.min);
//		charge_data_info.current_time[5] = hex_to_bcd(gt_sys_rtc_time.rtc_time.sec);

		// SegPrintf("%02d-%02d-%02d %02d:%02d:%02d\n",
		// 	charge_data_info.current_time[0],  // 年
		// 	charge_data_info.current_time[1],  // 月
		// 	charge_data_info.current_time[2],  // 日
		// 	charge_data_info.current_time[3],  // 时
		// 	charge_data_info.current_time[4],  // 分
		// 	charge_data_info.current_time[5]);  // 秒
	}

#if 0	
	static ts_rtc_time rtc_set;
	if(!memcmp(&rtc_set, &gt_sys_rtc_time.rtc_set, sizeof(ts_rtc_time)))
	{
		set_rtc_time(&gt_sys_rtc_time.rtc_set);
		memcpy(&rtc_set, &gt_sys_rtc_time.rtc_set, sizeof(ts_rtc_time));
	}
#endif

	cnt++;	

    
}

static void segger_read_task(void)
{
    char buffer[128]; // 用于存储读取的数据
    int bytesRead;
    // 检查是否有数据
    // if (SEGGER_RTT_HasKey())
    // {
    //     // 读取单个字符
    //     char key = SEGGER_RTT_GetKey();
    //     SEGGER_RTT_printf(0, "Received Key: %c\n", key);
    // }

    // 从缓冲区读取字符串
    bytesRead = SEGGER_RTT_Read(0, buffer, sizeof(buffer) - 1);
    if (bytesRead > 0)
    {
        buffer[bytesRead] = '\0'; // 添加字符串结束符
        SEGGER_RTT_printf(0, "Received String: %s\n", buffer);
    }
}


