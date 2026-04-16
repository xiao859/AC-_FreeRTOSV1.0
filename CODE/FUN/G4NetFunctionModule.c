#include "G4NetFunctionModule.h"
#include "bsp_uart.h"
#include "uart_print.h"
#include "SwitchFunctionModule.h"

/**********************************函数定义********************************/
static void Net_Uart4InputProcessCallback(uint8_t *data, uint8_t *len);

/**********************************变量定义********************************/
static Uart4RcvData g_tUart4RcvData;

/**********************************消息队列********************************/
static QueueHandle_t Uart4MessageQueue;

static void Uart4Message_Queue_Create(void)
{
	Uart4MessageQueue = xQueueCreate(4, 4);
}

static BaseType_t Uart4Message_Queue_Put(void *pvBuffer, TickType_t xTicksToWait)
{
	static BaseType_t xHigherPriorityTaskWoken = pdFALSE;

	return xQueueSendFromISR(Uart4MessageQueue, pvBuffer, &xHigherPriorityTaskWoken);
}

/* pdTRUE
 * pdFALSE
 */
static BaseType_t  Uart4Message_Queue_Get(void *pvBuffer, TickType_t xTicksToWait)
{
	return xQueueReceive(Uart4MessageQueue, pvBuffer, xTicksToWait);
}

static int8_t WaitFindStr(char *src, TickType_t timeout)
{
	uint8_t que_data;
	BaseType_t event = Uart4Message_Queue_Get(&que_data, timeout);
	if(event == pdTRUE)
	{
		if(strstr((char*)g_tUart4RcvData.data,src)!=0)
			return 0;		
	}
	return -1;
}


/**********************************中断数据回调****************************/
static void Net_Uart4InputProcessCallback(uint8_t *data, uint8_t *len)
{
	g_tUart4RcvData.len = *len > sizeof(g_tUart4RcvData.data) ? sizeof(g_tUart4RcvData.data) : *len;
	
	memcpy(g_tUart4RcvData.data, data, g_tUart4RcvData.len);

//	Uart4RcvData *p = &g_tUart4RcvData;
//	
//	Uart4Message_Queue_Put((Uart4RcvData*)&p, 0);
	uint8_t que_data = 1;
	Uart4Message_Queue_Put(&que_data, 0);
}


/**********************************外部调用****************************/
/* 4G网络设备硬件初始化 */
int8_t G4FunModInit(void)
{
	bsp_uart4_init();
	bsp_uart4_call(Net_Uart4InputProcessCallback);
	
	Uart4Message_Queue_Create();
	
	return 0;
}

int8_t G4FunModReset(void)
{
	SwitchOutputData *p = GetSwitchOutputData();
	p->BitSwitchSetData.NetReset = true;
	vTaskDelay(500);
	p->BitSwitchSetData.NetReset = false;
	vTaskDelay(500);
	
	return 0;
}

//模块快复位
static int8_t module_powoff(void)
{
	int ret;
	
	G4FunModReset();
	ret = WaitFindStr("RDY", 2000);
	if(ret == 0)
		return 0;
	ret = WaitFindStr("RDY", 2000);
	if(ret == 0)
		return 0;
	
	return -1;
}

//关闭回显
static int8_t close_ate(void)
{
	char *s = "ATE0\r\n";
	
	/* 发送命令 */
	net_printf("%s", s);
	
	/* 等待应答 */
	return WaitFindStr("OK", 2000);	
}

//查询SIM卡状态
static int8_t query_cpin(void)
{
	char *s = "AT+CPIN?\r\n";
	
	/* 发送命令 */
	net_printf("%s", s);
	
	/* 等待应答 */
	return WaitFindStr("OK", 2000);	
}

//查询信号强度
static int8_t query_csq(void)
{
	char *s = "AT+CSQ\r\n";
	/* 发送命令 */
	net_printf("%s", s);
	
	/* 等待应答 */
	return WaitFindStr("OK", 2000);	
}

//查询当前网络注册状态
static int8_t query_creg(void)
{
	char *s = "AT+CREG?\r\n";
	/* 发送命令 */
	net_printf("%s", s);
	
	/* 等待应答 */
	return WaitFindStr("+CREG: 0,1", 2000);			
}

//查询SIM卡号
static int8_t query_qccid(void)
{
	char *s = "AT+QCCID\r\n";
	/* 发送命令 */
	net_printf("%s", s);
	
	/* 等待应答 */
	return WaitFindStr("OK", 2000);			
}

//配置移动场景参数
static int8_t set_qicsgp(void)
{
	char *s = "AT+QICSGP";
	/* 发送命令 */
	net_printf("%s=1,1,\"CMIOT\",\"\",\"\",1\r\n", s);
	
	/* 等待应答 */
	return WaitFindStr("OK", 2000);		
}

//去激活
static int8_t set_qideact(void)
{
	char *s = "AT+QIDEACT=1\r\n";
	/* 发送命令 */
	net_printf("%s", s);
	
	/* 等待应答 */
	return WaitFindStr("OK", 2000);	
}

//激活移动场景
int8_t set_qiact(void)
{
	char *s = "AT+QIACT=1\r\n";
	/* 发送命令 */
	net_printf("%s", s);
	
	/* 等待应答 */
	return WaitFindStr("OK", 2000);	
}

