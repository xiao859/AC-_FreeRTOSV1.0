#include "NetFunctionAPP.h"
#include "driver_wdg.h"
#include "HDL_WS2812B.h"
#include "driver_uart2.h"
#include "driver_extflash.h"
#include "driver_intflash.h"

#include "EVSFunctionAPP.h"
#include "MiscCtrlApp.h"
#include "MeterFunctionAPP.h"
#include "CardFunctionAPP.h"
#include "TimerFunctionAPP.h"
#include "LCDFunctionAPP.h"
#include "LeakFunctionAPP.h"
#include "ERRFunctionAPP.h"
#include "BlueFunctionAPP.h"

#include "at_command.h"
#include "GlobalDataStruct.h"
#include "charger_to_server.h"
#include "blue_to_charger.h"
#include "server_common.h"
#include "SEGGER_RTT.h"
#include "Log.h"

#include "sys_config.h"


#define sta_buf_SIZE 3000
#define OTA_CMD_BUF_SIZE 3000
#define FLASH_DATA_SIZE 500

TimerHandle_t timer2_handle = 0;

TaskHandle_t RevcTask_handler;
TaskHandle_t BindTask_handler;
TaskHandle_t SendTask_handler;


volatile uint32_t net_connect_err = 0;// 4G错误标志

// char sta_buf[3000];     //总的存储
// char ota_cmd_buf[3000];    //命令存储
// char flash_data[2048];

// char *sta_buf = NULL;
// char *ota_cmd_buf = NULL;
// char *flash_data = NULL;

// static char sta_buf[3000];
// static char ota_cmd_buf[3000]; 
// static char flash_data[2048];


const char PILE_NUM[] = "32010600001163";  // 7字节桩编码
uint8_t pile_num[7];

char data_buf[100];

net_data_info g_t_net_data_info = {NET_MODULE_RESET};


/* 定义任务功能体函数 */
static void NetFunctionAppSendTask(void * pvParameters);
static void NetFunctionAppRecvTask(void * pvParameters);
static void NetFunctionAppBindTask(void * pvParameters);
static void NetFunctionAppOTATask(void * pvParameters);
static void timer2Callback(TimerHandle_t xTimer);

void NetAppSendFunction(void);
void NetAppRecvFunction(void);
void NetAppBindFunction(void);
void NetAppOTAFunction(void);



static void net_module_init_process(void);

// /* 初始化任务 */
// void NetFunctionAppTaskInit(void)
// {
// 	xTaskCreate(NetFunctionAppSendTask, "NetFunctionAppSendTask", 1024, NULL, 2, &SendTask_handler);
// 	xTaskCreate(NetFunctionAppRecvTask, "NetFunctionAppRevcTask", 1024, NULL, 2, &RevcTask_handler);
//     xTaskCreate(NetFunctionAppBindTask, "NetFunctionAppBindTask", 256, NULL, 1, &BindTask_handler);
//     xTaskCreate(NetFunctionAppOTATask, "NetFunctionAppOTATask", 1024, NULL, 1, NULL);
//     init_pack_send_mutex();
// 	timer2_handle = xTimerCreate("time2", 40000, pdTRUE,(void *)1, timer2Callback);
// }

/* 初始化任务 */
void NetFunctionAppTaskInit(void)
{
    // 调整后大小
//    xTaskCreate(NetFunctionAppSendTask, "NetFunctionAppSendTask", 768, NULL, 2, &SendTask_handler);     // 1024 -> 768 (减少256字)
//    xTaskCreate(NetFunctionAppRecvTask, "NetFunctionAppRevcTask", 1024, NULL, 3, &RevcTask_handler);     // 1024 -> 768 (减少256字)
//    xTaskCreate(NetFunctionAppBindTask, "NetFunctionAppBindTask", 256, NULL, 1, &BindTask_handler);     // 256  -> 192 (减少64字)
//    xTaskCreate(NetFunctionAppOTATask, "NetFunctionAppOTATask", 1024, NULL, 1, NULL);                    // 1024 -> 2048 (OTA需要更多栈)
//    
//    init_pack_send_mutex();
//    timer2_handle = xTimerCreate("time2", 40000, pdTRUE,(void *)1, timer2Callback);
}

void timer2_net_connect_start(uint32_t timer)
{
	xTimerStart(timer2_handle , timer);
}

static void convertStringToHex(const char* str, unsigned char* output) 
{    
    // 遍历字符串每两个字符并转换成字节
    for (int i = 0; i < 7; i++) 
    {
        // 使用 sscanf 将每对字符转换为一个字节
        sscanf(str + 2 * i, "%2hhx", &output[i]);
    }
}

static void convertHexToString(const unsigned char *hex_data, int hex_len, char *output)
{
    const char *hex_chars = "0123456789ABCDEF";
    
    for (int i = 0; i < hex_len; i++) 
    {
        output[i * 2] = hex_chars[(hex_data[i] >> 4) & 0x0F];
        output[i * 2 + 1] = hex_chars[hex_data[i] & 0x0F];
    }
    output[hex_len * 2] = '\0';
}

void busy_delay_ms(uint32_t ms)
{
    // 根据CPU频率校准的循环计数
    // 需要根据实际MCU主频进行调整
    volatile uint32_t cycles_per_ms = SystemCoreClock / 1000 / 3; // 粗略估算
    
    for (volatile uint32_t i = 0; i < ms; i++)
    {
        for (volatile uint32_t j = 0; j < cycles_per_ms; j++)
        {
            __NOP(); // 可选：插入空操作保证循环不被优化
        }
    }
}

