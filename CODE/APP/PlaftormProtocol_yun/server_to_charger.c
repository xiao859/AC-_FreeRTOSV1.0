#include <stdio.h>
#include <string.h>
#include "server_to_charger.h"
#include "charger_to_server.h"
#include "charger_data_struct.h"
#include "driver_intflash.h"
#include "GlobalDataStruct.h"
#include "BlueFunctionAPP.h"
#include "blue_to_charger.h"
#include "NetFunctionAPP.h"
#include "driver_extflash.h"
#include "EVSFunctionAPP.h"
#include "LCDFunctionAPP.h"
#include "LEDFunctionAPP.h"
#include "server_common.h"


#include "SEGGER_RTT.h"
#include "Log.h"

uint8_t on_cmd_frame_type_0X02(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X02\r\n\r\n");
    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
    PACK_DATA_0X02 data;
    memcpy(&data, pack->data, sizeof(PACK_DATA_0X02));
    if(is_my_charger_serial(data.charger_serial)) //检测桩编码
	{
        if(data.result == 0)
		{
			return 0;
        }
        else if (data.result == 1)
        {
            charge_data_info.connect_flag = 0;
        }
        else if(data.result  == 2) {
            pFlash_dev_save->bind = 0;                    //解绑
            memset(pFlash_dev_save->blue_uid, 0, 16);   	// UID重置为0
            charge_data_info.connect_flag = 0;
            spi_flash_sector_erase(0x280000); 
            vTaskDelay(200);
            spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
        }
    }
	
	return 1;
}

void on_cmd_frame_type_0X04(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X04\r\n\r\n");
    PACK_DATA_0X04 data;
    memcpy(&data,pack->data,sizeof(PACK_DATA_0X04));
    reset_heart_beat_cnt();
//    LOG_PRINT("INFO", "app_receive_heaet!\r\n\r\n");
}

uint8_t on_cmd_frame_type_0X06(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X06\r\n\r\n");
    PACK_DATA_0X06 data;
    memcpy(&data, pack->data, sizeof(PACK_DATA_0X06));
    if(is_my_charger_serial(data.charger_serial))
	{
		if(data.result == 0)
		{
			return 0;
		}
    }
	
	return 1;
}

void on_cmd_frame_type_0X0A(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X0A\r\n\r\n");
    PACK_DATA_0X0A data;
	
	memcpy(data.charger_serial, pack->data, 7);	//桩编号
    if(is_my_charger_serial(data.charger_serial))
	{
		data.model = &pack->data[7];
        update_current_fee_model(data.model);        
		copy_fee_model_to_meter();
    }
}


// static uint32_t reverse_bytes(uint32_t num) 
// {
//     uint32_t result = 0;
//     result |= (num & 0xFF) << 24;       // 获取最低字节并将其移动到最高字节
//     result |= (num & 0xFF00) << 8;      // 获取第二个字节并将其移动到倒数第二个字节
//     result |= (num & 0xFF0000) >> 8;    // 获取第三个字节并将其移动到第二个字节
//     result |= (num & 0xFF000000) >> 24; // 获取最高字节并将其移动到最低字节
//     return result;
// }