//是否激活成功
static int8_t query_qiact(void)
{
	char *s = "AT+QIACT?\r\n";

	/* 发送命令 */
	net_printf("%s", s);
	
	/* 等待应答 */
	return WaitFindStr("OK", 2000);	
}

//创建socket，连接网络
static int8_t creat_net_qiopen(void)
{
	char *s = "AT+QIOPEN";
	/* 发送命令 */
	net_printf("%s=1,0,\"TCP\",%s,%s,0,2\r\n", s, NET_IP, NET_PORT);
	
	vTaskDelay(3000);
	/* 等待应答 */
	return WaitFindStr("CONNECT", 2000);	
}

//static int8_t set_qiswtmd(void)
//{
//	char *s = "AT+QISWTMD = 0,2";
//	vTaskDelay(3000);
//	/* 等待应答 */
//	return WaitFindStr("CONNECT", 2000);
//}

int8_t G4FunModConnect(void)
{
	PtsSigninMessage p = GetSigninMessage();
	
	int ret;
	static uint8_t sta = 0;
	static uint8_t cnt_time;
	static uint8_t cnt_restar = 0; 	//记录重启次数
	static uint8_t cnt_count = 0;
	
	cnt_time++;
	if((cnt_time % 80 == 0) || (cnt_count >= 4))
	{
		cnt_time = 0;
		cnt_count = 0;
		sta = 0;
		cnt_restar++;
		if(cnt_restar >= 50)
		{
			p->FeedG4Restar = 1; //发送整桩重启标志
			cnt_restar = 0;
		}
	}
	
	switch(sta)
	{
		case 0:
		{
			ret = module_powoff();
			if(ret == 0)			
				sta = 1;
			break;
		}
		case 1:
		{		
			ret = close_ate();
			if(ret == 0)
			{		
				sta = 2;
			}
			break;			
		}
		case 2:
		{
			ret = query_cpin();
			if(ret == 0)	
			{		
				sta = 3;
			}
			break;
		}
		case 3:
		{	
			ret = query_csq();
			if(ret == 0)	
			{		
				sta = 4;
			}
			break;
		}	
		case 4:
		{	
			ret = query_creg();
			if(ret == 0)			
				sta = 5;
			break;
		}
		case 5:
		{
			ret = query_qccid();
			if(ret == 0)
				sta = 6;
			break;
		}
		case 6:
		{
			ret = set_qicsgp();
			if(ret == 0)
				
      /*读取SIM卡号*/				
			memcpy(p->SimCardNum, g_tUart4RcvData.data + 10, 20);		
			if(p->SimCardNum[0] == 0)
			{
				sta = 5;
			}
			else
			{
				sta = 7;
			}
					
			break;
		}	
		case 7:
		{
			ret = set_qideact();
			if(ret == 0)			
				sta = 8;
			break;
		}
		case 8:
		{
			ret = set_qiact();
			if(ret == 0)			
				sta = 9;
			break;
		}

		case 9:
		{
			ret = query_qiact();
			if(ret == 0)			
				sta = 10;
			break;
		}	
		case 10:
		{
			ret = creat_net_qiopen();
			if(ret == 0)			
				sta = 11;
			cnt_count++;
			break;
		}			
		case 11:
		{
			cnt_time = 0;
			cnt_count = 0;
			sta = 0;
			return 0;
		}
	}
	
	return -1;
}

/* 串口功能回环测试 */
void G4FunModLookbackTest(void)
{
	Uart4RcvData *p;
	BaseType_t event = Uart4Message_Queue_Get((Uart4RcvData*)&p, 0);
	if(event == pdTRUE)
	{
		bsp_uart4_write((uint8_t*)p->data, p->len);
	}
}

/**********************************功能接口****************************/
unsigned int crc16(unsigned char *buf, int len)
{
    unsigned int crc = 0xFFFF;
    for (int pos = 0; pos < len; pos++)
    {
        crc ^= (unsigned int)buf[pos]; // XOR byte into least sig. byte of crc
        for (int i = 8; i != 0; i--)   // Loop over each bit
        {
            if ((crc & 0x0001) != 0)   // If the LSB is set
            {
                crc >>= 1; 			   // Shift right and XOR 0xA001
                crc ^= 0xA001;
            }
            else                       // Else LSB is not set
            {
                crc >>= 1;             // Just shift right
            }
        }
    }

    //高低字节转换
//    crc = ((crc & 0x00ff) >>8 ) | ((crc & 0xff00) << 8);
    return crc;
}

bool crc16_checkout(unsigned int crcValue, unsigned char *buf, int len)
{
	unsigned int crc; 
	
	crc = crc16(buf, len);
	return (crc == crcValue) ? true : false;
}


int8_t NetSendWrite(uint8_t *data, uint8_t length)
{
	return bsp_uart4_write(data, length);
}

int8_t NetRecvRead(uint8_t **data, uint8_t *len, TickType_t xTicksToWait)
{
	uint8_t que_data;
	BaseType_t event = Uart4Message_Queue_Get(&que_data, xTicksToWait);
	if(event == pdTRUE)
	{
		*data = g_tUart4RcvData.data;
		*len = g_tUart4RcvData.len;
		
		return 0;
	}
	return -1;	
}



