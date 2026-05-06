#include "ERRFunctionAPP.h"
#include "GlobalDataStruct.h"
#include "MeterFunctionAPP.h"
#include "EVSFunctionAPP.h"
#include "MiscCtrlApp.h"
#include "NetFunctionAPP.h"
#include "LEDFunctionAPP.h"
#include "BlueFunctionAPP.h"

#include "log.h"
#include "driver_adc.h"
#include "driver_capture.h"
#include "charger_data_struct.h"
#include "driver_uart4.h"
#include "driver_gpio.h"

#define ERROR_TIMEOUT_5S 500
#define ERROR_TIMEOUT_3S 200
#define ERROR_TIMEOUT_1S 2
#define ERR_TIMEOUT_CNT 500 


charge_stat_t charge_state = {0};
pcharge_stat_t gt_charge_state(void)
{
    return &charge_state;
}

static uint32_t temp_err_cnt = 0;



static uint8_t get_cp_volvalue(void)
{
	p_collect_value p = get_collect_value();
	
	if((p->cp_value > MIN12V) &&  (p->cp_value < MAX12V))
	{
		return 0;
	}
	else if((p->cp_value > MIN9V) &&  (p->cp_value < MAX9V))
	{
		return 1;
	}
	else if((p->cp_value > MIN6V) &&  (p->cp_value < MAX6V))
	{
		return 2;
	}
	else
    {
        return 0xff;
    }
}

static CP_State_t detect_cp_state(void)
{
    p_collect_value p = get_collect_value();
    uint16_t CP_VOLTAGE = p->cp_value;
    
    // 正常状态检测
    if(CP_VOLTAGE > MIN12V && CP_VOLTAGE < MAX12V) 
        return CP_STATE_DISCONNECTED;
    if(CP_VOLTAGE > MIN9V && CP_VOLTAGE < MAX9V) 
        return CP_STATE_CONNECTED_9V;
    if(CP_VOLTAGE > MIN6V && CP_VOLTAGE < MAX6V) 
        return CP_STATE_CONNECTED_6V;
    
    // 检测是否为接地故障
    if(CP_VOLTAGE < 2000)  //2V以下判断CP接地
    { 
        return CP_STATE_GROUND_FAULT;
    }    
    // 其他电压异常
    return CP_STATE_VOLTAGE_ABNORMAL;
}

/**********************************************************************
 * 辅助函数：执行继电器检测
 * 返回值：true-检测到故障, false-无故障
 **********************************************************************/