void on_cmd_frame_type_0XA6(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0XA6\r\n\r\n");
    PACK_DATA_0XA6 data;
    memcpy(&data, pack->data, sizeof(PACK_DATA_0XA6));
    
    // 检查桩编号是否匹配
    if(!is_my_charger_serial(data.charger_serial)) 
    {
        return;
    }
        
    // 处理鉴权结果
    if(data.result == 0x01) // 鉴权成功
    { 
        charge_data_info.result_flag = 1;
        // 存储交易流水号
        set_trade_serial(data.gun_index, data.trade_serial);
        
        // 更新账户余额（单位转换：保留两位小数）
        charge_data_info.start_Account_balance = data.remain_money * 0.01;
        
        // 处理最大功率限制
        uint16_t max_power = data.max_power;

        if (max_power == 0){}
        else
        {
            // 计算需求电流（假设电压220V）
            charge_data_info.demand_cur = (max_power * 1000) / 220;
            charge_data_info.demand_cur = (charge_data_info.demand_cur < 5) ? 10 : charge_data_info.demand_cur;
        }
        
        // // 设置充电模式
        // set_charge_start_mode(gun_index, CHARGE_START_MODE_CARD);     
    } 
    else 
    { // 鉴权失败
        charge_data_info.result_flag = 0;
        SEGGER_RTT_TerminalOut(1, "!!!!!!!!!!!!! Result failed !!!!!!!!!!!!!\r\n");
        // // 处理不同错误类型
        switch(data.err_code) 
        {
            case 0x01: // 账户不存在
                SEGGER_RTT_TerminalOut(1, "!!!!!!!!!!!!! 0x01:Account not exist !!!!!!!!!!!!!\r\n");
                break;
            case 0x03: // 余额不足
                SEGGER_RTT_TerminalOut(1, "!!!!!!!!!!!!! 0x03:Insufficient balance !!!!!!!!!!!!!\r\n");
                break;
            case 0x07: // 密码错误
                SEGGER_RTT_TerminalOut(1, "!!!!!!!!!!!!! 0x07:Wrong password !!!!!!!!!!!!!\r\n");
                break;
            case 0x0B: // 不支持刷卡
                SEGGER_RTT_TerminalOut(1, "!!!!!!!!!!!!! 0x0B:No credit card support !!!!!!!!!!!!!\r\n");
                break;
            default:
                SEGGER_RTT_TerminalOut(1, "!!!!!!!!!!!!! Auth failed !!!!!!!!!!!!!\r\n");
                break;
        }
    }
}

void on_cmd_frame_type_0XA8(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0XA8\r\n\r\n");
	PACK_DATA_0XA8 data;
	
	uint8_t result = 1;
	uint8_t err_code = 0;

    uint16_t serial = ((pack->serial & 0xFF) << 8) | (pack->serial >> 8);
	
    memcpy(&data,pack->data,sizeof(PACK_DATA_0XA8));
	
    if(!is_my_charger_serial(data.charger_serial))
	{
        result = 0;
        err_code = 0x82;//桩编号不匹配
    }
	else if(get_user_current_action(data.gun_index-1))
	{
        result = 0;
        err_code = 0x83;//枪在使用
    }
	else if(is_gun_fault_occur(data.gun_index-1))
	{
        result = 0;
        err_code = 0x85;//设备故障
    }
	else if(get_gun_curr_status(data.gun_index-1) == 0)
	{
        result = 0;
        err_code = 0x84;//未插枪
    }
	else
	{
		PACK_DATA_0X3D *p_order = get_order_data();
		memset(p_order, 0, sizeof(PACK_DATA_0X3D));
		
		set_trade_serial(data.gun_index, data.trade_serial);
		set_charge_start_mode(data.gun_index-1, CHARGE_START_MODE_APP);
        charge_data_info.start_Account_balance = data.remain_money * 0.01;       
        
        
        charge_data_info.demand_cur = data.max_power * 1000 / 220;
		// charge_data_info.demand_cur = charge_data_info.demand_cur < 10? 10 : charge_data_info.demand_cur;
        /* 平台要求4档调节，1-4档分别是：5A，10A，16A，32A */
        charge_data_info.demand_cur = charge_data_info.demand_cur < 5? 10 : charge_data_info.demand_cur;
				
		charger_to_server_0XA7(data.gun_index,result,err_code, NULL, serial);
		return;
    }
	
	charger_to_server_0XA7(data.gun_index,result,err_code, data.trade_serial, serial);
}

