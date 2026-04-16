/*******************************************************************************
*文件名     : ble_common.c
*作用#include "blue_common.h"
       : 蓝牙公共操作接口
*/
#include "blue_common.h"
#include "blue_to_charger.h"
#include "charger_to_blue.h"
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "driver_uart2.h"
#include "AES_Encrypt.h"
#include "NetFunctionAPP.h"
#include "at_command.h"

#include "charger_data_struct.h"
#include "MeterFunctionAPP.h"
#include "GlobalDataStruct.h"
#include "driver_extflash.h"
#include "EVSFunctionAPP.h"
#include "driver_uart1.h"
#include "charger_to_blue.h"
#include "SEGGER_RTT.h"
#include "BlueFunctionAPP.h"
#include "Log.h"

static send_data_t send_data; 	 		 //BLE回复小程序
static rev_data_t rev_data;  			 //接受小程序数据	
//设备端预存的key、iv
static uint8_t blue_key[16] = {0x46, 0x74, 0x41, 0x6f, 0x31, 0x76, 0x77, 0x4d, 0x70, 0x61, 0x33, 0x77, 0x6b, 0x54, 0x6a, 0x74};
static uint8_t blue_iv[16] = {0x4e, 0x54, 0xc7, 0xad, 0xee, 0xb8, 0x13, 0x4e, 0x08, 0xd7, 0x77, 0xcc, 0x4f, 0x5a, 0x1b, 0xa6};
static uint8_t blue_key_raw[16] = {0x46, 0x74, 0x41, 0x6f, 0x31, 0x76, 0x77, 0x4d, 0x70, 0x61, 0x33, 0x77, 0x6b, 0x54, 0x6a, 0x74};
static uint8_t blue_iv_raw[16] = {0x4e, 0x54, 0xc7, 0xad, 0xee, 0xb8, 0x13, 0x4e, 0x08, 0xd7, 0x77, 0xcc, 0x4f, 0x5a, 0x1b, 0xa6};

uint8_t *access_blue_iv(void)
{
	return blue_iv;
}

uint8_t *access_blue_key(void)
{
	return blue_key;
}
send_data_t *access_send_data(void)
{
	return &send_data;
}	
rev_data_t *access_rev_data(void)
{
	return &rev_data;
}

/**  
*  @brief  --> 数据校验
*  @param  --> *ptr：数据  
*  @param  --> len：数据长度
*  @return --> 校验值             
*/
unsigned char xor_checksum(unsigned char *ptr, int len)
{
	unsigned char checksum = 0;
	unsigned int i = len;
	while(i--)
	{
		checksum ^=*ptr++;
	}
	return checksum;
	
}

void print_word_binary(uint16_t value) {
	/*
		Bit0：刷卡启动；
		Bit1：账号启动；
		Bit2：VIN 码启动；
		Bit3：蓝牙 PIN 码启动；
		Bit4：蓝牙命令启动
		Bit5：扫码启动；
		Bit6：即插即充启动；
		Bit7：Ibeacon 启动；
		Bit8：命令启动（如串口命令）；
		Bit9：WIFI 启动；
	*/
    for (int i = 15; i >= 0; i--) {
        SegPrintf("%c", (value & (1 << i)) ? '1' : '0');
    }
	SegPrintf("\r\n"); 
}

// 函数将两个字节拼接为一个字节
uint8_t combine_two_bytes_to_one(uint8_t first_byte, uint8_t second_byte) {
    return (first_byte << 4) | (second_byte & 0x0F);
}

// 函数将14字节的桩号压缩为7字节
void compress_piling_number(uint8_t *piling_number, uint8_t *compressed_number) {
	int i;
    for (i = 0; i < 7; i++) {
        compressed_number[i] = combine_two_bytes_to_one(piling_number[2 * i], piling_number[2 * i + 1]);
    }
}


