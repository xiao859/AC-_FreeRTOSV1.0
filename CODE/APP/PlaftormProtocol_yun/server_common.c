#include "server_common.h"
#include "server_to_charger.h"
#include "charger_to_server.h"
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "driver_uart2.h"
#include "AES_Encrypt_4G.h"
#include "NetFunctionAPP.h"
#include "at_command.h"

#include "charger_data_struct.h"
#include "MeterFunctionAPP.h"
#include "GlobalDataStruct.h"
#include "driver_extflash.h"
#include "EVSFunctionAPP.h"
#include "SEGGER_RTT.h"
#include "delay.h"
#include "Log.h"
static uint8_t mess_send_buf[300];
static unsigned char send_temp[300]={0};

bool powdown_first_flag = false;

ts_yun_cmd_ctrl yun_cmd_ctrl;

static uint8_t key[16] = "NT+AesKey1234567";
static uint8_t key_vi[16] = "NT+AesKey1234567";

//uint8_t charger_serial[CHARGER_SERIAL_LENGTH] = {0x32,0x01,0x06,0x00,0x00,0x11,0x63};
//uint8_t charger_serial[CHARGER_SERIAL_LENGTH] = {0x32,0x01,0x06,0x30,0x13,0x44,0x58};
uint8_t charger_serial[CHARGER_SERIAL_LENGTH] = {0};
uint8_t trade_serial[2][TRADE_SERIAL_LENGTH] = {0};
FEE_MODEL current_setting_fee_model = {0};

uint32_t heart_beat_cnt = 0;

// 定义互斥锁句柄
static SemaphoreHandle_t xPackSendMutex = NULL;

// 初始化互斥锁（在系统初始化时调用）
void init_pack_send_mutex(void)
{
    if(xPackSendMutex == NULL) {
        xPackSendMutex = xSemaphoreCreateMutex();
    }
}


bool is_all_zero(uint8_t arr[], size_t size) 
{
    for (int i = 0; i < size; i++) 
    {
        if (arr[i] != 0) 
        {
            return false; // 发现非0元素立即返回false
        }
    }
    return true; // 所有元素均为0
}

void set_charger_serial(uint8_t *serial)
{
	memcpy(charger_serial, serial, CHARGER_SERIAL_LENGTH);
}

void load_charger_serial(uint8_t *serial)
{
    memcpy(serial,charger_serial,CHARGER_SERIAL_LENGTH);
}

void set_trade_serial(uint8_t idx,uint8_t *serial)
{
    idx = idx - 1;
    if(idx < 2){
        memcpy(trade_serial[idx],serial,TRADE_SERIAL_LENGTH);
    }
}

void load_trade_serial(uint8_t idx,uint8_t *serial)
{
    idx = idx - 1;
    if(idx < 2){
        memcpy(serial,trade_serial[idx],TRADE_SERIAL_LENGTH);
    }
}


uint8_t is_my_charger_serial(uint8_t *serial)
{
    uint8_t ret = 0;
    if(!memcmp(&charger_serial[0],serial,CHARGER_SERIAL_LENGTH)){
        ret = 1;
    }
    return ret;
}

void reset_heart_beat_cnt(void)
{
    heart_beat_cnt = 0;
}

void increase_heart_beat_cnt(void)
{
    heart_beat_cnt++;
}

uint32_t get_heart_beat_cnt(void)
{
    return heart_beat_cnt;
}

//static unsigned char hex_to_bcd(unsigned char hex)
//{
//    return ((hex / 10) << 4) | (hex % 10);
//}

