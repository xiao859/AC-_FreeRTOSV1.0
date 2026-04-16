#include "charger_to_server.h"
#include "server_common.h"
#include <string.h>
#include <stdio.h>
#include "charger_data_struct.h"
#include "GlobalDataStruct.h"
#include "MeterFunctionAPP.h"
#include "EVSFunctionAPP.h"
#include "SEGGER_RTT.h"
#include "BlueFunctionAPP.h"
#include "LCDFunctionAPP.h"
#include "AES_Encrypt_4G.h"

#include "sys_config.h"
#include "Log.h"

#define START_BY_CARD 
#define START_BY_VIN 

start_mode_data gt_start_mode_data = {0};
start_mode_data gt_now_start_mode_data = {0};

static uint16_t pack_serial = 0;

typedef struct{
    uint32_t sec;
    uint8_t send_cnt;
    uint8_t ack_flag;
    PACK_DATA_0X3D bill;
}CURRENT_BILL;
static CURRENT_BILL s_current_bill[2] = {0};

void set_bill_ack_flag(uint8_t *trade_serial)
{
    for(uint8_t i = 0;i < 2;i++){
        if(!memcmp(s_current_bill[i].bill.trade_serial,trade_serial,TRADE_SERIAL_LENGTH)){
            s_current_bill[i].ack_flag = 1;
        }
    }
}

uint16_t get_start_mode_data(void)
{
    gt_start_mode_data.start_mode_byte = 0;
    gt_start_mode_data.start_mode_bit.card_start = 1;
    gt_start_mode_data.start_mode_bit.account_start = 1;
    gt_start_mode_data.start_mode_bit.bluetooth_pin_start = 1;
    gt_start_mode_data.start_mode_bit.bluetooth_cmd_start = 1;
    gt_start_mode_data.start_mode_bit.qrcode_start = 1;
    gt_start_mode_data.start_mode_bit.plug_play_start = 1;

	return gt_start_mode_data.start_mode_byte;
}

uint16_t get_now_start_mode_data(void)
{
    return gt_now_start_mode_data.start_mode_byte;
}

detection_status_data gt_detection_status_data;
uint16_t get_detection_status_data(void)
{
    gt_detection_status_data.detection_status_byte = 0;
    gt_detection_status_data.detection_status_bit.cp_voltage_detection = 1;
    gt_detection_status_data.detection_status_bit.diode_detection = 1;
    gt_detection_status_data.detection_status_bit.emergency_stop_detection = 1;
    gt_detection_status_data.detection_status_bit.grounding_detection = 1;
    gt_detection_status_data.detection_status_bit.over_temp_detection = 1;
    gt_detection_status_data.detection_status_bit.reinsert_gun_detection = 1;
    gt_detection_status_data.detection_status_bit.relay_disconnect_detection = 1;
    gt_detection_status_data.detection_status_bit.relay_stick_detection = 1;
    gt_detection_status_data.detection_status_bit.short_circuit_detection = 1;

    return gt_detection_status_data.detection_status_byte;
}

comm_status_data gt_comm_status_data;
uint8_t get_comm_status_data(void)
{
    gt_comm_status_data.comm_status_byte = 0;
    gt_comm_status_data.comm_status_bit.bluetooth = 1;
    gt_comm_status_data.comm_status_bit.card_reader = 1;
    gt_comm_status_data.comm_status_bit.g4_module = 1;

    return gt_comm_status_data.comm_status_byte;
}





//充电桩登录认证
/*
68 00 9F 00 00 00 00 00 00 00 00 00 00 01 44 4B 4E 34 6C 59 44 44 2F 62 71 4C 4C 38 75 69 
72 53 5A 74 57 33 42 56 6F 49 33 38 4D 57 43 63 6B 59 63 4B 71 44 73 72 6C 6F 38 51 4B 54 
68 43 37 47 2F 66 54 36 68 6A 54 6E 73 37 37 43 6D 71 72 35 58 53 78 69 48 38 75 42 39 34 
35 50 32 42 7A 77 65 75 36 67 3D 3D 32 01 06 00 29 18 00 01 01 02 01 00 76 34 2E 31 2E 35 
30 00 00 01 01 01 01 01 01 01 01 01 01 04 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 
00 00 06 04 00 00 00 00 00 00 00 00 58 18 
*/
void charger_to_server_0X01(void)
{
    pack_serial = 0;
    PACK_DATA_0X01 data = {0};
	
	memcpy(data.rsa_key, INIT_RSA_KEY, 88);
    load_charger_serial(data.charger_serial);
    data.charger_type = CHARGER_TYPE_AC;
    data.gun_num = 1;
    // data.protocol_ver = SERVER_PROTOCOL_VER;
	data.protocol_ver[0] = 0x01;
	data.protocol_ver[1] = 0x08;
	data.protocol_ver[2] = 0x01;
	
    memcpy(data.software_ver, PROJECT_VERSION, strlen(PROJECT_VERSION));
    SEGGER_RTT_TerminalOut(1, "                     ######### PROJECT_VERSION:");
    SEGGER_RTT_TerminalOut(1, PROJECT_VERSION);
    SEGGER_RTT_TerminalOut(1, " #########\r\n");
    data.net_conn_type = 0;
    memset(data.sim, 0x0, sizeof(data.sim));
    memcpy(data.sim, charge_data_info.ccid, 10);
    data.tele_factory = 0x04;
	
	// data.supp_gprs_type = 0x06;
	// data.curr_gprs_type = 0x04;
	
	// uint8_t token[] = {0x56,0x00,0x90,0x28, 0x46, 0x58, 0x75};// 创维token
	// uint8_t token[] = {0x77,0x25,0x07,0x17, 0x41, 0x10, 0x33};// 云快充token
    uint8_t token[] = TOKEN;
	memcpy(data.Token, token, 7);
	
    pack_and_send_server_data(FRAME_TYPE_0X01, 0, pack_serial, (uint8_t *)&data, sizeof(PACK_DATA_0X01));
    LOG_PRINT(1, "INFO", "charger to server 0X01\r\n\r\n");
    pack_serial++;
}

void charger_to_server_0X03(uint8_t gun_index,uint8_t gun_status)
{
    PACK_DATA_0X03 data = {0};
    load_charger_serial(data.charger_serial);
    data.gun_index = gun_index;
    data.gun_status = gun_status;
    pack_and_send_server_data(FRAME_TYPE_0X03, 0, pack_serial, (uint8_t *)&data, sizeof(PACK_DATA_0X03));
    LOG_PRINT(1, "INFO", "charger to server 0X03\r\n\r\n");
    pack_serial++;
}