void on_cmd_frame_type_0XAA(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0XAA\r\n\r\n");
	PACK_DATA_0XAA data;

    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
	
	uint8_t result = 1;
	uint8_t err_code = 0;

    uint16_t serial = ((pack->serial & 0xFF) << 8) | (pack->serial >> 8);
	
    memcpy(&data,pack->data,sizeof(PACK_DATA_0XAA));
	
    if(!is_my_charger_serial(data.charger_serial))
	{
        result = 0;
        err_code = 0x1;//桩编号不匹配
    }
	else if(get_user_current_action(data.gun_index-1))
	{
        result = 0;
        err_code = 0x2;//枪在使用
    }
	else if(is_gun_fault_occur(data.gun_index-1))
	{
        result = 0;
        err_code = 0x3;//设备故障
    }
	else if(get_gun_curr_status(data.gun_index-1) == 0)
	{
        result = 0;
        err_code = 0x5;//未插枪
    }
	else
	{
		PACK_DATA_0X3D *p_order = get_order_data();
		memset(p_order, 0, sizeof(PACK_DATA_0X3D));
		
		set_trade_serial(data.gun_index, data.trade_serial);
            
        charge_data_info.start_Account_balance = data.remain_money;
        if (data.max_power == 0){}
        else
        {
            charge_data_info.demand_cur = data.max_power * 1000 / 220;
            // charge_data_info.demand_cur = charge_data_info.demand_cur < 10? 10 : charge_data_info.demand_cur;
            /* 平台要求4档调节，1-4档分别是：5A，10A，16A，32A */
            charge_data_info.demand_cur = charge_data_info.demand_cur < 5? 10 : charge_data_info.demand_cur;
        }

        charge_data_info.charging_duration = data.charging_duration;        // 充电时长
        charge_data_info.charging_amount = data.charging_amount;            // 充电金额
        charge_data_info.charging_energy = data.charging_energy;            // 充电电量 (单位：Wh或kWh)
        charge_data_info.stop_on_disconnect = data.stop_on_disconnect;      // 断连停充
        charge_data_info.network_loss_timeout = data.network_loss_timeout;  // 断网停充超时时间 (单位：分钟)
        charge_data_info.start_method = data.start_method;                  // 启动方式 默认为0
        charge_data_info.delay_start = data.delay_start;                    // 延迟启动时间 (单位：分钟)
       
        ts_rtc_time st_tm;
        ts_rtc_time ed_tm;
        cp56time2a_to_datatime(data.start_time, &st_tm);
        cp56time2a_to_datatime(data.end_time, &ed_tm);

        charge_data_info.book_start_time = time_to_s(&st_tm);
        charge_data_info.book_end_time = time_to_s(&ed_tm);

        uint32_t current_ts = gt_sys_rtc_time.rtc_s;
        uint32_t today_base_ts = get_today_time_seconds(0, 0, 0); // 当天0点时间戳
        uint32_t current_seconds_in_day = current_ts - today_base_ts;

        /* =========== 预约逻辑判断 =========== */ 
        
        bool should_direct_start = true;  // 默认直接启动
        
        // 服务器指定预约时间为0时，为立即启动
        if (charge_data_info.book_start_time == 0 && charge_data_info.book_end_time == 0)
        {
            should_direct_start = true;
            charge_data_info.right_now_start = 1;
        }
        // 服务器指定了预约参数 → 预约模式
        else if (data.delay_start != 0 || data.charging_duration != 0)
        {
            should_direct_start = false;
        }
        // 本地预约开关已打开，且不在预约时间段内 → 预约模式
        else if (pFlash_dev_save->timed_effective_method == 1 || pFlash_dev_save->timed_effective_method == 2)
        {
            bool is_within_booking_time = false; //时间段判断，判断是否在定时时间段内
            
            // 检查是否设置了预约时间段
            if (exitflash_para.start_book_time_s == 0 && exitflash_para.end_book_time_s == 0)
            {
                // 未设置预约时间段，全天可用
                is_within_booking_time = true;
            }
            else if (exitflash_para.start_book_time_s == exitflash_para.end_book_time_s)
            {
                // 开始时间等于结束时间，视为全天可用（配置错误）
                is_within_booking_time = true;
            }
            else if (exitflash_para.start_book_time_s < exitflash_para.end_book_time_s)
            {
                // 不跨天
                is_within_booking_time = (current_seconds_in_day >= exitflash_para.start_book_time_s && 
                                          current_seconds_in_day <= exitflash_para.end_book_time_s);
            }
            else
            {
                // 跨天
                is_within_booking_time = (current_seconds_in_day >= exitflash_para.start_book_time_s || 
                                          current_seconds_in_day <= exitflash_para.end_book_time_s);
            }
            
            if (!is_within_booking_time)
            {
                should_direct_start = false;
            }
        }
        else
        {
            // 本地预约开关关闭，全天可用
        }
        
        // 根据判断结果执行
        if (should_direct_start)
        {
            // 直接启动充电
            set_charge_start_mode(data.gun_index-1, CHARGE_START_MODE_APP);
        }
        else
        {
            // 进入预约模式
            set_charge_mode(CHARGE_START_MODE_APP);
            result = 0x02;  // 预约状态码
        }
        
        charger_to_server_0XA7(data.gun_index, result, err_code, NULL, serial);
        return;
    }
    
    charger_to_server_0XA7(data.gun_index, result, err_code, data.trade_serial, serial);
}