static void NetFunctionAppSendTask(void * pvParameters)
{
//    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
//	//读取桩编号
//	internal_flash_read(0x0803F000, (uint32_t*)&gt_firmware_pile_para, sizeof(gt_firmware_pile_para));
//    // spi_flash_buffer_read((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t));
//    //加载一个计费模型，防止计量溢出
//    load_fee_model();

//	memcpy(charge_data_info.pile_num, gt_firmware_pile_para.pile_num, 20);
//	SegPrintf("<pile_num>: %s\r\n\r\n",gt_firmware_pile_para.pile_num);
//    
//	// 将桩编号转换成云快充识别的桩编号
//	convertStringToHex((char*)charge_data_info.pile_num, pile_num);
//    // convertStringToHex(PILE_NUM, pile_num);
//	
//	set_charger_serial(pile_num);

//    if (is_all_zero(pile_num, 7))
//        power_state.is_unwritten_id = 1;
//	
//	//读取蓝牙信息
//	// internal_flash_read(0x0803E800, (uint32_t*)&ble_save_data, sizeof(ts_ble_save_data));

//    if(gt_firmware_pile_para.pnp_flag == 0x5a && (gt_firmware_pile_para.pnp_mode == 0 || gt_firmware_pile_para.pnp_mode == 1))
//	{
//		charge_data_info.pnp_mode_flag = gt_firmware_pile_para.pnp_mode ;
//	}
//	
//	//IP地址
//	if(gt_firmware_pile_para.ip_addr_flag == 0x5a)
//		;
//	else
//		memcpy(gt_firmware_pile_para.ip_addr, NET_IP, 33);
//	
//	//IP端口号
//	if(gt_firmware_pile_para.port_flag == 0x5a)
//		;
//	else
//		gt_firmware_pile_para.port = NET_PORT;	

//    //读取flash中储存的平台设置
//    gt_now_start_mode_data.start_mode_byte = pFlash_dev_save->current_start_type;

//    charge_data_info.card_mode_flag = gt_now_start_mode_data.start_mode_bit.card_start;
//    charge_data_info.pnp_mode_flag  = gt_now_start_mode_data.start_mode_bit.plug_play_start;
//    
//    // if (pFlash_dev_save->current_start_type == 0xFFFF)
//    // {
//    //     gt_now_start_mode_data.start_mode_byte = 0;
//    //     charge_data_info.card_mode_flag = gt_now_start_mode_data.start_mode_bit.card_start = 1;
//    //     charge_data_info.pnp_mode_flag  = gt_now_start_mode_data.start_mode_bit.plug_play_start;
//    //     pFlash_dev_save->current_start_type = gt_now_start_mode_data.start_mode_byte;
//    // }

//    if (pFlash_dev_save->bind == 1)
//    {
//        charge_data_info.net_bind_state = 1;
//    }
//    else
//    {
//        charge_data_info.net_bind_state = 0;
//    }

//    if (pFlash_dev_save->max_current_set == 0xFF){}
//    else
//    {
//        charge_data_info.default_power_flag = 1;
//        charge_data_info.demand_cur = pFlash_dev_save->max_current_set;
//    }

//    if (charge_data_info.demand_cur == 32)
//    {
//        charge_data_info.default_power_flag = 0;
//    }
//    
//    
//    ts_rtc_time st_tm;
//    ts_rtc_time ed_tm;
//    cp56time2a_to_datatime(pFlash_dev_save->time_start_time, &st_tm);
//    cp56time2a_to_datatime(pFlash_dev_save->time_stop_time, &ed_tm);

//    charge_data_info.book_start_time = time_to_s(&st_tm);
//    charge_data_info.book_end_time = time_to_s(&ed_tm);

//    if (charge_data_info.book_end_time > 0 && charge_data_info.book_end_time < charge_data_info.book_start_time)
//    {
//        charge_data_info.book_end_time = charge_data_info.book_end_time + 86400;
//    }

//    if ((charge_data_info.book_start_time != 0 || charge_data_info.book_end_time != 0) && (pFlash_dev_save->timed_effective_method == 1 || pFlash_dev_save->timed_effective_method == 2))
//    {
//        charge_data_info.book_flag = 1;
//    }
//    else
//    {
//        charge_data_info.book_flag = 0;
//    }

	
	while(1)
	{
//		NetAppSendFunction();
		at_send_cmd("AT+QIACT?\r\n", "OK\r\n", cmd_buf, 2000);
		vTaskDelay(10);
	}	
}

static void NetFunctionAppRecvTask(void * pvParameters)
{
	while(1)
	{
		NetAppRecvFunction();
	}	
}

static void NetFunctionAppBindTask(void * pvParameters)
{
	while(1)
	{
		NetAppBindFunction();
        vTaskDelay(10);
	}	
}

static void NetFunctionAppOTATask(void * pvParameters)
{
    while (1)
    {
        NetAppOTAFunction();
    }
}


void NetAppSendFunction(void)
{
	net_module_init_process();
	vTaskDelay(10);	
}

void NetAppRecvFunction(void)
{
//    ts_uart2_data *p = NULL;
//    BaseType_t event = uart2_message_queue_get((uint32_t *)&p, portMAX_DELAY); //等待消息
//    if(event == pdTRUE)
//    {
//        at_recv_parser(p->data, p->length);
//    }
}    

/********************************************************************************/
/* 绑定相关逻辑 */
uint8_t checkBindTrigger(void)
{
    if(charge_data_info.net_bind_flag == 1)
    {
        return 1;
    }
    return 0;
}

void cleanupBinding(void)
{
    charge_data_info.net_bind_flag = 0;
}

void binding_success(void)
{
    charge_data_info.net_bind_state = 1;
    power_state.net_bind_success = 1;
}

void binding_delete(void)
{
    charge_data_info.net_bind_state = 0;
    
}

void binding_fault(void)
{
    charge_data_info.net_bind_state = 2;
    power_state.net_bind_fail = 1;
}