/*  
 * 基于创维充电_平台通讯补充协议V1.0修改
 * 充电心跳包（带信号强度和流量）
 */
void charger_to_server_0X0D(uint8_t gun_index,uint8_t gun_status, uint8_t signal)
{
    PACK_DATA_0X0D data = {0};
    load_charger_serial(data.charger_serial);
    data.gun_index = gun_index;
    data.gun_status = gun_status;
    data.net_traffic = 0;
    data.signal_strength = signal;
    pack_and_send_server_data(FRAME_TYPE_0X0D, 0, pack_serial, (uint8_t *)&data, sizeof(PACK_DATA_0X0D));
    LOG_PRINT(1, "INFO", "charger to server 0X0D\r\n\r\n");
    pack_serial++;
}

void charger_to_server_0X05(uint8_t num)
{
    PACK_DATA_0X05 data = {0};
    load_charger_serial(data.charger_serial);
    data.fee_model_no = num;
    pack_and_send_server_data(FRAME_TYPE_0X05,1,pack_serial,(uint8_t *)&data,sizeof(PACK_DATA_0X05));
    LOG_PRINT(1, "INFO", "charger to server 0X05\r\n\r\n");
    pack_serial++;
}

void charger_to_server_0X09(void)
{
    PACK_DATA_0X09 data = {0};
    load_charger_serial(data.charger_serial);
    pack_and_send_server_data(FRAME_TYPE_0X09,1,pack_serial,(uint8_t *)&data,sizeof(PACK_DATA_0X09));
    LOG_PRINT(1, "INFO", "charger to server 0X09\r\n\r\n");
    pack_serial++;
}



static void gun_status(uint8_t gun_sta)
{
    if(gun_sta == 1)
    {		
        SEGGER_RTT_TerminalOut(1, "GUN_FAULT\r\n");
    }
    else if(gun_sta == 2)
    {
        SEGGER_RTT_TerminalOut(1, "GUN_IDLE\r\n");
    }
    else if (gun_sta == 3)
    {
        SEGGER_RTT_TerminalOut(1, "GUN_CHARGING\r\n");
    }
    else if(gun_sta == 4)
    {
        SEGGER_RTT_TerminalOut(1, "GUN_CHARGING_STOP\r\n");
    }
    else if(gun_sta == 5)
    {
        SEGGER_RTT_TerminalOut(1, "GUN_MAINTENANCE\r\n");
    }
    else if (gun_sta == 6)
    {
        SEGGER_RTT_TerminalOut(1, "GUN_BOOK\r\n");
    }
}

void charger_to_server_0X13(uint8_t gun_index)
{
    PACK_DATA_0X13 data = {0};

    load_charger_serial(data.charger_serial);            // 桩编号
    data.gun_index = gun_index;                          // 枪编号
    data.status = get_devprot_curr_sta(gun_index);       // 状态

    gun_status(data.status);
    data.gun_back = 2;                                   // 枪是否归位
    data.gun_is_insert = get_gun_curr_status(gun_index); // 是否插枪

    if (data.status == 3 || data.status == 4)
    {
        load_trade_serial(gun_index, data.trade_serial);     // 交易流水号
        data.out_voltage = get_curr_voltage();           // 输出电压,小数点后一位,待机置0
        data.out_current = get_curr_current();           // 输出电流,小数点后一位,待机置0
        data.charge_energy = get_charge_ele();           // 充电度数，待机置零
        data.loss_energy = get_charge_ele();             // 计损充电度数，待机置零，未设置计损比例时等于充电度数
        data.gun_line_temp = get_charge_gun_temp() - 50; // 枪线温度
    }
    else
    {
        memset(data.trade_serial, 0, sizeof(data.trade_serial));
        data.out_voltage = 0;
        data.out_current = 0; // 输出电流,小数点后一位,待机置0
        data.charge_energy = 0;
        data.loss_energy = 0;
        data.gun_line_temp = 0;
    }

    memset(data.gun_line_num, 0, sizeof(data.gun_line_num)); // 枪线编码，没有置零
    data.soc = 0;                                            // 待机置零；交流桩置零
    data.battery_temp = 0;                                   // 电池组最高温度.整形，偏移量-50 oC；待机置零；交流桩置零
    data.charge_time = get_charge_time();                    // 累计充电时间
    data.remain_time = 0;                                    // 剩余时间，交流桩置零
    data.charge_money = get_charge_amount();                 // 已充金额
    data.hard_fault = get_devprot_curr_err(gun_index);       // 硬件故障

    pack_and_send_server_data(FRAME_TYPE_0X13, 1, pack_serial, (uint8_t *)&data, sizeof(PACK_DATA_0X13));
    LOG_PRINT(1, "INFO", "charger to server 0X13\r\n\r\n");
    pack_serial++;
}

void charger_to_server_0X19(uint8_t gun_index)
{
    PACK_DATA_0X19 data = {0};
    load_charger_serial(data.charger_serial);
    load_trade_serial(gun_index,data.trade_serial);
    pack_and_send_server_data(FRAME_TYPE_0X19,1,pack_serial,(uint8_t *)&data,sizeof(PACK_DATA_0X19));
    LOG_PRINT(1, "INFO", "charger to server 0X19\r\n\r\n");
    pack_serial++;
}

void charger_to_server_0XA5(uint8_t gun_index, uint8_t *card_id, uint8_t start_mode)
{
    PACK_DATA_0XA5 data = {0};
    load_charger_serial(data.charger_serial);
	data.gun_index = gun_index;
    // if (charge_data_info.pnp_mode_flag)
    // {
    //     data.start_mode = 0x09;
    // }
    // else if (charge_data_info.blue_flag)
    // {
    //     data.start_mode = 0x08;
    // }
    // else if(charge_data_info.blue_no_sense_flag)
    // {
    //     data.start_mode = 0x07;
    // } 
    // else 
    // {
    //     data.start_mode = 0x01;
    //     memcpy(data.card_no, card_id, 8);
    // }

    data.start_mode = start_mode;
    memcpy(data.card_no, card_id, 8);

    
    data.password_flag = 0x0;
    //data.password
    memset((uint8_t *)&data.vin,0x0,sizeof(data.vin));
    vTaskDelay(500);
    pack_and_send_server_data(FRAME_TYPE_0XA5,1,pack_serial,(uint8_t *)&data,sizeof(PACK_DATA_0XA5));
    LOG_PRINT(1, "INFO", "charger to server 0XA5\r\n\r\n");
    pack_serial++;
}