void on_cmd_frame_type_0X36(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X36\r\n\r\n");
    uint16_t serial = ((pack->serial & 0xFF) << 8) | (pack->serial >> 8);
    PACK_DATA_0X36 data;
    memcpy(&data,pack->data,sizeof(PACK_DATA_0X36));
    charger_to_server_0X35(data.gun_index, serial);
    reset_start_flag();
	set_charge_stop_mode(data.gun_index-1, STOP_CHARGE_AS_APP);
    if (charge_data_info.dev_port_status != DEV_CHARGE)
    {
        set_charge_mode(0);
        led_flag_info.book_flag = 0; // 预约灯语关
    }
//    pack_cmd_to_charge_task(data.gun_index-1,CHARGE_TASK_CMD_USER_STOP_CHARGE,0);
//    charger_to_server_0X19(data.gun_index);
//    charger_to_server_0x3B(data.gun_index,0,0x01,STOP_CHARGE_AS_APP);
}

uint8_t on_cmd_frame_type_0X40(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X40\r\n\r\n");
    PACK_DATA_0X40 data;
    memcpy(&data,pack->data,sizeof(PACK_DATA_0X40));
    if(data.result)
	{
    }
	else
	{
        set_bill_ack_flag(data.trade_serial);

    }
	
	return 0;
}

void on_cmd_frame_type_0X42(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X42\r\n\r\n");
    PACK_DATA_0X42 data;
    uint16_t serial = ((pack->serial & 0xFF) << 8) | (pack->serial >> 8);
    
    uint32_t rcv_card_id = 0;
    uint8_t reset = 0;
    CHARGING_GUN_CTRL *gun_ctrl = NULL;
    memcpy(&data,pack->data,sizeof(PACK_DATA_0X42));
    memcpy(&rcv_card_id,&data.phy_cardid[4],0x04);

    if(is_my_charger_serial(data.charger_serial))
	{
        gun_ctrl = get_charge_ctrl(data.gun_index-1);
        if((rcv_card_id == gun_ctrl->card_id) || (rcv_card_id == 0))
		{
			uint32_t mon = charge_data_info.start_Account_balance * 100;
			
			
			charge_data_info.start_Account_balance = data.remain_money * 0.01;
			
//            update_remain_money_to_gun(data.gun_index-1,data.remain_money);
        }
		else
		{
            reset = 0x02;
        }
    }
	else
	{
        reset = 0x01;
    }
    charger_to_server_0X41(rcv_card_id, reset, serial);
}

// static bool MyMemcmp(uint8_t* str1, uint8_t* str2, uint16_t length)
// {
//     while(length--)
//     {
//         if(*(str1++) != *(str2++))
//         {
//             return false;
//         }
//     }
//     return true;
// }

// void on_cmd_frame_type_0X4D(SERVER_PACK *pack)
// {
//     PACK_DATA_0X4D data;

//     memcpy(&data,pack->data,sizeof(PACK_DATA_0X4D));
//     if(is_my_charger_serial(data.charger_serial))
// 	{
// 		if(data.gun_index == 1)
// 		{
// 			if(charge_data_info.dev_port_status == DEV_CHARGE)
// 			{
// 				charger_to_server_0X4C(data.trade_serial,1, 2);
// 				return;
// 			}
			
// 	        PACK_DATA_0X3D *p_order = get_ack_order_data();
// 			if(MyMemcmp(data.trade_serial, p_order->trade_serial, 16) == false)
// 			{
// 				charger_to_server_0X4C(data.trade_serial,1, 1);
// 				return;
// 			}
			
// 			charger_to_server_0X4C(data.trade_serial,0, 0);
// 			vTaskDelay(50);
//             send_ack_order_data();			
// 			return;
// 		}		
// 	}
// }

