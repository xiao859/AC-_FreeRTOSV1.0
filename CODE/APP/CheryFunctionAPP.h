#ifndef __CHERYFUNCTIONAPP_H
#define __CHERYFUNCTIONAPP_H


#include <stdint.h>
#include <string.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* 数据转换 */

#define sw16(A) ((((uint16_t)(A) & 0xff00) >> 8) | (((uint16_t)(A) & 0x00ff) << 8))
#define sw32(A) ((((uint32_t)(A) & 0xff000000) >> 24) | (((uint32_t)(A) & 0x00ff0000) >> 8) | (((uint32_t)(A) & 0x0000ff00) << 8) | (((uint32_t)(A) & 0x000000ff) << 24))
#define sw64(A) ((uint64_t)(\
				(((uint64_t)(A)& (uint64_t)0x00000000000000ffULL) << 56) | \
				(((uint64_t)(A)& (uint64_t)0x000000000000ff00ULL) << 40) | \
				(((uint64_t)(A)& (uint64_t)0x0000000000ff0000ULL) << 24) | \
				(((uint64_t)(A)& (uint64_t)0x00000000ff000000ULL) << 8) | \
				(((uint64_t)(A)& (uint64_t)0x000000ff00000000ULL) >> 8) | \
				(((uint64_t)(A)& (uint64_t)0x0000ff0000000000ULL) >> 24) | \
				(((uint64_t)(A)& (uint64_t)0x00ff000000000000ULL) >> 40) | \
				(((uint64_t)(A)& (uint64_t)0xff00000000000000ULL) >> 56) ))
				
typedef union _integer32 {
	uint8_t bytes[4];
	uint32_t value;
}Integer32;

typedef union _integer16 {
	uint8_t bytes[4];
	uint32_t value;
}Integer16;    
/*************************************/

/* 版本号 */
//#define  HARDWAREVERSION    0x17030101   //硬件版本 
//#define	 SOLFWAREVERSION    0x170C0401   //软件版本
#define  HARDWAREVERSION    0x17030101   //硬件版本 

#define	 SOLFWAREVERSION    0x20250315   //软件版本(升级时必须改)
#define  SOLFWAREVERSION_C  "20250315"   //软件版本，字符串形式(升级时必须改) 

#define  HARDWARE4G_VERSION 0x17030101   //4G硬件版本
#define  SOLFWARE4G_VERSION 0x17030D01   //4G软件版本
/*************************************/

#define BYTE_ALIGN   __attribute__ ((packed))  //单字节对齐

#define  CHERY_PROTOCOL_VER   1       //服务器协议版本

typedef struct {
	uint8_t start_field1; 		//起始域1
	uint8_t start_field2; 		//起始域2
	uint8_t protocol_ver; 		//协议版本
	uint16_t function_cmd; 		//功能码
	uint8_t pile_num[20]; 		//充电桩编号
	uint8_t Port;          		//枪号
	uint8_t sum_crc;        	//校验码
	uint8_t fill_len;       	//补位长度
	uint16_t encry_len;   		//数据域加密后的长度
	uint8_t encry_type;   		//加密类型
	uint8_t pack_type;    		//包类型
	uint8_t pack_num;      		//包编码
	uint8_t pack_total;   		//包总数
    uint8_t pack_data[1400];  	//数据域	
}BYTE_ALIGN ts_chery_pack_data;

typedef struct {
	uint8_t ser_req_reg_info[16];  //服务器登录加密信息
	uint8_t last_key[16];          //注册成功后的秘钥 由平台生成返回
}ts_chery_data_info; //接收到的应答信息
extern ts_chery_data_info chery_data_info;

typedef struct {
	uint8_t authentication_permission; //鉴权权限
	uint8_t bluetooth_key;             //蓝牙钥匙
	uint8_t auto_chg;                  //即插即用
}ts_chery_para_cfg; //参数配置

typedef struct{
	uint8_t status;   //应答状态
	
}ts_chery_send_data_ack;	//发送应答数据数据

typedef enum
{
	CHERY_DATA_INIT = 0,
	CHERY_REGPILE = 1,	 //注册桩编码
	CHERY_REQREG = 2,		 // 请求登陆
	CHERY_REG= 3,          // 登陆 
	CHERY_HEARTBEAT = 4,   //心跳
} CHERY_STAGE_TYPE_STEP;

typedef struct {
	uint8_t start_event_send_flag;	//启动事件发送标志
	uint8_t charge_event_send_flag; //充电事件发送标志
	uint8_t stop_event_send_flag;   //停止事件发生发送标志
	uint8_t order_record_send_flag; //订单记录发送标志
	uint8_t para_set_ack_flag;      //参数设置应答标志
	
	uint8_t add_order_record_send_flag;
	
	uint8_t ctrl_cmd_ack;           //控制命令应答
	uint8_t ctrl_cmd_ack_res;       //控制命令应答结果
	uint8_t ctrl_cmd_ack_uuid[6];
}ts_chery_cmd_ctrl;
extern ts_chery_cmd_ctrl chery_cmd_ctrl;

typedef struct{
	uint8_t UpdataAgreement;
	uint8_t FtpIp[4]; 
	uint16_t FtpPort;
	uint8_t FileNameLen; //主控硬件版本
	uint8_t FileName[50];
	uint8_t UserLen;
	uint8_t User[50];
	uint8_t PasswordLen;
	uint8_t Password[50];
	uint8_t SolfType;
	uint32_t McuSVer;
	uint32_t McuHVer;
	uint32_t Net4gSVer;
	uint32_t Net4gHVer;
	uint8_t SignType;
	uint16_t SignLen;
	uint8_t SignData[32];
}BydNet4gUpdataInfo;  //平台返回的版本信息


/* 功能函数 */
void chery_public_data_init(void); //初始化公共参数
void app_chery_function_send_message(void);
void app_chery_function_recv_message(uint8_t *data, uint16_t length);



#endif

