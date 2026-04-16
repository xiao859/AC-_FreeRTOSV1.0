#include "LEDFunctionAPP.h"
#include "GlobalDataStruct.h"
#include "ERRFunctionAPP.h"
#include "NetFunctionAPP.h"
#include "sys_config.h"

#include "HDL_WS2812B.h"


ts_led_flag led_flag_info;

static void led_signal_task(void);

/* 初始化任务 */
static void LEDFunctionAppTaskInit(void)
{
	xTaskCreate(LEDFunctionAppTask, "LEDFunctionAppTask", 192, NULL, 4, NULL);
}

void LEDFunctionAppInit(void)
{
	LEDFunctionAppTaskInit();
}
static void LEDFunctionAppTask(void * pvParameters)
{	
	while(1)
	{
		LEDAppFunction();
        vTaskDelay(10);
	}
}

static void LEDAppFunction(void)
{
	led_signal_task();
}

// 创维led
void led_signal_task(void)
{
	p_err_code_data p_err = get_err_code_data();
    p_net_err_code_data p_net_err_code = get_net_err_code_data();

	static uint32_t led_main_timer = 0;
    static uint8_t update_start_flag = 0;

	/* 未写桩编号：七彩流动效果 */
    if (power_state.is_unwritten_id)
    {
        led_main_timer = 0;
        smooth_flowing_rainbow(1080, 15); // 单次实现七彩流动效果1080
    }
	else
	{
        /* 急停故障：静态全红色,100%亮度,故障码:E001,保持时间:实时*/
        if (p_err->err_code_bit.stop_err)
        {
            if (led_flag_info.compatibility_start_mode == 1 || led_flag_info.pe_mode == 1)
            {
                if (led_flag_info.pe_mode == 1)
                {
                    set_half_leds(0, 0, 0, 0, 255, 0);
                } 
                else if (led_flag_info.compatibility_start_mode == 1)
                {
                    set_half_leds(0, 0, 0, 255, 255, 255);
                }
                
                led_main_timer = 0;
            }
            else
            {
                led_main_timer = 0;
                set_all_leds(255, 0, 0);
            }
        }
        /* 漏电故障：全红色亮灭闪烁，1S，100%亮度 故障码:E002,保持时间:一直保持 */
        else if (p_err->err_code_bit.ac_protec_err)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_all_leds(255, 0, 0);
            }
            else
            {
                // 全0灭，可以理解为亮度都为0
                set_all_leds(0, 0, 0);
            }
        }
        /*  输出短路故障：一半红色交替亮灭闪烁，1S，100%亮度 故障码:E003,保持时间:保持到重新检测 */
        else if (p_err->err_code_bit.scp_err)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_half_leds(255, 0, 0, 0, 0, 0);
            }
            else
            {
                set_half_leds(0, 0, 0, 255, 0, 0);
            }
        }
        /* 过温 一半红色一半黄色交替，1S，100%亮度 E004*/
        else if (p_err->err_code_bit.temp_err == 1 || p_err->err_code_bit.guntemp_err == 1)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_half_leds(255, 0, 0, 255, 255, 0);
            }
            else
            {
                set_half_leds(255, 255, 0, 255, 0, 0);
            }
        }
        /* 过流故障：一半红色一半白色交替，1S，100%亮度  E005  保持30秒*/
        else if (led_flag_info.cur_out)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_half_leds(255, 0, 0, 255, 255, 255);
            }
            else
            {
                set_half_leds(255, 255, 255, 255, 0, 0);
            }
        }
        /* 计量芯片故障：一半蓝色，一半黄色交替，1S，60%亮度  E006  实时*/
        else if (p_err->err_code_bit.meter_ic_err)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_half_leds(0, 0, 153, 153, 153, 0);
            }
            else
            {
                set_half_leds(153, 153, 0, 0, 0, 153);
            }
        }
        /* 地线故障：一半黄色，一半绿色交替，1S，60%亮度  E011  实时*/
        else if (p_err->err_code_bit.pe_err == 1 || p_err->err_code_bit.ln_set_err == 1)
        // else if (p_err->err_code_bit.pe_err == 1)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_half_leds(153, 153, 0, 0, 153, 0);
            }
            else
            {
                set_half_leds(0, 153, 0, 153, 153, 0);
            }
        }
        /* 零火线反接：一半红色，一半蓝色交替，1S，60%亮度 */
        // else if (p_err->err_code_bit.ln_set_err == 1)
        // {
        //     if (xTaskGetTickCount() - led_main_timer > 2000)
        //     {
        //         led_main_timer = xTaskGetTickCount();
        //     }
        //     if (xTaskGetTickCount() - led_main_timer > 1000)
        //     {
        //         set_half_leds(153, 0, 0, 0, 0, 204);
        //     }
        //     else
        //     {
        //         set_half_leds(0, 0, 153, 204, 0, 0);
        //     }
        // }
        /* 欠压故障：一半黄色交替亮灭，1S，60%亮度  E012  实时*/
        else if (p_err->err_code_bit.vol_low_err)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_half_leds(153, 153, 0, 0, 0, 0);
            }
            else
            {
                set_half_leds(0, 0, 0, 153, 153, 0);
            }
        }
        /* 过压故障：全黄色交替亮灭，1S，60%亮度  E013  实时*/
        else if (p_err->err_code_bit.vol_out_err)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_all_leds(0, 0, 0);
            }
            else
            {
                set_all_leds(153, 153, 0);
            }
        }
        /* 粘连故障，静态紫色 60%亮度  E014  保持一分钟*/
        else if (p_err->err_code_bit.ac_relay_err)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 60000)
            {
                reset_leds();
            }
            else
            {
                set_all_leds(153, 0, 153);
            }
        }
        /* 继电器无法吸合故障，一半紫色交替亮灭，1S，60%亮度  E015  保持一分钟*/
        else if (p_err->err_code_bit.relay_fail_err)  // 修正标志位
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_half_leds(153, 0, 153, 0, 0, 0);
            }
            else
            {
                set_half_leds(0, 0, 0, 153, 0, 153);
            }
        }
        /* 无二极管：全白色常亮，60%亮度  E016  实时/插拔枪 */
        else if (p_err->err_code_bit.cp_no_diode_err)
        {
            led_main_timer = 0;
            set_all_leds(153, 153, 153);
        }
        /* CP短路：全白色闪烁，1S，60%亮度  E017  实时 */
        else if (p_err->err_code_bit.cp_ground_err)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_all_leds(0, 0, 0);
            }
            else
            {
                set_all_leds(153, 153, 153);
            }
        }
        /* CP电压异常：一半白色交替亮灭，1S，60%亮度  E018  实时 */
        else if (p_err->err_code_bit.cp_voltage_err)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_half_leds(153, 153, 153, 0, 0, 0);
            }
            else
            {
                set_half_leds(0, 0, 0, 153, 153, 153);
            }
        }
        // /* 交流频率异常：一半红色一半白色交替，1S，100%亮度  E01A  实时 */
        // else if (p_err->err_code_bit.ac_freq_err)
        // {
        //     if (xTaskGetTickCount() - led_main_timer > 2000)
        //     {
        //         led_main_timer = xTaskGetTickCount();
        //     }
        //     if (xTaskGetTickCount() - led_main_timer > 1000)
        //     {
        //         set_half_leds(255, 0, 0, 0, 0, 0);
        //     }
        //     else
        //     {
        //         set_half_leds(0, 0, 0, 255, 255, 255);
        //     }
        // }
        /* 正常状态处理 *//* 软件升级：当前百分比进度1S闪烁，60%亮度 */
        else if (power_state.upgrading)
        {
           //开始下载时清空led
           if (update_start_flag == 0)
           {
               update_start_flag = 1;
               reset_leds();
           }

           if (xTaskGetTickCount() - led_main_timer > 2000)
           {
               led_main_timer = xTaskGetTickCount();
           }
           if (xTaskGetTickCount() - led_main_timer > 1000)
           {
               set_led(charge_data_info.progress, 0, 0, 153);
               // PWM_WS2812B_Show(LED_NUM);
           }
           else
           {
               set_loc_led(charge_data_info.progress, 0, 0, 0);    
               PWM_WS2812B_Show(LED_NUM);
           }
        }
