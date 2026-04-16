#ifndef __NETFUNCTIONAPP_H
#define __NETFUNCTIONAPP_H

#include "FreeRTOS.h"
#include "task.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "timers.h"


// #define NET_IP "8.130.152.38"
// #define NET_PORT 7520


// #define NET_IP "device.ykccn.com"
// #define NET_PORT 9000

// #define NET_IP "114.55.7.88" //云快充测试平台
// #define NET_PORT 8781

// #define NET_IP "uat-device.ykccn.com"
// #define NET_PORT 8782

// #define NET_IP "121.199.192.223"
// #define NET_PORT 8768 

 #define NET_IP "iot-tcp.stratosiot.com" //创维测试平台
 #define NET_PORT 8887 

// #define NET_IP "36.35.21.166"
// #define NET_PORT 8887 



typedef enum {
	NET_MODULE_RESET,      		//模块复位
	NET_MODULE_CLOSE_ATE,  		//关闭回显
	NET_MODULE_QUERY_CPIN, 		//查询CPIN
	NET_MODULE_SET_QICSGP,      //模组定死连接为ipv4
	NET_MODULE_QUERY_CSQ,  		//查询信号CSQ
	NET_MODULE_QUERY_CREG, 		//查询信号CREG
    NET_MODULE_QUERY_QCCID, 	//查询信号CREG
	NET_MODULE_QUERY_CIMI, 	    //查询信号CIMI
	NET_MODULE_QUERY_QICSGP,	//查询QICSGP
    NET_MODULE_QUERY_QIDEACT,	//查询QIDEACT
	NET_MODULE_SET_QIACT,  		//查询QIACT
	NET_MODULE_QUERY_QIACT,
	NET_MODULE_OPEN_CONNECT,    //打开连接
	LX_USER_WORK_ING,           //工作中
}te_net_step_sta;

typedef struct 
{
	te_net_step_sta net_step_sta; 
	char net_ccid[20];
}net_data_info, *p_net_data_info;

extern volatile uint32_t net_connect_err;// 4G错误标志


typedef enum
{
	BL_FSM_START,				//状态机开始
	BL_FSM_START_OK,			//状态机开始完成
	BL_FSM_STOP,				//状态机停止
	
	BL_FSM_4G_MODULE_INIT,      //4G模块初始化
	BL_FSM_GET_FILE_SIZE,       //获取升级文件大小
	BL_FSM_FILE_DOWN_LOAD,      //升级文件下载
	BL_FSM_CLOSE_SOCKET,        //关闭网络
	BL_FSM_MEM_CPY,        		//内存拷贝
	BL_FSM_NULL,
	
} teBLFSM;

typedef struct 
{
	uint32_t filesize;
}ts_ftp_filedata;

typedef enum {
	NET_OTA_MODULE_RESET,      		//模块复位
	NET_OTA_MODULE_TEST_AT,         //AT命令测试
	NET_OTA_MODULE_CLOSE_ATE,  		//关闭回显
	NET_OTA_MODULE_QUERY_CPIN, 		//查询CPIN
	NET_OTA_MODULE_QUERY_CSQ,  		//查询信号CSQ
	NET_OTA_MODULE_QUERY_CREG, 		//查询信号CREG
    NET_OTA_MODULE_QUERY_QCCID, 	//查询信号CREG
	NET_OTA_MODULE_QUERY_QICSGP,	//查询QICSGP
    NET_OTA_MODULE_QUERY_QIDEACT,	//查询QIDEACT
	NET_OTA_MODULE_SET_QIACT,  		//设置QIACT
	NET_OTA_MODULE_QUERY_QIACT,     //查询QIACT

    NET_OTA_MODULE_HTTP_CFG_CONTEXTID,      // 配置HTTP使用的PDP上下文ID
    NET_OTA_MODULE_HTTP_CFG_RESPHEADER,     // 配置HTTP响应头输出
    NET_OTA_MODULE_HTTP_SET_URL,            // 设置HTTP请求的URL
    NET_OTA_MODULE_HTTP_GET,                // 发送HTTP GET请求
    NET_OTA_MODULE_HTTP_READ,               // 读取HTTP响应数据
    NET_OTA_MODULE_HTTP_POST,               // 发送HTTP POST请求
    NET_OTA_MODULE_HTTP_READ_RESPONSE,      // 读取HTTP POST响应

}te_net_ota_step_sta;

typedef enum {
    NET_BIND_MODULE_RESET,
    NET_BIND_MODULE_HTTP_CFG_CONTEXTID,      // 配置HTTP使用的PDP上下文ID
    NET_BIND_MODULE_HTTP_CFG_RESPHEADER,     // 配置HTTP响应头输出
    NET_BIND_MODULE_HTTP_CFG_SSLCTXID,       // 配置SSL上下文ID
    NET_BIND_MODULE_SSL_CFG_VERSION,         // 配置SSL版本
    NET_BIND_MODULE_SSL_CFG_CIPHERSUITE,     // 配置SSL密码套件
    NET_BIND_MODULE_SSL_CFG_SECLEVEL,        // 配置SSL安全级别
    NET_BIND_MODULE_HTTP_SET_URL,            // 设置HTTP请求的URL
    // NET_BIND_MODULE_HTTP_POST,               // 发送HTTP POST请求
    // NET_BIND_MODULE_HTTP_READ_RESPONSE,      // 读取HTTP响应数据
    
} te_net_bind_step_sta; //绑定流程

typedef enum {
    BIND_STATE_IDLE,           // 空闲状态，等待绑定触发
    BIND_STATE_STARTING,       // 绑定开始，初始化阶段
    BIND_STATE_IN_PROGRESS,    // 绑定进行中，执行绑定流程
    BIND_STATE_COMPLETE,       // 绑定成功完成
    BIND_STATE_TIMEOUT         // 绑定超时
} BindingState_t;

bool BootloadFunction_FSM(void);


void NetFunctionAppTaskInit(void);
void timer2_net_connect_start(uint32_t timer);

void load_charger_serial(uint8_t *serial);

int8_t net_ota_module_init_process(void);
int8_t get_http_data(uint32_t *data, uint32_t filenum, uint32_t filetemp);
int8_t get_http_filesize(uint32_t *data);
int8_t close_socket(void);
int8_t get_httpfile_data(char *sbuf, char *data, uint16_t *length, uint32_t filetemp, int timeout);

// static int8_t allocate_buffers(void);
// static void free_ota_buffers(void);

int8_t ota_at_send_cmd(char *sbuf, char *resp, int timeout);
char* wait_for_urc(const char *urc, int timeout_ms);

int8_t net_bind_init_process(void);

void binding_success(void);//置绑定成功为1
void binding_delete(void);//清除绑定状态

void reset_net_bind_state(void);//重置绑定







#endif