static uint8_t reqnum = 0;
int8_t executeBindingStep(char *Uid)
{
    timer2_net_connect_start(40000);
    char token_data[20];
    uint8_t token[] = TOKEN;
    convertHexToString(token, sizeof(token), token_data);

    // POST请求：发送正式请求 (lastReq=1)
    if(at_send_cmd("AT+QHTTPPOST=56,80,80\r\n", "CONNECT", cmd_buf, 5000) == 0)
    {
        // 等待CONNECT后发送POST数据
        vTaskDelay(100);
        char post[100];

        if (reqnum >= 20)
        {
            sprintf(post, "pileCode=%s&authKey=%s&lastReq=1\r\n", charge_data_info.pile_num, token_data); // 发送正式请求
        }
        else
        {
            sprintf(post, "pileCode=%s&authKey=%s&lastReq=0\r\n", charge_data_info.pile_num, token_data); // 发送正式请求
        }
        
        // 等待POST完成的响应
        if(at_send_cmd(post, "+QHTTPPOST: 0,200", cmd_buf, 15000) == 0)
        {
            vTaskDelay(50);
            // 进入读取响应状态
            // if(at_send_cmd("AT+QHTTPREAD=80\r\n", "+QHTTPREAD: 0", cmd_buf, 10000) == 0)
            if(at_send_cmd("AT+QHTTPREAD=80\r\n", "{", sta_buf, 10000) == 0)
            {
                char statusCode[10];
                char methodType[10];
                char description[50];
                char uid[50];
                SegPrintf("%s\r\n", sta_buf);
                
                // 使用 sscanf 提取数据
                int8_t resut = sscanf(sta_buf, "{\"statusCode\":\"%[^\"]\",\"methodType\":\"%[^\"]\",\"description\":\"%[^\"]\",\"result\":{\"uid\":\"%[^\"]\"}}", statusCode, methodType, description, uid);
                if(resut >= 3)
                {
                    int code = atoi(statusCode);
                    if (code == 200)
                    {
                        reqnum++;
                        if (strstr(sta_buf, "\"result\""))
                        {
                            strncpy(Uid, uid, sizeof(Uid));
                            return 1; //绑定成功
                        }
                    }
                }
                
                return 0;// 手机没绑定
            }
            else 
            {
                return -1;
            }
        }
        else
        {
            return -1;
        }
    }
    else 
    {
        return -1;
    }
        
    return -1;
}

BindingState_t state = BIND_STATE_IDLE;
TickType_t stateStartTime;

void NetAppBindFunction(void)
{    
    switch (state) 
    {
        case BIND_STATE_IDLE:
        {
            if (charge_data_info.net_bind_state == 1)
            {
                return;
            }

            // 等待触发信号
            if (checkBindTrigger()) 
            {
                state = BIND_STATE_STARTING;
                stateStartTime = xTaskGetTickCount();
            }
            break;
        }
        
        case BIND_STATE_STARTING:
        {
            static uint16_t timeout = 0;
            int8_t ret = net_bind_init_process();
            if(ret == 0)
            {
                vTaskDelay(100);
                timeout = 0;
                state = BIND_STATE_IN_PROGRESS;
            }
            else if (ret == -1)
            {
                timeout++;
                if (timeout > 30000)
                {
					timeout = 0;
                    state = BIND_STATE_TIMEOUT;
                }
            }
            break;            
        }
        
        case BIND_STATE_IN_PROGRESS:
        {
            static uint16_t requestCounter = 300;
            char uid[20];
            
            if ((xTaskGetTickCount() - stateStartTime) >= pdMS_TO_TICKS(60000)) 
            {
                state = BIND_STATE_TIMEOUT;
            } 
            else 
            {
                // 每3秒执行一次请求
                if (requestCounter >= 300) 
                {
                    if(executeBindingStep(uid) == 1)
                    {
                        uint8_t blue_uid[20];
                        flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
                        convertStringToHex(uid, blue_uid);
                        memcpy(pFlash_dev_save->blue_uid, blue_uid, 16);   	// UID
                        pFlash_dev_save->bind = 1;
                        pFlash_dev_save->pin_reset_flag = 1;
                        spi_flash_sector_erase(0x280000); 
                        spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
                        state = BIND_STATE_COMPLETE;
                    }
                    requestCounter = 0;
                }
                else
                {
                    requestCounter++;
                }
            }
            break;
        }      

        case BIND_STATE_COMPLETE:
        {
            binding_success();
            vTaskDelay(500);
            cleanupBinding();
            state = BIND_STATE_IDLE;
            break;
        }

        case BIND_STATE_TIMEOUT:
        {
            binding_fault();
            vTaskDelay(500);
            cleanupBinding();
            state = BIND_STATE_IDLE;
            break;
        }
    }
}

//绑定网络配置
te_net_bind_step_sta net_step_stat = {NET_BIND_MODULE_HTTP_CFG_CONTEXTID};