void on_cmd_frame_type_0X52(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X52\r\n\r\n");
    PACK_DATA_0X52 data;
    uint16_t serial = ((pack->serial & 0xFF) << 8) | (pack->serial >> 8);
	
    memcpy(&data,pack->data,sizeof(PACK_DATA_0X52));
    if(is_my_charger_serial(data.charger_serial))
	{
		if(charge_data_info.dev_port_status != DEV_CHARGE)
		{
			charger_to_server_0X51(0, serial);
			return;
		}
		
		if(charge_data_info.dev_port_status == DEV_CHARGE)
		{			
			uint16_t pow = 0;
			pow = data.pow_max > 7 ? 7 : data.pow_max;
            			
			charge_data_info.demand_cur = pow * 1000 / 220;
			// charge_data_info.demand_cur = charge_data_info.demand_cur < 10? 10 : charge_data_info.demand_cur;
            /* 平台要求4档调节，1-4档分别是：5A，10A，16A，32A */
            charge_data_info.demand_cur = charge_data_info.demand_cur < 5? 10 : charge_data_info.demand_cur;
			charger_to_server_0X51(1, serial);
			
			return;
		}
    }
}

void on_cmd_frame_type_0X56(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X56\r\n\r\n");
    PACK_DATA_0X56 data;
    
    uint16_t serial = ((pack->serial & 0xFF) << 8) | (pack->serial >> 8);
	
    st_cp56time2a cp56_time = {0};

    memcpy(&data,pack->data,sizeof(PACK_DATA_0X56));
    if(is_my_charger_serial(data.charger_serial))
	{
        memcpy((uint8_t *)&cp56_time,data.current_time,7);
        charger_to_server_0X55(data.current_time, serial);
		
		ts_rtc_time rtc_time;
		
        rtc_time.year = cp56_time.Compts.year;
        rtc_time.mon  = cp56_time.Compts.month;
        rtc_time.day  = cp56_time.Compts.mday;
        rtc_time.hour = cp56_time.Compts.hour;
        rtc_time.min  = cp56_time.Compts.min;
        rtc_time.sec  = cp56_time.Compts.msec / 1000;
		
		set_rtc_time(&rtc_time);
        
        charge_data_info.check_the_time = 1;
        
        if(charge_data_info.dev_port_status == DEV_CHARGE  && charge_data_info.start_time[0] <= 0x19  
                                                           && charge_data_info.start_time[2] <= 0x01)
        {
            memcpy(charge_data_info.start_time, &rtc_time, sizeof(charge_data_info.start_time));
            charge_data_info.start_time_s = time_to_s(&rtc_time);
        }
    }
}

uint8_t on_cmd_frame_type_0X58(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X58\r\n\r\n");
    PACK_DATA_0X58 data;
	
	memcpy(data.charger_serial, pack->data, 7);	//桩编号
    if(is_my_charger_serial(data.charger_serial))
	{
		data.model = &pack->data[7];
        update_current_fee_model(data.model);
		copy_fee_model_to_meter();
		
		return 0;
    }
	return 1;
}

void on_cmd_frame_type_0X60(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X60\r\n\r\n");
    PACK_DATA_0X60 data;
    uint16_t serial = ((pack->serial & 0xFF) << 8) | (pack->serial >> 8);
	
    memcpy(&data,pack->data,sizeof(PACK_DATA_0X60));
    if(is_my_charger_serial(data.charger_serial))
	{
		if(charge_data_info.dev_port_status != DEV_CHARGE)
		{
			charger_to_server_0X59(0, serial);
			return;
		}
		
		if(charge_data_info.dev_port_status == DEV_CHARGE)
		{			
			

            charge_data_info.default_demand_cur = data.pow_max * 1000 / 220;
			// charge_data_info.demand_cur = charge_data_info.demand_cur < 10? 10 : charge_data_info.demand_cur;
            /* 平台要求4档调节，1-4档分别是：5A，10A，16A，32A */
            charge_data_info.default_demand_cur = charge_data_info.default_demand_cur < 5? 10 : charge_data_info.default_demand_cur;

			
            ts_rtc_time st_tm;
            ts_rtc_time ed_tm;
            cp56time2a_to_datatime(data.start_time, &st_tm);
            cp56time2a_to_datatime(data.end_time, &ed_tm);

            charge_data_info.pow_start_time = time_to_s(&st_tm);
            charge_data_info.pow_end_time = time_to_s(&ed_tm);	
            charge_data_info.default_power_flag = 1;		
			charger_to_server_0X59(1, serial);
			return;
		}
    }
}