// void charger_to_server_0X33(uint8_t gun_index,uint8_t result,uint8_t err_code)
// {
//     PACK_DATA_0xA7 data = {0};
//     load_charger_serial(data.charger_serial);
//     load_trade_serial(gun_index,data.trade_serial);
//     data.gun_index = gun_index;
//     data.result = result;
//     data.err_code = err_code;
//     pack_and_send_server_data(FRAME_TYPE_0XA7,0,pack_serial,(uint8_t *)&data,sizeof(PACK_DATA_0xA7));
//     pack_serial++;
// }

void charger_to_server_0XA7(uint8_t gun_index,uint8_t result,uint8_t err_code, uint8_t *trade, uint16_t serial)
{
    PACK_DATA_0XA7 data = {0};
    load_charger_serial(data.charger_serial);
	
	if(trade == NULL )
		load_trade_serial(gun_index,data.trade_serial);
	else
		memcpy(data.trade_serial, trade, 16);
	
    data.gun_index = gun_index;
    data.result = result;
    data.err_code = err_code;
    // pack_and_send_server_data(FRAME_TYPE_0XA7,1,serial,(uint8_t *)&data,sizeof(PACK_DATA_0XA7));
    pack_and_send_server_data(FRAME_TYPE_0XA7,1,serial,(uint8_t *)&data,sizeof(PACK_DATA_0XA7));
    LOG_PRINT(1, "INFO", "charger to server 0XA7\r\n\r\n");
    pack_serial++;
}

void charger_to_server_ready_0XA7(uint8_t gun_index,uint8_t result,uint8_t err_code, uint8_t *trade)
{
    PACK_DATA_0XA7 data = {0};
    load_charger_serial(data.charger_serial);
	
	if(trade == NULL )
		load_trade_serial(gun_index,data.trade_serial);
	else
		memcpy(data.trade_serial, trade, 16);
	
    data.gun_index = gun_index;
    data.result = result;
    data.err_code = err_code;
    // pack_and_send_server_data(FRAME_TYPE_0XA7,1,serial,(uint8_t *)&data,sizeof(PACK_DATA_0XA7));
    pack_and_send_server_data(FRAME_TYPE_0XA7,1,pack_serial,(uint8_t *)&data,sizeof(PACK_DATA_0XA7));
    LOG_PRINT(1, "INFO", "charger to server ready 0XA7\r\n\r\n");
    pack_serial++;
}


void charger_to_server_0X35(uint8_t gun_index, uint16_t serial)
{
    PACK_DATA_0X35 data = {0};
    load_charger_serial(data.charger_serial);
    data.gun_index = gun_index;
	data.reseut = 0x01;
    pack_and_send_server_data(FRAME_TYPE_0X35,1,serial,(uint8_t *)&data,sizeof(PACK_DATA_0X35));
    LOG_PRINT(1, "INFO", "charger to server 0X35\r\n\r\n");
    pack_serial++;
}


PACK_DATA_0X3D order_data;	     //订单数据
PACK_DATA_0X3D addi_order_data;   //补单数据
PACK_DATA_0X3D ack_order_data;   //召单数据
PACK_DATA_0X3D offline_order_data; //离线订单数据

PACK_DATA_0X3D *get_order_data(void)
{
	return &order_data;
}

PACK_DATA_0X3D *get_add_order_data(void)
{
	return &addi_order_data;
}

PACK_DATA_0X3D *get_ack_order_data(void)
{
	return &ack_order_data;
}
// 离线订单数据
PACK_DATA_0X3D *get_offline_order_data(void)
{
	return &offline_order_data;
}