int8_t net_bind_init_process(void)
{
    if (g_t_net_data_info.net_step_sta < 11)
    {
        return -1;
    }

    static uint16_t timeout = 0;
    
    char http_url[256] = "https://iot-api.stratosiot.com/retail/pile/apply";

    switch(net_step_stat)
    {
        case NET_BIND_MODULE_RESET:
        {
            net_step_stat = NET_BIND_MODULE_HTTP_CFG_CONTEXTID;
            return -1;
        }

        case NET_BIND_MODULE_HTTP_CFG_CONTEXTID:
        {
            // 配置HTTP使用的PDP上下文ID为1
            if(at_send_cmd("AT+QHTTPCFG=\"contextid\",1\r\n", "OK\r\n", cmd_buf, 5000) == 0)
            {
                timeout = 0;
                net_step_stat++; // 进入下一状态
            }
            else 
            {
                timeout++;
                if(timeout >= 3) net_step_stat = NET_BIND_MODULE_RESET; // 超时3次则重置模块
            }
            break;
        }
        
        case NET_BIND_MODULE_HTTP_CFG_RESPHEADER:
        {
            // 配置响应头输出，使能后可获取服务器响应头信息
            if(at_send_cmd("AT+QHTTPCFG=\"responseheader\",0\r\n", "OK\r\n", cmd_buf, 5000) == 0)
            {
                timeout = 0;
                net_step_stat++; // 进入下一状态
            }
            else 
            {
                timeout++;
                if(timeout >= 3) net_step_stat = NET_BIND_MODULE_RESET; // 超时3次则重置模块
            }
            break;
        }
        
        case NET_BIND_MODULE_HTTP_CFG_SSLCTXID:
        {
            // 配置SSL上下文ID为1
            if(at_send_cmd("AT+QHTTPCFG=\"sslctxid\",1\r\n", "OK\r\n", cmd_buf, 5000) == 0)
            {
                timeout = 0;
                net_step_stat++; // 进入下一状态
            }
            else 
            {
                timeout++;
                if(timeout >= 3) net_step_stat = NET_BIND_MODULE_RESET;
            }
            break;
        }
        
        case NET_BIND_MODULE_SSL_CFG_VERSION:
        {
            // 配置SSL版本为4 (TLS 1.2)
            if(at_send_cmd("AT+QSSLCFG=\"sslversion\",1,4\r\n", "OK\r\n", cmd_buf, 5000) == 0)
            {
                timeout = 0;
                net_step_stat++; // 进入下一状态
            }
            else 
            {
                timeout++;
                if(timeout >= 3) net_step_stat = NET_BIND_MODULE_RESET;
            }
            break;
        }
        
        case NET_BIND_MODULE_SSL_CFG_CIPHERSUITE:
        {
            // 配置SSL密码套件为0xFFFF (所有支持的密码套件)
            if(at_send_cmd("AT+QSSLCFG=\"ciphersuite\",1,0xFFFF\r\n", "OK\r\n", cmd_buf, 5000) == 0)
            {
                timeout = 0;
                net_step_stat++; // 进入下一状态
            }
            else 
            {
                timeout++;
                if(timeout >= 3) net_step_stat = NET_BIND_MODULE_RESET;
            }
            break;
        }
        
        case NET_BIND_MODULE_SSL_CFG_SECLEVEL:
        {
            // 配置SSL安全级别为0 (不验证证书)
            if(at_send_cmd("AT+QSSLCFG=\"seclevel\",1,0\r\n", "OK\r\n", cmd_buf, 5000) == 0)
            {
                timeout = 0;
                net_step_stat++; // 进入下一状态
            }
            else 
            {
                timeout++;
                if(timeout >= 3) net_step_stat = NET_BIND_MODULE_RESET;
            }
            break;
        }
        
        case NET_BIND_MODULE_HTTP_SET_URL:
        {
            char temp[100] = {0};
            // 发送URL长度和超时时间命令，格式: AT+QHTTPURL=<url_length>,<timeout>
            sprintf(temp, "AT+QHTTPURL=%d,80\r\n", strlen(http_url));
            
            // 发送URL设置命令，等待CONNECT响应
            if(at_send_cmd(temp, "CONNECT", cmd_buf, 5000) == 0)
            {
                // 等待CONNECT后发送URL内容
                vTaskDelay(100);
                // printf(http_url); // 发送URL内容
                
                // 等待URL设置完成的OK响应
                if(at_send_cmd(http_url, "OK", cmd_buf, 10000) == 0)
                {
                    timeout = 0;
                    return 0; // 进入下一状态
                }
                else
                {
                    timeout++; // 增加超时计数
                }
            }
            else 
            {
                timeout++; // 增加超时计数
            }
            
            if(timeout >= 3) net_step_stat = NET_BIND_MODULE_RESET; // 超时3次则重置模块
            break;
        }
                
    }
}

void reset_net_bind_state(void)
{
    net_step_stat = NET_BIND_MODULE_RESET;
}