//CRC 码表高字?
static const uint8_t gabyCRCHi[] =
{
    0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,
    0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,
    0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,0x01,0xc0,
    0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,
    0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x00,0xc1,
    0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,
    0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x00,0xc1,
    0x81,0x40,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,
    0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,
    0x80,0x41,0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,
    0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,
    0x81,0x40,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,
    0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,
    0x80,0x41,0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,
    0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,
    0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,
    0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,
    0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,
    0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,0x01,0xc0,
    0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,
    0x01,0xc0,0x80,0x41,0x00,0xc1,0x81,0x40,0x01,0xc0,
    0x80,0x41,0x00,0xc1,0x81,0x40,0x00,0xc1,0x81,0x40,
    0x01,0xc0,0x80,0x41,0x01,0xc0,0x80,0x41,0x00,0xc1,
    0x81,0x40,0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,
    0x00,0xc1,0x81,0x40,0x01,0xc0,0x80,0x41,0x01,0xc0,
    0x80,0x41,0x00,0xc1,0x81,0x40
};
//CRC 码表低字?
static const uint16_t gabyCRCLo[] =
{
    0x00,0xc0,0xc1,0x01,0xc3,0x03,0x02,0xc2,0xc6,0x06,
    0x07,0xc7,0x05,0xc5,0xc4,0x04,0xcc,0x0c,0x0d,0xcd,
    0x0f,0xcf,0xce,0x0e,0x0a,0xca,0xcb,0x0b,0xc9,0x09,
    0x08,0xc8,0xd8,0x18,0x19,0xd9,0x1b,0xdb,0xda,0x1a,
    0x1e,0xde,0xdf,0x1f,0xdd,0x1d,0x1c,0xdc,0x14,0xd4,
    0xd5,0x15,0xd7,0x17,0x16,0xd6,0xd2,0x12,0x13,0xd3,
    0x11,0xd1,0xd0,0x10,0xf0,0x30,0x31,0xf1,0x33,0xf3,
    0xf2,0x32,0x36,0xf6,0xf7,0x37,0xf5,0x35,0x34,0xf4,
    0x3c,0xfc,0xfd,0x3d,0xff,0x3f,0x3e,0xfe,0xfa,0x3a,
    0x3b,0xfb,0x39,0xf9,0xf8,0x38,0x28,0xe8,0xe9,0x29,
    0xeb,0x2b,0x2a,0xea,0xee,0x2e,0x2f,0xef,0x2d,0xed,
    0xec,0x2c,0xe4,0x24,0x25,0xe5,0x27,0xe7,0xe6,0x26,
    0x22,0xe2,0xe3,0x23,0xe1,0x21,0x20,0xe0,0xa0,0x60,
    0x61,0xa1,0x63,0xa3,0xa2,0x62,0x66,0xa6,0xa7,0x67,
    0xa5,0x65,0x64,0xa4,0x6c,0xac,0xad,0x6d,0xaf,0x6f,
    0x6e,0xae,0xaa,0x6a,0x6b,0xab,0x69,0xa9,0xa8,0x68,
    0x78,0xb8,0xb9,0x79,0xbb,0x7b,0x7a,0xba,0xbe,0x7e,
    0x7f,0xbf,0x7d,0xbd,0xbc,0x7c,0xb4,0x74,0x75,0xb5,
    0x77,0xb7,0xb6,0x76,0x72,0xb2,0xb3,0x73,0xb1,0x71,
    0x70,0xb0,0x50,0x90,0x91,0x51,0x93,0x53,0x52,0x92,
    0x96,0x56,0x57,0x97,0x55,0x95,0x94,0x54,0x9c,0x5c,
    0x5d,0x9d,0x5f,0x9f,0x9e,0x5e,0x5a,0x9a,0x9b,0x5b,
    0x99,0x59,0x58,0x98,0x88,0x48,0x49,0x89,0x4b,0x8b,
    0x8a,0x4a,0x4e,0x8e,0x8f,0x4f,0x8d,0x4d,0x4c,0x8c,
    0x44,0x84,0x85,0x45,0x87,0x47,0x46,0x86,0x82,0x42,
    0x43,0x83,0x41,0x81,0x80,0x40
};

uint16_t calc_crc16(uint8_t * pData, uint16_t len)
{
    uint8_t byCRCHi = 0xff;
    uint8_t byCRCLo = 0xff;
    uint8_t byIdx;
    uint16_t crc;
    while(len--)
    {
        byIdx = byCRCHi ^* pData++;
        byCRCHi = byCRCLo ^ gabyCRCHi[byIdx];
        byCRCLo = gabyCRCLo[byIdx];
    }
    crc = byCRCHi;
    crc <<= 8;
    crc += byCRCLo;
    return crc;
}


uint8_t unpack_server_data(uint8_t *buf,uint16_t len,SERVER_PACK *pack)
{
//     uint16_t ret = 0;
// 	uint16_t calc_crc = 0;
   
//     if(!buf || len < SERVER_PACK_MIN_LEN){
//         return ret;
//     }

//     if(buf[0] == SERVER_PACK_START_FLAG)
// 	{
//         pack->start_flag = buf[0];
//         pack->len        = buf[1] << 8 | buf[2];
//         pack->serial     = buf[3] + (buf[4] << 8);
//         pack->encrypt_flag = buf[12];
//         pack->frame_type = buf[13];
//         if(pack->len > 4)
// 		{
//             pack->data = &buf[14];
// //            memcpy(pack->data,&buf[14],pack->len-4);
//         }
//         pack->crc = (buf[len - 2] << 8)+ buf[len - 1];
		
//         calc_crc = calc_crc16(&buf[3],pack->len);
//         if(pack->crc == calc_crc)
// 		{
//             ret = 1;
//         }
//     }
//     return ret;
    uint16_t ret = 0;
    uint16_t calc_crc = 0;
   
    if(!buf || len < SERVER_PACK_MIN_LEN){
        return ret;
    }

    if(buf[0] == SERVER_PACK_START_FLAG)
    {
        pack->start_flag = buf[0];
        pack->len        = buf[1];  // 直接取单字节长度
        pack->serial     = buf[2] + (buf[3] << 8);  
        pack->encrypt_flag = buf[4];  
        pack->frame_type = buf[5];  
        if(pack->len > 4)
        {
            pack->data = &buf[6];  
        }
        pack->crc = (buf[len - 2] << 8)+ buf[len - 1];
        
        calc_crc = calc_crc16(&buf[2], pack->len);  
        if(pack->crc == calc_crc)
        {
            ret = 1;
        }
    }
    return ret;
}

