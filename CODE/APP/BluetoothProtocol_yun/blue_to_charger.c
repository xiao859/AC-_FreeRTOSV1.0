/*******************************************************************************
*文件名     : blue_to_charger.c
*作用       : 桩端接受app
*/
#include "blue_to_charger.h"
#include "charger_to_server.h"
#include <string.h>
#include "Log.h"
#include "charger_to_blue.h"
#include "charger_data_struct.h"
#include "driver_intflash.h"
#include "blue_common.h"
#include "AES_Encrypt.h"
#include "driver_extflash.h"
#include "EVSFunctionAPP.h"
#include "LEDFunctionAPP.h"
#include "BlueFunctionAPP.h"

appData_t appData;

//token的key、iv
static uint8_t blue_token_key[16];
static uint8_t blue_token_iv[16];
static uint8_t blue_token[32];

static uint8_t order_number_exists = 0;
static uint8_t ble_set_pin = 0;

void set_order_number(uint8_t sn) {
    order_number_exists = sn;
}
uint8_t get_order_number(void) {
    return order_number_exists;
}
uint8_t get_ble_set_pin(void) {
    return ble_set_pin;
}
void set_ble_set_pin(uint8_t pin) {
    ble_set_pin = pin;
}

static uint16_t merge_two_char_bytes(char high_char, char low_char) {
    // 将字符转换为对应的数值
    uint8_t high_byte = high_char - '0';
    uint8_t low_byte = low_char - '0';

    // 将高字节左移8位，然后与低字节进行按位或操作，合并成16位数值
    return ((uint16_t)high_byte << 4) | low_byte;
}


//函数申明
PACK_DATA_0X3D *get_order_data(void);

