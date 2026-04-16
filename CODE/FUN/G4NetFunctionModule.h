#ifndef __G4NETFUNCTIONMODULE_H
#define __G4NETFUNCTIONMODULE_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include <string.h>
#include "GlobalDataStruct.h"
#include <stdbool.h>

typedef struct {
	
	uint8_t data[150];
	uint8_t len;
}Uart4RcvData;

typedef int8_t (* FUN_P)(uint8_t num);

typedef struct{
	uint8_t msg[150];
	FUN_P func_process;
}NetMessage_Item;

#define UBOUND(Array)  (sizeof(Array)/sizeof(Array[0]))
/*连接服务器宏定义*/
#define NET_TCP "TCP"
#define NET_UDP "UDP"

///*测试服务器的IP和端口号*/

//#define NET_IP  "101.37.31.12"	//服务器的IP地址
//#define NET_PORT "6248"         	//服务器的端口号


/*正式服务器的IP和端口号*/
#define NET_IP  "dpc.gateway.usteu.com"	//服务器的IP地址
#define NET_PORT "7522"         	//服务器的端口号


typedef enum {
	SIGN_IN = 0x40,  //签到 
	HEART   = 0x41,  //心跳包
	STATE   = 0x42,  //状态包
	CHARGE  = 0x43,  //充电包
	STOP    = 0x44,  //停止包
}NetFuncCmd;

extern uint8_t chargr_sta;

int8_t G4FunModInit(void);
void G4FunModLookbackTest(void);
int8_t G4FunModReset(void);
int8_t G4FunModConnect(void);

unsigned int crc16(unsigned char *buf, int len);
bool crc16_checkout(unsigned int crcValue, unsigned char *buf, int len);
int8_t NetSendWrite(uint8_t *data, uint8_t length);
static int8_t module_powoff(void);

//int8_t NetRecvData(PNetInfoData pdata, TickType_t xTicksToWait);
int8_t NetRecvRead(uint8_t **data, uint8_t *len, TickType_t xTicksToWait);

int8_t SigninSendMessage1(uint8_t cmd, PNetInfoData pdata, TickType_t xTicksToWait); //签到报文  主动上传
int8_t HeartSendMessage1(uint8_t cmd, PNetInfoData pdata, TickType_t xTicksToWait);	//心跳报文  主动上传
int8_t StateSendMessage1(uint8_t cmd, PNetInfoData pdata, TickType_t xTicksToWait);  //状态报文  主动上传
int8_t ChargeSendMessage1(uint8_t cmd, uint8_t port, PNetInfoData pdata, TickType_t xTicksToWait); //充电报文  主动上传
int8_t StopSendMessage1(uint8_t cmd, uint8_t port, PNetInfoData pdata, TickType_t xTicksToWait); //停止报文  主动上传

int8_t ReceiveDataMessage(PNetInfoData pdata, TickType_t xTicksToWait);

#endif

