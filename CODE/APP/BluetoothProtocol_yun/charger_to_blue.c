/*******************************************************************************
*文件名     : charger_to_blue.c
*作用       : 桩发送到app
*/
#include "charger_to_blue.h"
#include "blue_common.h"
#include <string.h>
#include "charger_data_struct.h"
#include "GlobalDataStruct.h"
#include "ERRFunctionAPP.h"
#include "MeterFunctionAPP.h"
#include "EVSFunctionAPP.h"
#include "BlueFunctionAPP.h"
#include "blue_to_charger.h"
#include "ERRFunctionAPP.h"
#include "SEGGER_RTT.h"
#include "AES_Encrypt.h"
#include "charger_to_server.h"
#include "BlueFunctionAPP.h"

#define EXCLUDED_FAULTS_MASK ((1 << 0) | (1 << 1) | (1 << 2))  // 对应 vol_out_err, vol_low_err, cur_out_err
                                                               // 用于刨除过压欠压过流的bit


static uint16_t number;
static uint16_t err_code(void)
{
	p_err_code_data p_err_code = get_err_code_data();

	if(p_err_code->err_code_bit.stop_err) {
		return EMERGENCY_STOP;
	}
    else if (p_err_code->err_code_bit.ac_protec_err == 1)
    {
        return LEAKAGE;
    }
    else if (p_err_code->err_code_bit.ac_relay_err == 1)
    {
        return RELAY_STICK;
    }
    else if (p_err_code->err_code_bit.cp_voltage_err == 1)
    {
        return CP_VOLTAGE_ABNORMAL;
    }
    else if (p_err_code->err_code_bit.cp_ground_err == 1)
    {
        return CP_SHORT;
    }
    else if (p_err_code->err_code_bit.ac_freq_err == 1)
    {
        return AC_FREQUENCY_ABNORMAL;
    }
    else if (p_err_code->err_code_bit.vol_out_err == 1)
    {
        return HIGH_VOLTAGE;
    }
    else if (p_err_code->err_code_bit.vol_low_err == 1)
    {
        return LOW_VOLTAGE;
    }
    else if (p_err_code->err_code_bit.temp_err == 1)
    {
        return OVER_TEMPERATURE;
    }
    else if (p_err_code->err_code_bit.scp_err == 1)
    {
        return OUTPUT_SHORT;
    }
    else if (p_err_code->err_code_bit.relay_fail_err == 1)
    {
        return OUTPUT_SHORT;
    }
    else if (p_err_code->err_code_bit.pe_err == 1)
    {
        return RELAY_NO_SUCK;
    }
    else if (p_err_code->err_code_bit.guntemp_err == 1)
    {
        return OVER_TEMPERATURE;
    }
    else if (p_err_code->err_code_bit.cp_no_diode_err == 1)
    {
        return NO_DIODE;
    }
    else if (p_err_code->err_code_bit.net_disconn_err == 1)
    {
        return NETWORK_DISCONNECT;
    }
    else if (p_err_code->err_code_bit.meter_ic_err == 1)
    {
        return METER_CHIP_FAULT;
    }
    // else if (p_err_code->err_code_bit.ln_set_err == 1)
    // {

    // }
    else
    {
        return NO_FAULT;
    }
}


static uint8_t dev_staus(void)
{
	p_err_code_data p_err_code = get_err_code_data();
    pcharge_stat_t charge_sta = gt_charge_state();
	uint8_t ret = IDLE;

	if((p_err_code->err_code_byte & ~EXCLUDED_FAULTS_MASK) != 0) { //故障
		ret = FAULT;
		SegPrintf("status: fault\r\n"); 
	}
    else if(charge_sta->out_current_reason == 1 || charge_sta->low_voltage_reason == 1 || charge_sta->over_voltage_reason == 1){
        ret = FAULT;
		SegPrintf("status: fault\r\n");
    }
    else if (power_state.upgrading){
    	ret = MAINTENANCE;
		SegPrintf("status: maintenance\r\n"); 
    }
    else if(charge_sta->out_current_reason == 1 || charge_sta->low_voltage_reason == 1 || charge_sta->over_voltage_reason == 1){
        ret = FAULT;
		SegPrintf("status: fault\r\n");
    }
    else if (power_state.upgrading){
    	ret = MAINTENANCE;
		SegPrintf("status: maintenance\r\n"); 
    }
	else if((charge_data_info.dev_port_status == DEV_IDLE)) {
		ret = IDLE;
		SegPrintf("status: idle\r\n"); 
	}
	else if(charge_data_info.dev_port_status == DEV_CHARGE || charge_data_info.dev_port_status == DEV_START) {
		ret = CHARGING;
		SegPrintf("status: charging\r\n"); 
	}
    else if (charge_data_info.dev_port_status == DEV_PAUSE){
		ret = CHARGING_PAUSE;
		SegPrintf("status: pause\r\n"); 
    }
	else if(charge_data_info.dev_port_status == DEV_BOOK && gt_evs_ctrl.evs_event.event_start_type != 0) {
		ret = RESERVATION;
		SegPrintf("status: reservation\r\n"); 
	}
	return ret;
}

static uint8_t gun_staus(void)
{
	uint8_t ret = GUN_STATUS_GUNIDLE;

	if(gt_charge_manger.gun_sta == GUN_STATUS_GUNIDLE) {
		ret = GUN_STATUS_GUNIDLE;
		SegPrintf("gun: out\r\n"); 
	}
	else if(gt_charge_manger.gun_sta == GUN_STATUS_GUNIN) {
		ret = GUN_STATUS_GUNIN;
		SegPrintf("gun: in\r\n"); 
	}
	return ret;
}