/********************************************************************************/
/* 基本网络配置相关逻辑 */
static void net_module_init_process(void)
{
	static uint8_t timeout_cnt = 0;
    static uint16_t netth_timeout = 0;
    
    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
	
	switch(g_t_net_data_info.net_step_sta)
	{
		case NET_MODULE_RESET:
		{
            SEGGER_RTT_TerminalOut(1, "############################## 4G RESET ##############################\r\n");
			ptsGPIOOutputData pOutput = GetGPIOOutputData();
			
			pOutput->GPIOOutDataBit.NetRST = false;
			vTaskDelay(500);
			pOutput->GPIOOutDataBit.NetRST = true;
			vTaskDelay(800);
			pOutput->GPIOOutDataBit.NetRST = false;

            if (charge_data_info.dev_port_status == DEV_CHARGE && charge_data_info.offline_start_flag != 1)
            {
                charge_data_info.charging_offline_flag = 1; // 在线时充电中进入reset，判断为掉线
            }
			
			if(at_send_cmd("", "RDY\r\n", cmd_buf,10000) == 0)
			{
				// vTaskDelay(2000);
				g_t_net_data_info.net_step_sta++;
                net_connect_err = 0;
			}

            net_connect_err++;
			
			memset(cmd_buf, 0, sizeof(cmd_buf));
					
			break;
		}
		case NET_MODULE_CLOSE_ATE:
		{
			if(at_send_cmd("ATE0\r\n", "OK\r\n", cmd_buf, 2000) == 0)
			{
				g_t_net_data_info.net_step_sta++;
				timeout_cnt = 0;
                net_connect_err = 0;
			}	
			memset(cmd_buf, 0, sizeof(cmd_buf));
			
			/* 重连 */
			timeout_cnt++;
			
			if(timeout_cnt >= 5)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta = NET_MODULE_RESET;
			}
				
			break;
		}
		case NET_MODULE_QUERY_CPIN:
		{
			if(at_send_cmd("AT+CPIN?\r\n", "OK\r\n", cmd_buf, 5000) == 0)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta++;
                net_connect_err = 0;
			}

			/* 重连 */
			timeout_cnt++;
			
			if(timeout_cnt >= 3)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta = NET_MODULE_RESET;
			}
			
			memset(cmd_buf, 0, sizeof(cmd_buf));

			break;
		}	
		case NET_MODULE_SET_QICSGP:
		{
			if(at_send_cmd("AT+QICSGP=1,1\r\n", "OK\r\n", cmd_buf, 5000) == 0)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta++;
                net_connect_err = 0;
			}

			/* 重连 */
			timeout_cnt++;
			
			if(timeout_cnt >= 3)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta = NET_MODULE_RESET;
			}
			
			memset(cmd_buf, 0, sizeof(cmd_buf));

			break;
		}		
		case NET_MODULE_QUERY_CSQ:
		{
			char csq[3] = {0};
			uint8_t csq_value = 0;
			
			if(at_send_cmd("AT+CSQ\r\n", "+CSQ: ", sta_buf, 2000) == 0)
			{
				memcpy(csq, sta_buf + 8, 2);
				
				csq_value = atoi(csq);
				if(csq_value != 99)
				{
					timeout_cnt = 0;
					g_t_net_data_info.net_step_sta++;
                    net_connect_err = 0;
				}
				else
					vTaskDelay(1000);
			}
			
			memset(sta_buf, 0, sizeof(sta_buf));
			memset(cmd_buf, 0, sizeof(cmd_buf));
			
			/* 重连 */
			timeout_cnt++;
			
			if(timeout_cnt >= 8)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta = NET_MODULE_RESET;
			}
			break;
		}
		case NET_MODULE_QUERY_CREG:
		{
			if(at_send_cmd("AT+CREG?\r\n", "+CREG: 0,1", sta_buf, 2000) == 0)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta++;
                net_connect_err = 0;
			}
			
			memset(sta_buf, 0, sizeof(cmd_buf));
			memset(cmd_buf, 0, sizeof(cmd_buf));
			
			/* 重连 */
			timeout_cnt++;
			
			if(timeout_cnt >= 8)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta = NET_MODULE_RESET;
			}
			break;
		}
		case NET_MODULE_QUERY_QCCID:
		{
			if(at_send_cmd("AT+QCCID\r\n", "+QCCID: ", sta_buf, 2000) == 0)
			{
				timeout_cnt = 0;
				memcpy(charge_data_info.ccid, sta_buf+8, 20);
				g_t_net_data_info.net_step_sta++;
                net_connect_err = 0;
			}
	
			memset(sta_buf, 0, sizeof(sta_buf));
			memset(cmd_buf, 0, sizeof(cmd_buf));
			
			/* 重连 */
			timeout_cnt++;
			
			if(timeout_cnt >= 5)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta = NET_MODULE_RESET;
			}
			
			break;
		}
		case NET_MODULE_QUERY_CIMI:
		{

			g_t_net_data_info.net_step_sta++;
            net_connect_err = 0;
			
			break;
		}
		
        case NET_MODULE_QUERY_QICSGP:
		{
			if(at_send_cmd("AT+QICSGP=1\r\n", "OK\r\n", cmd_buf, 5000) == 0)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta++;
			}
			
			memset(cmd_buf, 0, sizeof(cmd_buf));
			
			/* 重连 */
			timeout_cnt++;
			
			if(timeout_cnt >= 5)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta = NET_MODULE_RESET;
			}
			break;
		}
		case NET_MODULE_QUERY_QIDEACT:
		{
			if(at_send_cmd("AT+QIDEACT=1\r\n", "OK\r\n", cmd_buf, 5000) == 0)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta++;
			}
			
			memset(cmd_buf, 0, sizeof(cmd_buf));
			
			/* 重连 */
			timeout_cnt++;
			
			if(timeout_cnt >= 5)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta = NET_MODULE_RESET;
			}
			break;
		}
		case NET_MODULE_SET_QIACT:
		{
			if(at_send_cmd("AT+QIACT=1\r\n", "OK\r\n", cmd_buf, 2000) == 0)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta++;
			}
			
			memset(cmd_buf, 0, sizeof(cmd_buf));
			
			/* 重连 */
			timeout_cnt++;
			
			if(timeout_cnt >= 5)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta = NET_MODULE_RESET;
			}
			break;
		}
		case NET_MODULE_QUERY_QIACT:
		{
			if(at_send_cmd("AT+QIACT?\r\n", "OK\r\n", cmd_buf, 2000) == 0)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta++;
			}
			
			memset(cmd_buf, 0, sizeof(cmd_buf));
			
			/* 重连 */
			timeout_cnt++;
			
			if(timeout_cnt >= 5)
			{
				timeout_cnt = 0;
				g_t_net_data_info.net_step_sta = NET_MODULE_RESET;
			}
			
			break;
		}
		
		case NET_MODULE_OPEN_CONNECT:
		{
            if (charge_data_info.net_bind_state == 1 || pFlash_dev_save->bind == 1)
            {
                char temp[50];
                sprintf(temp, "AT+QIOPEN=1,0,\"TCP\",%s,%d,0,1\r\n", gt_firmware_pile_para.ip_addr, gt_firmware_pile_para.port);
                printf(temp);
                SEGGER_RTT_TerminalOut(1, "send-> ");
                SEGGER_RTT_TerminalOut(1, temp);

                if(at_find_cmd(cmd_buf, "+QIOPEN: 0,0", 35000) == 0)
                {
                    timeout_cnt = 0;
                    g_t_net_data_info.net_step_sta++;
                    net_connect_err = 0;    
                    charge_data_info.connect_flag = 1; //连接标志
                    charge_data_info.charging_offline_flag = 0; // 清除充电中断连标志
                    timer2_net_connect_start(40000);
                    SEGGER_RTT_TerminalOut(1, "############################## 4G TCP/IP CONNECT ##############################\r\n");
                }
                
                memset(cmd_buf, 0, sizeof(cmd_buf));
                memset(sta_buf, 0, sizeof(sta_buf));
                
                /* 重连 */
                timeout_cnt++;
                
                if(timeout_cnt >= 5)
                {
                    timeout_cnt = 0;
                    g_t_net_data_info.net_step_sta = NET_MODULE_RESET;
                }
            }
            else
            {
                if (netth_timeout >= 3000) //每一分钟获取一次信号强度，防止4G模块自动休眠
                {
                    netth_timeout = 0;
                    get_signal_strength();
                }
                netth_timeout++;
            }

						
			break;
		}
		
		case LX_USER_WORK_ING:
		{	
            /* 处理触发事件应答平台 */
            app_yun_function_send_message();
            
            if(charge_data_info.connect_flag == 0) //掉线
            {
                reset_send_step_flag();
                g_t_net_data_info.net_step_sta = NET_MODULE_RESET; //重连
            }
            
            break;		
        }
	}
}