void on_cmd_frame_type_0X92(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X92\r\n\r\n");
    PACK_DATA_0X92 data;
    uint16_t serial = ((pack->serial & 0xFF) << 8) | (pack->serial >> 8);
	
    memcpy(&data,pack->data,sizeof(PACK_DATA_0X56));
    if(is_my_charger_serial(data.charger_serial))
	{
		if((data.ctrl == 0x01) || (data.ctrl == 0x02))
		{
			charger_to_server_0X91(0x01, serial);
			vTaskDelay(20);
			__disable_irq();
			vTaskDelay(500);
			NVIC_SystemReset();	
		}
    }
}

// void on_cmd_frame_type_0X5B(SERVER_PACK *pack)
// {
//     PACK_DATA_0X5B data;
	
//     memcpy(&data,pack->data,sizeof(PACK_DATA_0X5B));
//     if(is_my_charger_serial(data.charger_serial))
// 	{
// 		if(data.gun_index == 0x01)
// 		{
// 			if(data.qr_type == 0x00)
// 			{
				
// 				//拷贝二维码
// 				memcpy(charge_data_info.qr_code, data.qr_data, data.qr_len);
// 				charge_data_info.qr_code[data.qr_len+1] = '\0';
				
// 				charger_to_server_0X5A(data.gun_index, 0x01);
// 				return;
// 			}

// 		}
//     }
// 	charger_to_server_0X5A(data.gun_index, 0x00);
// }



void on_cmd_frame_type_0X94(SERVER_PACK *pack)
{  
    LOG_PRINT(1, "INFO", "server to charger 0X94\r\n\r\n");
	PACK_DATA_0X94 data94;
    uint16_t serial = ((pack->serial & 0xFF) << 8) | (pack->serial >> 8);
	
    memcpy(&data94,pack->data,sizeof(PACK_DATA_0X94));
    if(is_my_charger_serial(data94.charger_serial))
	{
		if(data94.pile_type == 0x02) //交流桩
		{	
			charger_to_server_0X93(0x00, serial);
			
			bootload_para.load_flag[0] = 0xaa;
			bootload_para.load_flag[1] = 0x55;
			bootload_para.load_flag[2] = 0xaa;
			bootload_para.load_flag[3] = 0x55;
			
			strcpy(bootload_para.user_name, data94.username); //用户名
			strcpy(bootload_para.passwd, data94.passwd);      //密码
			strcpy(bootload_para.ftp_ip, data94.ftp_addr);    //IP地址

            bootload_para.ftp_ip[16] = 0;
			
			bootload_para.ftp_port[0] = 0; 
			bootload_para.ftp_port[1] = 0; 
			bootload_para.ftp_port[2] = data94.ftp_port >> 8; 
			bootload_para.ftp_port[3] = data94.ftp_port;
		
			char file_path[32] = "\0";
			sprintf(file_path, "%s", data94.file_path);
			strcpy(bootload_para.file_path, file_path);
			
			
			// __disable_irq();
			vTaskDelay(200);
			// NVIC_SystemReset();	

            
			return;
		}
    }
	charger_to_server_0X93(0x02, serial);
}

//void on_cmd_frame_type_0X58(SERVER_PACK *pack)
//{
//    uint8_t result = 0;
//    PACK_DATA_0X58 data;
//    memcpy(data.charger_serial, pack->data, 7);	//桩编号
//    if(is_my_charger_serial(data.charger_serial))
//	{
//		data.model = &pack->data[7];
//        update_current_fee_model(data.model);
//        result = 1;
//    }
//    charger_to_server_0X57(result);
//}