/**  
*  @brief  --> 连接命令
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X01(void)
{
	uint8_t data[256]; 

	send_data_t *pSend_data = access_send_data();

	//初始化发送参数
	pSend_data->s_connect_info.version[0] = 0x01;       	//版本号
	pSend_data->s_connect_info.version[1] = 0x00;       
	pSend_data->s_connect_info.version[2] = 0x01;
	pSend_data->s_connect_info.crc_version = 0x02;      	//CRC版本号

	//构造发送数据
	data[0] = pSend_data->s_connect_info.version[0];
    data[1] = pSend_data->s_connect_info.version[1];
    data[2] = pSend_data->s_connect_info.version[2];
    data[3] = pSend_data->s_connect_info.crc_version;
    data[4] = SK_AES_128; //加密方式
    data[5] = 0x00; 	  //使用默认 PIN 码
    data[6] = 0x01;       //0 未知，1 交流充电桩，2 直流
    data[7] = 0x01;       //0 创维，1 能通，2 核达
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_CONNECT_CMD, 0, data, 8);
}

/**  
*  @brief  --> 加密申请命令
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X02(void)
{
	uint8_t data[256]; 
	send_data_t *pSend_data = access_send_data();
	rev_data_t *pRev_data = access_rev_data();

	//构造发送数据
	data[0] = pRev_data->r_encryption_info.sk_enc_type;  		//加密方式
	data[1] = 0;       										//秘钥方式(设备端默认0)
	memcpy(&data[2], pSend_data->s_encryption_info.sk_bt_key, 16);//秘钥
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_ENC_REQUEST_CMD, 0, data, 18);
}

/**  
*  @brief  --> 加密测试
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X03(void)
{
	uint8_t data[256]; 
	int ret;

	//构造发送数据
	data[0] = SK_AES_128; 
	data[1] = 'd';  		
	data[2] = 'e';  		
	data[3] = 'v';  
	data[4] = '_';  
	data[5] = 'e';  
	data[6] = 'n';  
	data[7] = 'c'; 
	data[8] = '_';  
	data[9] = 't';  
	data[10] = 'e';
	data[11] = 's';  
	data[12] = 't';
	ret = AES_add_pkcs7Padding(data, 13); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_ENC_TEST_CMD, 1, data, ret);
}

/**  
*  @brief  --> 解密校验
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X04(void)
{
	uint8_t data[256]; 
	int ret;

	//构造发送数据
	data[0] = SK_AES_128; 
	data[1] = appData.appDataBit.encryption_is_ok; 
	ret = AES_add_pkcs7Padding(data, 2); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_DEC_VERIFY_CMD, 1, data, ret);
}

/**  
*  @brief  --> 校验
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X05(void)
{
	uint8_t data[256]; 
	int ret;

	//构造发送数据
	data[0] = 0x00; //保留
	data[1] = appData.appDataBit.token_verif_is_ok; //校验
	ret = AES_add_pkcs7Padding(data, 2); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_TOREX_VERIFY_CMD, 1, data, ret);
}

/**  
*  @brief  --> 设备绑定、解绑
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X06(void)
{
	uint8_t data[256]; 
	int ret;
	
	// send_data_t *pSend_data = access_send_data();
	rev_data_t *pRev_data = access_rev_data();

	//构造发送数据
	data[0] = pRev_data->r_dev_bind.command_type;  			//绑定、解绑
	data[1] = 0x00;       									//默认执行成功
	ret = AES_add_pkcs7Padding(data, 2); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_DEV_BAND_CMD, 1, data, ret);
}

/**  
*  @brief  --> 设备信息
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X10(void)
{
	uint8_t data[256]; 
	uint16_t len = 0;
	uint16_t ret = 0;

	flash_dev_save_t *flash_dev_save = access_flash_dev_save();

	//构造发送数据
	memset(&data[1], 0, sizeof(data)-1);
	data[0] = 0; len+=1;//默认0
	//设备型号
	strcpy((char*)&data[1],"NAM:AC_CHARGE"); len+=strlen("NAM:AC_CHARGE"); 
	strcpy((char*)&data[len]," "); len+=strlen(" ");               //空格结束
	//桩编号
	strcpy((char*)&data[len],"SN:"); len+=strlen("SN:");
	memcpy(&data[len],gt_firmware_pile_para.pile_num,14); len+=14; 
	strcpy((char*)&data[len]," "); len+=strlen(" ");               //空格结束
	//客户的序列号
	strcpy((char*)&data[len],"CSN:"); len+=strlen("CSN:");
	strcpy((char*)&data[len]," "); len+=strlen(" ");               //空格结束
	//MAC
	strcpy((char*)&data[len],"MAC:"); len+=strlen("MAC:");
	memcpy(&data[len],blue_info_data.slave_device.local_mac_addr,6); len+=6; 
	strcpy((char*)&data[len]," "); len+=strlen(" ");               //空格结束
	//HW
	strcpy((char*)&data[len],"HW:"); len+=strlen("HW:");
	strcpy((char*)&data[len],"v2.2"); len+=strlen("v2.2");
	strcpy((char*)&data[len]," "); len+=strlen(" ");               //空格结束
	//HW
	strcpy((char*)&data[len],"HW:"); len+=strlen("HW:");
	strcpy((char*)&data[len],"v2.2"); len+=strlen("v2.2");
	strcpy((char*)&data[len]," "); len+=strlen(" ");               //空格结束
	//SF
	strcpy((char*)&data[len],"SF:"); len+=strlen("SF:");
	strcpy((char*)&data[len],"v1.1.0"); len+=strlen("v1.1.0");
	strcpy((char*)&data[len]," "); len+=strlen(" ");               //空格结束
	//SVN
	strcpy((char*)&data[len],"SVN:"); len+=strlen("SVN:");
	strcpy((char*)&data[len]," "); len+=strlen(" ");               //空格结束
	//BUT
	strcpy((char*)&data[len],"BUT:"); len+=strlen("BUT:");
	strcpy((char*)&data[len]," "); len+=strlen(" ");               //空格结束
	//KEY
	if(flash_dev_save->bind == 1) { //绑定给空
		strcpy((char*)&data[len],"KEY:"); len+=strlen("KEY:");
		strcpy((char*)&data[len]," "); len+=strlen(" ");               //空格结束
	}
	else { //没有绑定就是桩的token
		strcpy((char*)&data[len],"KEY:66006166364967"); len+=strlen("KEY:66006166364967");
		// strcpy((char*)&data[len],"KEY:41007419623532"); len+=strlen("KEY:41007419623532");

		strcpy((char*)&data[len]," "); len+=strlen(" ");               //空格结束
	}
	//BA
	strcpy((char*)&data[len],"BA:"); len+=strlen("BA:");
	if(flash_dev_save->bind == 1) { //绑定给1
		strcpy((char*)&data[len],"1"); len+=strlen("1");
	}
	else { //没有绑定就是0
		strcpy((char*)&data[len],"0"); len+=strlen("0");
	}
	strcpy((char*)&data[len]," "); len+=strlen(" ");       //空格结束
	data[len] = '\0'; 

	ret = AES_add_pkcs7Padding(data, len); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_GET_DEV_INFO, 1, data, ret);
}


/**  
*  @brief  --> 查询工作信息
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X13(void)
{
	uint8_t data[256]; 
	uint16_t ret = 0;
	uint16_t i = 0;

	p_collect_value p = get_collect_value();
	send_data_t *pSend_data = access_send_data();

	//初始化发送参数
	pSend_data->dev_work_info.check_type = 0;  //默认是0
	pSend_data->dev_work_info.cap.dev_type = 0; //0是交流桩
	pSend_data->dev_work_info.cap.gun_num = 1;  //gun_num 枪的数量（1-2）
	pSend_data->dev_work_info.cap.max_pwr = 7000; //最大功率 （默认7KW） 
	pSend_data->dev_work_info.cap.max_cur = 32;   //最大电流 （默认32A）
	pSend_data->dev_work_info.cap.max_volt = 264; // 最大工作电压 （默认264V）
	pSend_data->dev_work_info.cap.norm_num = 6;   // 1种组合 （最小1 最大6）
	pSend_data->dev_work_info.cap.vc[0].volt = 220; //支持的充电电压1 （默认220V）
	pSend_data->dev_work_info.cap.vc[0].cur = 32;   //支持的充电电流1 （默认32A）
	pSend_data->dev_work_info.cap.vc[1].volt = 0; 
	pSend_data->dev_work_info.cap.vc[1].cur = 0;   
	pSend_data->dev_work_info.cap.vc[2].volt = 0; 
	pSend_data->dev_work_info.cap.vc[2].cur = 0;  
	pSend_data->dev_work_info.cap.vc[3].volt = 0; 
	pSend_data->dev_work_info.cap.vc[3].cur = 0;  
	pSend_data->dev_work_info.cap.vc[4].volt = 0; 
	pSend_data->dev_work_info.cap.vc[4].cur = 0;  
	pSend_data->dev_work_info.cap.vc[5].volt = 0; 
	pSend_data->dev_work_info.cap.vc[5].cur = 0;  
	// if(p_err_code->err_code_bit.pe_err) {
	// 	pSend_data->dev_work_info.pet_dct = 0; //断开
	// } else {
	// 	pSend_data->dev_work_info.pet_dct = 1; //接地
	// }
	pSend_data->dev_work_info.pet_dct = 1; //接地

	pSend_data->dev_work_info.temp[0] = 50; //L/L1温度  -50 的偏移
	pSend_data->dev_work_info.temp[1] = 50; //N温度
	pSend_data->dev_work_info.temp[2] = 50; //L2温度
	pSend_data->dev_work_info.temp[3] = 50; //L3温度
	pSend_data->dev_work_info.is_enable_re_inser = 0; //是否开启上次充电结束后，需要重新插枪  默认不开启
	pSend_data->dev_work_info.bt_status = 1; //蓝牙连接
	pSend_data->dev_work_info.disp_status = err_code(); //面板 LED 灯状态和错误码
	pSend_data->dev_work_info.hw_check_cap =	SK_CTL_EM_STOP_CHECK_ENABLE |   //硬件检测功能
        									SK_CTL_CP_CHECK_ENABLE |
        									SK_CTL_DIODE_CHECK_ENABLE |
       										SK_CTL_PE_CHECK_ENABLE |
        									SK_CTL_SHORT_CUT_CHECK_ENABLE |
        									SK_CTL_RELAY_STICKING_CHECK_ENABLE |
       		 								SK_CTL_RELAY_CTL_CHECK_ENABLE |
        									SK_CTL_TEMP_CHECK_ENABLE |
        									SK_CTL_BL_CHECK_ENABLE;

										//当前桩支持的所有启动方式 
	pSend_data->dev_work_info.pile_start_cap = SK_CH_PILE_SUP_BY_CARD |    //支持刷卡启动
											 SK_CH_PILE_SUP_BY_BT_CMD |  //支持蓝牙命令启动
											 SK_CH_PILE_SUP_BY_APP |     //APP扫码
											 SK_CH_PILE_SUP_BY_INPUT|    //支持即插即充
											 SK_CH_PILE_SUP_BY_BLE;      //支持蓝牙PIN启动
	pSend_data->dev_work_info.reverse = 0; 		  //保留字段
	pSend_data->dev_work_info.disc.enable_stop = 0; //是否断连停充
	pSend_data->dev_work_info.disc.timeout = 5;     //断连停充超时时间5分钟
	//枪1
	pSend_data->dev_work_info.gun[0].cp_volt = p->cp_value / 100;   //p->cp_value值为11948
	SegPrintf("cp: %dV\r\n",pSend_data->dev_work_info.gun[0].cp_volt); 
	//SegPrintf("cp: %.1fv\r\n",(float)pSend_data->dev_work_info.gun[0].cp_volt / 10.0); 	
	pSend_data->dev_work_info.gun[0].cc_volt = 0;	 //CC电压
	pSend_data->dev_work_info.gun[0].gun_re_inser = 1; //1：重新插入，0 未重新插拔
	pSend_data->dev_work_info.gun[0].start_type = SK_CH_PILE_SUP_BY_CARD |    //支持刷卡启动
												SK_CH_PILE_SUP_BY_BT_CMD |  //支持蓝牙命令启动
												SK_CH_PILE_SUP_BY_APP |     //APP扫码
												SK_CH_PILE_SUP_BY_INPUT|    //支持即插即充
												SK_CH_PILE_SUP_BY_BLE;      //支持蓝牙PIN启动
	pSend_data->dev_work_info.gun[0].car_status = 1; //车辆	
	pSend_data->dev_work_info.gun[0].charge_cap = SK_CH_PILE_SUP_BY_CARD |    //支持刷卡启动
												SK_CH_PILE_SUP_BY_BT_CMD |  //支持蓝牙命令启动
												SK_CH_PILE_SUP_BY_APP |     //APP扫码
												SK_CH_PILE_SUP_BY_INPUT|    //支持即插即充
												SK_CH_PILE_SUP_BY_BLE;      //支持蓝牙PIN启动
	//Gun_info 1 枪信息
	pSend_data->dev_work_info.gun[0].gun.status = dev_staus(); 
	pSend_data->dev_work_info.gun[0].gun.gun_in_home = 1; //枪归位
	pSend_data->dev_work_info.gun[0].gun.gun_insert = gun_staus(); //插枪状态
	pSend_data->dev_work_info.gun[0].gun.out_volt = get_curr_voltage();           // 输出电压,小数点后一位,待机置0
	pSend_data->dev_work_info.gun[0].gun.out_cur = get_curr_current();           // 输出电流,小数点后一位,待机置0
	pSend_data->dev_work_info.gun[0].gun.gun_tem = get_charge_gun_temp() - 50; // 枪线温度
	memset(pSend_data->dev_work_info.gun[0].gun.gun_sn, 0, sizeof(pSend_data->dev_work_info.gun[0].gun.gun_sn)); //枪线序列号
	pSend_data->dev_work_info.gun[0].gun.sos = 0; //待机置零标志
	pSend_data->dev_work_info.gun[0].gun.bat_maxtem = 0; //电池组最高温度
	pSend_data->dev_work_info.gun[0].gun.total_char_time = get_charge_time();     // 累计充电时间;
	pSend_data->dev_work_info.gun[0].gun.remain_char_time = 0; //剩余充电时间
	if(charge_data_info.dev_port_status == DEV_CHARGE) {
		pSend_data->dev_work_info.gun[0].gun.char_consum = (uint32_t)((exitflash_para.cnt_energy * 10000) - charge_data_info.start_power);     
	}
	else {
		pSend_data->dev_work_info.gun[0].gun.char_consum =0;
	}        
	SegPrintf("energy: %u\r\n",pSend_data->dev_work_info.gun[0].gun.char_consum); 
	pSend_data->dev_work_info.gun[0].gun.lost_consum = (uint32_t)((exitflash_para.cnt_energy * 10000)) - charge_data_info.start_power;           // 充电度数，待机置零
	pSend_data->dev_work_info.gun[0].gun.paid_amount = get_charge_amount();       //已充金额
	SegPrintf("amount : %u\r\n",pSend_data->dev_work_info.gun[0].gun.paid_amount); 
	pSend_data->dev_work_info.gun[0].gun.hard_error = 0; //硬件故障码

	//构造发送数据
	data[i] = pSend_data->dev_work_info.check_type; i+=1;
	memcpy(&data[i], &pSend_data->dev_work_info.cap, sizeof(sk_charge_dev_cap_t)); i+=sizeof(sk_charge_dev_cap_t); //33
	data[i] = pSend_data->dev_work_info.pet_dct; i+=1;							
	data[i] = pSend_data->dev_work_info.temp[0]; i+=1;
	data[i] = pSend_data->dev_work_info.temp[1]; i+=1;					
	data[i] = pSend_data->dev_work_info.temp[2]; i+=1;					
	data[i] = pSend_data->dev_work_info.temp[3]; i+=1;			
	data[i] = pSend_data->dev_work_info.is_enable_re_inser; i+=1;					
	data[i] = pSend_data->dev_work_info.bt_status; i+=1;
	memcpy(&data[i], (void*)&pSend_data->dev_work_info.disp_status, 2); i+=2;
	memcpy(&data[i], (void*)&pSend_data->dev_work_info.hw_check_cap, 2); i+=2;
	memcpy(&data[i], (void*)&pSend_data->dev_work_info.pile_start_cap, 2); i+=2;
	memcpy(&data[i], (void*)&pSend_data->dev_work_info.reverse, 2); i+=2;
	memcpy(&data[i], &pSend_data->dev_work_info.disc, sizeof(sk_charge_disconnect_info_t)); i+=sizeof(sk_charge_disconnect_info_t);
	memcpy(&data[i], &pSend_data->dev_work_info.gun[0], sizeof(sk_bt_gun_info_t)); i+=sizeof(sk_bt_gun_info_t);
	// memcpy(&data[i], &pSend_data->dev_work_info.gun[1], sizeof(sk_bt_gun_info_t)); i+=sizeof(sk_bt_gun_info_t);

	//i当前就是长度
	//SegPrintf("len: %d\r\n",i); 
	ret = AES_add_pkcs7Padding(data, i); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_GET_WORK_INFO, 1, data, ret);
}

/**  
*  @brief  --> 查询订单
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X16(void)
{
	uint8_t data[256]; 
	uint16_t ret = 0;
	uint16_t i =0;
	uint8_t gun = 1;
	uint8_t pile_num[7];
	uint8_t is_data;

	send_data_t *pSend_data = access_send_data();
	rev_data_t *pRev_data = access_rev_data();
	
	//初始化发送参数
	if(pRev_data->r_inquiry_order.type != 0x03) {  //类型不是"只查未上传"
		return;
	}
	is_data =0;
	PACK_DATA_0X3D *porder = get_add_order_data();
	//有保存订单信息且非充电状态
	if((porder->write_flag == 0x5a5a) && (charge_data_info.dev_port_status != DEV_CHARGE))
	{
		add_updata_order_data();
		pSend_data->s_inquiry_order.total_list = 0X01; //订单数量1
		pSend_data->s_inquiry_order.now_list = 0X01;
		pSend_data->s_inquiry_order.gunnum = 0x01;
		pSend_data->s_inquiry_order.status = 0x00;  //未上传
		is_data = 1;
		SegPrintf("order send\r\n");  
	}
	else { //无订单
		pSend_data->s_inquiry_order.total_list = 0X00; //无订单
		pSend_data->s_inquiry_order.now_list = 0X00;
		pSend_data->s_inquiry_order.gunnum = 0x01;
		pSend_data->s_inquiry_order.status = 0x01;  //已上传
		is_data = 0;
		SegPrintf("no order send\r\n");  
	}

	if(is_data == 1) {
		if(get_order_number()) { //生成离线订单
			set_order_number(0); //重置
			compress_piling_number((uint8_t*)gt_firmware_pile_para.pile_num, pile_num);
			memcpy(pSend_data->s_inquiry_order.trade.head.trade_sn, pile_num, 7);
			memcpy(pSend_data->s_inquiry_order.trade.head.trade_sn+7, &gun, 1);
			memcpy(pSend_data->s_inquiry_order.trade.head.trade_sn+8, charge_data_info.current_time, 6);
			memcpy(pSend_data->s_inquiry_order.trade.head.trade_sn+14, &number, 2);number++;
			SegPrintf("sn: "); 
			for (i = 0; i < 16; i++) {
				SegPrintf("%02x ",pSend_data->s_inquiry_order.trade.head.trade_sn[i]); 
			}
			SegPrintf("\r\n"); 
		}

		//桩号
		memcpy(pSend_data->s_inquiry_order.trade.head.pile_sn, pile_num, 7);
		//枪号
		pSend_data->s_inquiry_order.trade.head.gun_no = gun;

		memcpy(pSend_data->s_inquiry_order.trade.start_time, order_data.start_time, 7); 		//开始时间
		// SegPrintf("%02d-%02d-%02d %02d:%02d:%02d\n",
		// 	pSend_data->s_inquiry_order.trade.start_time[6],  // 年
		// 	pSend_data->s_inquiry_order.trade.start_time[5],  // 月
		// 	pSend_data->s_inquiry_order.trade.start_time[4],  // 日
		// 	pSend_data->s_inquiry_order.trade.start_time[3],  // 时
		// 	pSend_data->s_inquiry_order.trade.start_time[2],  // 分
		// 	(pSend_data->s_inquiry_order.trade.start_time[1] << 8) | pSend_data->s_inquiry_order.trade.start_time[0]  // 秒
		// );
		memcpy(pSend_data->s_inquiry_order.trade.stop_time, order_data.end_time, 7);   
		// SegPrintf("%02d-%02d-%02d %02d:%02d:%02d\n",
		// 	pSend_data->s_inquiry_order.trade.stop_time[6],  // 年
		// 	pSend_data->s_inquiry_order.trade.stop_time[5],  // 月
		// 	pSend_data->s_inquiry_order.trade.stop_time[4],  // 日
		// 	pSend_data->s_inquiry_order.trade.stop_time[3],  // 时
		// 	pSend_data->s_inquiry_order.trade.stop_time[2],  // 分
		// 	(pSend_data->s_inquiry_order.trade.stop_time[1] << 8) | pSend_data->s_inquiry_order.trade.stop_time[0]  // 秒
		// ); 		
		memcpy(pSend_data->s_inquiry_order.trade.meter_num, order_data.meter_num, 6);   		
		memcpy(pSend_data->s_inquiry_order.trade.meter_cipher, order_data.meter_key, 34);     
		pSend_data->s_inquiry_order.trade.meter_pro_ver = order_data.meter_protol[1]<< 8 | order_data.meter_protol[0]; //电表协议版本号
		pSend_data->s_inquiry_order.trade.enc_type = order_data.key_type; //加密方式
		
		pSend_data->s_inquiry_order.trade.top_price = order_data.peroid_rate_data[0].rate_cell_price;
		pSend_data->s_inquiry_order.trade.top_pwr = order_data.peroid_rate_data[0].rate_ele;
		pSend_data->s_inquiry_order.trade.loss_tip_pwr = order_data.peroid_rate_data[0].loss_ele;
		pSend_data->s_inquiry_order.trade.tip_amount = order_data.peroid_rate_data[0].rate_price;
		
		pSend_data->s_inquiry_order.trade.peak_price = order_data.peroid_rate_data[1].rate_cell_price;
		pSend_data->s_inquiry_order.trade.peak_pwr = order_data.peroid_rate_data[1].rate_ele;
		pSend_data->s_inquiry_order.trade.loss_peak_pwr = order_data.peroid_rate_data[1].loss_ele;
		pSend_data->s_inquiry_order.trade.peak_amount = order_data.peroid_rate_data[1].rate_price;
		
		pSend_data->s_inquiry_order.trade.flat_price = order_data.peroid_rate_data[2].rate_cell_price;
		pSend_data->s_inquiry_order.trade.flat_pwr = order_data.peroid_rate_data[2].rate_ele;
		pSend_data->s_inquiry_order.trade.loss_flat_pwr = order_data.peroid_rate_data[2].loss_ele;
		pSend_data->s_inquiry_order.trade.flat_amount = order_data.peroid_rate_data[2].rate_price;
		
		pSend_data->s_inquiry_order.trade.valley_price = order_data.peroid_rate_data[3].rate_cell_price;
		pSend_data->s_inquiry_order.trade.valley_pwr = order_data.peroid_rate_data[3].rate_ele;
		pSend_data->s_inquiry_order.trade.loss_valley_pwr = order_data.peroid_rate_data[3].loss_ele;
		pSend_data->s_inquiry_order.trade.valley_amount = order_data.peroid_rate_data[3].rate_price;
		
		memcpy(pSend_data->s_inquiry_order.trade.total_meter_start, (void*)order_data.meter_start_value, 5);
		SegPrintf("start_value: %llu\r\n", charge_data_info.start_power); 
		
		uint64_t end_power = (uint64_t)(exitflash_para.cnt_energy * 10000);
		SegPrintf("end_power: %llu\r\n", end_power); 
		memcpy(pSend_data->s_inquiry_order.trade.total_meter_stop, (void*)&end_power, 5);

		uint32_t charge_energy = end_power - charge_data_info.start_power;
		SegPrintf("charge_energy: %u\r\n",charge_energy ); 
		pSend_data->s_inquiry_order.trade.total_pwr = charge_energy;

		memcpy((void*)pSend_data->s_inquiry_order.trade.loss_total_pwr, (void*)order_data.loss_total_energy, 4);
		memcpy((void*)pSend_data->s_inquiry_order.trade.consum_amount, (void*)order_data.consumption, 4);
		memcpy((void*)pSend_data->s_inquiry_order.trade.vin_code, (void*)order_data.vin, 17);
		pSend_data->s_inquiry_order.trade.trade_flag = order_data.trade_flag;
		memcpy((void*)pSend_data->s_inquiry_order.trade.trade_date, (void*)order_data.trade_data, 7);
		pSend_data->s_inquiry_order.trade.stop_reason = order_data.stop_reason;
		memcpy((void*)pSend_data->s_inquiry_order.trade.phy_card_no, (void*)order_data.phy_cardid, 8);
	}

	//构造发送数据
	i =0;
	data[0] = pRev_data->r_inquiry_order.type;i+=1;  		   //查询类型
	data[1] = pSend_data->s_inquiry_order.total_list; i+=1;    //总条数
	data[2] = pSend_data->s_inquiry_order.now_list; i+=1;
	data[3] = pSend_data->s_inquiry_order.gunnum; i+=1;
	data[4] = pSend_data->s_inquiry_order.status; i+=1;
	if(is_data == 1) {
		memcpy(&data[5], &pSend_data->s_inquiry_order.trade, sizeof(sk_charge_trade_record_t)); i+=sizeof(sk_charge_trade_record_t);
	}
	
	ret = AES_add_pkcs7Padding(data, i); //填充后的长度
	// SegPrintf("ret: %d\r\n",ret); 
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_GET_TRAIDE_INFO, 1, data, ret);
}



/**  
*  @brief  --> 获取充电桩系统配置
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X19(void)
{
	uint8_t data[256]; 
	uint16_t ret = 0;
	uint16_t i =0;
	
	send_data_t *pSend_data = access_send_data();

	//初始化发送参数
	pSend_data->s_get_system_set.gunnum = 0x00;    //单枪固定位0
	pSend_data->s_get_system_set.pile_type = 2; //0 未设置。1 商用，2 家用
	pSend_data->s_get_system_set.pile_Power = 70;  //7KW
	pSend_data->s_get_system_set.module_type = 1;  //1:ECM600（移远模组）
	pSend_data->s_get_system_set.start_type =   SK_CH_PILE_SUP_BY_CARD |    //支持刷卡启动
											  SK_CH_PILE_SUP_BY_BLE |     //支持蓝牙PIN启动
											  SK_CH_PILE_SUP_BY_BT_CMD |  //支持蓝牙命令启动
											  SK_CH_PILE_SUP_BY_APP |     //APP扫码
											  SK_CH_PILE_SUP_BY_INPUT;    //支持即插即充
											  
	// pSend_data->s_get_system_set.current_start_type = pSend_data->s_get_system_set.current_start_type |
	// 												SK_CH_PILE_SUP_BY_BT_CMD |  //支持蓝牙命令启动										
	// 												SK_CH_PILE_SUP_BY_APP;      //APP扫码

	pSend_data->s_get_system_set.hardware_detection = SK_CTL_EM_STOP_CHECK_ENABLE |  // 急停开关检测
													SK_CTL_CP_CHECK_ENABLE |       // CP电压检测
													SK_CTL_DIODE_CHECK_ENABLE |    // 二极管检测
													SK_CTL_PE_CHECK_ENABLE |       // 接地检测
													SK_CTL_SHORT_CUT_CHECK_ENABLE | // 输出短路检测
													SK_CTL_RELAY_STICKING_CHECK_ENABLE | // 继电器粘连检测
													SK_CTL_RELAY_CTL_CHECK_ENABLE |   // 继电器闭合检测
													SK_CTL_TEMP_CHECK_ENABLE |    // 温度检测
													SK_CTL_BL_CHECK_ENABLE;       // 计量芯片检测
	// pSend_data->s_get_system_set.current_hardware_detection = SK_CTL_EM_STOP_CHECK_ENABLE |  // 急停开关检测
	// 														SK_CTL_CP_CHECK_ENABLE |       // CP电压检测
	// 														SK_CTL_DIODE_CHECK_ENABLE |    // 二极管检测
	// 														SK_CTL_PE_CHECK_ENABLE |       // 接地检测
	// 														SK_CTL_SHORT_CUT_CHECK_ENABLE | // 输出短路检测
	// 														SK_CTL_RELAY_STICKING_CHECK_ENABLE | // 继电器粘连检测
	// 														SK_CTL_RELAY_CTL_CHECK_ENABLE |   // 继电器闭合检测
	// 														SK_CTL_TEMP_CHECK_ENABLE |    // 温度检测
	// 														SK_CTL_BL_CHECK_ENABLE;       // 计量芯片检测
	pSend_data->s_get_system_set.Hardware_features = SK_HW_SUP_4G_MODULE | // 支持4G模块
												   SK_HW_SUP_BLUETOOTH | // 支持蓝牙
												   SK_HW_SUP_CARD;       // 支持刷卡
	pSend_data->s_get_system_set.current_hardware_features = SK_HW_SUP_4G_MODULE | // 支持4G模块
												  		   SK_HW_SUP_BLUETOOTH | // 支持蓝牙
												           SK_HW_SUP_CARD;       // 支持刷卡 
	pSend_data->s_get_system_set.restart_needed_exception = 0x00; //不需要
	// pSend_data->s_get_system_set.compatibility_start_mode = 0; 
	pSend_data->s_get_system_set.delayed_start_time = 0; 

	pSend_data->s_get_system_set.network_unconnect_charging_stop = 0; 
	pSend_data->s_get_system_set.network_unconnect_timeout = 0; 
	/******************** 不支持 ************************/
	pSend_data->s_get_system_set.relay_stop_charging_tempe = 0; 
	pSend_data->s_get_system_set.relay_half_power_tempe = 0; 
	pSend_data->s_get_system_set.relay_full_power_tempe = 0; 
	pSend_data->s_get_system_set.gun_stop_charging_tempe = 0; 
	pSend_data->s_get_system_set.gun_half_power_tempe = 0; 
	pSend_data->s_get_system_set.gun_full_power_tempe = 0; 
	pSend_data->s_get_system_set.gun_maxstoptempe = 0; 
	pSend_data->s_get_system_set.gun_maxstoptempe = 0; 
	pSend_data->s_get_system_set.cp_positive_voltage_range = 0; 
	pSend_data->s_get_system_set.cp_negative_voltage_range = 0; 
	pSend_data->s_get_system_set.ble_use_password = 0; 
	/*******************************************************/
	pSend_data->s_get_system_set.bound_cards_num = 0; 
	pSend_data->s_get_system_set.VIN_codes_num = 0; 
	pSend_data->s_get_system_set.card_number_length = 0; 
	memset(pSend_data->s_get_system_set.card1, 0, 8);
	memset(pSend_data->s_get_system_set.card2, 0, 8);
	memset(pSend_data->s_get_system_set.card3, 0, 8);
	memset(pSend_data->s_get_system_set.card4, 0, 8);
	memset(pSend_data->s_get_system_set.VIN1, 0, 17);
	memset(pSend_data->s_get_system_set.VIN2, 0, 17);
	memset(pSend_data->s_get_system_set.VIN3, 0, 17);
	memset(pSend_data->s_get_system_set.VIN4, 0, 17);
	memset(pSend_data->s_get_system_set.VIN5, 0, 17);

	//构造发送数据
	data[i] = 0x00; i+=1; //0 读取全部
	data[i] = pSend_data->s_get_system_set.gunnum; i+=1;
	data[i] = pSend_data->s_get_system_set.pile_type; i+=1;
	memcpy(&data[i],(void*)&pSend_data->s_get_system_set.pile_Power,2);i+=2;
	data[i] = pSend_data->s_get_system_set.module_type; i+=1;
	memcpy(&data[i],(void*)&pSend_data->s_get_system_set.start_type,2);i+=2;
	//print_word_binary(pSend_data->s_get_system_set.start_type);
	memcpy(&data[i],(void*)&pSend_data->s_get_system_set.current_start_type,2);i+=2;
	print_word_binary(pSend_data->s_get_system_set.current_start_type);
	memcpy(&data[i],(void*)&pSend_data->s_get_system_set.hardware_detection,2);i+=2;
	memcpy(&data[i],(void*)&pSend_data->s_get_system_set.current_hardware_detection,2);i+=2;
	data[i] = pSend_data->s_get_system_set.Hardware_features; i+=1;
	data[i] = pSend_data->s_get_system_set.current_hardware_features; i+=1;
	data[i] = pSend_data->s_get_system_set.restart_needed_exception; i+=1;
	data[i] = pSend_data->s_get_system_set.connect_type; i+=1;
	data[i] = pSend_data->s_get_system_set.max_current_set; i+=1;
	data[i] = pSend_data->s_get_system_set.compatibility_start_mode; i+=1;
	memcpy(&data[i],(void*)&pSend_data->s_get_system_set.delayed_start_time,2);i+=2;
	data[i] = pSend_data->s_get_system_set.timed_effective_method; i+=1;
	memcpy(&data[i], pSend_data->s_get_system_set.time_start_time, 7);i+=7;
	memcpy(&data[i], pSend_data->s_get_system_set.time_stop_time, 7);i+=7;
	data[i] = pSend_data->s_get_system_set.network_unconnect_charging_stop; i+=1;
	memcpy(&data[i],(void*)&pSend_data->s_get_system_set.network_unconnect_timeout,2);i+=2;
	data[i] = pSend_data->s_get_system_set.relay_stop_charging_tempe; i+=1;
	data[i] = pSend_data->s_get_system_set.relay_half_power_tempe; i+=1;
	data[i] = pSend_data->s_get_system_set.relay_full_power_tempe; i+=1;
	data[i] = pSend_data->s_get_system_set.gun_stop_charging_tempe = 60; i+=1;
	data[i] = pSend_data->s_get_system_set.gun_half_power_tempe = 60; i+=1;
	data[i] = pSend_data->s_get_system_set.gun_full_power_tempe = 60; i+=1;
	data[i] = pSend_data->s_get_system_set.gun_maxstoptempe; i+=1;
	data[i] = pSend_data->s_get_system_set.gun_maxstoptempe; i+=1;
	data[i] = pSend_data->s_get_system_set.cp_positive_voltage_range; i+=1;
	data[i] = pSend_data->s_get_system_set.cp_negative_voltage_range; i+=1;
	data[i] = pSend_data->s_get_system_set.ble_use_password; i+=1;
	data[i] = pSend_data->s_get_system_set.bound_cards_num; i+=1;
	data[i] = pSend_data->s_get_system_set.VIN_codes_num; i+=1;
	data[i] = pSend_data->s_get_system_set.card_number_length; i+=1;

	ret = AES_add_pkcs7Padding(data, i); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_GET_SYS_SETTING, 1, data, ret);
}