static bool perform_relay_check(ptsGPIOOutputData pOutput, uint32_t* p_no_ac_err_cnt) 
{
    static uint16_t cap_valu1, cap_valu2;
    uint32_t local_err_cnt = 0;
    
    // 开启信号继电器
    pOutput->GPIOOutDataBit.SING_REL = 1;
    driver_gpio_write(&pOutput->GPIOOutDataByte);
    vTaskDelay(pdMS_TO_TICKS(RELAY_STABLE_DELAY_MS));
    
    // 执行多次采样
    for (uint8_t i = 0; i < SAMPLE_COUNT; i++) 
    {
        cap_valu1 = 0;
        cap_valu2 = 0;
        get_capture_value(&cap_valu1, &cap_valu2);
        clear_capture_value();
        
        // 检测交流信号状态
        if (cap_valu1 == 0 || cap_valu2 == 0) 
        {
            local_err_cnt++;
            if (cap_valu1 == 50 || cap_valu2 == 50)
            {
                local_err_cnt = 0;
            }
        }
        
        // 添加短延迟避免密集采样
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    
    // 关闭信号继电器（无论是否故障）
    pOutput->GPIOOutDataBit.SING_REL = 0;
    driver_gpio_write(&pOutput->GPIOOutDataByte);
    
    // 更新错误计数
    *p_no_ac_err_cnt += local_err_cnt;
    
    // 检查是否达到故障阈值
    if (*p_no_ac_err_cnt >= SIGNAL_LOSS_THRESHOLD) 
    {
        // 故障时确保继电器关闭
        pOutput->GPIOOutDataBit.SING_REL = 0;
        driver_gpio_write(&pOutput->GPIOOutDataByte);
        return true;
    }
    
    return false;
}

/*****************************************************************************/
/* 定义任务功能体函数 */
static void ErrFunctionAppTask(void * pvParameters);


/* 初始化任务 */
static void ErrFunctionAppTaskInit(void)
{
	xTaskCreate(ErrFunctionAppTask, "ErrFunctionAppTask", 256, NULL, 11, NULL);
}

void ErrFunctionAppInit(void)
{
	ErrFunctionAppTaskInit();
}

static void err_state_monitor(void);

ts_err_flag err_flag[ERR_LEN];
static void ErrFunctionAppTask(void * pvParameters)
{
	vTaskDelay(3000);	
	while(1)
	{
		err_state_monitor();
		vTaskDelay(10);
	}	
}

/******************************************************** */

// 全局变量
static TickType_t lastFaultTime = 0;
static uint8_t faultCount = 0;

// 报告故障函数
void reportFault(FaultType fault) 
{
    TickType_t currentTime = xTaskGetTickCount();
    p_err_code_data p_err_code = get_err_code_data();
    
    // 检查是否在5秒窗口内
    if ((currentTime - lastFaultTime) < 5000) 
    {
        faultCount++;
    } 
    else 
    {
        // 不在窗口内，重置计数
        faultCount = 0;
    }
    
    // 更新最后故障时间
    lastFaultTime = currentTime;
    
    // 检查是否超过阈值
    if (faultCount > 2) 
    {
        if (fault == FAULT_OVER_VLOTAGE)
        {
            p_err_code->err_code_bit.vol_out_err = 1;
        }
        if (fault == FAULT_LOW_VOLTAGE)
        {
            p_err_code->err_code_bit.vol_low_err = 1;
        }
        faultCount = 0; // 重置计数
    }
}

static void err_state_monitor(void)//注释CP、网络、4G相关故障
{
	PtsGPIOInputData pInput = GetGPIOInputData();
    ptsGPIOOutputData pOutput = GetGPIOOutputData();

    p_charge_manger p_charge_manger = get_charge_manger();
    pcharge_stat_t charge_sta = gt_charge_state();
	
	p_err_code_data p_err_code = get_err_code_data();
    p_net_err_code_data p_net_err_code = get_net_err_code_data();
	p_collect_value p = get_collect_value();

    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();

	
	//校准中 不检测故障
	if (gt_meter_info.cal_realyopen_flag == 1)
		return;

//	if(get_cp_volvalue() == 0)
//	{
//		memset(err_flag, 0, sizeof(err_flag));
//		p_err_code->err_code_bit.cp_no_diode_err = 0;
//	}

	if((charge_data_info.dev_port_status == DEV_CHARGE) || (charge_data_info.dev_port_status == DEV_PAUSE))
	{
        if (p_err_code->err_code_bit.stop_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_ESTOP;          // 停止原因为急停故障
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        }
        else if (p_err_code->err_code_bit.ac_protec_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_LEAKAGE_FAULT;  // 停止原因为漏电保护故障
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        }

        else if (p_err_code->err_code_bit.ac_relay_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = 0x19;                     // 停止原因为粘连故障
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        }

//        else if (p_err_code->err_code_bit.cp_voltage_err == 1)
//        {
//            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
//            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_CP_VOLT_FAULT;  // 停止原因为CP电压异常
//            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
//        }

//        else if (p_err_code->err_code_bit.cp_ground_err == 1)
//        {
//            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
//            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_CP_SHORT_FAULT; // 停止原因为CP短路故障
//            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
//        }

        else if (p_err_code->err_code_bit.ac_freq_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_AC_FREQ_FAULT;  // 停止原因为交流频率异常
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        }

        // else if ((p_err_code->err_code_bit.vol_out_err == 1) || (p_err_code->err_code_bit.vol_low_err == 1))
        // {
        //     gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
        //     gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_VOLT_FAULT;     // 停止原因为电压异常故障
        //     charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        // }

        else if (charge_sta->over_voltage_reason == 1 || charge_sta->low_voltage_reason == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_VOLT_FAULT;     // 停止原因为电压异常故障
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
            return;
        }


        else if (p_err_code->err_code_bit.temp_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                           // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = CHG_START_FAIL_TEMP_FAULT; // 停止原因为温度异常故障
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte;  // 故障码
        }

        else if (p_err_code->err_code_bit.scp_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = 0x18;                     // 停止原因为短路故障
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        }

        // 以下是新增的故障类型
        else if (charge_sta->out_current_reason == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                         // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_CURRENT_FAULT; // 停止原因过流            
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte;    //故障码
            return;
        }

        else if (p_err_code->err_code_bit.pe_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_GROUND_FAULT;   // 停止原因地线断开故障
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        }

        else if (p_err_code->err_code_bit.guntemp_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                           // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = CHG_START_FAIL_TEMP_FAULT; // 停止原因枪温故障
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte;  // 故障码
        }

        else if (p_err_code->err_code_bit.cp_no_diode_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = 0x1A;                     // 停止原因无二极管故障
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        }

        else if (p_err_code->err_code_bit.relay_fail_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = 0x56;                     // 停止原因继电器无法吸合
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        }

        else if (p_err_code->err_code_bit.net_disconn_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = 0x8A;                     // 停止原因网络断连
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        }

        else if (p_err_code->err_code_bit.meter_ic_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = 0x71;                     // 停止原因计量芯片故障
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        }

        else if (p_err_code->err_code_bit.ln_set_err == 1)
        {
            gt_evs_ctrl.evs_event.event_ctrl_flag = 3;                          // 停止事件
            gt_evs_ctrl.evs_event.event_stop_reason = 0xff;                     // 停止原因零火反接
            charge_data_info.order_fault_code = gt_err_code_data.err_code_byte; // 故障码
        }
    }

    // //遍历故障次数 超过次数 结束订单
	// for(uint8_t i = 0; i < ERR_LEN ; i++)
	// {
	// 	if(err_flag[i].err_cnt >= 3)
	// 	{
	// 		if((charge_data_info.dev_port_status == DEV_CHARGE) || (charge_data_info.dev_port_status == DEV_PAUSE))
	// 		{
	// 			gt_evs_ctrl.evs_event.event_ctrl_flag = 3; 		            //停止事件	
	// 			gt_evs_ctrl.evs_event.event_stop_reason	 = 0x7a; 	//停止原因为故障
	// 			charge_data_info.order_fault_code = gt_err_code_data.err_code_byte;	//故障码		
	// 		}			
	// 	}
	// }
/**********************************************************************/
    //急停故障
	if(pInput->GPIOInputDataBit.Stop)
	{
		vTaskDelay(10);
		if(pInput->GPIOInputDataBit.Stop)
		{
			p_err_code->err_code_bit.stop_err = 1;
		}
	}
	else 
	{
		if(p_err_code->err_code_bit.stop_err == 1)
        {
            vTaskDelay(2000);
            p_err_code->err_code_bit.stop_err = 0;
        }
	}
	
	if(p_err_code->err_code_bit.stop_err == 1)
		return;

/**********************************************************************/
	//漏电故障
	if((pInput->GPIOInputDataBit.leak == 1) && (leak_init_flag == 1))
	{
		p_err_code->err_code_bit.ac_protec_err = 1;
	}
	// else 
	// {
	// 	if(p_err_code->err_code_bit.ac_protec_err == 1)
	// 		vTaskDelay(100);
		
	// 	// //拔枪恢复
	// 	// if(get_cp_volvalue() == 0)
	// 	// 	p_err_code->err_code_bit.ac_protec_err = 0;
	// }
	
	if(p_err_code->err_code_bit.ac_protec_err == 1)
    {
        p_err_code->err_code_bit.ac_relay_err = 0;
        return;
    }
/**********************************************************************/
    //粘连
    uint16_t cap_value1 = 0;
    uint16_t cap_value2 = 0;
    static uint16_t cap_err_tt = 0;
    static uint32_t cap_err_cnt = 0;
    static TickType_t adhesion_recovery_timestamp = 0; //粘连恢复时间戳

    cap_err_cnt++;
    if(cap_err_cnt >= 10)
    {
        cap_err_cnt = 0;
        
        get_capture_value(&cap_value1, &cap_value2);
        clear_capture_value();
        
        if((cap_value1 == 50) || (cap_value2 == 50))
        {
            cap_err_tt++;
            if(cap_err_tt >= 10)
                cap_err_tt = 10;
        }   
        else
        {
            if(cap_err_tt > 0)
                cap_err_tt--;
        }

    }

    if((cap_err_tt >= 10) && (charge_data_info.dev_port_status != DEV_CHARGE))
    {
        p_err_code->err_code_bit.ac_relay_err = 1;
        // 故障发生时重置恢复时间戳
        adhesion_recovery_timestamp = 0;
    }
    else 
    {
        if(cap_err_tt == 0) 
        {
            if(p_err_code->err_code_bit.ac_relay_err == 1)
            {
                // 开始恢复流程
                if(adhesion_recovery_timestamp == 0)
                {
                    // 记录恢复开始时间
                    adhesion_recovery_timestamp = xTaskGetTickCount();
                }
                
                // 检查是否完成1分钟保持
                if(xTaskGetTickCount() - adhesion_recovery_timestamp >= pdMS_TO_TICKS(60000))
                {
                    // 恢复完成，清除故障
                    p_err_code->err_code_bit.ac_relay_err = 0;
                    adhesion_recovery_timestamp = 0;
                }
            }
        }
        else
        {
            // 如果cap_err_tt不是0，重置恢复时间戳
            adhesion_recovery_timestamp = 0;
        }
    }

    if(p_err_code->err_code_bit.ac_relay_err == 1)
        return;
/**********************************************************************/
    // 短路保护故障
    static TickType_t scp_recovery_timestamp = 0; // 新增：短路保护恢复时间戳

    if(p_err_code->err_code_bit.scp_err == 1)
    {
        // 首次进入故障状态，记录时间戳
        if (scp_recovery_timestamp == 0) 
        {
            scp_recovery_timestamp = xTaskGetTickCount();
        }
        
        // 检查是否达到1分钟延迟
        if (xTaskGetTickCount() - scp_recovery_timestamp >= pdMS_TO_TICKS(60000)) 
        {
            p_err_code->err_code_bit.scp_err = 0;
            scp_recovery_timestamp = 0; // 重置时间戳
        }
    }

    if(p_err_code->err_code_bit.scp_err == 1)
        return;
/**********************************************************************/
    // 过流故障
    if(gt_meter_data.ecc_i >= 35200)
    {
        // 持续检测逻辑
        if(p_err_code->err_code_bit.cur_out_err == 0)
        {
            if (gt_meter_data.ecc_i >= 35200)
            {
                charge_sta->timer_tt = 0;
                charge_sta->out_current_timer++; // 过流时间

                if (charge_sta->out_current_timer > 700) // 过流时间到达5s后的2s时断开继电器
                {
                    led_flag_info.cur_out = 1;
                    charge_sta->out_current_count++;
                    p_err_code->err_code_bit.cur_out_err = 1;
                    charge_sta->out_current_timer = 0;
                    if (charge_sta->out_current_count >= 3)
                    {
                        charge_sta->out_current_count = 0;
                        charge_sta->out_current_reason = 1; // 当out_current_reason = 1时不可恢复
                        return;
                    }
                }
            }
        }
    }

    if(p_err_code->err_code_bit.cur_out_err == 1 && charge_sta->out_current_reason != 1)
    {
        if (charge_sta->out_current_count <= 3)
        {
            charge_sta->timer_t++;
            if (charge_sta->timer_t > 3000)
            {
                charge_sta->timer_t = 0;
                p_err_code->err_code_bit.cur_out_err = 0;
                led_flag_info.cur_out = 0;
            }

            if (gt_meter_data.ecc_v > 165000 && gt_meter_data.ecc_v < 264000)
            {
                if (get_cp_volvalue() == 1 || get_cp_volvalue() == 2)
                {
                    if (get_cp_volvalue() == 1)
                    {
                        p_err_code->err_code_bit.cur_out_err = 0;
                        led_flag_info.cur_out = 0;
                    }
                }
            }
        }
        else
        {
            return;    
        }
    }
/**********************************************************************/	
    // 过压故障 
    // 过压故障阈值 264V
    if(gt_meter_data.ecc_v >= 264000)  
    {
        /*
         *  1. 充电前检测：阻止启动
         *  实时检测,5秒内连续超过两次低压或高压就算是异常
         */
        if ((charge_data_info.dev_port_status == DEV_START) || 
            (charge_data_info.dev_port_status == DEV_IDLE ) || 
            (charge_data_info.dev_port_status == DEV_BOOK ) || 
            (charge_data_info.dev_port_status == DEV_STOP ) ||
            (charge_data_info.dev_port_status == DEV_FAULT)) 
        {
            reportFault(FAULT_OVER_VLOTAGE);
            return;
        }
        
        // 2. 充电中处理
        if (charge_data_info.dev_port_status == DEV_CHARGE) 
        {
            // 首次检测到过压
            if (p_err_code->err_code_bit.vol_out_err == 0) 
            {                        
                // 过压持续3s则判断为故障
                if (gt_meter_data.ecc_v >= 264000) 
                {
                    charge_sta->over_voltage_timer++;
                    if (charge_sta->over_voltage_timer > 300)
                    {
                        charge_sta->over_voltage_timer = 0;
                        p_err_code->err_code_bit.vol_out_err = 1;
                        charge_sta->voltage_count++;

                        if (charge_sta->voltage_count >= 5)
                        {
                            charge_sta->voltage_count = 0;
                            charge_sta->over_voltage_reason = 1;
                            return;
                        }
                    }
                }
            }
        }
    }
    else 
    {
        if(gt_meter_data.ecc_v <= 242000 && (p_err_code->err_code_bit.vol_out_err == 1))// 电压恢复正常范围
        {
            // 3. 恢复逻辑（需满足连续故障次数<=5）
            if(charge_sta->voltage_count <= 5 && charge_sta->over_voltage_reason == 0) 
            {
                vTaskDelay(500); // 恢复延迟
                p_err_code->err_code_bit.vol_out_err = 0;
            }
            
            // // 4. 拔枪恢复（无条件清除故障）
            // if(get_cp_volvalue() == 0) 
            // {
            //     p_err_code->err_code_bit.vol_out_err = 0;
            //     charge_sta->over_voltage_count = 0;  // 重置计数器
            // }
        }
    }

    if(p_err_code->err_code_bit.vol_out_err == 1)
    return;

/**********************************************************************/    
	//欠压故障  //欠压
	if(gt_meter_data.ecc_v <= 165000)
	{
        /*
         *  1. 充电前检测：阻止启动
         *  实时检测,5秒内连续超过两次低压或高压就算是异常
         */
        if ((charge_data_info.dev_port_status == DEV_START) || 
            (charge_data_info.dev_port_status == DEV_IDLE ) || 
            (charge_data_info.dev_port_status == DEV_BOOK ) || 
            (charge_data_info.dev_port_status == DEV_STOP ) ||
            (charge_data_info.dev_port_status == DEV_FAULT)) 
        {
            reportFault(FAULT_LOW_VOLTAGE);
            return;
        }
        
        // 2. 充电中处理
        if (charge_data_info.dev_port_status == DEV_CHARGE) 
        {
            // 首次检测到欠压，启动5秒计时
            if (p_err_code->err_code_bit.vol_low_err == 0) 
            {
                // 5秒后仍欠压
                if (gt_meter_data.ecc_v <= 165000) 
                {
                    charge_sta->low_voltage_timer++;
                    if (charge_sta->low_voltage_timer > 300)
                    {
                        charge_sta->low_voltage_timer = 0;
                        p_err_code->err_code_bit.vol_low_err = 1;
                        charge_sta->voltage_count++;
                        if (charge_sta->voltage_count >= 5)
                        {
                            charge_sta->voltage_count = 0;
                            charge_sta->low_voltage_reason = 1;
                            return;
                        } 
                    }
                }
            }
        }
    }
    else
    {
        if(gt_meter_data.ecc_v >= 198000 && (p_err_code->err_code_bit.vol_low_err == 1))// 电压恢复正常范围
        {
            // 3. 恢复逻辑（需满足连续故障次数<3）
            if(charge_sta->voltage_count <= 5 && charge_sta->low_voltage_reason == 0) 
            {
                vTaskDelay(500); // 恢复延迟
                p_err_code->err_code_bit.vol_low_err = 0;
            }
            
            // 4. 拔枪恢复（无条件清除故障）
            // if(get_cp_volvalue() == 0) 
            // {
            //     p_err_code->err_code_bit.vol_low_err = 0;
            //     charge_sta->voltage_count = 0;  // 重置计数器
            // }
        }
    }

	if(p_err_code->err_code_bit.vol_low_err == 1)
		return;
/**********************************************************************/
	//过温故障  //上报订单
    if (charge_data_info.temp_err_flag_board == 1)
    {
        p_err_code->err_code_bit.temp_err = 1;				
    }
	else if(p->temp_value > 100)
	{
		vTaskDelay(10);
		if(p->temp_value > 100)
		{
			vTaskDelay(10);
			if(p->temp_value > 100)
			{
				p_err_code->err_code_bit.temp_err = 1;				
			}
		}
	}
	else 
	{
		if(p->temp_value < 80)
		{
			if(p_err_code->err_code_bit.temp_err == 1)
            {
				vTaskDelay(2000);			
                p_err_code->err_code_bit.temp_err = 0;
            }
		}
	}
	
	if(p_err_code->err_code_bit.temp_err == 1)
		return;
/**********************************************************************/
//    // CP状态检测
//    static uint16_t err_cnt[ERR_LEN] ={0};
//    CP_State_t current_state = detect_cp_state();

//    if(current_state == CP_STATE_GROUND_FAULT) {
//        // 只处理接地故障
//      	if(err_cnt[CP_ERR] < ERROR_TIMEOUT_3S)
//		{
//			err_cnt[CP_ERR] ++;
//		}
//		else
//		{
//			err_cnt[CP_ERR] = ERROR_TIMEOUT_3S - 100;
//			p_err_code->err_code_bit.cp_ground_err  = 1;
//            p_err_code->err_code_bit.cp_voltage_err = 0;
//        }	
//    } 
//    else if(current_state == CP_STATE_VOLTAGE_ABNORMAL) {
//        // 只处理电压异常
//        if(err_cnt[CP_ERR] < ERROR_TIMEOUT_3S)
//		{
//			err_cnt[CP_ERR] ++;
//		}
//		else
//		{
//			err_cnt[CP_ERR] = ERROR_TIMEOUT_3S - 100;
//			p_err_code->err_code_bit.cp_voltage_err = 1;
//            p_err_code->err_code_bit.cp_ground_err  = 0;
//        }	
//    } 
//    else {
//        // 正常状态清除所有故障
//        if(p_err_code->err_code_bit.cp_err == 1 && err_cnt[CP_ERR] > 0) 
//        {
//            err_cnt[CP_ERR]--;
//        } 
//        else 
//        {
//            err_cnt[CP_ERR] = 0;
//            if (p_err_code->err_code_bit.cp_err == 1)
//            {
//                vTaskDelay(2000);
//                p_err_code->err_code_bit.cp_ground_err = p_err_code->err_code_bit.cp_voltage_err = p_err_code->err_code_bit.cp_err = 0;
//            }
//        }
//    }

//    if (p_err_code->err_code_bit.cp_ground_err == 1 || p_err_code->err_code_bit.cp_voltage_err == 1) 
//    {
//        p_err_code->err_code_bit.cp_err = 1;
//    }

//    // //拔枪恢复
//    // if(get_cp_volvalue() == 0)
//    // {
//    //     if (p_err_code->err_code_bit.cp_err == 1)
//    //         vTaskDelay(2000);
//    //     p_err_code->err_code_bit.cp_ground_err = p_err_code->err_code_bit.cp_voltage_err = p_err_code->err_code_bit.cp_err = 0;
//    // }

//    if (p_err_code->err_code_bit.cp_err == 1)
//        return;

/**********************************************************************/
	//枪温故障
//   if(charge_data_info.temp_err_flag_gun == 1)
//   {
//       temp_err_cnt++;
//		if(temp_err_cnt >= ERR_TIMEOUT_CNT)
//		{
//			temp_err_cnt = 0;
//			p_err_code->err_code_bit.guntemp_err = 1;
//			return;
//		}
//   }
//	else if(p->gun_temp_value > 85)  //110
//	{
//		temp_err_cnt++;
//		if(temp_err_cnt >= ERR_TIMEOUT_CNT)
//		{
//			temp_err_cnt = 0;
//			p_err_code->err_code_bit.guntemp_err = 1;
//			return;
//		}
//	}
//	else if(p->gun_temp_value < 75 && !(charge_data_info.dev_port_status == DEV_CHARGE))
//	{
//		temp_err_cnt = 0;
//        if(p_err_code->err_code_bit.guntemp_err == 1)
//        {
//            vTaskDelay(2000);
//            p_err_code->err_code_bit.guntemp_err = 0;
//        }

//        // //拔枪恢复
//        // if(get_cp_volvalue() == 0)	
//        //     p_err_code->err_code_bit.guntemp_err = 0;
//	}
//   
//   if(p_err_code->err_code_bit.guntemp_err == 1)
//       return;	
/**********************************************************************/
	//地线与火零反接(通过外部中断读取数据进行判断 地线值：50  火零反接值：100)
    //检测时间 地线值：9  火零反接值：18
	static uint8_t pe_err_cnt = 0;
	static uint16_t peln_exti_cnt = 0;  
	static uint8_t ln_err_cnt = 0;
	static uint16_t pe_ln_cnt = 0;	
	
	peln_exti_cnt++;
	if(peln_exti_cnt > ERROR_TIMEOUT_1S)
	{	
		peln_exti_cnt = 0;
		pe_ln_cnt =	pe_ln_err_cnt;
		pe_ln_err_cnt = 0;
		if((pe_ln_cnt > 0) && (pe_ln_cnt < 3)) 			
		{
			pe_err_cnt++;
			if(pe_err_cnt >= 2)
				pe_err_cnt = 2;
		}	
		else
		{
			if(pe_err_cnt > 0)
				pe_err_cnt--;
		}
		
		if((pe_ln_cnt >= 3) && (pe_ln_cnt < 6))
		{
			ln_err_cnt++;
			if(ln_err_cnt >= 2)
				ln_err_cnt = 2;
		}	
		else
		{
			if(ln_err_cnt > 0)
				ln_err_cnt--;
		}			
	}	
	
	if(pe_err_cnt >= 2)
	{
        if (pFlash_dev_save->detect_methods & 0x0008)
        {
            p_err_code->err_code_bit.pe_err = 1;
        }
        else
        {
            p_err_code->err_code_bit.pe_err = 0;
        }
	}
	else if(pe_err_cnt < 2) 
	{
		if(pe_err_cnt == 0) 
		{
			if(p_err_code->err_code_bit.pe_err == 1)
            {
				vTaskDelay(2000);
				p_err_code->err_code_bit.pe_err = 0;

            }			
		}
	}	
	
	if(p_err_code->err_code_bit.pe_err == 1)
		return;	
	
	if(ln_err_cnt >= 2)
	{
		p_err_code->err_code_bit.ln_set_err = 1;
	}
	else if(ln_err_cnt < 2) 
	{
		if(ln_err_cnt == 0) 
		{
			if(p_err_code->err_code_bit.ln_set_err == 1)
            {
				vTaskDelay(2000);
				p_err_code->err_code_bit.ln_set_err = 0;
            }
		}
	}
	
	if(p_err_code->err_code_bit.ln_set_err == 1)
		return;
/**********************************************************************/
    /* 计量芯片故障 E006  实时*/
    static uint16_t ecc_err_num = 0;
    if (xTaskGetTickCount() - last_ecc_update_time > 2000)// 当2s无数据时，认为计量芯片故障
    {
        ecc_err_num++;
        if (ecc_err_num > 20)
        {
            ecc_err_num = 20;
            p_err_code->err_code_bit.meter_ic_err = 1;
        }
    }
    else
    {
        ecc_err_num--;
        p_err_code->err_code_bit.meter_ic_err = 0;
    }

    if(p_err_code->err_code_bit.meter_ic_err == 1)
    return;
/**********************************************************************/
    /* 继电器无法吸合故障 E015 */
    static uint32_t no_ac_err_cnt = 0;         // 交流信号丢失计数
    static TickType_t check_start_timestamp = 0; // 检测开始时间戳
    static TickType_t fault_recovery_timestamp = 0; // 故障恢复时间戳
    static RelayCheckState relay_state = RELAY_CHECK_IDLE;

    // 1. 故障恢复检测（放在最前面处理）
    if (relay_state == RELAY_CHECK_FAULT && p_err_code->err_code_bit.relay_fail_err) 
    {
        // 首次进入故障恢复状态，记录时间戳
        if (fault_recovery_timestamp == 0) 
        {
            fault_recovery_timestamp = xTaskGetTickCount();
        }
        
        // 检查是否达到一分钟延迟
        if (xTaskGetTickCount() - fault_recovery_timestamp >= pdMS_TO_TICKS(60000)) 
        {
            p_err_code->err_code_bit.relay_fail_err = 0;
            no_ac_err_cnt = 0;
            relay_state = RELAY_CHECK_IDLE; // 完全复位状态机
            // 重置故障恢复时间戳，准备下一次检查
            fault_recovery_timestamp = 0;
        }
    }

    // 2. 如果存在故障则提前返回（在状态机处理前）
    if (p_err_code->err_code_bit.relay_fail_err) 
    {
        return;
    }

    // 3. 主状态机 - 仅在继电器应吸合状态下检测
    if(pOutput->GPIOOutDataBit.KA_L == 1 && pOutput->GPIOOutDataBit.KA_N == 1) 
    {
        static uint8_t relay_failcnt = 0;
        pOutput->GPIOOutDataBit.SING_REL = 0;
        driver_gpio_write(&pOutput->GPIOOutDataByte);
        switch (relay_state) 
        {
            case RELAY_CHECK_IDLE:
            {
                if (gt_meter_data.ecc_i > CURRENT_THRESHOLD_MA) 
                {
                    // 有电流：重置故障计数，关闭信号继电器
                    no_ac_err_cnt = 0;
                    p_err_code->err_code_bit.relay_fail_err = 0;
                    pOutput->GPIOOutDataBit.SING_REL = 0;
                    driver_gpio_write(&pOutput->GPIOOutDataByte);
                } 
                else 
                {
                    // 无电流：进入首次检测等待状态
                    vTaskDelay(2000);
                    check_start_timestamp = xTaskGetTickCount();
                    relay_state = RELAY_CHECK_FIRST_DELAY;
                }
                break;
            }
                
            case RELAY_CHECK_FIRST_DELAY:
            {
                if (xTaskGetTickCount() - check_start_timestamp >= pdMS_TO_TICKS(FIRST_CHECK_DELAY_MS)) 
                {
                    if (gt_meter_data.ecc_i > CURRENT_THRESHOLD_MA)
                    {
                        relay_state = RELAY_CHECK_IDLE;
                        return;
                    }

                    // 执行继电器检测（合并的公共函数）
                    if (perform_relay_check(pOutput, &no_ac_err_cnt)) 
                    {
                        // 检测到故障
                        p_err_code->err_code_bit.relay_fail_err = 1;
                        relay_state = RELAY_CHECK_FAULT;
                        return; // 故障时提前返回
                    }

                    
                    // 无故障：进入周期性检测状态
                    relay_state = RELAY_CHECK_PERIODIC;
                    check_start_timestamp = xTaskGetTickCount();
                }
                break;
            }
                
            case RELAY_CHECK_PERIODIC:
            {
                if (relay_failcnt > 3)
                {
                    p_err_code->err_code_bit.relay_fail_err = 1;
                    relay_state = RELAY_CHECK_FAULT;
                    return; // 故障时提前返回
                }

                if (xTaskGetTickCount() - check_start_timestamp >= pdMS_TO_TICKS(PERIODIC_CHECK_DELAY_MS)) 
                {
                    if (gt_meter_data.ecc_i > CURRENT_THRESHOLD_MA)
                    {
                        relay_state = RELAY_CHECK_IDLE;
                        return;
                    }

                    // 执行继电器检测
                    if (perform_relay_check(pOutput, &no_ac_err_cnt)) 
                    {
                        relay_failcnt++;
                    }  
                    // 重置检测时间戳
                    check_start_timestamp = xTaskGetTickCount();
                }
                break;  
            }
                
            case RELAY_CHECK_FAULT:
            {
                no_ac_err_cnt = 0;  // 重置计数器
                relay_failcnt = 0;
                break;
            }
        }
        no_ac_err_cnt = 0;
    } 
    else 
    {
        // 继电器未吸合状态：重置状态机
        relay_state = RELAY_CHECK_IDLE;
        no_ac_err_cnt = 0;
        // pOutput->GPIOOutDataBit.SING_REL = 0; // 确保信号继电器关闭
        // driver_gpio_write(&pOutput->GPIOOutDataByte);
    }
/**********************************************************************/
    // /* 交流频率异常 E01A  实时 */
    // uint16_t freq_value1 = 0;
	// uint16_t freq_value2 = 0;
    // static uint32_t ac_freq_err_cnt = 0;
    // ac_freq_err_cnt++;
	// if(ac_freq_err_cnt >= 10)
	// {
	// 	ac_freq_err_cnt = 0;
		
	// 	get_capture_value(&freq_value1, &freq_value2);
	// 	clear_capture_value();
		
	// 	if((freq_value1 >= 55) || (freq_value2 >= 55))// 超出额定值的10%
	// 	{
    //         p_err_code->err_code_bit.ac_hz_err = 1;
	// 	}	
	// 	else
	// 	{
    //         p_err_code->err_code_bit.ac_hz_err = 0;
	// 	}
	// }
    // if(p_err_code->err_code_bit.ac_hz_err == 1)
    // return;

/**********************************************************************/
//    /* 网络断连 E019  实时 */
//   if (charge_data_info.connect_flag == 0)
//   {
//       p_net_err_code->net_err_code_bit.net_disconn_err = 1;
//   }
//   else
//   {
//       p_net_err_code->net_err_code_bit.net_disconn_err = 0;
//   }
/**********************************************************************/
//    /* 4G故障 E007  实时*/
//    if (net_connect_err > 10)
//    {
//        p_net_err_code->net_err_code_bit.iot_err = 1;
//    }
//    else
//    {
//        p_net_err_code->net_err_code_bit.iot_err = 0;
//    }

//    if(p_net_err_code->net_err_code_bit.iot_err == 1)
//    {
//        net_connect_err = 0;
//    }
/**********************************************************************/
}