// void pack_and_send_server_data(uint8_t type,uint8_t encrypt,uint16_t serial,uint8_t *pdata,uint16_t len)
// {
//     uint16_t index = 0;
//     uint16_t crc = 0;
	
// 	uint16_t length = 0;
    
//     mess_send_buf[index++] = SERVER_PACK_START_FLAG;	//帧头
//     mess_send_buf[index++] = 0;            	            //数据长度
// 	// mess_send_buf[index++] = 0;
//     mess_send_buf[index++] = (serial >> 8) & 0xFF;      //帧序列号
//     mess_send_buf[index++] =  serial & 0xFF;
// 	// index = index+7;                        //发送时间
//     mess_send_buf[index++] = encrypt;
//     mess_send_buf[index++] = type;
	
// 	//不加密
// 	if(encrypt == 0)
// 	{
// 		if((len > 0) && (pdata))
//         {
// 			memcpy(&mess_send_buf[index], pdata, len);
// 		}
// 		length = len;
		
// 		index = index + len;
//     }
// 	else
// 	{
// 		memcpy(send_temp, pdata, len);
		
// 		uint8_t ret = AES_add_pkcs7Padding_4G(send_temp, len);
// 		AES_Encrypt_CBC_4G(send_temp, send_temp, ret, key_vi);
		
// 		memcpy(&mess_send_buf[index], send_temp, ret);

// 		index = index+ret;
		
// 		//更新数据长度
// 		length = ret;
// 	}
	
//     // mess_send_buf[1] = (length + 11) >> 8;            	//数据长度
// 	mess_send_buf[1] = (length + 4);
	
//     crc = calc_crc16(&mess_send_buf[2], length + 4);
	
// 	mess_send_buf[index++] = (crc >> 8) & 0xFF;
//     mess_send_buf[index++] = crc & 0xFF;

//     printf("AT+QISEND=0,%d\r\n", index);
//     vTaskDelay(10);

//     driver_uart2_write(mess_send_buf, index);
//     SEGGER_RTT_printf(0, "send-> ");
// 	for(int i=0;i<index;i++)
// 	{
// 		SEGGER_RTT_printf(0, "%02X  ",mess_send_buf[i]);
// 	}
// 	SEGGER_RTT_printf(0, "\r\n");


//     memset(mess_send_buf, 0, sizeof(mess_send_buf));
// 	memset(send_temp, 0, sizeof(send_temp));
// }

void pack_and_send_server_data(uint8_t type, uint8_t encrypt, uint16_t serial, uint8_t *pdata, uint16_t len)
{
        uint8_t key_vii[16] = "NT+AesKey1234567";
        // 尝试获取互斥锁，等待最多100ms
        uint16_t index = 0;
        uint16_t crc = 0;
        uint16_t length = 0;
        if(xSemaphoreTake(xPackSendMutex, pdMS_TO_TICKS(150)) == pdTRUE) 
        {
            mess_send_buf[index++] = SERVER_PACK_START_FLAG;    //帧头
            mess_send_buf[index++] = 0;                         //数据长度
            mess_send_buf[index++] = (serial >> 8) & 0xFF;      //帧序列号
            mess_send_buf[index++] =  serial & 0xFF;
            mess_send_buf[index++] = encrypt;
            mess_send_buf[index++] = type;
            
            //不加密
            if(encrypt == 0) {
                if((len > 0) && (pdata)) {
                    memcpy(&mess_send_buf[index], pdata, len);
                }
                length = len;
                index = index + len;
            } else {
                memcpy(send_temp, pdata, len);
                
                uint8_t ret = AES_add_pkcs7Padding_4G(send_temp, len);
                AES_Encrypt_CBC_4G(send_temp, send_temp, ret, key_vii);

                memcpy(&mess_send_buf[index], send_temp, ret);
                index = index + ret;
                
                //更新数据长度
                length = ret;
            }
            
            mess_send_buf[1] = (length + 4);
            
            crc = calc_crc16(&mess_send_buf[2], length + 4);
            
            mess_send_buf[index++] = (crc >> 8) & 0xFF;
            mess_send_buf[index++] = crc & 0xFF;
            char temp[20];
            sprintf(temp, "AT+QISEND=0,%d\r", index);
            driver_uart2_write((uint8_t*)temp, strlen(temp));
            vTaskDelay(10);

            driver_uart2_write(mess_send_buf, index);
            // vTaskDelay(25);

            // SEGGER_RTT_printf(0, "send-> ");
            // for(int i=0; i<index; i++) {
            //     SEGGER_RTT_printf(0, "%02X  ", mess_send_buf[i]);
            // }
            // SEGGER_RTT_printf(0, "\r\n");
            LOG_PRINT_HEX(1, "SEND", mess_send_buf, index);

            memset(mess_send_buf, 0, sizeof(mess_send_buf));
            memset(send_temp, 0, sizeof(send_temp));
            
            // 释放互斥锁
            xSemaphoreGive(xPackSendMutex);
        } else {
            // 获取互斥锁失败的处理
            SEGGER_RTT_printf(0, "Error: Could not acquire mutex for pack_and_send_server_data\r\n");
        }
}