FEE_MODEL setting_fee_model = {0};
void updata_order_data(void)
{
	load_trade_serial(1, order_data.trade_serial);	       //交易流水号
	load_charger_serial(order_data.charger_serial);        //桩编号
	order_data.gun_index = 1;                              //枪编号

    // SEGGER_RTT_TerminalOut(1, "%02d-%02d-%02d %02d:%02d:%02d\n",charge_data_info.start_time[0],  // 年
    //                                             charge_data_info.start_time[1],  // 月
    //                                             charge_data_info.start_time[2],  // 日
    //                                             charge_data_info.start_time[3],  // 时
    //                                             charge_data_info.start_time[4],  // 分
    //                                             charge_data_info.start_time[5]);  // 秒

    // SEGGER_RTT_TerminalOut(1, "%02d-%02d-%02d %02d:%02d:%02d\n",charge_data_info.end_time[0],  // 年
    //                                             charge_data_info.end_time[1],  // 月
    //                                             charge_data_info.end_time[2],  // 日
    //                                             charge_data_info.end_time[3],  // 时
    //                                             charge_data_info.end_time[4],  // 分
    //                                             charge_data_info.end_time[5]);  // 秒

	get_cp56time_from_datetime(order_data.start_time, charge_data_info.start_time);	    //开始时间
	get_cp56time_from_datetime(order_data.end_time,charge_data_info.end_time);  		//结束时间

    // SEGGER_RTT_TerminalOut(1, "%02d-%02d-%02d %02d:%02d:%02d\n",order_data.start_time[6],  // 年
    //                                             order_data.start_time[5],  // 月
    //                                             order_data.start_time[4],  // 日
    //                                             order_data.start_time[3],  // 时
    //                                             order_data.start_time[2],  // 分
    //                                             order_data.start_time[1] | order_data.start_time[0]);  // 秒

    // SEGGER_RTT_TerminalOut(1, "%02d-%02d-%02d %02d:%02d:%02d\n",order_data.end_time[6],  // 年
    //                                             order_data.end_time[5],  // 月
    //                                             order_data.end_time[4],  // 日
    //                                             order_data.end_time[3],  // 时
    //                                             order_data.end_time[2],  // 分
    //                                             order_data.end_time[1] | order_data.end_time[0]);  // 秒
	
	memset(order_data.meter_num, 0, sizeof(order_data.meter_num));         //电表表号6
	memset(order_data.meter_key, 0, sizeof(order_data.meter_key));         //电表密文34
	
    memset(order_data.meter_protol, 0, sizeof(order_data.meter_protol));   //电表协议版本号2
	order_data.key_type = 0;                                               //加密方式

	memcpy(order_data.meter_start_value, &charge_data_info.start_power, sizeof(order_data.meter_start_value));  //电表总起始值5
	memcpy(order_data.meter_end_value, &charge_data_info.end_power, sizeof(order_data.meter_end_value));        //电表总终止值5
	
    order_data.total_energy = (uint32_t)(gt_meter_info.pq * 10000);		        //总电量4

    order_data.loss_total_energy = 0;	                    //计损总电量4
	order_data.consumption = gt_meter_info.amt * 10000;		        //消费金额4
	memset(order_data.vin, 0x30, sizeof(order_data.vin));   //电动汽车VIN码17	
	
    /* 交易标识 */
	if(charge_data_info.start_type == CHARGE_START_MODE_CARD) //刷卡启动
		order_data.trade_flag = 0x04;
	else if(charge_data_info.start_type == CHARGE_START_MODE_APP) //app启动
		order_data.trade_flag = 0x01;
    else if(charge_data_info.start_type == CHARGE_START_MODE_BLUE_NO_SENSE) //蓝牙无感
        order_data.trade_flag = 0x07;
    else if(charge_data_info.start_type == CHARGE_START_MODE_BLUE_COMMAND) //蓝牙命令
        order_data.trade_flag = 0x08;
    else if(charge_data_info.start_type == CHARGE_START_MODE_PNP) //即插即充
        order_data.trade_flag = 0x09;
	
	get_cp56time_from_datetime(order_data.trade_data,charge_data_info.current_time);     //交易日期
	order_data.stop_reason = charge_data_info.stop_reason;		                                                 //停止原因
	memset(order_data.phy_cardid, 0, sizeof(order_data.phy_cardid));		             //物理卡号
	

	for(uint8_t m = 0; m < 4; m++)
	{
        order_data.peroid_rate_data[m].rate_cell_price = 0;
        order_data.peroid_rate_data[m].rate_ele = 0;
        order_data.peroid_rate_data[m].loss_ele = 0;
        order_data.peroid_rate_data[m].rate_price = 0;
	}

	FEE_MODEL *fee = get_setting_fee_model();

      // 尖峰平谷费率类型映射
    const uint8_t rate_types[4] = {RATE_TYPE_PEAK, RATE_TYPE_HIGH, RATE_TYPE_NORMAL, RATE_TYPE_LOW};

        // 计算每个费率时段的电量和金额
    for(uint8_t i = 0; i < 4; i++)  // 尖峰平谷4个时段
    {
        uint8_t rate_type = rate_types[i];
        
        // 获取该费率类型的电费+服务费费率
        double rate_value = 0.0;
        for(uint8_t j = 0; j < 4; j++)
        {
            if(fee->pile_ratio[j].rate_type == rate_type)
            {
                rate_value = fee->pile_ratio[j].ele_ratio + fee->pile_ratio[j].ser_ratio;
                break;
            }
        }

        // 计算该费率类型的电量（从48个时段中汇总）
        double period_energy = 0.0;
        for(uint8_t k = 0; k < 48; k++)
        {
            if(gt_meter_info.period_info[k].rate_type == rate_type)
            {
                period_energy += gt_meter_info.period_info[k].ele; // Wh转kWh
            }
        }

        // 设置协议要求的字段（转换为协议精度）
        order_data.peroid_rate_data[i].rate_cell_price = (uint32_t)(rate_value); // 5位小数精度
        order_data.peroid_rate_data[i].rate_ele = (uint32_t)(period_energy * 10);     // 4位小数精度
        order_data.peroid_rate_data[i].loss_ele = 0; // 计损电量=电量
        order_data.peroid_rate_data[i].rate_price = (uint32_t)(period_energy) * (uint32_t)(rate_value) * 0.0001; // 金额(4位小数)
    }

    // 保留48个时段的电量信息（按协议要求）
    for(uint8_t j = 0; j < 48; j++)
    {
        order_data.period_ele[j] = (uint32_t)(gt_meter_info.period_info[j].ele * 10); // kWh转0.0001kWh
    }

}

void add_updata_order_data(void)
{
	load_trade_serial(1, addi_order_data.trade_serial);	       //交易流水号
	load_charger_serial(addi_order_data.charger_serial);        //桩编号
	addi_order_data.gun_index = 1;                              //枪编号
	
	get_cp56time_from_datetime(addi_order_data.start_time, charge_data_info.start_time);	    //开始时间
	get_cp56time_from_datetime(addi_order_data.end_time,charge_data_info.current_time);  	//结束时间
	
	memset(addi_order_data.meter_num, 0, sizeof(addi_order_data.meter_num));         //电表表号6
	memset(addi_order_data.meter_key, 0, sizeof(addi_order_data.meter_key));         //电表密文34
	
    memset(addi_order_data.meter_protol, 0, sizeof(addi_order_data.meter_protol));   //电表协议版本号2
	addi_order_data.key_type = 0;                                               //加密方式

	memcpy(addi_order_data.meter_start_value, &charge_data_info.start_power, sizeof(addi_order_data.meter_start_value));  //电表总起始值5
	
	memcpy(addi_order_data.meter_end_value, &charge_data_info.current_power, sizeof(addi_order_data.meter_end_value));    //电表总终止值5
	
	addi_order_data.total_energy = gt_meter_info.pq * 10000;		        //总电量4
    addi_order_data.loss_total_energy = 0;	                    //计损总电量4
	addi_order_data.consumption = gt_meter_info.amt * 10000;		        //消费金额4
	memset(addi_order_data.vin, 0x30, sizeof(addi_order_data.vin));   //电动汽车VIN码17	
	
    /* 交易标识 */
	if(charge_data_info.start_type == CHARGE_START_MODE_CARD) //刷卡启动
		addi_order_data.trade_flag = 0x04;
	else if(charge_data_info.start_type == CHARGE_START_MODE_APP) //app启动
		addi_order_data.trade_flag = 0x01;
    else if(charge_data_info.start_type == CHARGE_START_MODE_BLUE_NO_SENSE) //蓝牙无感
        addi_order_data.trade_flag = 0x07;
    else if(charge_data_info.start_type == CHARGE_START_MODE_BLUE_COMMAND) //蓝牙命令
        addi_order_data.trade_flag = 0x08;
    else if(charge_data_info.start_type == CHARGE_START_MODE_PNP) //即插即充
        addi_order_data.trade_flag = 0x09;


	get_cp56time_from_datetime(addi_order_data.trade_data,charge_data_info.current_time);     //交易日期
	addi_order_data.stop_reason = 0x83;		                                                 //停止原因
	memset(addi_order_data.phy_cardid, 0, sizeof(order_data.phy_cardid));		             //物理卡号
	
	for(uint8_t m = 0; m < 4; m++)
	{
        addi_order_data.peroid_rate_data[m].rate_cell_price = 0;
        addi_order_data.peroid_rate_data[m].rate_ele = 0;
        addi_order_data.peroid_rate_data[m].loss_ele = 0;
        addi_order_data.peroid_rate_data[m].rate_price = 0;
	}
	
	FEE_MODEL *fee = get_setting_fee_model();

    // 尖峰平谷费率类型映射
    const uint8_t rate_types[4] = {RATE_TYPE_PEAK, RATE_TYPE_HIGH, RATE_TYPE_NORMAL, RATE_TYPE_LOW};

    // 计算每个费率时段的电量和金额
    for(uint8_t i = 0; i < 4; i++)  // 尖峰平谷4个时段
    {
        uint8_t rate_type = rate_types[i];
        
        // 获取该费率类型的电费+服务费费率
        double rate_value = 0.0;
        for(uint8_t j = 0; j < 4; j++)
        {
            if(fee->pile_ratio[j].rate_type == rate_type)
            {
                rate_value = fee->pile_ratio[j].ele_ratio + fee->pile_ratio[j].ser_ratio;
                break;
            }
        }

        // 计算该费率类型的电量（从48个时段中汇总）
        double period_energy = 0.0;
        for(uint8_t k = 0; k < 48; k++)
        {
            if(gt_meter_info.period_info[k].rate_type == rate_type)
            {
                period_energy += gt_meter_info.period_info[k].ele; // Wh转kWh
            }
        }

        // 设置协议要求的字段（转换为协议精度）
        addi_order_data.peroid_rate_data[i].rate_cell_price = (uint32_t)(rate_value); // 5位小数精度
        addi_order_data.peroid_rate_data[i].rate_ele = (uint32_t)(period_energy * 10);     // 4位小数精度
        addi_order_data.peroid_rate_data[i].loss_ele = 0; // 计损电量=电量
        addi_order_data.peroid_rate_data[i].rate_price = (uint32_t)(period_energy) * (uint32_t)(rate_value) * 0.0001; // 金额(4位小数)
    }

    // 保留48个时段的电量信息（按协议要求）
    for(uint8_t j = 0; j < 48; j++)
    {
        addi_order_data.period_ele[j] = (uint32_t)(gt_meter_info.period_info[j].ele * 10); // kWh转0.0001kWh
    }
}