#if (PROJECT_TYPE == 1)
        /* 云平台绑定成功 绿色慢闪 1s 保持10s */
        else if (power_state.net_bind_success)
        {
            static TickType_t bind_success_start_time = 0;
            if (bind_success_start_time == 0)
            {
                bind_success_start_time = xTaskGetTickCount();
            }
            
            if (xTaskGetTickCount() - bind_success_start_time > 10000)
            {
                bind_success_start_time = 0;
                power_state.net_bind_success = 0;
            }
            else
            {
                if (xTaskGetTickCount() - led_main_timer > 1000)
                {
                    led_main_timer = xTaskGetTickCount();
                }
                if (xTaskGetTickCount() - led_main_timer > 500)
                {
                    set_all_leds(0, 153, 0);  // 绿色亮
                }
                else
                {
                    set_all_leds(0, 0, 0);    // 灭
                }
            }
        }
        /* 云平台绑定失败 黄色快闪 0.2s 保持10s */
        else if (power_state.net_bind_fail)
        {
            static TickType_t bind_fail_start_time = 0;
            if (bind_fail_start_time == 0)
            {
                bind_fail_start_time = xTaskGetTickCount();
            }
            
            if (xTaskGetTickCount() - bind_fail_start_time > 10000)
            {
                bind_fail_start_time = 0;
                power_state.net_bind_fail = 0;
            }
            else
            {
                if (xTaskGetTickCount() - led_main_timer > 200)
                {
                    led_main_timer = xTaskGetTickCount();
                }
                if (xTaskGetTickCount() - led_main_timer > 100)
                {
                    set_all_leds(153, 153, 0);  // 黄色亮
                }
                else
                {
                    set_all_leds(0, 0, 0);      // 灭
                }
            }
        }
        /* 进入云平台绑定：绿色快闪 0.2s 持续直到绑定出结果 */
        else if (charge_data_info.net_bind_flag == 1)
        {
            if (xTaskGetTickCount() - led_main_timer > 200)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 100)
            {
                set_all_leds(0, 153, 0);  // 绿色亮
            }
            else
            {
                set_all_leds(0, 0, 0);    // 灭
            }
        }  