void get_cp56time_from_datetime(uint8_t *buff, uint8_t *datetime)
{
    st_cp56time2a cp56time = {0};

    cp56time.Compts.year = datetime[0];
    cp56time.Compts.month = datetime[1];
    cp56time.Compts.mday = datetime[2];
    cp56time.Compts.hour = datetime[3];
    cp56time.Compts.min = datetime[4];
    cp56time.Compts.msec = datetime[5]*1000;
	
    buff[0] = cp56time.time & 0xFF;
    buff[1] = (cp56time.time >> 8)  & 0xFF;
    buff[2] = (cp56time.time >> 16) & 0xFF;
    buff[3] = (cp56time.time >> 24) & 0xFF;
    buff[4] = (cp56time.time >> 32) & 0xFF;
    buff[5] = (cp56time.time >> 40) & 0xFF;
    buff[6] = (cp56time.time >> 48) & 0xFF;
}

void datatime_to_cp56time2a(uint8_t *buff, ts_rtc_time *time)
{
    st_cp56time2a cp56time = {0};

    cp56time.Compts.year = time->year;
    cp56time.Compts.month = time->mon;
    cp56time.Compts.mday = time->day;
    cp56time.Compts.hour = time->hour;
    cp56time.Compts.min = time->min;
    cp56time.Compts.msec = time->sec * 1000;
	
    buff[0] = cp56time.time & 0xFF;
    buff[1] = (cp56time.time >> 8)  & 0xFF;
    buff[2] = (cp56time.time >> 16) & 0xFF;
    buff[3] = (cp56time.time >> 24) & 0xFF;
    buff[4] = (cp56time.time >> 32) & 0xFF;
    buff[5] = (cp56time.time >> 40) & 0xFF;
    buff[6] = (cp56time.time >> 48) & 0xFF;
}

void cp56time2a_to_datatime(uint8_t *buff, ts_rtc_time *rtc_time) 
{
    st_cp56time2a cp56time = {0};
    
    // 将7字节数据组合到64位整数的低56位
    cp56time.time = (uint64_t)buff[0]        |  // 字节0 (LSB)
                    ((uint64_t)buff[1] << 8)  |
                    ((uint64_t)buff[2] << 16) |
                    ((uint64_t)buff[3] << 24) |
                    ((uint64_t)buff[4] << 32) |
                    ((uint64_t)buff[5] << 40) |
                    ((uint64_t)buff[6] << 48); // 字节6 (MSB)

    // 提取时间分量
    rtc_time->year = cp56time.Compts.year;
    rtc_time->mon  = cp56time.Compts.month;
    rtc_time->day  = cp56time.Compts.mday;
    rtc_time->hour = cp56time.Compts.hour;
    rtc_time->min  = cp56time.Compts.min;
    rtc_time->sec  = cp56time.Compts.msec / 1000;  // 毫秒转秒
    rtc_time->week = cp56time.Compts.wday;
}


// 更新平台下发的计费模型
void update_current_fee_model(uint8_t *data)
{
    if(!data) {
        return;
    }
    
    // 计费模型编号（2字节）
    current_setting_fee_model.fee_model_no = (data[1] << 8) | data[0];
    data += 2;
    
    // 解析4种费率类型（每种包含电费和服务费）
    for (int i = 0; i < 4; i++) {
        // 费率类型（尖峰平谷）按顺序存储
        current_setting_fee_model.pile_ratio[i].rate_type = i;
        
        // 电费费率（4字节，精确到5位小数）
        memcpy(&current_setting_fee_model.pile_ratio[i].ele_ratio, data, 4);
        data += 4;
        
        // 服务费费率（4字节，精确到5位小数）
        memcpy(&current_setting_fee_model.pile_ratio[i].ser_ratio, data, 4);
        data += 4;
    }
    
    // 计损比例（1字节）
    current_setting_fee_model.loss_ratio = *data++;

    // 48个时段的费率号（每个时段对应尖峰平谷中的一种）
    memcpy(current_setting_fee_model.fee_num, data, 48);

    spi_flash_sector_erase(0x003000);
    vTaskDelay(100);
    spi_flash_buffer_write((uint8_t *)&current_setting_fee_model, 0x003000, sizeof(current_setting_fee_model));
    vTaskDelay(100);

}