void on_cmd_frame_type_0X0E(SERVER_PACK *pack)
{
    LOG_PRINT(1, "INFO", "server to charger 0X0E\r\n\r\n");

	PACK_DATA_0X0E data;
    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
    send_data_t *pSend_data = access_send_data();

    uint16_t serial = ((pack->serial & 0xFF) << 8) | (pack->serial >> 8);
	
    memcpy(&data,pack->data,sizeof(PACK_DATA_0X0E));
    if(is_my_charger_serial(data.charger_serial))
	{
        // 设置设备信息参数
        charge_data_info.operate_type = data.operate_type;                         // 桩运营类型：0-未设置，1-商用，2-家用

        if (data.start_methods == 0){}
        else if (data.start_methods == 0x8000)
        {
            gt_now_start_mode_data.start_mode_byte = 0;
            pSend_data->s_get_system_set.current_start_type = 0;
            pFlash_dev_save->current_start_type = 0;
        }
        else 
        {
            gt_now_start_mode_data.start_mode_byte = data.start_methods;
            pSend_data->s_get_system_set.current_start_type = data.start_methods;
            pFlash_dev_save->current_start_type = data.start_methods;
        }

        charge_data_info.card_mode_flag = gt_now_start_mode_data.start_mode_bit.card_start;
        charge_data_info.pnp_mode_flag  = gt_now_start_mode_data.start_mode_bit.plug_play_start;

        // 设置启动和检测方式
        
        // 设置设备配置参数
        // charge_data_info.start_method = data.compat_start_mode;    // 兼容启动方式
        if (data.delay_start_time == 0){}
        else if (data.delay_start_time == 0x8000)
        {
            charge_data_info.delay_start = 0;
        }
        else
        {
            charge_data_info.delay_start = data.delay_start_time;     // 延迟启动时间
        }


        if (data.detect_methods == 0){} //硬件使用的检测方式
        else if (data.detect_methods == 0x8000)
        {
            pFlash_dev_save->detect_methods = 0;
            pSend_data->s_get_system_set.current_hardware_detection = 0;
        }
        else
        {
            pFlash_dev_save->detect_methods = data.detect_methods;
            pSend_data->s_get_system_set.current_hardware_detection = data.detect_methods;
        }
        
        // if(data.start_methods == 0){} // 当前启动类型

        // else if (data.start_methods == 0x8000)
        // {
        //     pFlash_dev_save->current_start_type = 0;
        // }
        // else
        // {
        //     pFlash_dev_save->current_start_type = data.start_methods;
        // }
        
        if(data.connect_type == 0){}
        else if (data.connect_type == 0x80)
        {
            pFlash_dev_save->connect_type = 0;
            pSend_data->s_get_system_set.connect_type = 0; 
        }
        else
        {
            pFlash_dev_save->connect_type = data.connect_type; // 连接方式 0：未设置，1：云平台，2，蓝牙直连（有网络的默认 1，无网络默认 2)
            pSend_data->s_get_system_set.connect_type = data.connect_type;
        }

        if(data.max_current == 0){}
        else if (data.max_current == 0x80) // 最大电流设置
        {
            charge_data_info.default_power_flag = 1;
            pFlash_dev_save->max_current_set = 0;
            pSend_data->s_get_system_set.max_current_set = 0; 
        }
        else
        {
            charge_data_info.default_power_flag = 1;
            pFlash_dev_save->max_current_set = data.max_current; 
            pSend_data->s_get_system_set.max_current_set = data.max_current;
            charge_data_info.demand_cur = data.max_current;
        }

        if (charge_data_info.demand_cur == 32)
        {
            charge_data_info.default_power_flag = 0;
        }

        // 切换兼容模式
        if(data.compat_start_mode == 0){}
        else if (data.compat_start_mode == 0x80)
        {
            pFlash_dev_save->compatibility_start_mode = 0;
            pSend_data->s_get_system_set.compatibility_start_mode = 0; 
        }
        else
        {
            pSend_data->s_get_system_set.compatibility_start_mode = data.compat_start_mode;
            pFlash_dev_save->compatibility_start_mode = data.compat_start_mode; // 兼容启动方式
        }

        uint32_t today_base_ts  = get_today_time_seconds(0, 0, 0);
        if(data.timer_mode == 0){}
        else if (data.timer_mode == 0x80)
        {
            pSend_data->s_get_system_set.timed_effective_method = 0; 
            pFlash_dev_save->timed_effective_method = 0;
            charge_data_info.book_start_time = 0;
            charge_data_info.book_end_time = 0;

            if (charge_data_info.dev_port_status != DEV_CHARGE)
            {
                set_charge_mode(0);
            }

            set_recovery_flag(1);

            // 清除一下是否当天触发过标志
            exitflash_para.start_book_time_s = 0;
            exitflash_para.end_book_time_s = 0;
            charge_data_info.book_flag = 0;
        }
        else
        {
            pSend_data->s_get_system_set.timed_effective_method = data.timer_mode;
            pFlash_dev_save->timed_effective_method = data.timer_mode; // 定时生效方式
            ts_rtc_time st_tm;
            ts_rtc_time ed_tm;
            cp56time2a_to_datatime(data.timer_start, &st_tm);
            cp56time2a_to_datatime(data.timer_end, &ed_tm);

            charge_data_info.book_start_time = time_to_s(&st_tm);
            charge_data_info.book_end_time = time_to_s(&ed_tm);

            exitflash_para.start_book_time_s = charge_data_info.book_start_time - today_base_ts;
            exitflash_para.end_book_time_s = charge_data_info.book_end_time - today_base_ts;

            memcpy(pFlash_dev_save->time_start_time, data.timer_start, 7); // 定时开始时间
            memcpy(pFlash_dev_save->time_stop_time, data.timer_end, 7); // 定时结束时间

            memcpy(pSend_data->s_get_system_set.time_start_time, data.timer_start, 7);
            memcpy(pSend_data->s_get_system_set.time_stop_time, data.timer_end, 7);

            charge_data_info.book_flag = 1;
        }


        // 设置温度保护参数
        
        // 设置电压检测参数
        
        // 设置蓝牙参数
        
        // 设置认证参数
        
        // 设置卡号（将32位card_id转换为8字节BCD码）
        
        // 清空其他卡号和VIN码字段
        charger_to_server_0X0F(1, 0x01, serial);

        spi_flash_sector_erase(0x280000); 
        spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash

        exitflash_para.flash_flag = 0x5a5a;

        spi_flash_sector_erase(0);
        vTaskDelay(200);
        spi_flash_buffer_write((uint8_t *)&exitflash_para, 0, sizeof(ts_exitflash_para));

        if (gt_firmware_pile_para.pnp_mode != charge_data_info.pnp_mode_flag)
        {         
            gt_firmware_pile_para.pnp_mode = charge_data_info.pnp_mode_flag;
            gt_firmware_pile_para.pnp_flag = 0x5a;
            internal_flash_erase_page(0x0803F000);
            vTaskDelay(50);
            internal_flash_write(0x0803F000, (uint32_t*)&gt_firmware_pile_para, sizeof(firmware_pile_para));
            vTaskDelay(50);
        }
        return;
    }
    vTaskDelay(100);
    charger_to_server_0X0F(1, 0x00, serial);
}