/**  
*  @brief  --> 创维数据帧解析
*  @param  --> packet：报文帧  
*  @return --> 无           
*/
void app_ble_function_recv_message(sk_bt_packet_t *packet)
{
    // ========== 第一步：验证数据包指针 ==========
    if (packet == NULL) 
    {
        LOG_PRINT(0, "INFO", "ERROR: packet is NULL\n");
        return;
    }

    // ========== 第二步：验证帧头 ==========
    if (packet->tag != 0x55AA) 
    {
        LOG_PRINT(0, "INFO", "ERROR: Invalid packet tag: 0x%04X\n", packet->tag);
        return;
    }
    // ========== 第三步：验证payload_len ==========
    // 注意：payload_len表示buf中的有效数据长度
    if (packet->payload_len > sizeof(packet->buf)) 
    {
        LOG_PRINT(0, "INFO", "ERROR: payload_len too large: %d > %zu\n", packet->payload_len, sizeof(packet->buf));
        return;
    }

    LOG_PRINT_HEX(0, "PARSE_DATA", packet->buf, packet->payload_len);

	flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();

	switch(packet->opcode)
	{
		/*连接和绑定*/
		case SK_BT_CONNECT_CMD: 
		{
			//重连后需要登录重置key和iv
			memcpy(blue_key, blue_key_raw, 16);
			memcpy(blue_iv, blue_iv_raw, 16);
			ble_cmd_frame_type_0X01(packet);

			//解绑状态下，未输入配对码，不走连接流程
			if((get_match_status() == 0) && (pFlash_dev_save->bind == 0)) {  
				charger_to_blue_0X07(SK_BT_CONNECT_CMD);
			}
            else if(pFlash_dev_save->pin_reset_flag == 1) {
                charger_to_blue_0X07(SK_BT_CONNECT_CMD);
            }
			else {
				charger_to_blue_0X01();
			}
             
			break;
		}	
		/*密钥请求*/
		case SK_BT_ENC_REQUEST_CMD: 
		{
			ble_cmd_frame_type_0X02(packet);
			charger_to_blue_0X02();
			aes_init(blue_key); //更新key值设置
             
			break;
		}	
		/*加密测试*/
		case SK_BT_ENC_TEST_CMD: 
		{
			ble_cmd_frame_type_0X03(packet);
			charger_to_blue_0X03();
             
			break;
		}	
		/*解密校验*/
		case SK_BT_DEC_VERIFY_CMD: 
		{
			ble_cmd_frame_type_0X04(packet);
			charger_to_blue_0X04();
             
			break;
		}	
		/*设备token校验*/
		case SK_BT_TOREX_VERIFY_CMD: 
		{
			ble_cmd_frame_type_0X05(packet);	
			charger_to_blue_0X05();
             
			break;
		}	
		/*绑定*/
		case SK_BT_DEV_BAND_CMD: 
		{
			ble_cmd_frame_type_0X06(packet);
			charger_to_blue_0X06();
             
			break;
		}	
		/*获取设备信息*/
		case SK_BT_GET_DEV_INFO: 
		{
			ble_cmd_frame_type_0X10(packet);
			charger_to_blue_0X10();
             
			break;
		}	
		/*查询工作信息*/
		case SK_BT_GET_WORK_INFO: 
		{
			ble_cmd_frame_type_0X13(packet);
			charger_to_blue_0X13();
             
			break;
		}
		/*查询订单状态*/
		case SK_BT_GET_TRAIDE_INFO: 
		{
			ble_cmd_frame_type_0X16(packet);
			charger_to_blue_0X16();
             
			break;
		}
		/*获取充电桩系统配置*/
		case SK_BT_GET_SYS_SETTING: 
		{
			ble_cmd_frame_type_0X19(packet);
			charger_to_blue_0X19();
             
			break;
		}
		/*对时*/
		case SK_BT_SET_TIME_INFO: 
		{
			ble_cmd_frame_type_0X42(packet);
			charger_to_blue_0X42();
             
			break;
		}	
		/*充电相关命令*/
		case SK_BT_SET_CHAR_CMD: 
		{
			ble_cmd_frame_type_0X44(packet);
			charger_to_blue_0X44();
             
			break;
		}	
		/*订单设置*/
		case SK_BT_SET_TRAIDE_INFO: 
		{
			ble_cmd_frame_type_0X45(packet);
			charger_to_blue_0X45();
             
			break;
		}	
		/*充电桩系统设置*/
		case SK_BT_SETS_SETTING: 
		{
			ble_cmd_frame_type_0X48(packet);
			charger_to_blue_0X48();
             
			break;
		}	
		/*恢复出厂设置*/
		case SK_BT_DEV_REST: 
		{
			ble_cmd_frame_type_0X49(packet);
			charger_to_blue_0X49();

            vTaskDelay(9000);
            NVIC_SystemReset();
			break;
		}	 
		default: break;
	}
}

/**  
*  @brief  --> 蓝牙模组发送
*  @param  --> mac_addr：发送方mac地址    
*  @param  --> opcode：操作码
*  @param  --> enc_flag：是否加密
*  @param  --> data：数据
*  @param  --> len：数据长度
*  @return --> 无           
*/
static uint8_t buf[1024];
static uint8_t enc[1024];

void ble_pack_data_send( uint8_t *mac_addr, uint8_t opcode, uint8_t enc_flag, uint8_t *data, uint16_t len)
{
	unsigned char checksum;
	uint8_t datalen;
	uint8_t *p = &buf[0];	

	*p++ = 0x01;
	*p++ = 0xFC;
	*p++ = 0x18;
	*p++ = (len + 7 + 10);  		//数据长度+蓝牙指令长度
	memcpy(p, mac_addr, 6);p += 6; 	//mac地址
	*p++ = 0x02;            		//UUID长度
	*p++ = 0x02;            		//UUID
	*p++ = 0xFF;            		//UUID
	*p++ = (len+7);            		//数据长度

	//数据帧
	*p++ = 0x55;
	*p++ = 0xaa;
	*p++ = opcode;
	*p++ = enc_flag;
	*p++ = (len >> 8) & 0XFF; // 取高8位
	*p++ = len & 0xFF; // 取低8位
	if(enc_flag) { //加密
		//int ret = AES_add_pkcs7Padding(data, len); //填充后的长度,调用发送函数前填充过，不需要填充
		AES_Encrypt_CBC(data, enc, len, blue_iv);
		memcpy(p, enc, len);p+= len; 		//数据
	}
	else { //不加密
		memcpy(p, data, len);p+= len; 		//数据	
	}
	checksum = xor_checksum(&buf[14], len+6);*p++ = checksum;  //校验值
	datalen = p - &buf[0];
	if(xSemaphoreTake(ble_xMutex, portMAX_DELAY) == pdTRUE){
		driver_uart1_write(buf, datalen);
        xSemaphoreGive(ble_xMutex);  // 发送完成后释放信号量
	}	
    LOG_PRINT_HEX(0, "SEND", buf, datalen);
    SEGGER_RTT_printf(0, "\r\n\r\n");
}