void load_fee_model(void)
{
    spi_flash_buffer_read((uint8_t *)&current_setting_fee_model, 0x003000, sizeof(current_setting_fee_model));
    vTaskDelay(100);
    copy_fee_model_to_meter();
}

//拷贝模型数据到计量数据
static uint16_t period_time[] = {0x0000, 0x0030, 0x0100, 0x0130, 0x0200, 0x0230, 0x0300, 0x0330, 0x0400, 0x0430, 0x0500, 0x0530, 
	                             0x0600, 0x0630, 0x0700, 0x0730, 0x0800, 0x0830, 0x0900, 0x0930, 0x1000, 0x1030, 0x1100, 0x1130, 
	                             0x1200, 0x1230, 0x1300, 0x1330, 0x1400, 0x1430, 0x1500, 0x1530, 0x1600, 0x1630, 0x1700, 0x1730, 
	                             0x1800, 0x1830, 0x1900, 0x1930, 0x2000, 0x2030, 0x2100, 0x2130, 0x2200, 0x2230, 0x2300, 0x2330, 0x2400
};

// 拷贝模型数据到计量数据
void copy_fee_model_to_meter(void)
{
    // 设置48个时段的费率
    for(int i = 0; i < 48; i++) 
    {
        // 获取时段对应的费率类型
        uint8_t fee_type = current_setting_fee_model.fee_num[i];
        
        // 验证费率类型有效性
        if(fee_type > 3) 
        {
            fee_type = RATE_TYPE_LOW; // 默认使用谷费率
        }
        
        // 查找对应费率的电费和服务费
        for(int j = 0; j < 4; j++) 
        {
            if(current_setting_fee_model.pile_ratio[j].rate_type == fee_type) 
            {
                // 转换为浮点数（除以100000得到实际费率）
                gt_meter_info.period_info[i].cell_price = current_setting_fee_model.pile_ratio[j].ele_ratio * 0.00001;
                
                gt_meter_info.period_info[i].ser_price = current_setting_fee_model.pile_ratio[j].ser_ratio * 0.00001;
                
                break;
            }
        }
        
        // 设置时段起止时间
        gt_meter_info.period_info[i].begin = period_time[i];
        gt_meter_info.period_info[i].end = period_time[i + 1];
        
        // 记录费率类型（用于后续统计）
        gt_meter_info.period_info[i].rate_type = fee_type;
    }
}


FEE_MODEL *get_setting_fee_model(void)
{
    return &current_setting_fee_model;
}