/********************************************************************************/
/* 应用层OTA相关逻辑 */
ts_ftp_filedata ftp_filedata;
teBLFSM gteBLFSM = BL_FSM_START;

uint16_t flash_length;

void NetAppOTAFunction(void)
{
    if (charge_data_info.dev_port_status == DEV_IDLE || charge_data_info.dev_port_status == DEV_BOOK) // 只有在当桩是空闲状态下才进行升级
    {
        uint32_t flash_flag = 0;
        flash_flag = (bootload_para.load_flag[0] << 24) | (bootload_para.load_flag[1] << 16) 
            |        (bootload_para.load_flag[2] << 8)  | (bootload_para.load_flag[3]);

        if(flash_flag == 0xAA55AA55)
        {
            vTaskDelay(1000);//延时一秒让send能正确发送实时数据
            SEGGER_RTT_TerminalOut(1, "############################## OTA START ##############################\r\n");

            set_ble_set_pin(1);
            vTaskDelay(5000);
            // vTaskSuspend(RevcTask_handler);
            vTaskSuspend(SendTask_handler);
            vTaskSuspend(BindTask_handler);
            vTaskSuspend(EVSTask_handler);
            vTaskSuspend(MeterTask_handler);
            vTaskSuspend(CardTask_handler);
            vTaskSuspend(LCDTask_handler);
            vTaskSuspend(LeakTask_handler);
            vTaskSuspend(BlueRecvTask_handler);
            vTaskSuspend(BlueSendTask_handler);
            vTaskSuspend(MiscTask_handler); //杂项放最后否则会不喂看门狗

            vTaskDelay(200);
            driver_wdg_feed();

            // // 设置USART2中断优先级为高
            // NVIC_SetPriority(USART2_IRQn, 0x0F);

            // // 屏蔽优先级低于0x10的中断
            // __set_BASEPRI(0x10 << (8 - __NVIC_PRIO_BITS));


            vTaskDelay(200);
            driver_wdg_feed();

            // 执行OTA升级
            uint8_t ota_result = 1; // 假设升级失败
            do
            {
                if(!BootloadFunction_FSM())
                {
                    ota_result = 0; // 升级成功
                    break;
                }
                driver_wdg_feed();
                vTaskDelay(10);
            } 
            while(1);

            // 无论升级成功与否，都释放内存
            // free_ota_buffers();

            // 恢复中断屏蔽
            __set_BASEPRI(0);


            if(ota_result == 0)
            {
                driver_wdg_feed();
                // 升级成功，准备重启
                vTaskDelay(200);
                NVIC_SystemReset();
            }
            else
            {
                vTaskResume(MiscTask_handler); //杂项放第一个先喂看门狗
                vTaskResume(RevcTask_handler);
                vTaskResume(SendTask_handler);
                vTaskResume(BindTask_handler);
                vTaskResume(EVSTask_handler);
                vTaskResume(MeterTask_handler);
                vTaskResume(CardTask_handler);
                vTaskResume(LCDTask_handler);
                vTaskResume(LeakTask_handler);
                vTaskResume(BlueRecvTask_handler);
                vTaskResume(BlueSendTask_handler);
                memset(&bootload_para, 0, sizeof(ts_bootload_para));// 升级失败，清除升级标志
                SEGGER_RTT_TerminalOut(1, "############################## OTA FAULT ##############################\r\n");
                // 可以选择记录错误或采取其他恢复措施
            }
        }
        else
        {
            vTaskDelay(500);
        }
    }
}