void updata_offline_order_data(void)
{
	load_trade_serial(1, offline_order_data.trade_serial);	       //交易流水号
	load_charger_serial(offline_order_data.charger_serial);        //桩编号
	offline_order_data.gun_index = 1;                              //枪编号

    // SEGGER_RTT_TerminalOut(1, "%02d-%02d-%02d %02d:%02d:%02d\n",charge_data_info.start_time[0],  // 年
    //                                             charge_data_info.start_time[1],  // 月
    //                                             charge_data_info.start_time[2],  // 日
    //                                             charge_data_info.start_time[3],  // 时
    //                                             charge_data_info.start_time[4],  // 分
    //                                             charge_data_info.start_time[5]);  // 秒

    // SEGGER_RTT_TerminalOut(1, "%02d-%02d-%02d %02d:%02d:%02d\n",charge_data_info.end_time[0],  // 年
    //                                             charge_data_info.end_time[1],  // 月
    //                                             charge_data_info.end_time[2],  // 日
    //                                             charge_data_info.end_time[3],  // 时
    //                                             charge_data_info.end_time[4],  // 分
    //                                             charge_data_info.end_time[5]);  // 秒

	get_cp56time_from_datetime(offline_order_data.start_time, charge_data_info.start_time);	    //开始时间
	get_cp56time_from_datetime(offline_order_data.end_time,charge_data_info.end_time);  		//结束时间

    // SEGGER_RTT_TerminalOut(1, "%02d-%02d-%02d %02d:%02d:%02d\n",offline_order_data.start_time[6],  // 年
    //                                             offline_order_data.start_time[5],  // 月
    //                                             offline_order_data.start_time[4],  // 日
    //                                             offline_order_data.start_time[3],  // 时
    //                                             offline_order_data.start_time[2],  // 分
    //                                             offline_order_data.start_time[1] | offline_order_data.start_time[0]);  // 秒

    // SEGGER_RTT_TerminalOut(1, "%02d-%02d-%02d %02d:%02d:%02d\n",offline_order_data.end_time[6],  // 年
    //                                             offline_order_data.end_time[5],  // 月
    //                                             offline_order_data.end_time[4],  // 日
    //                                             offline_order_data.end_time[3],  // 时
    //                                             offline_order_data.end_time[2],  // 分
    //                                             offline_order_data.end_time[1] | offline_order_data.end_time[0]);  // 秒
	
	memset(offline_order_data.meter_num, 0, sizeof(offline_order_data.meter_num));         //电表表号6
	memset(offline_order_data.meter_key, 0, sizeof(offline_order_data.meter_key));         //电表密文34
	
    memset(offline_order_data.meter_protol, 0, sizeof(offline_order_data.meter_protol));   //电表协议版本号2
	offline_order_data.key_type = 0;                                               //加密方式

	memcpy(offline_order_data.meter_start_value, &charge_data_info.start_power, sizeof(offline_order_data.meter_start_value));  //电表总起始值5
	memcpy(offline_order_data.meter_end_value, &charge_data_info.end_power, sizeof(offline_order_data.meter_end_value));        //电表总终止值5
	
    offline_order_data.total_energy = (uint32_t)(gt_meter_info.pq * 10000);		        //总电量4

    offline_order_data.loss_total_energy = 0;	                    //计损总电量4
	offline_order_data.consumption = gt_meter_info.amt * 10000;		        //消费金额4
	memset(offline_order_data.vin, 0x30, sizeof(offline_order_data.vin));   //电动汽车VIN码17	
    
    /* 交易标识 */
	if(charge_data_info.start_type == CHARGE_START_MODE_CARD) //刷卡启动
		offline_order_data.trade_flag = 0x84;
	else if(charge_data_info.start_type == CHARGE_START_MODE_APP) //app启动
		offline_order_data.trade_flag = 0x81;
    else if(charge_data_info.start_type == CHARGE_START_MODE_BLUE_NO_SENSE) //蓝牙无感
        offline_order_data.trade_flag = 0x87;
    else if(charge_data_info.start_type == CHARGE_START_MODE_BLUE_COMMAND) //蓝牙命令
        offline_order_data.trade_flag = 0x88;
    else if(charge_data_info.start_type == CHARGE_START_MODE_PNP) //即插即充
        offline_order_data.trade_flag = 0x89;
        
	get_cp56time_from_datetime(offline_order_data.trade_data,charge_data_info.current_time);     //交易日期
	offline_order_data.stop_reason = charge_data_info.stop_reason;		                                                 //停止原因
	memset(offline_order_data.phy_cardid, 0, sizeof(offline_order_data.phy_cardid));		             //物理卡号
	

	for(uint8_t m = 0; m < 4; m++)
	{
        offline_order_data.peroid_rate_data[m].rate_cell_price = 0;
        offline_order_data.peroid_rate_data[m].rate_ele = 0;
        offline_order_data.peroid_rate_data[m].loss_ele = 0;
        offline_order_data.peroid_rate_data[m].rate_price = 0;
	}

	FEE_MODEL *fee = get_setting_fee_model();

      // 尖峰平谷费率类型映射
    const uint8_t rate_types[4] = {RATE_TYPE_PEAK, RATE_TYPE_HIGH, RATE_TYPE_NORMAL, RATE_TYPE_LOW};

        // 计算每个费率时段的电量和金额
    for(uint8_t i = 0; i < 4; i++)  // 尖峰平谷4个时段
    {
        uint8_t rate_type = rate_types[i];
        
        // 获取该费率类型的电费+服务费费率
        double rate_value = 0.0;
        for(uint8_t j = 0; j < 4; j++)
        {
            if(fee->pile_ratio[j].rate_type == rate_type)
            {
                rate_value = fee->pile_ratio[j].ele_ratio + fee->pile_ratio[j].ser_ratio;
                break;
            }
        }

        // 计算该费率类型的电量（从48个时段中汇总）
        double period_energy = 0.0;
        for(uint8_t k = 0; k < 48; k++)
        {
            if(gt_meter_info.period_info[k].rate_type == rate_type)
            {
                period_energy += gt_meter_info.period_info[k].ele; // Wh转kWh
            }
        }

        // 设置协议要求的字段（转换为协议精度）
        offline_order_data.peroid_rate_data[i].rate_cell_price = (uint32_t)(rate_value); // 5位小数精度
        offline_order_data.peroid_rate_data[i].rate_ele = (uint32_t)(period_energy * 10);     // 4位小数精度
        offline_order_data.peroid_rate_data[i].loss_ele = 0; // 计损电量=电量
        offline_order_data.peroid_rate_data[i].rate_price = (uint32_t)(period_energy) * (uint32_t)(rate_value) * 0.0001; // 金额(4位小数)
    }

    // 保留48个时段的电量信息（按协议要求）
    for(uint8_t j = 0; j < 48; j++)
    {
        offline_order_data.period_ele[j] = (uint32_t)(gt_meter_info.period_info[j].ele * 10); // kWh转0.0001kWh
    }

}