PACK_DATA_0X3D add_order_data;
static uint8_t getcsq = 0;
//应用云快充功能发送报文处理
uint8_t yun_stage_type_step;
void app_yun_function_send_message(void)
{
	static uint16_t heart_timeout = 0;
    static uint16_t netth_timeout = 0;
	static uint16_t sta_timeout = 0;
	static uint16_t record_timeout = 0;
	static uint16_t add_record_timeout = 0;
	
	switch(yun_stage_type_step)
	{
		case FRAME_TYPE_0X00:
		{
			yun_stage_type_step++;
			break;
		}
		//充电桩登录认证
		case FRAME_TYPE_0X01:
		{
			charger_to_server_0X01();
            vTaskDelay(1000);
            break;
		}

		//充电桩心跳包
		case FRAME_TYPE_0X03:
		{
            if (charge_data_info.offline_start_flag == 0)
            {
                charger_to_server_0X13(1);					
            }
            vTaskDelay(500);
            charger_to_server_0X0B(0, charge_data_info.logic_cardnum);
            vTaskDelay(500);
            uint8_t getcsq = get_signal_strength();
			charger_to_server_0X0D(1, 0, getcsq);
            SEGGER_RTT_TerminalOut(1, "////////////first heart////////////\r\n");
            // charger_to_server_0X03(1, 0);
			vTaskDelay(2000);
			break;
		}		
        
		//计费模型验证请求
		case FRAME_TYPE_0X05:
		{
			charger_to_server_0X05(0);
			vTaskDelay(2000);
			break;
		}
		
		//计费模型验证请求
		case FRAME_TYPE_0X09:
		{
			charger_to_server_0X09();
			vTaskDelay(5000);
			break;
		}
		
		//正常工作中
		case FRAME_TYPE_0X80:
		{
            /* 1分钟获取一次当前信号强度 */
            if (netth_timeout >= 3000) //60s
            {
                netth_timeout = 0;
                getcsq = get_signal_strength();
            }

			//充电桩心跳包 10秒周期上送
			if(heart_timeout >= 500)  //10S
			{
				heart_timeout = 0;

				// charger_to_server_0X03(1, 0);
                charger_to_server_0X0D(1, 0, getcsq);				
			}

            if (charge_data_info.app_real_start_flag == 1)
            {
                charge_data_info.app_real_start_flag = 0;
                charger_to_server_ready_0XA7(1,0x03,0x00, NULL);
            }
				
			//状态包上送
			if(gun_sta_updata(1) == 1)
			{
				sta_timeout = 0;
                vTaskDelay(300);
                if (charge_data_info.offline_start_flag == 0)
                {
                    charger_to_server_0X13(1);					
                }
			}
			else if(charge_data_info.dev_port_status == DEV_CHARGE)			//充电桩状态包 待机5分钟，充电15秒
			{
				if(sta_timeout >= 750)
				{
					sta_timeout = 0;
                    if (charge_data_info.offline_start_flag == 0)
                    {
                        charger_to_server_0X13(1);					
                    }
				}	
			}
			else
			{
				if(sta_timeout >= 15000)
				{
					sta_timeout = 0;
                    if (charge_data_info.offline_start_flag == 0)
                    {
                        charger_to_server_0X13(1);					
                    }
				}			
			}
			
            if (charge_data_info.pnp_mode_send_flag == 1) //发送0x0B, 更新即插即充
            {
                charge_data_info.pnp_mode_send_flag = 0;
                charger_to_server_0X0B(0, charge_data_info.logic_cardnum);
            }
			
			//补单报文判断
			if((powdown_first_flag == false))
			{
				//读存储数据
				spi_flash_buffer_read((uint8_t *)&add_order_data, 8192, sizeof(PACK_DATA_0X3D));
				
				//判断存储标志
				if(add_order_data.write_flag == 0x5a5a)
				{
					PACK_DATA_0X3D *padd_order = get_add_order_data();
					PACK_DATA_0X3D *pack_order = get_ack_order_data();
					
					memcpy((uint8_t *)padd_order, &add_order_data, sizeof(PACK_DATA_0X3D));	
					memcpy((uint8_t *)pack_order, &add_order_data, sizeof(PACK_DATA_0X3D));
					
					yun_cmd_ctrl.add_order_record_send_flag = 1;
				}
					
				powdown_first_flag = true;
			}
			
			//发送补单报文
			if(yun_cmd_ctrl.add_order_record_send_flag == 1)
			{
				if(add_record_timeout % 1500 == 0) //30S
				{
					add_record_timeout = 0;
					
					// send_add_order_data();
                    send_ack_order_data();
				}
				add_record_timeout++;
			}
			else
			{
				add_record_timeout = 0;
			}
			
			//订单发送报文
			if(yun_cmd_ctrl.order_record_send_flag == 1)
			{
				if(record_timeout % 1500 == 0) //30S  上报三次
				{
                    updata_order_data();
					
					//同步召回订单
					sync_ack_order();
					
					send_order_data();
					
					record_timeout = 0;
				}
				record_timeout++;
				
			}
			else
			{
				record_timeout = 0;
			}
			
			//故障发生
			static uint8_t old_err = 0;
			if(old_err != is_gun_fault_occur(1))
			{
				old_err = is_gun_fault_occur(1);
				if(old_err == 1)
					fault_set();
				else
					fault_reset();
			}
			
			
			netth_timeout++;
			heart_timeout++;
			sta_timeout++;
			
			break;
		}
		
		default:break;
	}
}

void reset_send_step_flag(void)
{
	yun_stage_type_step = FRAME_TYPE_0X00;
}