bool BootloadFunction_FSM(void)
{

	static uint16_t timeout = 0;
	static uint32_t index = 0;
	pts_bootload_para p = get_bootload_para();
	uint32_t flash_flag = 0;
	flash_flag = (p->load_flag[0] << 24) | (p->load_flag[1] << 16) | (p->load_flag[2] << 8) | p->load_flag[3];
	
	if(flash_flag != 0xAA55AA55)
	{
		return false;
	}

	switch((uint16_t)gteBLFSM)
	{
		case BL_FSM_START:
		{
			gteBLFSM = BL_FSM_START_OK;
			break;
		}
		case BL_FSM_START_OK:
		{
			gteBLFSM = BL_FSM_4G_MODULE_INIT;
			break;
		}

		case BL_FSM_STOP:
		{
			return false;
		}
		
		//4G模块初始化
		case BL_FSM_4G_MODULE_INIT:
		{
			int8_t ret = net_ota_module_init_process();
			if(ret == 0)
				gteBLFSM = BL_FSM_GET_FILE_SIZE;
            else
				timeout++;
			if(timeout >= 10)
			{
				timeout = 0;
				gteBLFSM = BL_FSM_STOP;
			}
			break;
		}
		
		//获取升级文件大小
		case BL_FSM_GET_FILE_SIZE:
		{
			uint32_t filesize;
			int8_t ret = get_http_filesize(&filesize);
			if(ret == 0)
			{
				ftp_filedata.filesize = filesize;
				gteBLFSM = BL_FSM_FILE_DOWN_LOAD;
				timeout = 0;
			}
			else
				timeout++;
			if(timeout >= 5)
			{
				timeout = 0;
				gteBLFSM = BL_FSM_4G_MODULE_INIT;
			}
			break;
		}
		
		//升级文件下载
		case BL_FSM_FILE_DOWN_LOAD:
		{
			char temp[100];
            char flash_data[FLASH_DATA_SIZE];
            uint32_t filesize;
            static uint16_t filenum = 0;
            static uint32_t filetemp = 256;
			//uint32_t start_flash_addr = 0x0801e000;
			uint32_t start_exflash_addr = 0x180000;

            int8_t ret = get_http_data(&filesize, index, filetemp);
            if (ret == 0)
            {
                sprintf(temp, "AT+QHTTPREAD=60");
				if(get_httpfile_data(temp, flash_data, &flash_length, filetemp, 10000) == 0)
                {
                    
                    if((start_exflash_addr + index) % sFLASH_SPI_SECTORSIZE == 0)
                    {
                        spi_flash_sector_erase(start_exflash_addr + index);	
                        vTaskDelay(100);	
                        driver_wdg_feed();				
                    }
                    
                    spi_flash_buffer_write((uint8_t *)flash_data, start_exflash_addr + index, filetemp);
                    // 偏移地址
                    
                    index += flash_length;
                    filenum++;
                    if (filenum == (ftp_filedata.filesize / filesize))
                    {
                        filetemp = ftp_filedata.filesize - index;
                    }

					charge_data_info.progress = ((index * 100) / ftp_filedata.filesize) / 10;
                    SegPrintf("##### OTA DOWNLOADING %d% #####\r\n", charge_data_info.progress);
                    
                    //判断接受完成
                    if((flash_length <= 256) && (index == ftp_filedata.filesize))
                    {
                        gteBLFSM = BL_FSM_CLOSE_SOCKET;
                        bootload_para.file_size = filenum * 256;

                        // 存储
                        internal_flash_erase_page(0x803f800);
                        vTaskDelay(100);
                        driver_wdg_feed();
                        internal_flash_write(0x803f800, (uint32_t*)&bootload_para, sizeof(ts_bootload_para));
                        vTaskDelay(200);
                        driver_wdg_feed();

                    }
                    
                    timeout = 0;
                }
                else
                    timeout++;
                if(timeout >= 6)
                {
                    timeout = 0;
                    gteBLFSM = BL_FSM_4G_MODULE_INIT;
                }
            }
			
			
			flash_length = 0;
			memset(flash_data, 0, FLASH_DATA_SIZE);
			
			break;
		}
			
		case BL_FSM_CLOSE_SOCKET:
		{	
			int ret = close_socket();
			if(ret == 0)
			{
				timeout = 0;
                gteBLFSM = BL_FSM_STOP;
			}
			else
				timeout++;
			if(timeout >= 10)
			{
				timeout = 0;
                gteBLFSM = BL_FSM_STOP;
			}
			break;
		}
	}
	
	return true;
}


te_net_ota_step_sta net_step_sta = {NET_OTA_MODULE_HTTP_CFG_CONTEXTID};

int8_t net_ota_module_init_process(void)
{
	pts_bootload_para p = get_bootload_para();
	
	
	static uint16_t timeout = 0;
    
	switch(net_step_sta)
	{
        case NET_OTA_MODULE_HTTP_CFG_CONTEXTID:
        {
            // 配置HTTP使用的PDP上下文ID为1
            if(at_send_cmd("AT+QHTTPCFG=\"contextid\",1\r\n", "OK\r\n", cmd_buf, 5000) == 0)
            {
                timeout = 0;
                net_step_sta++; // 进入下一状态
            }
            else 
            {
                timeout++;
                if(timeout >= 3) 
                    return -1; // 超时3次则重置模块
            }
            memset(cmd_buf, 0, sizeof(cmd_buf));
            break;
        }
        
        case NET_OTA_MODULE_HTTP_CFG_RESPHEADER:
        {
            // 配置响应头输出，使能后可获取服务器响应头信息
            if(at_send_cmd("AT+QHTTPCFG=\"responseheader\",0\r\n", "OK\r\n", cmd_buf, 5000) == 0)
            {
                timeout = 0;
                net_step_sta++; // 进入下一状态
            }
            else 
            {
                timeout++;
                if(timeout >= 3) 
                    return -1; // 超时3次则重置模块
            }
            memset(cmd_buf, 0, sizeof(cmd_buf));
            break;
        }
        
        case NET_OTA_MODULE_HTTP_SET_URL:
        {
            char http_url[256];
            sprintf(http_url, "http://%s%s", bootload_para.ftp_ip, bootload_para.file_path);

            char temp[100] = {0};
            // 发送URL长度和超时时间命令，格式: AT+QHTTPURL=<url_length>,<timeout>
            sprintf(temp, "AT+QHTTPURL=%d,60\r\n", strlen(http_url));
            
            // 发送URL设置命令，等待CONNECT响应
            if(at_send_cmd(temp, "CONNECT", cmd_buf, 5000) == 0)
            {
                // 等待CONNECT后发送URL内容
                vTaskDelay(100);
                driver_wdg_feed();
                printf(http_url); // 发送URL内容
                
                // 等待URL设置完成的OK响应
                if(at_send_cmd("", "OK\r\n", cmd_buf, 10000) == 0)
                {
                    timeout = 0;
                    memset(cmd_buf, 0, sizeof(cmd_buf));
                    return 0;
                    // net_step_sta++; // 进入下一状态
                }
                else
                {
                    timeout++; // 增加超时计数
                }
                memset(cmd_buf, 0, sizeof(cmd_buf));
            }
            else 
            {
                timeout++; // 增加超时计数
            }
            
            if(timeout >= 3) 
                return -1; // 超时3次则重置模块
            break;
        }
    }
    
    return -1; // 默认返回失败
}