uint8_t order_send_buf[1200];
static void charger_to_server_0x3D(PACK_DATA_0X3D *order)
{
    uint8_t *p = &order_send_buf[0];
    
    // 1-9: 基本信息和电表信息
    memcpy(p, order->trade_serial, sizeof(order->trade_serial));      // 1.交易流水号(16)
    p += sizeof(order->trade_serial);
    
    memcpy(p, order->charger_serial, sizeof(order->charger_serial)); // 2.桩编号(7)
    p += sizeof(order->charger_serial);
    
    *p++ = order->gun_index;                                         // 3.枪编号(1)
    
    memcpy(p, order->start_time, sizeof(order->start_time));         // 4.开始时间(7)
    p += sizeof(order->start_time);    
    
    memcpy(p, order->end_time, sizeof(order->end_time));             // 5.结束时间(7)
    p += sizeof(order->end_time);    

    memcpy(p, order->meter_num, sizeof(order->meter_num));           // 6.电表表号(6)
    p += sizeof(order->meter_num);    
    
    memcpy(p, order->meter_key, sizeof(order->meter_key));           // 7.电表密文(34)
    p += sizeof(order->meter_key);    

    memcpy(p, order->meter_protol, sizeof(order->meter_protol));     // 8.电表协议版本号(2)
    p += sizeof(order->meter_protol);    
    
    *p++ = order->key_type;                                          // 9.加密方式(1)

    // 10.尖峰平谷费率数据 (按协议顺序：尖→峰→平→谷)
    for(uint8_t i = 0; i < 4; i++) 
    {
        // 单价 (4字节, 精确到5位小数)
        memcpy(p, &order->peroid_rate_data[i].rate_cell_price, 4);
        p += 4;
        
        // 电量 (4字节, 精确到4位小数)
        memcpy(p, &order->peroid_rate_data[i].rate_ele, 4);
        p += 4;

        // 计损电量 (4字节, 精确到4位小数)
        memcpy(p, &order->peroid_rate_data[i].loss_ele, 4);
        p += 4;

        // 金额 (4字节, 精确到4位小数)
        memcpy(p, &order->peroid_rate_data[i].rate_price, 4);
        p += 4;
    }

    // 11-20: 后续字段
    memcpy(p, order->meter_start_value, sizeof(order->meter_start_value));  // 11.电表总起始值(5)
    p += sizeof(order->meter_start_value);    
    
    memcpy(p, order->meter_end_value, sizeof(order->meter_end_value));      // 12.电表总终止值(5)
    p += sizeof(order->meter_end_value);    
    
    memcpy(p, &order->total_energy, 4);      // 13.总电量(4)
    p += 4;

    memcpy(p, &order->loss_total_energy, 4); // 14.计损总电量(4)
    p += 4;

    memcpy(p, &order->consumption, 4);       // 15.消费金额(4)
    p += 4;

    memcpy(p, &order->vin, sizeof(order->vin));               // 16.电动汽车VIN码(17)
    p += sizeof(order->vin);
    
    *p++ = order->trade_flag;                                // 17.交易标识(1)

    memcpy(p, &order->trade_data, sizeof(order->trade_data)); // 18.交易日期(7)
    p += sizeof(order->trade_data);
    
    *p++ = order->stop_reason;                               // 19.停止原因(1)
    
    memcpy(p, &order->phy_cardid, sizeof(order->phy_cardid)); // 20.物理卡号(8)
    p += sizeof(order->phy_cardid);
            
    pack_and_send_server_data(FRAME_TYPE_0X3D, 1, pack_serial, order_send_buf, p - &order_send_buf[0]);
    LOG_PRINT(1, "INFO", "charger to server 0X3D\r\n\r\n");
    pack_serial++;
}