/**  
*  @brief  --> 设置时间
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X42(void)
{
	uint8_t data[256]; 
	uint16_t ret = 0;

	rev_data_t *pRev_data = access_rev_data();

	data[0] = pRev_data->r_set_systime.sk_bt_set_time_type;
	data[1] = 0;  //执行成功
	ret = AES_add_pkcs7Padding(data, 2); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_SET_TIME_INFO, 1, data, ret);
}

/**  
*  @brief  --> 充电相关命令
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X44(void)
{
	uint8_t data[256]; 
	uint16_t ret = 0;

	send_data_t *pSend_data = access_send_data();
	rev_data_t *pRev_data = access_rev_data();

	data[0] = pRev_data->r_charge_setting.charge_type;
	data[1] = pSend_data->s_charge_setting.status;  //执行状态
	SegPrintf("result: %d\r\n",pSend_data->s_charge_setting.status);  
	ret = AES_add_pkcs7Padding(data, 2); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_SET_CHAR_CMD, 1, data, ret);
}

/**  
*  @brief  --> 充电相关命令
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X45(void)
{
	uint8_t data[256]; 
	uint16_t ret = 0;

	rev_data_t *pRev_data = access_rev_data();
	
	data[0] = pRev_data->r_set_trade_info.type;
	data[1] = 0;  //执行成功
	ret = AES_add_pkcs7Padding(data, 2); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_SET_TRAIDE_INFO, 1, data, ret);
}

/**  
*  @brief  --> 充电桩系统设置
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X48(void)
{
	uint8_t data[256]; 
	uint16_t ret = 0;

	data[0] = 0; //预留
	data[1] = 0;  //执行成功
	ret = AES_add_pkcs7Padding(data, 2); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_SETS_SETTING, 1, data, ret);
}

/**  
*  @brief  --> 恢复出厂设置
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X49(void)
{
	uint8_t data[256]; 
	uint16_t ret = 0;

	rev_data_t *pRev_data = access_rev_data();
	
	data[0] = pRev_data->r_factory_reset.reset_type; //重置类型
	data[1] = 0;  //执行成功
	ret = AES_add_pkcs7Padding(data, 2); //填充后的长度
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_DEV_REST, 1, data, ret);
}


/**  
*  @brief  --> 权限回复
*  @param  --> 无
*  @return --> 无           
*/
void charger_to_blue_0X07(uint8_t cmd)
{
	uint8_t data[256]; 

	//构造发送数据
	data[0] = cmd;
    data[1] = 0x00;
    data[2] = 0x00;
    data[3] = 0x00;
    data[4] = 0x00; 
    data[5] = 0x00; 	  
    data[6] = 0x00;       
    data[7] = 0x00;     
	data[7] = 0x00;    
	ble_pack_data_send(blue_info_data.slave_device.remote_mac_addr, SK_BT_PERMISSION_CMD, 0, data, 9);
}