void app_yun_function_recv_message(SERVER_PACK *pack)
{
	switch(pack->frame_type)
	{
		//登录认证请求返回
		case FRAME_TYPE_0X02: 
		{
			if(on_cmd_frame_type_0X02(pack) == 0)
			{
				if(charge_data_info.dev_port_status == DEV_CHARGE) //充电桩充电中  直接到心跳
					yun_stage_type_step = FRAME_TYPE_0X03;
				else
					yun_stage_type_step = FRAME_TYPE_0X05;
			}
			break;
		}	
		//心跳包应答
		case FRAME_TYPE_0X04:
		{
			on_cmd_frame_type_0X04(pack);
			yun_stage_type_step = FRAME_TYPE_0X80;
            charge_data_info.first_heart_flag = 1;

			timer2_net_connect_start(40000);
			
			break;
		}
		//计费模型验证请求应答
		case FRAME_TYPE_0X06:
		{
			if(on_cmd_frame_type_0X06(pack) == 0)
			{
				yun_stage_type_step = FRAME_TYPE_0X03;
			}		
			else
			{
				yun_stage_type_step = FRAME_TYPE_0X09;
			}
			break;
		}	

		//计费模型请求应答
		case FRAME_TYPE_0X0A:	
		{
			on_cmd_frame_type_0X0A(pack);
			yun_stage_type_step = FRAME_TYPE_0X03;
			
			break;
		}	

        case FRAME_TYPE_0XA6:
        {
            on_cmd_frame_type_0XA6(pack);
			break;
        }

		//启动
		// case FRAME_TYPE_0XA8:
        case FRAME_TYPE_0XAA:
		{
			// on_cmd_frame_type_0XA8(pack);
            on_cmd_frame_type_0XAA(pack);
			break;
		}
		
		//停止
		case FRAME_TYPE_0X36:
		{
			on_cmd_frame_type_0X36(pack);
			break;
		}
		
		//订单应答
		case FRAME_TYPE_0X40:
		{
			if(on_cmd_frame_type_0X40(pack) == 0)
			{			
				//清楚订单数据
				yun_cmd_ctrl.add_order_record_send_flag = 0;
				PACK_DATA_0X3D *paddorder = get_add_order_data();
				memset(paddorder, 0, sizeof(PACK_DATA_0X3D)); 
				
				yun_cmd_ctrl.order_record_send_flag = 0;
				PACK_DATA_0X3D *porder = get_order_data();
				memset(porder, 0, sizeof(PACK_DATA_0X3D)); 
				
				//清除存储的订单数据
				spi_flash_sector_erase(8192);
				vTaskDelay(100);
				porder->write_flag = 0;
				spi_flash_buffer_write((uint8_t *)porder, 8192, sizeof(PACK_DATA_0X3D));

                period_temp_energy = 0;
				//清除订单数据c
				clean_meter_info_flag = 1;
					
			}
			break;
		}

		//默认最大功率下发
		case FRAME_TYPE_0X60:
		{
			on_cmd_frame_type_0X60(pack);
			break;
		}
       
		
		//时间对时
		case FRAME_TYPE_0X56:
		{
			on_cmd_frame_type_0X56(pack);
			break;
		}
		
		//计费模型下发
		case FRAME_TYPE_0X58:
		{
			uint8_t ret = 0;
			if(on_cmd_frame_type_0X58(pack) == 0)
			{
				ret = 1;
			}
			else
			{
				ret = 0;
			}
			charger_to_server_0X57(ret);
			break;
		}
		
		//远程重启
		case FRAME_TYPE_0X92:
		{
			on_cmd_frame_type_0X92(pack);
			break;
		}
		
		// //二维码设置
		// case FRAME_TYPE_0X5B:
		// {
		// 	on_cmd_frame_type_0X5B(pack);
		// 	break;
		// }
		
		//远程升级
		case FRAME_TYPE_0X94:
		{
			on_cmd_frame_type_0X94(pack);
			break;
		}
		
		//远程账户余额更新
		case FRAME_TYPE_0X42:
		{
			on_cmd_frame_type_0X42(pack);
			break;
		}
		
		//交易记录召唤
		// case FRAME_TYPE_0X4D:
		// {
		// 	on_cmd_frame_type_0X4D(pack);
		// 	break;
		// }	

  		//设置功率
		case FRAME_TYPE_0X52:
		{
			on_cmd_frame_type_0X52(pack);
			break;
		}	  

        //设备重置
        case FRAME_TYPE_0X96:
        {
            on_cmd_frame_type_0X96(pack);
            break;
        }

        //系统设置
        case FRAME_TYPE_0X0E:
        {
            on_cmd_frame_type_0X0E(pack);
            break;
        }
		
		
		default: break;
	}
}


void init_aes_cbc_key(void)
{
	aes_init_4G(key);
}

void decrypt_data(SERVER_PACK *pack, uint8_t *data, uint16_t *len)
{
	uint16_t lenth = pack->len - 4;
	
	if(pack->encrypt_flag == 0x01)
	{
		memcpy(data, pack->data, lenth);
		
		AES_Decrypt_CBC_4G(data, data, lenth, key_vi);
		lenth = AES_delete_pkcs7Padding_4G(data, lenth);			
	}
	else
	{
		memcpy(data, pack->data, lenth);
	}
	
	pack->data = data;	
}


//启动时初始化信息
void start_event_init_data(void)
{
	// uint8_t data8;
	
	// //订单号
	// memset(charge_data_info.order_num, 0, 10);
	// memcpy(charge_data_info.order_num, charge_data_info.current_time, 6 );
	// data8= xTaskGetTickCount() %100;
	// charge_data_info.order_num[9] = ((data8 /10) *16) +data8 % 10;

	// data8 =  (xTaskGetTickCount()/100) %100;
	// charge_data_info.order_num[8] =((data8 /10)*16) +data8 % 10;

	// data8 =  (xTaskGetTickCount()/10000) %100;
	// charge_data_info.order_num[7] =((data8 /10)*16) +data8 % 10;

	// data8 =   (xTaskGetTickCount()/1000000) %100;
	// charge_data_info.order_num[6] =((data8 /10)*16) +data8 % 10;	
	
	//启动类型
	charge_data_info.start_type =  gt_evs_ctrl.evs_event.event_start_type;
	
	//启动时间
	memcpy(charge_data_info.start_time, charge_data_info.current_time, 6);
	charge_data_info.start_time_s = gt_sys_rtc_time.rtc_s;
	    
	//启动电量
	charge_data_info.start_power = exitflash_para.cnt_energy * 10000;
    charge_data_info.current_power = charge_data_info.start_power + gt_meter_info.pq * 10000;
	SegPrintf("start_power: %llu\r\n",charge_data_info.start_power); 
	//停止原因
	charge_data_info.stop_reason = 0;
}