void send_order_data(void)
{
	charger_to_server_0x3D(&order_data);
}

void send_add_order_data()
{
	charger_to_server_0x3D(&addi_order_data);
}

void send_ack_order_data()
{
	charger_to_server_0x3D(&ack_order_data);
}

void send_offline_order_data(void)
{
	charger_to_server_0x3D(&offline_order_data);
}

void sync_ack_order(void)
{
	memcpy((uint8_t *)&ack_order_data, &order_data, sizeof(PACK_DATA_0X3D));	
}

void charger_to_server_0X41(uint32_t card_id,uint8_t result, uint16_t serial)
{
    PACK_DATA_0X41 data = {0};
    load_charger_serial(data.charger_serial);
    data.result = result;
    memcpy(&data.phy_cardid[4],&card_id,4);
    pack_and_send_server_data(FRAME_TYPE_0X41,1,serial,(uint8_t *)&data,sizeof(PACK_DATA_0X41));
    LOG_PRINT(1, "INFO", "charger to server 0X41\r\n\r\n");
    pack_serial++;
}

// void charger_to_server_0X4C(uint8_t *trade, uint8_t result, uint8_t err_code)
// {
//     PACK_DATA_0X4C data = {0};
//     load_charger_serial(data.charger_serial);
// 	data.gun_index = 1;

//     memcpy(data.trade_serial, trade, 16);
//     data.result = result;
// 	data.err_code = err_code;
//     pack_and_send_server_data(FRAME_TYPE_0X4C,0,pack_serial,(uint8_t *)&data,sizeof(PACK_DATA_0X4C));
//     pack_serial++;
// }

void charger_to_server_0X51(uint8_t result, uint16_t serial)
{
    PACK_DATA_0X51 data = {0};
    load_charger_serial(data.charger_serial);
	data.gun_index = 1;
    data.result = result;
    pack_and_send_server_data(FRAME_TYPE_0X51,1,serial,(uint8_t *)&data,sizeof(PACK_DATA_0X51));
    LOG_PRINT(1, "INFO", "charger to server 0X51\r\n\r\n");
    pack_serial++;
}

void charger_to_server_0X55(uint8_t *datatime, uint16_t serial)
{
    PACK_DATA_0X55 data = {0};
    load_charger_serial(data.charger_serial);
	memcpy(data.current_time, datatime, sizeof(data.current_time));
    pack_and_send_server_data(FRAME_TYPE_0X55, 0, serial, (uint8_t *)&data, sizeof(PACK_DATA_0X55));
    LOG_PRINT(1, "INFO", "charger to server 0X55\r\n\r\n");
    pack_serial++;
}

void charger_to_server_0X57(uint8_t result)
{
    PACK_DATA_0X57 data = {0};
    load_charger_serial(data.charger_serial);
    data.result = result;
    pack_and_send_server_data(FRAME_TYPE_0X57,1,pack_serial,(uint8_t *)&data,sizeof(PACK_DATA_0X57));
    LOG_PRINT(1, "INFO", "charger to server 0X57\r\n\r\n");
    pack_serial++;
}

void charger_to_server_0X59(uint8_t result, uint16_t serial)
{
    PACK_DATA_0X59 data = {0};
    load_charger_serial(data.charger_serial);
    data.result = result;
    data.gun_index = 1;
    pack_and_send_server_data(FRAME_TYPE_0X59,1,serial,(uint8_t *)&data,sizeof(PACK_DATA_0X59));
    LOG_PRINT(1, "INFO", "charger to server 0X59\r\n\r\n");
    pack_serial++;
}


void charger_to_server_0X91(uint8_t result, uint16_t serial)
{
    PACK_DATA_0X91 data = {0};
    load_charger_serial(data.charger_serial);
    data.result = result;
    pack_and_send_server_data(FRAME_TYPE_0X91,1,serial,(uint8_t *)&data,sizeof(PACK_DATA_0X91));
    LOG_PRINT(1, "INFO", "charger to server 0X91\r\n\r\n");
    pack_serial++;
}

// void charger_to_server_0X5A(uint8_t gun_index, uint8_t result)
// {
//     PACK_DATA_0X5A data = {0};
//     load_charger_serial(data.charger_serial);
// 	data.gun_index = gun_index;
//     data.result = result;
//     pack_and_send_server_data(FRAME_TYPE_0X5A,0,pack_serial,(uint8_t *)&data,sizeof(PACK_DATA_0X5A));
//     pack_serial++;
// }

void charger_to_server_0X93(uint8_t result, uint16_t serial)
{ 
    PACK_DATA_0X93 data = {0};
    load_charger_serial(data.charger_serial);
    data.result = result;
    pack_and_send_server_data(FRAME_TYPE_0X93, 1, serial, (uint8_t *)&data, sizeof(PACK_DATA_0X93));
    LOG_PRINT(1, "INFO", "charger to server 0X93\r\n\r\n");
    pack_serial++;
}

// void charger_to_server_0X50(uint8_t gun_index, uint8_t fault_type, uint16_t fault_code, uint8_t *time)
// {
// 	PACK_DATA_0X50 data = {0};
	
// 	load_charger_serial(data.charger_serial);
// 	data.gun_index = gun_index;
// 	data.fault_type = fault_type;
// 	data.fault_code = fault_code;
// 	memcpy(data.fault_time, time, sizeof(data.fault_time));
	
//     pack_and_send_server_data(FRAME_TYPE_0X50,0,pack_serial,(uint8_t *)&data,sizeof(PACK_DATA_0X50));
//     pack_serial++;
// }

// void charger_to_server_0X4B(uint8_t gun_index, uint8_t fault_type, uint16_t fault_code, uint8_t *time)
// {
// 	PACK_DATA_0X4B data = {0};
	
// 	load_charger_serial(data.charger_serial);
// 	data.gun_index = gun_index;
// 	data.fault_type = fault_type;
// 	data.fault_code = fault_code;
// 	memcpy(data.fault_time, time, sizeof(data.fault_time));

//     pack_and_send_server_data(FRAME_TYPE_0X4B,0,pack_serial,(uint8_t *)&data,sizeof(PACK_DATA_0X4B));
//     pack_serial++;
// }