#endif     
        /* 刷卡有效：绿色闪烁两下 */
        else if (power_state.card_valid)
        {
            TickType_t current_time = xTaskGetTickCount();
            TickType_t elapsed = current_time - led_main_timer;
            if (elapsed >= 2000) 
            {
                led_main_timer = current_time;
                elapsed = 0;
                // power_state.card_valid = 0;
            }

            // 闪烁逻辑：前1000ms内，每250ms切换一次状态
            if (elapsed < 1000) 
            {
                // 判断是否在亮灯时间段 (0-250ms 或 500-750ms)
                if ((elapsed % 500) < 250) 
                {
                    set_all_leds(0, 0, 0);   // 灭灯
                } 
                else 
                {
                    set_all_leds(0, 255, 0); // 亮绿灯
                }
            } 
        }
        /* 无效卡：橙色闪烁两下 */
        else if (power_state.card_invalid)
        {
            TickType_t current_time = xTaskGetTickCount();
            TickType_t elapsed = current_time - led_main_timer;
            if (elapsed >= 2000) 
            {
                led_main_timer = current_time;
                elapsed = 0;
            }

            // 闪烁逻辑：前1000ms内，每250ms切换一次状态
            if (elapsed < 1000) 
            {
                // 判断是否在亮灯时间段 (0-250ms 或 500-750ms)
                if ((elapsed % 500) < 250) 
                {
                    set_all_leds(0, 0, 0);   // 灭灯
                } 
                else 
                {
                    set_all_leds(255, 165, 0); // 亮绿灯
                }
            } 
            // power_state.card_invalid = 0;
        }
#if (PROJECT_TYPE == 1)
        /* 充电中网络断连：一半蓝色一半白色交替，1S，60%亮度  E019  实时 */
        else if (charge_data_info.charging_offline_flag == 1)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_half_leds(153, 153, 153, 0, 0, 153);
            }
            else
            {
                set_half_leds(0, 0, 153, 153, 153, 153);
            }
        }
#endif
        /* 充电中（有电流输出）：两边向中间叠加，头部橙色 */
        else if (power_state.charging_with_current)
        {
            set_middle_leds_charging_yes(); // 参数1表示有电流
        }
        /* 充电中（无电流输出）：两边向中间叠加，单绿色 */
        else if (power_state.charging_without_current)
        {
            set_middle_leds_charging_no(); // 参数0表示无电流
        }
#if (PROJECT_TYPE == 1)
        /* 4G故障：全蓝1S闪烁，60%亮度  E007  实时*/
        else if (p_net_err_code->net_err_code_bit.iot_err)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_all_leds(0, 0, 153);
            }
            else
            {
                set_all_leds(0, 0, 0);
            }
        }
        /* 网络断连：一半蓝色一半白色交替，1S，60%亮度  E019  实时 */
        else if (p_net_err_code->net_err_code_bit.net_disconn_err)
        {
            if (xTaskGetTickCount() - led_main_timer > 2000)
            {
                led_main_timer = xTaskGetTickCount();
            }
            if (xTaskGetTickCount() - led_main_timer > 1000)
            {
                set_half_leds(153, 153, 153, 0, 0, 153);
            }
            else
            {
                set_half_leds(0, 0, 153, 153, 153, 153);
            }
        }
        /* 预约等待：2S慢呼吸，60%亮度 */
        else if (led_flag_info.book_flag == 1)
        {
            breathing_effect_fixed(0, 0, 153); // 2秒周期，60%亮度
        }
#endif
        /* 插枪连接S2：绿色对称呼吸跑马灯，100%亮度 */
        else if (power_state.gun_connected_s2)
        {
            breathing_insert_gun();
        }
        /* 插枪断开S2：黄色2S慢呼吸，60%亮度 */
        else if (power_state.gun_connected)
        {
            breathing_effect_fixed(153, 153, 0); // 2秒周期，60%亮度
        }
        /* 正常待机：静态绿色，60%亮度 */
        else 
        {
            led_main_timer = 0;
            set_all_leds(0, 153, 0);
        }
    }

}