void charge_event_current_data(void)
{
    charge_data_info.output_vol = gt_meter_data.ecc_v * 0.01;
    charge_data_info.output_cur = gt_meter_data.ecc_i * 0.01;
    charge_data_info.power = gt_meter_data.ecc_p * 0.1;
    charge_data_info.temp = gt_collect_value.temp_value + 40;

    charge_data_info.duration = gt_sys_rtc_time.rtc_s - charge_data_info.start_time_s;

    charge_data_info.current_power = charge_data_info.start_power + gt_meter_info.pq * 10000;
    // 电表读数
}

void stop_event_init_data(void)
{	
    //结束电量	
    charge_data_info.end_power = charge_data_info.start_power + gt_meter_info.pq * 10000;
    charge_data_info.current_power = charge_data_info.end_power;
	//结束时间
	memcpy(charge_data_info.end_time, charge_data_info.current_time, 6);
	charge_data_info.end_time_s = gt_sys_rtc_time.rtc_s;
	charge_data_info.duration = charge_data_info.end_time_s - charge_data_info.start_time_s;

    // if (charge_data_info.connect_flag == 0)
    // {
    //     uint32_t start_flash_addr = 0x003000;
    //     uint32_t middle_flash_addr = 0x004000;
    //     static uint32_t flash_addr = 0x003000;
    //     PACK_DATA_0X3D *porder = get_offline_order_data();
                
    //     // if (exitflash_para.offline_order_num == 0)//无订单时
    //     // {
    //     //     spi_flash_sector_erase(start_flash_addr);
    //     // }
    //     // if (exitflash_para.offline_order_num == 16)//到下一扇区时
    //     // {
    //     //     spi_flash_sector_erase(middle_flash_addr); 
    //     // }
    //     // if (exitflash_para.offline_order_num == 32)//写满时
    //     // {
    //     //     exitflash_para.offline_order_num = 0;
    //     //     flash_addr = 0x003000;
    //     // }
    //     // //更新离线订单数据
    //     // updata_offline_order_data();
    //     // exitflash_para.offline_order_num++;

    //     flash_addr += 0x100;

    //     spi_flash_sector_erase(0);
    //     exitflash_para.flash_flag = 0x5a5a;
    //     spi_flash_buffer_write((uint8_t *)&exitflash_para, 0, sizeof(ts_exitflash_para));

    //     //保存数据
    //     vTaskDelay(100);
    //     porder->write_flag = 0x5a5a;
    //     spi_flash_buffer_write((uint8_t *)porder, flash_addr, sizeof(PACK_DATA_0X3D));

    // }
    if (charge_data_info.offline_start_flag == 1) //暂时这么处理，当为离线启动时，直接清除计量数据
    {
        clean_metedata();
    }

	//停止原因
	charge_data_info.stop_reason = gt_evs_ctrl.evs_event.event_stop_reason;


	//SEGGER_RTT_printf(0,"stop_event_init_data\r\n");
}

bool start_command_sent = false;
// 启动方式
void start_methods(void)
{
    if (start_command_sent) 
    {
        return;
    }

    if (charge_data_info.mastercard_flag == 1)
    {
        return;
    }

    if (charge_data_info.connect_flag == 0)
    {
        return;
    }

    switch (gt_evs_ctrl.evs_event.event_start_type) 
    {
        case CHARGE_START_MODE_CARD: //刷卡启动
        {
            charger_to_server_0XA5(1, charge_data_info.logic_cardnum, 0x01);
            start_command_sent = true;
            break;
        }
        case CHARGE_START_MODE_BLUE_NO_SENSE: //蓝牙无感启动
        {
            charger_to_server_0XA5(1, 0, 0x07);
            start_command_sent = true;
            break;
        }
        case CHARGE_START_MODE_BLUE_COMMAND: //蓝牙命令启动
        {
            charger_to_server_0XA5(1, 0, 0x08);
            start_command_sent = true;
            break;
        }
        case CHARGE_START_MODE_PNP: //即插即充启动
        {
            charger_to_server_0XA5(1, 0, 0x09);
            start_command_sent = true;
            break;
        }
        default: break;
    }
}

//重置发送
void reset_start_flag(void)
{
    start_command_sent = false;
}