void charger_to_server_0X0B(uint8_t gun_index, uint8_t *card_id)
{
    PACK_DATA_0X0B data = {0};
    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
    
    // 加载充电桩序列号
    load_charger_serial(data.charger_serial);
    
    // 设置设备信息参数
    data.gun_index = gun_index;                    // 使用传入的枪号参数
    data.operate_type = 2;                      // 桩运营类型：0-未设置，1-商用，2-家用
    data.power = 0x0046;                        // 电桩功率：70*0.1=7.0KW
    data.module_type = 1;                       // 4G模组类型
    data.support_start_methods = get_start_mode_data();         //桩支持的启动能力
    data.current_start_methods = get_now_start_mode_data();     //当前使用的启动方式
    data.support_detect_methods = get_detection_status_data();  //硬件支持的检测能力
    if (pFlash_dev_save->detect_methods == 0xFFFF)
    {
        data.current_detect_methods = get_detection_status_data();
    }
    else
    {
        data.current_detect_methods = pFlash_dev_save->detect_methods;  //当前使用的检测方式
    }
    data.support_modules = get_comm_status_data();              //硬件功能模块支持方式
    data.current_modules = get_comm_status_data();              //当前使用的硬件模块
    
    // 设置设备配置参数
    data.restart_triggers = 1;
    if (pFlash_dev_save->connect_type == 0xFF || pFlash_dev_save->connect_type == 0)
    {
        data.connect_type = charge_data_info.connect_flag ? 1 : 2;
    }
    else
    {
        data.connect_type = pFlash_dev_save->connect_type;
    }

    if (pFlash_dev_save->max_current_set == 0xFF)
    {
        data.max_current = 32;
    }
    else
    {
        data.max_current = pFlash_dev_save->max_current_set;
    }
    
    data.compat_start_mode = pFlash_dev_save->compatibility_start_mode;
    data.delay_start_time = charge_data_info.delay_start;

    if (pFlash_dev_save->timed_effective_method == 0xFF)
    {
        data.timer_mode = 0;
        memset(data.timer_start, 0, sizeof(data.timer_start));
        memset(data.timer_end, 0, sizeof(data.timer_end));
    }
    else
    {
        data.timer_mode = pFlash_dev_save->timed_effective_method;
        memcpy(data.timer_start, pFlash_dev_save->time_start_time, sizeof(data.timer_start));
        memcpy(data.timer_end, pFlash_dev_save->time_stop_time, sizeof(data.timer_end));
    }

    // 新增网络相关参数
    data.stop_on_disconnect = charge_data_info.stop_on_disconnect;                // 默认开启断网停充
    data.network_loss_timeout = charge_data_info.network_loss_timeout;             // 默认断网超时10分钟
    
    // 温度保护参数
    data.relay_stop_temp = 100;
    data.relay_half_power_temp = 90;
    data.relay_full_power_temp = 80;
    data.gun_stop_temp = 85;
    data.gun_half_power_temp = 75;
    data.gun_full_power_temp = 65;
    data.gun_cutoff_temp = 100;
    
    // 电压检测参数
    data.cp_positive_range = 10;
    data.cp_negative_range = 10;
    
    // 蓝牙和认证参数
    data.bluetooth_use_pwd = 1;
    data.bind_card_count = 1;                   // 默认绑定1张卡
    data.vin_count = 0;
    data.card_len = 8;
    
    // 设置卡号
    memcpy(data.card1, card_id, 8);   

    // 打包并发送数据
    pack_and_send_server_data(FRAME_TYPE_0X0B, 1, pack_serial, (uint8_t *)&data, sizeof(PACK_DATA_0X0B));
    LOG_PRINT(1, "INFO", "charger to server 0X0B\r\n\r\n");
    pack_serial++;
}

void charger_to_server_0X0F(uint8_t gun_index, uint32_t set_status, uint16_t serial)
{
    PACK_DATA_0X0F data = {0};
    
    // 加载充电桩序列号
    load_charger_serial(data.charger_serial);
    
    // 设置设备信息参数
    data.gun_index = gun_index;                    // 使用传入的枪号参数
    data.set_status = set_status;
    // 打包并发送数据
    pack_and_send_server_data(FRAME_TYPE_0X0F, 1, serial, (uint8_t *)&data, sizeof(PACK_DATA_0X0F));
    LOG_PRINT(1, "INFO", "charger to server 0X0F\r\n\r\n");
    pack_serial++;
}

void charger_to_server_0X95(uint8_t gun_index, uint32_t set_status, uint16_t serial)
{
    PACK_DATA_0X95 data = {0};
    
    // 加载充电桩序列号
    load_charger_serial(data.charger_serial);
    
    // 设置设备信息参数
    data.set_status = set_status;
    // 打包并发送数据
    pack_and_send_server_data(FRAME_TYPE_0X95, 1, serial, (uint8_t *)&data, sizeof(PACK_DATA_0X95));
    LOG_PRINT(1, "INFO", "charger to server 0X95\r\n\r\n");
    pack_serial++;
}





uint16_t err_code_flag = 0;

void fault_set(void)
{
	uint16_t err_code = 0;
	uint8_t time[7];
	
	if(gt_err_code_data.err_code_bit.vol_out_err)
		err_code = Y_VOL_OUT_ERR;    //过压
	
	else if(gt_err_code_data.err_code_bit.cur_out_err)
		err_code = Y_CUR_OUT_ERR;  	//过流故障
	else if(gt_err_code_data.err_code_bit.ac_relay_err)
		err_code = Y_AC_RELAY_ERR;  	//粘连故障
	else if(gt_err_code_data.err_code_bit.pe_err)
		err_code = Y_PE_ERR;  	    //地线断开故障	
	else if(gt_err_code_data.err_code_bit.stop_err)
		err_code = Y_STOP_ERR;  	    //急停故障	
	else if(gt_err_code_data.err_code_bit.temp_err)
		err_code = Y_TEMP_ERR;  	    //温度故障	
	else if(gt_err_code_data.err_code_bit.cp_err)
		err_code = Y_CP_ERR;  	    //CP故障	
	else if(gt_err_code_data.err_code_bit.ac_protec_err)
		err_code = Y_AC_PROTEC_ERR;  	//漏电保护
	else if(gt_err_code_data.err_code_bit.cp_no_diode_err)
		err_code = Y_DIOE_ERR;  	    //二极管故障	
    else 
		err_code = 0;
	
	err_code_flag = err_code;
    get_cp56time_from_datetime(time,charge_data_info.current_time);
	// charger_to_server_0X50(1, 4, err_code, time);
}

void fault_reset(void)
{
	uint8_t time[7];
	
    get_cp56time_from_datetime(time,charge_data_info.current_time);
	// charger_to_server_0X4B(1, 4, err_code_flag, time);	
}


