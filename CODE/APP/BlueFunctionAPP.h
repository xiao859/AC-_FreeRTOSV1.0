#ifndef __BLUEFUNCTIONAPP_H
#define __BLUEFUNCTIONAPP_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include <stdbool.h>
#include "semphr.h"

#define BYTE_ALIGN   __attribute__ ((packed))  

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


#define TXDATA_LEN_MAX       300

extern TaskHandle_t BlueRecvTask_handler;
extern TaskHandle_t BlueSendTask_handler;


enum SB16_DEV_ADV
{
	ADV_ON = 1,
	ADV_OFF = 0
};

enum SB16_DEV_SCAN
{
	SCAN_ON = 1,
	SCAN_OFF = 0
};

enum SB16_PHY_RX
{
	PHY_RX_1MBPS = 0x01,
	PHY_RX_2MBPS = 0x02,
	PHY_RX_CODED = 0x04
};

enum SB16_PHY_TX
{
	PHY_TX_1MBPS = 0x01,
	PHY_TX_2MBPS = 0x02,
	PHY_TX_CODED = 0x04
};

enum SB16_SCAN_FLAG
{
	BLE_SCAN_STOP = 0x00,
	BLE_SCAN_START = 0x01
};

enum SB16_DEV_RECONN
{
	RECONN_ON = 1,
	RECONN_OFF = 0
};

#define LSD_OPERATE_ADV                      0x00
#define LSD_OPERATE_SCANNING                 0x01
#define LSD_OPERATE_CONNECT                  0x02
#define LSD_OPERATE_DISCONNECT               0x03
#define LSD_UPDATE_CONNECTPARAM              0x04
#define LSD_UPDATE_DLE                       0x05
#define LSD_UPDATE_PHY                       0x06

#define LSD_UPDATE_MTU                       0x10
#define LSD_READ_EIGENVALUES                 0x12  
#define LSD_WRITR_EVUUID                     0x13  
#define LSD_WRITR_EVHAND                     0x14  
#define LSD_ENABLE_NOTIFY                    0x15  

#define LSD_REALTIMESTATUS_INQUIRE           0x20  
#define LSD_REALTIMEPARAM_INQUIRE            0x21  

#define LSD_PROTOCOLPARAM_SET                0x30  
#define LSD_PROTOCOLPARAM_INQUIRE            0x31  
#define LSD_ADVPARAM_SET                     0x32  
#define LSD_ADVPARAM_INQUIRE                 0x33  
#define LSD_SCANPARAM_SET                    0x34  
#define LSD_SCANPARAM_INQUIRE                0x35  
#define LSD_CONNECTPARAM_SET                 0x36  
#define LSD_CONNECTPARAM_INQUIRE             0x37  
#define LSD_DEVICENAME_SET                   0x38  
#define LSD_DEVICENAME_INQUIRE               0x39  

#define LSD_SERVERPARAM_SET                  0x3A  
#define LSD_SERVERPARAM_INQUIRE              0x3B  
#define LSD_SERVERPARAM_SET_UUID             0x3C
#define LSD_PEERPARAM_INQUIRE                0x3D

#define LSD_UARTPARAM_SET                    0x40  
#define LSD_UARTPARAM_INQUIRE                0x41  
#define LSD_DEOUTDELAY_PARAM_SET             0x42
#define LSD_DEOUTDELAY_PARAM_INQUIRE         0x43
#define LSD_TXPOWER_PARAM_SET                0x44
#define LSD_TXPOWER_PARAM_INQUIRE            0x45
#define LSD_DEVICE_MACADDR_SET               0x46
#define LSD_OPERATE_RECONN                   0x47
#define LSD_RECONN_MACADDR_SET               0x48
#define LSD_RECONN_PARAM_SET                 0x49
#define LSD_RECONN_PARAM_INQUIRE             0x4A

#define LSD_OPERATE_OTA                      0x4F

#define LSD_DEVICEPARAM_INQUIRE              0xF0  
#define LSD_DEVICE_RESET                     0xF1  


#define LSD_EXPLAN_INITFINISH                0x80  
#define LSD_EXPLAN_RECEIVEDBROADCAST         0x82  
#define LSD_EXPLAN_SCANFINISH                0x83  
#define LSD_EXPLAN_CONNECTFINISH             0x84  
#define LSD_EXPLAN_DISCONNECT                0x85  
#define LSD_EXPLAN_UPDATACP                  0x86  
#define LSD_EXPLAN_UPDATADLE                 0x87  
#define LSD_EXPLAN_UPDATAPHY                 0x88  
#define LSD_EXPLAN_UPDATAMTU                 0x89  
#define LSD_EXPLAN_DISCOVERYFINISH           0x8A  
#define LSD_EXPLAN_READBACK                  0x8B  
#define LSD_EXPLAN_RECEIVEDATA               0x8C  
#define LSD_MATCH_REQUEST                  	 0x8E  
#define LSD_MATCH_STATUS               		 0x8F  

typedef struct {
	uint8_t server_uuid[2];
	uint8_t write_uuid[2];
	uint8_t read_uuid[2];
	uint8_t local_mac_addr[6]; 	
	uint8_t remote_mac_addr[6]; 
	uint8_t connect_flag;       
	uint8_t rec_data[128];      
	uint8_t rec_length;         
	uint8_t rec_flag;
}ts_blue_info;

typedef struct {
	ts_blue_info slave_device;
	ts_blue_info master_device;
	uint8_t random_number[10];
}ts_blue_info_data;

typedef struct {
	uint8_t master_connect_ack;
	uint8_t master_notify_ack;
	uint8_t master_mtu_ack;
	uint8_t master_auth_ack;
	uint8_t master_car_ack;
	uint8_t master_car_sta;
}ts_blue_cmd_step;

typedef struct {
    uint8_t bind;                               //绑定状态
    uint8_t blue_uid[16];                       //UID
    uint32_t blue_pin;                          //PIN码
    uint16_t current_start_type;                //当前启动类型
    uint16_t detect_methods;                    //硬件使用的检测方式
    uint8_t connect_type;                       //连接方式 0：未设置，1：云平台，2，蓝牙直连（有网络的默认 1，无网络默认 2)
    uint8_t max_current_set;                    //最大电流设置
    uint8_t compatibility_start_mode;           //兼容启动方式
    uint8_t timed_effective_method;             //定时生效方式
    uint8_t time_start_time[7];                 //定时开始时间
    uint8_t time_stop_time[7];                  //定时结束时间
    uint8_t pin_reset_flag;                       //重置pin码
}flash_dev_save_t;

extern ts_blue_info_data blue_info_data;
extern SemaphoreHandle_t ble_xMutex;

extern void BlueFunctionAppInit(void);
extern flash_dev_save_t* access_flash_dev_save(void);
extern uint8_t get_match_status(void);
#endif