/**  
*  @brief  --> 连接命令
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X01(sk_bt_packet_t *packet)
{
	LOG_PRINT(0, "INFO", "********** device connect **********\r\n");
	rev_data_t *pRev_data = access_rev_data();
	
    pRev_data->r_connect_info.version[0] = packet->buf[0];  //版本号
	pRev_data->r_connect_info.version[1] = packet->buf[1];
	pRev_data->r_connect_info.version[2] = packet->buf[2];
	pRev_data->r_connect_info.crc_version = packet->buf[3]; //CRC版本
	pRev_data->r_connect_info.sk_enc_type = (sk_enc_type_t)packet->buf[4]; //加密方式
	pRev_data->r_connect_info.app_type = packet->buf[5];    //APP类型
}

/**  
*  @brief  --> 加密申请命令
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X02(sk_bt_packet_t *packet)
{
	LOG_PRINT(0, "INFO", "********** Encryption request **********\r\n");
	uint8_t *pBlue_iv = access_blue_iv();
	uint8_t *pBlue_key = access_blue_key();
	rev_data_t *pRev_data = access_rev_data();

    pRev_data->r_encryption_info.sk_enc_type = (sk_enc_type_t)packet->buf[0];  	  //加密方式
	pRev_data->r_encryption_info.sk_bt_key_type = (sk_bt_key_type_t)packet->buf[1]; //秘钥方式
	if(pRev_data->r_encryption_info.sk_bt_key_type == 0) //默认
	{
		memcpy(pRev_data->r_encryption_info.sk_bt_key, &packet->buf[2], 16);            //秘钥16字节
	}
	else if(pRev_data->r_encryption_info.sk_bt_key_type == 1)
	{
		for(int i=0; i<16 ;i++) //基数 
		{
			if (i % 2 == 0) {   //0,2,4,6,8,10,12,14
				pBlue_key[i] = packet->buf[2+i];
				pBlue_iv[i] = packet->buf[2+i];
			} 
		}
	}
	else if(pRev_data->r_encryption_info.sk_bt_key_type == 2)
	{
		for(int i=0; i<16 ;i++) //偶数
		{
			if (i % 2 != 0) { 
				pBlue_key[i] = packet->buf[2+i];
				pBlue_iv[i] = packet->buf[2+i];
			} 
		}
	}
    LOG_PRINT_HEX(0, "KEY", pBlue_key, 16);
    LOG_PRINT_HEX(0, "IV", pBlue_iv, 16);
}

/**  
*  @brief  --> 加密测试
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X03(sk_bt_packet_t *packet)
{
	rev_data_t *pRev_data = access_rev_data();

	memset(pRev_data->r_encryption_test.test_data, 0, 13);
	memcpy(pRev_data->r_encryption_test.test_data, &packet->buf[1], 12);  //获取解密数据
	if(strstr((const char*)pRev_data->r_encryption_test.test_data, (const char*)"app_enc_test") != NULL) //解密成功 
	{
		appData.appDataBit.encryption_is_ok = 0;  							//桩解密成功
		LOG_PRINT(0, "INFO", "********** app_enc_test success **********\r\n");
	}
	else {
		appData.appDataBit.encryption_is_ok = 1;  							//桩解密失败
		LOG_PRINT(0, "INFO", "********** app_enc_test fail **********\r\n");
	}
}

/**  
*  @brief  --> 解密校验
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X04(sk_bt_packet_t *packet)
{
	rev_data_t *pRev_data = access_rev_data();

	pRev_data->r_decryption_verif.sk_enc_type = (sk_enc_type_t)packet->buf[0];  	  //加密方式
	pRev_data->r_decryption_verif.decryption_status = packet->buf[1];  	          //解密状态
	if(pRev_data->r_decryption_verif.decryption_status == 0) {  //app解密成功
		LOG_PRINT(0, "INFO", "********** dev_enc_test success **********\r\n");
	}
	else {//app解密失败
		LOG_PRINT(0, "INFO", "********** dev_enc_test fail **********\r\n");
	}
}

/**  
*  @brief  --> 设备 token 校验
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X05(sk_bt_packet_t *packet)
{
	flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
	uint8_t *pBlue_key = access_blue_key();
	rev_data_t *pRev_data = access_rev_data();
	int i,len,j;

	LOG_PRINT(0, "INFO", "********** token Verification **********\r\n");
	pRev_data->r_token_verif.reserved = packet->buf[0];  //预留

	//获取token
	memcpy(blue_token, &packet->buf[1], 16);  

	//获取iv
	memcpy(blue_token_iv, pFlash_dev_save->blue_uid, 8);
	blue_token_iv[8] = 'S';
	blue_token_iv[9] = 'K';
	j=0;
	for(i=0;i<6;i++) 
	{
		blue_token_iv[10+i] = merge_two_char_bytes(gt_firmware_pile_para.pile_num[2+j],gt_firmware_pile_para.pile_num[3+j]);
		j+=2;
	}

	//获取key
	memcpy(blue_token_key, pFlash_dev_save->blue_uid+8, 8);
	blue_token_key[8] = 'S';
	blue_token_key[9] = 'K';
	j=0;
	for(i=0;i<6;i++) 
	{
		blue_token_key[10+i] =  merge_two_char_bytes(gt_firmware_pile_para.pile_num[2+j],gt_firmware_pile_para.pile_num[3+j]);
		j+=2;
	}
	aes_init(blue_token_key); //更新key值设置
	AES_Decrypt_CBC(blue_token, blue_token, 16, blue_token_iv);//解密
	len = AES_delete_pkcs7Padding(blue_token, 16);//删除 PKCS7 填充
	aes_init(pBlue_key);      //更新key值设置

	if(strstr((const char*)blue_token, (const char*)"token") != NULL) {
		LOG_PRINT_HEX(0, "TOKEN", blue_token, len - 5);
		appData.appDataBit.token_verif_is_ok = 0;  		//校验成功	
	}
	else {
		LOG_PRINT(0, "ERROR", "token: error\r\n");
		appData.appDataBit.token_verif_is_ok = 1;  		//校验失败
	}
	
}

/**  
*  @brief  --> 绑定
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X06(sk_bt_packet_t *packet)
{
	flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
	uint8_t *pBlue_key = access_blue_key();
	rev_data_t *pRev_data = access_rev_data();
	int i,len,j;

	pRev_data->r_dev_bind.command_type = packet->buf[0];    	//命令类型  0绑定  1解绑
	if(pRev_data->r_dev_bind.command_type == 0) { //绑定
		//保存UID和Token 
		memcpy(pFlash_dev_save->blue_uid, &packet->buf[1], 16);   	// UID
		memcpy(blue_token, &packet->buf[17], 16);   			    // Token
		pFlash_dev_save->bind = 1;

		//获取iv
		memcpy(blue_token_iv, pFlash_dev_save->blue_uid, 8);
		blue_token_iv[8] = 'S';
		blue_token_iv[9] = 'K';
		j=0;
		for(i=0;i<6;i++) 
		{
			blue_token_iv[10+i] = merge_two_char_bytes(gt_firmware_pile_para.pile_num[2+j],gt_firmware_pile_para.pile_num[3+j]);
			j+=2;
		}
        LOG_PRINT_HEX(0, "IV", blue_token_iv, 16);

		//获取key
		memcpy(blue_token_key, pFlash_dev_save->blue_uid+8, 8);
		blue_token_key[8] = 'S';
		blue_token_key[9] = 'K';
		j=0;
		for(i=0;i<6;i++) 
		{
			blue_token_key[10+i] = merge_two_char_bytes(gt_firmware_pile_para.pile_num[2+j],gt_firmware_pile_para.pile_num[3+j]);
			j+=2;
		}
        LOG_PRINT_HEX(0, "KEY", blue_token_key, 16);

		aes_init(blue_token_key); //更新key值设置
		AES_Decrypt_CBC(blue_token, blue_token, 16, blue_token_iv);//解密
		len = AES_delete_pkcs7Padding(blue_token, 16);//删除 PKCS7 填充
		aes_init(pBlue_key);      //更新key值设置

		if(strstr((const char*)blue_token, (const char*)"token") != NULL) {
			LOG_PRINT(0, "INFO", "token: ");
            LOG_PRINT_HEX(0, "TOKEN", blue_token, 16);
		}
		else {
			LOG_PRINT(0, "ERROR", "token: error\r\n");
		}

		LOG_PRINT(0, "INFO", "\r\nbind ok\r\n");
	}
	else if(pRev_data->r_dev_bind.command_type == 1) { //解绑
		pFlash_dev_save->bind = 0;
		memset(pFlash_dev_save->blue_uid, 0, 16);   	// UID重置为0
		LOG_PRINT(0, "INFO", "unbind ok\r\n");
	}
	spi_flash_sector_erase(0x280000); 
	spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
	spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280100, sizeof(flash_dev_save_t)); //保存设置到flash
	spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280200, sizeof(flash_dev_save_t)); //保存设置到flash
}

/**  
*  @brief  --> 查询设备信息命令
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X10(sk_bt_packet_t *packet)
{
	rev_data_t *pRev_data = access_rev_data();

	pRev_data->r_inquiry.command = packet->buf[0];  
	LOG_PRINT(0, "INFO", "********** get device info **********\r\n");
}

/**  
*  @brief  --> 查询命令
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X13(sk_bt_packet_t *packet)
{
	LOG_PRINT(0, "INFO", "********** get work info **********\r\n");
}

/**  
*  @brief  --> 获取订单信息
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X16(sk_bt_packet_t *packet)
{
	rev_data_t *pRev_data = access_rev_data();

	pRev_data->r_inquiry_order.type = (sk_bt_trade_check_type_t)packet->buf[0]; //0是定订单号 1指定时间 2 模糊时间区间查询 3只查询未上传
	pRev_data->r_inquiry_order.gunnum = packet->buf[1];
	pRev_data->r_inquiry_order.order_len = packet->buf[2];
	memset(pRev_data->r_inquiry_order.order_data, 0, 16);
	memcpy(pRev_data->r_inquiry_order.order_data, &packet->buf[3], pRev_data->r_inquiry_order.order_len);  
	LOG_PRINT(0, "INFO", "********** get order info **********\r\n");
}

/**  
*  @brief  --> 获取充电桩系统配置
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X19(sk_bt_packet_t *packet)
{
	LOG_PRINT(0, "INFO", "********** get system config **********\r\n");
}

/**  
*  @brief  --> 对时
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X42(sk_bt_packet_t *packet)
{
	rev_data_t *pRev_data = access_rev_data();

	pRev_data->r_set_systime.sk_bt_set_time_type = (sk_bt_set_time_type_t)packet->buf[0];  
	LOG_PRINT(0, "INFO", "********** set time **********\r\n"); 	//0UTC  1时间戳
	if(pRev_data->r_set_systime.sk_bt_set_time_type == 0) {
		//处理UTC时间
	}
	else if(pRev_data->r_set_systime.sk_bt_set_time_type == 1) {
		//处理时间戳
	}
}

/**  
*  @brief  --> 充电相关命令
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X44(sk_bt_packet_t *packet)
{
	send_data_t *pSend_data = access_send_data();
	rev_data_t *pRev_data = access_rev_data();

	pRev_data->r_charge_setting.charge_type = (sk_bt_set_charge_type_t)packet->buf[0];
	if(pRev_data->r_charge_setting.charge_type == 0x00) {
		LOG_PRINT(0, "INFO", "********** stop charge **********\r\n"); 
        if (charge_data_info.dev_port_status != DEV_CHARGE) {
            set_charge_mode(0);
            led_flag_info.book_flag = 0; // 预约灯语关
        }
	} else if(pRev_data->r_charge_setting.charge_type == 0x01) {
		LOG_PRINT(0, "INFO", "********** start charge **********\r\n"); 
	}
	pRev_data->r_charge_setting.gun_no = packet->buf[1];  
	pRev_data->r_charge_setting.account_balance = packet->buf[5] << 24 |  //单位为 0.01 元
												packet->buf[4] << 16 |
												packet->buf[3] << 8 |
												packet->buf[2];
	pRev_data->r_charge_setting.max_power = packet->buf[7] << 8 | packet->buf[6];  //保留，暂时不用，默认为 0

	//充电时长（非必要，可以指定时间，单位为分钟，为 0 时不指定）
	pRev_data->r_charge_setting.charge_duration = packet->buf[9] << 8 | packet->buf[8];  

	//充电金额（非必要，可以指定本次充电金额，注意充电金额要小于等于账户余额，单位为 0.01 元，为 0 时不指定）
	pRev_data->r_charge_setting.charge_amount = packet->buf[13] << 24 |  //单位为 0.01 元
											  packet->buf[12] << 16 |
											  packet->buf[11] << 8 |
											  packet->buf[10];

	//充电电量（非必要，可以指定本次充电电量，单位为度 0.01KW/时（度），为 0 时不指定）
	pRev_data->r_charge_setting.charge_energy = packet->buf[17] << 24 |  
											  packet->buf[16] << 16 |
											  packet->buf[15] << 8 |
											  packet->buf[14];
	//兼容方式启动。0 新国标，1 兼容模式（兼容模式要针对不支持新国标在如检测不到二极管，在兼容模式下，设备不去检测二极管，不做短路检测）
	pRev_data->r_charge_setting.start_mode = packet->buf[18]; 

	pRev_data->r_charge_setting.delay_start = packet->buf[20] << 8 | packet->buf[19]; //延时启动。单位分钟

	//定时开始时间。CP56Time2a 格式
	pRev_data->r_charge_setting.start_time[6] =  packet->buf[27] & 0x7f;  //年
	pRev_data->r_charge_setting.start_time[5] =  packet->buf[26] & 0x0f;  //月
	pRev_data->r_charge_setting.start_time[4] =  packet->buf[25] & 0x1f;  //日
	pRev_data->r_charge_setting.start_time[3] =  packet->buf[24] & 0x1f;  //时
	pRev_data->r_charge_setting.start_time[2] =  packet->buf[23] & 0x3f;  //分
	pRev_data->r_charge_setting.start_time[1] =  packet->buf[22];  //秒
	pRev_data->r_charge_setting.start_time[0] =  packet->buf[21];  //秒

	//定时结束时间。CP56Time2a 格式。时间不设置时，按充满或其他条件结束
	pRev_data->r_charge_setting.stop_time[6] =  packet->buf[34] & 0x7f;  //年
	pRev_data->r_charge_setting.stop_time[5] =  packet->buf[33] & 0x0f;  //月
	pRev_data->r_charge_setting.stop_time[4] =  packet->buf[32] & 0x1f;  //日
	pRev_data->r_charge_setting.stop_time[3] =  packet->buf[31] & 0x1f;  //时
	pRev_data->r_charge_setting.stop_time[2] =  packet->buf[30] & 0x3f;  //分
	pRev_data->r_charge_setting.stop_time[1] =  packet->buf[29];  //秒
	pRev_data->r_charge_setting.stop_time[0] =  packet->buf[28];  //秒

    if (pRev_data->r_charge_setting.start_time[6] == 0 && pRev_data->r_charge_setting.start_time[5] == 0 &&
        pRev_data->r_charge_setting.start_time[4] == 0 && pRev_data->r_charge_setting.start_time[3] == 0 &&
        pRev_data->r_charge_setting.start_time[2] == 0 && pRev_data->r_charge_setting.start_time[1] == 0 &&
        pRev_data->r_charge_setting.start_time[0] == 0 && charge_data_info.dev_port_status != DEV_CHARGE &&
        pRev_data->r_charge_setting.charge_type != 0x00
        )
    {
        charge_data_info.right_now_start = 1;
    }

	memcpy(pRev_data->r_charge_setting.reserved, &packet->buf[35], 4); //预留
	pRev_data->r_charge_setting.password_required = packet->buf[39]; //是否需要密码：0 不需要，1 需要

	//卡号
	memcpy(pRev_data->r_charge_setting.account_or_card_number, &packet->buf[40], 8);  
	
	//密码
	memcpy(pRev_data->r_charge_setting.password, &packet->buf[48], 16);  

	//VIN码
	memcpy(pRev_data->r_charge_setting.vin_code, &packet->buf[54], 17); 

	// if(rev_data.r_charge_setting.charge_type == 0x00) { //停止充电
	// 	gt_evs_ctrl.evs_event.event_ctrl_flag = 3; 		//启动事件
	// 	gt_evs_ctrl.evs_event.event_stop_reason	 = BLUE_CTRL_STOP; 	//停止原因为蓝牙	
	// } 
	// else if (rev_data.r_charge_setting.charge_type == 0x01) { //开始充电
	// 	gt_evs_ctrl.evs_event.event_ctrl_flag = 1; 		//启动事件
	// 	gt_evs_ctrl.evs_event.event_start_type = 3; 	//启动方式为蓝牙启动启动
	// }

	switch(pRev_data->r_charge_setting.charge_type) {

		case 0x00: //停止充电
		{
			pSend_data->s_charge_setting.status = 1;  //执行失败
			if(charge_data_info.dev_port_status == DEV_CHARGE)//充电中
			{
				set_charge_stop_mode(1, STOP_CGARGE_AS_HAND);          //3 蓝牙停止
                reset_start_flag();
				pSend_data->s_charge_setting.status = 0;  //执行成功
			}
			break;
		}
		case 0x01: //启动充电
		{
			pSend_data->s_charge_setting.status = 1;  //执行失败

			if(is_gun_fault_occur(1)) //故障
			{
				LOG_PRINT(0, "INFO", "device fault \r\n"); 	
			}
			else if(get_gun_curr_status(1) == 0) //未插枪
			{
				LOG_PRINT(0, "INFO", "gun is not insert\r\n");   
			}
			else if((charge_data_info.dev_port_status != DEV_IDLE) && (charge_data_info.dev_port_status != DEV_BOOK)) //设备空闲或预约
			{
				LOG_PRINT(0, "INFO", "device not idle or book\r\n");
			}
			else if(pRev_data->r_charge_setting.account_balance <100) //小于1元
			{
				LOG_PRINT(0, "INFO", "less money\r\n");  
			}
			else
			{
				if(charge_data_info.connect_flag) {  //4G在线走4G流程
					LOG_PRINT(0, "INFO", "4G start\r\n");  
					set_charge_mode(CHARGE_START_MODE_BLUE_COMMAND);
				}
				else { 
					LOG_PRINT(0, "INFO", "BLE start\r\n");  
					set_charge_mode(CHARGE_START_MODE_BLUE_COMMAND);         //3蓝牙启动
					order_number_exists = 1;        //生成订单
				}
				pSend_data->s_charge_setting.status = 0;  //执行成功	
			}
		}
		default:
			break;
	}
}

/**  
*  @brief  --> 充电设置
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X45(sk_bt_packet_t *packet)
{
	LOG_PRINT(0, "INFO", "********** set order info **********\r\n");
	rev_data_t *pRev_data = access_rev_data();

	pRev_data->r_set_trade_info.type = packet->buf[0];
	if(packet->buf[1] == 0x01) { //重新上传
		LOG_PRINT(0, "INFO", "upload again\r\n");
	}
	else if(packet->buf[1] == 0x02) { //上传成功
		LOG_PRINT(0, "INFO", "upload success\r\n");
		PACK_DATA_0X3D *porder = get_order_data();
		memset(porder, 0, sizeof(PACK_DATA_0X3D)); 
		//清除存储的订单数据
		spi_flash_sector_erase(8192);
		vTaskDelay(100);
		porder->write_flag = 0;  //已上传
		spi_flash_buffer_write((uint8_t *)porder, 8192, sizeof(PACK_DATA_0X3D));
		//清除订单数据
		clean_meter_info_flag = 1;
	}
	else if(packet->buf[1] == 0x03) { //上传失败
		LOG_PRINT(0, "INFO", "upload fail\r\n");
	}
	else {
		LOG_PRINT(0, "INFO", "other\r\n");
	}
	
}

/**  
*  @brief  --> 充电桩系统设置
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X48(sk_bt_packet_t *packet)
{
	LOG_PRINT(0, "INFO", "********** set system config **********\r\n");
	flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
	send_data_t *pSend_data = access_send_data();

	//枪号
	// if (packet->buf[1] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[1] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.gunnum = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.pile_type = packet->buf[1]; 
	// }

	//桩运营类型
	// if (packet->buf[2] == 0) {
	// } else if (packet->buf[2] == 0x80) {
	// 	send_data.s_get_system_set.pile_type = 0; 
	// 	flash_dev_save.pile_type = 0;
	// 	SegPrintf("pile type : 0\r\n"); 	
	// } else {
	// 	send_data.s_get_system_set.pile_type = packet->buf[2]; 
	// 	flash_dev_save.pile_type = packet->buf[2];
	// 	SegPrintf("pile type : %x\r\n",send_data.s_get_system_set.pile_type); 	
	// }
	

	//桩使用的启动方式
	uint16_t current_start_type = (packet->buf[4] << 8) | packet->buf[3];
	if (current_start_type == 0) {
	} else if (current_start_type == 0x8000) {
		pSend_data->s_get_system_set.current_start_type = 0;
        gt_now_start_mode_data.start_mode_byte = 0;
		pFlash_dev_save->current_start_type = 0;
		LOG_PRINT(0, "INFO", "current charge type: 0\r\n");
	} else {
		pSend_data->s_get_system_set.current_start_type = current_start_type;
		pFlash_dev_save->current_start_type = current_start_type;
        gt_now_start_mode_data.start_mode_byte = current_start_type;
		LOG_PRINT(0, "INFO", "current charge type: %02x\r\n",pSend_data->s_get_system_set.current_start_type);
		print_word_binary(current_start_type);
	}
    charge_data_info.card_mode_flag = gt_now_start_mode_data.start_mode_bit.card_start;
    charge_data_info.pnp_mode_flag  = gt_now_start_mode_data.start_mode_bit.plug_play_start;

	//硬件使用的检测方式
	uint16_t current_hardware_detection = (packet->buf[6] << 8) | packet->buf[5];
	if (current_hardware_detection == 0) {
	} else if (current_hardware_detection == 0x8000) {
        pFlash_dev_save->detect_methods = 0;
		pSend_data->s_get_system_set.current_hardware_detection = 0; //全关
	} else {
        pFlash_dev_save->detect_methods = current_hardware_detection;
		pSend_data->s_get_system_set.current_hardware_detection = current_hardware_detection; 
	}

	// //硬件功能模块设置
	// if (packet->buf[7] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[7] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.current_hardware_features = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.current_hardware_features = packet->buf[7]; 
	// }

	// //异常触发是否需要重启
	// if (packet->buf[8] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[8] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.restart_needed_exception = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.restart_needed_exception = packet->buf[8] ; 
	// }

	//连接方式
	if (packet->buf[9] == 0) {
	} else if (packet->buf[9] == 0x80) {
		pSend_data->s_get_system_set.connect_type = 0; 
		pFlash_dev_save->connect_type = 0;
		LOG_PRINT(0, "INFO", "connect type : 0\r\n");
	} else {
		pSend_data->s_get_system_set.connect_type = packet->buf[9]; 
		pFlash_dev_save->connect_type = packet->buf[9];
		if(pSend_data->s_get_system_set.connect_type == 1)LOG_PRINT(0, "INFO", "connect type : yun\r\n");
		else if(pSend_data->s_get_system_set.connect_type == 2)LOG_PRINT(0, "INFO", "connect type : ble\r\n");
	}

	//最大电流设置
	if (packet->buf[10] == 0) {
	} else if (packet->buf[10] == 0x80) {
		pSend_data->s_get_system_set.max_current_set = 0; 
		pFlash_dev_save->max_current_set = 0;
		LOG_PRINT(0, "INFO", "max current set : 0\r\n");
	} else {
		pSend_data->s_get_system_set.max_current_set = packet->buf[10]; 
		pFlash_dev_save->max_current_set = packet->buf[10];
		charge_data_info.demand_cur = packet->buf[10];  //当前电流
        charge_data_info.default_power_flag = 1;
		LOG_PRINT(0, "INFO", "max current set : %d\r\n",pFlash_dev_save->max_current_set);
	}

    if (charge_data_info.demand_cur == 32)
    {
        charge_data_info.default_power_flag = 0;
    }

	//兼容启动方式
	if (packet->buf[11] == 0) {
	} else if (packet->buf[11] == 0x80) {
		// 特定条件处理
		pSend_data->s_get_system_set.compatibility_start_mode = 0; 
		pFlash_dev_save->compatibility_start_mode = 0;
		LOG_PRINT(0, "INFO", "compatibility start mode: 0\r\n");
	} else {
		// 其他情况，直接使用接收到的值
		pSend_data->s_get_system_set.compatibility_start_mode = packet->buf[11] ; 
		pFlash_dev_save->compatibility_start_mode = packet->buf[11];
		LOG_PRINT(0, "INFO", "compatibility start mode: %d\r\n",pSend_data->s_get_system_set.compatibility_start_mode);
	}

	//延时启动时间
	uint16_t delayed_start_time = packet->buf[13] << 8 | packet->buf[12];
	if (delayed_start_time == 0) {
	} else if (delayed_start_time== 0x8000) {
		pSend_data->s_get_system_set.delayed_start_time = 0; 
		LOG_PRINT(0, "INFO", "delaye start time: 0\r\n");
	} else {
		pSend_data->s_get_system_set.delayed_start_time = delayed_start_time; 
		LOG_PRINT(0, "INFO", "delaye start time: %d\r\n",delayed_start_time);
	}

	//定时生效方式
	if (packet->buf[14] == 0) {
	} else if (packet->buf[14] == 0x80) {
		pSend_data->s_get_system_set.timed_effective_method = 0; 
		pFlash_dev_save->timed_effective_method = 0;
		if (charge_data_info.dev_port_status != DEV_CHARGE)
    {
			set_charge_mode(0);
    }

    set_recovery_flag(1);
		LOG_PRINT(0, "INFO", "time mode: close\r\n");
	} else {
		pSend_data->s_get_system_set.timed_effective_method = packet->buf[14] ; 
		pFlash_dev_save->timed_effective_method = packet->buf[14];
		if(pFlash_dev_save->timed_effective_method ==1)LOG_PRINT(0, "INFO", "time mode : one time\r\n");
		else if(pFlash_dev_save->timed_effective_method ==2)LOG_PRINT(0, "INFO", "time mode : every day\r\n");
	}

	if((packet->buf[14] == 0x80) || (packet->buf[14] == 1) || (packet->buf[14] == 2) ) {  //关闭  一次 每天
		//定时开始时间
		pSend_data->s_get_system_set.time_start_time[6] =  packet->buf[21] & 0x7f;  //年
		pSend_data->s_get_system_set.time_start_time[5] =  packet->buf[20] & 0x0f;  //月
		pSend_data->s_get_system_set.time_start_time[4] =  packet->buf[19] & 0x1f;  //日
		pSend_data->s_get_system_set.time_start_time[3] =  packet->buf[18] & 0x1f;  //时
		pSend_data->s_get_system_set.time_start_time[2] =  packet->buf[17] & 0x3f;  //分
		pSend_data->s_get_system_set.time_start_time[1] =  packet->buf[16];  //秒
		pSend_data->s_get_system_set.time_start_time[0] =  packet->buf[15];  //秒
		memcpy(pFlash_dev_save->time_start_time, pSend_data->s_get_system_set.time_start_time, 7);
		// 打印格式化的时间
		LOG_PRINT(0, "INFO", "%02d-%02d-%02d %02d:%02d:%02d\n",
			pSend_data->s_get_system_set.time_start_time[6],  // 年
			pSend_data->s_get_system_set.time_start_time[5],  // 月
			pSend_data->s_get_system_set.time_start_time[4],  // 日
			pSend_data->s_get_system_set.time_start_time[3],  // 时
			pSend_data->s_get_system_set.time_start_time[2],  // 分
			(pSend_data->s_get_system_set.time_start_time[1] << 8) | pSend_data->s_get_system_set.time_start_time[0]  // 秒
		);
		//定时结束时间
		pSend_data->s_get_system_set.time_stop_time[6] =  packet->buf[28] & 0x7f;  //年
		pSend_data->s_get_system_set.time_stop_time[5] =  packet->buf[27] & 0x0f;  //月
		pSend_data->s_get_system_set.time_stop_time[4] =  packet->buf[26] & 0x1f;  //日
		pSend_data->s_get_system_set.time_stop_time[3] =  packet->buf[25] & 0x1f;  //时
		pSend_data->s_get_system_set.time_stop_time[2] =  packet->buf[24] & 0x3f;  //分
		pSend_data->s_get_system_set.time_stop_time[1] =  packet->buf[23];  //秒
		pSend_data->s_get_system_set.time_stop_time[0] =  packet->buf[22];  //秒
		memcpy(pFlash_dev_save->time_stop_time, pSend_data->s_get_system_set.time_stop_time, 7);
		// 打印格式化的时间
		LOG_PRINT(0, "INFO", "%02d-%02d-%02d %02d:%02d:%02d\n",
			pSend_data->s_get_system_set.time_stop_time[6],  // 年
			pSend_data->s_get_system_set.time_stop_time[5],  // 月
			pSend_data->s_get_system_set.time_stop_time[4],  // 日
			pSend_data->s_get_system_set.time_stop_time[3],  // 时
			pSend_data->s_get_system_set.time_stop_time[2],  // 分
			(pSend_data->s_get_system_set.time_stop_time[1] << 8) | pSend_data->s_get_system_set.time_stop_time[0]  // 秒
		);
	}

    if (pFlash_dev_save->timed_effective_method == 0xFF){}
    else if (pFlash_dev_save->timed_effective_method == 1 || pFlash_dev_save->timed_effective_method == 2)
    {
        charge_data_info.book_flag = 1;
        ts_rtc_time st_tm;
        ts_rtc_time ed_tm;
        cp56time2a_to_datatime(pFlash_dev_save->time_start_time, &st_tm);
        cp56time2a_to_datatime(pFlash_dev_save->time_stop_time, &ed_tm);

        charge_data_info.book_start_time = time_to_s(&st_tm);
        charge_data_info.book_end_time = time_to_s(&ed_tm);

        if (charge_data_info.book_end_time > 0 && charge_data_info.book_end_time < charge_data_info.book_start_time)
        {
            charge_data_info.book_end_time = charge_data_info.book_end_time + 86400;
        }

        exitflash_para.start_book_time_s = charge_data_info.book_start_time - get_today_time_seconds(0, 0, 0);
        exitflash_para.end_book_time_s = charge_data_info.book_end_time - get_today_time_seconds(0, 0, 0);
        
    }
    else
    {
        charge_data_info.book_flag = 0;
    }


	// //继电器停充温度
	// if (packet->buf[29] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[29] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.relay_stop_charging_tempe = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.relay_stop_charging_tempe = packet->buf[29] ; 
	// }

	// //继电器降半功率温度
	// if (packet->buf[30] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[30] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.relay_half_power_tempe = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.relay_half_power_tempe = packet->buf[30] ; 
	// }

	// //继电器恢复全功率温度
	// if (packet->buf[31] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[31] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.relay_full_power_tempe = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.relay_full_power_tempe = packet->buf[31] ; 
	// }

	// //枪头停充温度
	// if (packet->buf[32] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[32] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.gun_stop_charging_tempe = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.gun_stop_charging_tempe = packet->buf[32] ; 
	// }

	// //枪头降半功率温度
	// if (packet->buf[33] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[33] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.gun_half_power_tempe = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.gun_half_power_tempe = packet->buf[33] ; 
	// }

	// //枪头恢复全功率温度
	// if (packet->buf[34] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[34] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.gun_full_power_tempe = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.gun_full_power_tempe = packet->buf[34] ; 
	// }

	// //枪头温升截止温度
	// if (packet->buf[35] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[35] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.gun_maxstoptempe = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.gun_maxstoptempe = packet->buf[35] ; 
	// }

	// //CP 正电压范围 10 表示+1.0V
	// if (packet->buf[36] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[36] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.cp_positive_voltage_range = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.cp_positive_voltage_range = packet->buf[36] ; 
	// }

	// //CP 负压范围 10 表示+1.0V
	// if (packet->buf[37] == 0) {
	// 	// 默认情况处理
	// } else if (packet->buf[37] == 0x80) {
	// 	// 特定条件处理
	// 	send_data.s_get_system_set.cp_negative_voltage_range = 0; 
	// } else {
	// 	// 其他情况，直接使用接收到的值
	// 	send_data.s_get_system_set.cp_negative_voltage_range = packet->buf[37] ; 
	// }

	// //蓝牙是否使用密码
	// if (packet->buf[38] == 0) {
	// 	// 默认情况处理
	// } 

	// //蓝牙密码重置/清除
	// if (packet->buf[39] == 0) {
	// 	// 默认情况处理
	// } 

	//蓝牙PIN码
	uint32_t pin = packet->buf[43] << 24 | 
				   packet->buf[42] << 16 |
				   packet->buf[41] << 8 |
				   packet->buf[40];
	if (pin == 0) {
	} else if (pin == 0x80000000) {
		pFlash_dev_save->blue_pin = 0; 
        pFlash_dev_save->pin_reset_flag = 1;
		LOG_PRINT(0, "INFO", "blue_pin: 0\r\n");
	} else {
		// 其他情况，直接使用接收到的值
		pFlash_dev_save->blue_pin = pin; 
        pFlash_dev_save->pin_reset_flag = 1;
		ble_set_pin = 1;
		LOG_PRINT(0, "INFO", "blue_pin: %d\r\n",pFlash_dev_save->blue_pin);
	}

    exitflash_para.flash_flag = 0x5a5a;

    spi_flash_sector_erase(0);
    vTaskDelay(200);
    spi_flash_buffer_write((uint8_t *)&exitflash_para, 0, sizeof(ts_exitflash_para));

	spi_flash_sector_erase(0x280000); 
	spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
	spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280100, sizeof(flash_dev_save_t)); //保存设置到flash
	spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280200, sizeof(flash_dev_save_t)); //保存设置到flash
}

/**  
*  @brief  --> 恢复出厂设置
*  @param  --> packet：创维数据帧
*  @return --> 无           
*/
void ble_cmd_frame_type_0X49(sk_bt_packet_t *packet)
{
	LOG_PRINT(0, "INFO", "********** factory data reset **********\r\n");

	flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
	rev_data_t *pRev_data = access_rev_data();
	
	pRev_data->r_factory_reset.reset_type = packet->buf[0]; //重置类型
	
	//数据重置操作
	pFlash_dev_save->bind = 0;                    //解绑
	memset(pFlash_dev_save->blue_uid, 0, 16);     //UID重置为0
	if(pFlash_dev_save->blue_pin == 123456) {
		ble_set_pin = 2;
		LOG_PRINT(0, "INFO", "ble_set_pin = 2\r\n");
	}
	else {
		pFlash_dev_save->blue_pin = 123456;           //重置配对码
		ble_set_pin = 1;
		LOG_PRINT(0, "INFO", "ble_set_pin = 1\r\n");
	}
    pFlash_dev_save->current_start_type = 0x0001;
    pFlash_dev_save->compatibility_start_mode = 0;
    pFlash_dev_save->connect_type = 0;
    pFlash_dev_save->max_current_set = 32;
    pFlash_dev_save->detect_methods = 0x01FF;
    memset(pFlash_dev_save->time_start_time, 0, 7);
    memset(pFlash_dev_save->time_stop_time, 0, 7);
    pFlash_dev_save->timed_effective_method = 0;

    spi_flash_sector_erase(0);  
    vTaskDelay(1000);  
    
	spi_flash_sector_erase(0x280000); 
	spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
	spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280100, sizeof(flash_dev_save_t)); //保存设置到flash
	spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280200, sizeof(flash_dev_save_t)); //保存设置到flash
}