// 等待URC响应的辅助函数
char* wait_for_urc(const char *urc, int timeout_ms)
{
    while (timeout_ms > 0)
    {
        if (strstr(sta_buf, urc)) 
        {
            return strstr(sta_buf, urc);
        }
        
        timeout_ms--;
        vTaskDelay(1);
        driver_wdg_feed();
    }
    
    return NULL; // 超时，返回失败
}

// HTTP数据读取函数
int8_t get_http_data(uint32_t *data, uint32_t filenum, uint32_t filetemp)
{    
    char temp[100];

    sprintf(temp, "AT+QHTTPGETEX=60,%d,%d", filenum, filetemp);

    // 发送HTTP GET请求，设置响应超时时间为120秒
    if(at_send_cmd(temp, "OK\r\n", cmd_buf, 5000) == 0)
    {
        char* ptr = wait_for_urc("+QHTTPGET:", 120000);
        // 等待服务器响应URC (Unsolicited Result Code)
        if(ptr != NULL)
        {
            // 解析响应，获取错误代码、HTTP状态码和内容长度
            int err_code, http_status, content_len;
            if(sscanf(ptr, "+QHTTPGET: %d,%d,%d", &err_code, &http_status, &content_len) >= 2)
            {
                // 检查请求是否成功 (错误码为0且HTTP状态为200)
                if(err_code == 0 && http_status == 206)
                {
                    *data = (uint32_t)content_len;
                    memset(cmd_buf, 0, sizeof(cmd_buf));
                    memset(sta_buf, 0, sizeof(sta_buf));
                    return 0;
                }
            }
        }
    }
    memset(cmd_buf, 0, sizeof(cmd_buf));
    memset(sta_buf, 0, sizeof(sta_buf));  
    return -1; // 读取完成确认超时
}

int8_t get_http_filesize(uint32_t *data)
{	
    if(at_send_cmd("AT+QHTTPGET=120\r\n", "OK\r\n", cmd_buf, 5000) == 0)
    {
        char* ptr = wait_for_urc("+QHTTPGET:", 120000);
        // 等待服务器响应URC (Unsolicited Result Code)
        if(ptr != NULL)
        {
            // 解析响应，获取错误代码、HTTP状态码和内容长度
            int err_code, http_status, content_len;
            int8_t resut = sscanf(ptr, "+QHTTPGET: %d,%d,%d", &err_code, &http_status, &content_len);
            if(resut >= 2)
            {
                // 检查请求是否成功 (错误码为0且HTTP状态为200)
                if(err_code == 0 && http_status == 200)
                {
                    *data = (uint32_t)content_len; // 保存文件大小
                    // 取消请求
                    if(at_send_cmd("AT+QHTTPSTOP\r\n", "OK\r\n", cmd_buf, 5000) == 0)
                    {
                        memset(cmd_buf, 0, sizeof(cmd_buf));
                        memset(sta_buf, 0, sizeof(sta_buf));
                        return 0;
                    }
                }
            }
        }
    }
    memset(cmd_buf, 0, sizeof(cmd_buf));
    memset(sta_buf, 0, sizeof(sta_buf));
    return -1;
}


int8_t close_socket(void)
{
	if(at_send_cmd("AT+QHTTPSTOP\r\n", "OK\r\n", cmd_buf, 10000) == 0)	
	{
		return 0;
	}
	return -1;
}

int8_t get_httpfile_data(char *sbuf, char *data, uint16_t *length, uint32_t filetemp, int timeout)
{
    printf("%s\r\n", sbuf);
    ota_send_flag = 1;

    while(timeout > 0 )
    {    
        if (ota_send_flag == 0)
        {
            char* d_str;
            d_str = strstr(ota_data, "CONNECT\r\n");
            if(d_str)
            {
                //记录数据
                memcpy(data, d_str + 9, filetemp);
                *length = filetemp;
                
                memset(ota_data, 0, sizeof(ota_data));
                return 0;
            }
            memset(ota_data, 0, sizeof(ota_data));
        }    
        else if (ota_send_flag == 2)
        {
            return -1;
        }
        timeout--;
        vTaskDelay(1);
        driver_wdg_feed();
    }

   return -1;

}	



static void timer2Callback(TimerHandle_t xTimer)
{
	charge_data_info.connect_flag = 0;
}

// // 内存分配函数
// static int8_t allocate_buffers(void) 
// {
//     sta_buf = pvPortMalloc(3000);
//     if (sta_buf == NULL) return -1;
    
//     ota_cmd_buf = pvPortMalloc(3000);
//     if (ota_cmd_buf == NULL) {
//         vPortFree(sta_buf);
//         sta_buf = NULL;
//         return -1;
//     }
    
//     flash_data = pvPortMalloc(2048);
//     if (flash_data == NULL) {
//         vPortFree(sta_buf);
//         vPortFree(ota_cmd_buf);
//         sta_buf = NULL;
//         ota_cmd_buf = NULL;
//         return -1;
//     }
    
//     return 0;
// }

// // 内存释放函数
// static void free_ota_buffers(void) 
// {
//     if (sta_buf != NULL) {
//         vPortFree(sta_buf);
//         sta_buf = NULL;
//     }
    
//     if (ota_cmd_buf != NULL) {
//         vPortFree(ota_cmd_buf);
//         ota_cmd_buf = NULL;
//     }
    
//     if (flash_data != NULL) {
//         vPortFree(flash_data);
//         flash_data = NULL;
//     }
// }
/********************************************************************************/