void on_cmd_frame_type_0X96(SERVER_PACK *pack)
{        
    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
    LOG_PRINT(1, "INFO", "server to charger 0X96\r\n\r\n");
	PACK_DATA_0X96 data;
    uint16_t serial = ((pack->serial & 0xFF) << 8) | (pack->serial >> 8);
	
    memcpy(&data,pack->data,sizeof(PACK_DATA_0X96));
    if(is_my_charger_serial(data.charger_serial))
	{
        charger_to_server_0X95(1, 0x01, serial);        
        reset_net_bind_state();
        binding_delete();
        set_ble_set_pin(2);
        pFlash_dev_save->blue_pin = 123456;
        pFlash_dev_save->bind = 0;                    //解绑
        memset(pFlash_dev_save->blue_uid, 0, 16);     //UID重置为0
        pFlash_dev_save->current_start_type = 0x0001;
        pFlash_dev_save->compatibility_start_mode = 0;
        pFlash_dev_save->connect_type = 0;
        pFlash_dev_save->max_current_set = 32;
        pFlash_dev_save->detect_methods = 0x01FF;
        memset(pFlash_dev_save->time_start_time, 0, 7);
        memset(pFlash_dev_save->time_stop_time, 0, 7);
        pFlash_dev_save->timed_effective_method = 0;
        spi_flash_sector_erase(0x280000); 
		vTaskDelay(1000);
        spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
		vTaskDelay(10000);

        NVIC_SystemReset();
		
        //预留
        return;
    }
    charger_to_server_0X95(1, 0x00, serial);
}



