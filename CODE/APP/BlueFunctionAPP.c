#include "BlueFunctionAPP.h"
#include "GlobalDataStruct.h"
#include "Log.h"
#include "driver_uart1.h"
#include "AES_Encrypt.h"
#include "EVSFunctionAPP.h"
#include "driver_intflash.h"
#include "driver_extflash.h"
#include "blue_common.h"
#include "blue_to_charger.h"

#define IS_VALID_YEAR(y) ((y) <= 99)
#define IS_VALID_MONTH(m) ((m) >= 1 && (m) <= 12)
#define IS_VALID_DAY(d) ((d) >= 1 && (d) <= 31)
#define IS_VALID_HOUR(h) ( (h) <= 23)
#define IS_VALID_MINUTE(m) ( (m) <= 59)
#define IS_VALID_SECOND(s) ((s) <= 59)

//定义变量
TaskHandle_t BlueRecvTask_handler;
TaskHandle_t BlueSendTask_handler;
SemaphoreHandle_t ble_xMutex;    	//互斥信号量
ts_blue_info_data blue_info_data;   //蓝牙设备信息

//静态变量
static uint8_t lsd_adv_data_num = 0; 
static uint8_t cmd_tx_buf[TXDATA_LEN_MAX];
static uint16_t cmd_tx_len;
static ts_blue_cmd_step blue_cmd_step;
static sk_bt_packet_t sk_bt_packet;
flash_dev_save_t flash_dev_save;  //蓝牙设备参数存储
static uint8_t lsd_match_status = 0; 
flash_dev_save_t* access_flash_dev_save(void) 
{
    return &flash_dev_save;
}

uint8_t get_match_status(void) {
    return lsd_match_status;
}

//函数申明
void BlueRecvFunctionAppTask(void * pvParameters);
void BlueSendFunctionAppTask(void * pvParameters);
void ble_app_function_task(void);
void lsd_ble_information_back(uint8_t *back_data);
void ble_para_inint(void);

//将数字的每一位转换为 ASCII 码值的十六进制表示
static int convertNumberToAsciiHex(uint32_t number, unsigned char* asciiValues) {
    if (number == 0) {
        asciiValues[0] = '0'; // '0' 的 ASCII 码值
        return 1; // 返回存储的位数
    }

    int count = 0;
    while (number > 0) {
        int digit = number % 10; // 提取最后一位数字
        asciiValues[count++] = digit + '0'; // 转换为 ASCII 码值并存储
        number /= 10; // 去掉最后一位数字
    }

    return count; // 返回存储的位数
}

void bluetooth_read_flash_data(void)
{
	int i;
	send_data_t *pSend_data = access_send_data();

	//读取flash
	spi_flash_buffer_read((uint8_t *)&flash_dev_save, 0x280000, sizeof(flash_dev_save_t));

	//绑定和UID
	if(flash_dev_save.bind != 1) {  //未初始化
		flash_dev_save.bind = 0; //未绑定
	}
	SegPrintf("\r\n======================== read flash data ========================\r\n");
	SegPrintf("bind status and uid: %d ",flash_dev_save.bind);
	for(i=0; i<16; i++)
	{
		SegPrintf("%02X ", flash_dev_save.blue_uid[i]);
	}
	SegPrintf("\r\n");

	//PIN码
	if((flash_dev_save.blue_pin == 0) || (flash_dev_save.blue_pin > 999999)) {
		flash_dev_save.blue_pin = 123456;
	}
	SegPrintf("ble PIN: %u\r\n",flash_dev_save.blue_pin);

	//启动方式
	if(flash_dev_save.current_start_type == 0XFFFF){
		flash_dev_save.current_start_type = 0x0001;
	}
	pSend_data->s_get_system_set.current_start_type = flash_dev_save.current_start_type;
	SegPrintf("current charge type: %02x ",pSend_data->s_get_system_set.current_start_type);
	print_word_binary(pSend_data->s_get_system_set.current_start_type);

	//连接方式
	pSend_data->s_get_system_set.connect_type = flash_dev_save.connect_type;
	if((pSend_data->s_get_system_set.connect_type != 1) || (pSend_data->s_get_system_set.connect_type != 2))
	{
        pSend_data->s_get_system_set.connect_type  = 2; //默认蓝牙连接
    }
	SegPrintf("connect type: %d\r\n",pSend_data->s_get_system_set.connect_type);

	//电流设置
	pSend_data->s_get_system_set.max_current_set = flash_dev_save.max_current_set;
	if((pSend_data->s_get_system_set.max_current_set > 32)|| (pSend_data->s_get_system_set.max_current_set == 0))
    {
        pSend_data->s_get_system_set.max_current_set  = 32; //默认电流32
    }
	SegPrintf("max current: %d\r\n",pSend_data->s_get_system_set.max_current_set);

	//兼容启动模式
	pSend_data->s_get_system_set.compatibility_start_mode = flash_dev_save.compatibility_start_mode;
	if((pSend_data->s_get_system_set.compatibility_start_mode != 1) || (pSend_data->s_get_system_set.compatibility_start_mode != 2))
    {
        pSend_data->s_get_system_set.compatibility_start_mode  = 1; //默认 1
    }
	SegPrintf("compatibility start mode: %d\r\n",pSend_data->s_get_system_set.compatibility_start_mode);

    //当前使用的检测方式
	if(flash_dev_save.detect_methods == 0xFFFF)
    {
        pSend_data->s_get_system_set.current_hardware_detection = flash_dev_save.detect_methods = 0x01FF;
    }
    pSend_data->s_get_system_set.current_hardware_detection = flash_dev_save.detect_methods;
	SegPrintf("current hardware detection: %02x ",pSend_data->s_get_system_set.current_hardware_detection);
    print_word_binary(pSend_data->s_get_system_set.current_hardware_detection);

	//定时模式
	pSend_data->s_get_system_set.timed_effective_method = flash_dev_save.timed_effective_method;
	if((pSend_data->s_get_system_set.timed_effective_method != 0) &&
	  (pSend_data->s_get_system_set.timed_effective_method != 1)  &&
	  (pSend_data->s_get_system_set.timed_effective_method != 2))
    {
        pSend_data->s_get_system_set.timed_effective_method  = 0; //默认关闭
    }
	SegPrintf("time mode: %d\r\n",pSend_data->s_get_system_set.timed_effective_method);
	
	//定时开始时间
	if (IS_VALID_YEAR(flash_dev_save.time_start_time[6]) &&
    	IS_VALID_MONTH(flash_dev_save.time_start_time[5]) &&
    	IS_VALID_DAY(flash_dev_save.time_start_time[4]) &&
    	IS_VALID_HOUR(flash_dev_save.time_start_time[3]) &&
    	IS_VALID_MINUTE(flash_dev_save.time_start_time[2]) &&
    	IS_VALID_SECOND((flash_dev_save.time_start_time[1] << 8) | flash_dev_save.time_start_time[0])) 
	{
		memcpy(pSend_data->s_get_system_set.time_start_time, flash_dev_save.time_start_time, 7);
	}
	else {
		memset(pSend_data->s_get_system_set.time_start_time, 0 , sizeof(pSend_data->s_get_system_set.time_start_time));
	}
	SegPrintf("start time: %02d-%02d-%02d %02d:%02d:%02d\r\n",
        pSend_data->s_get_system_set.time_start_time[6],  // 年
        pSend_data->s_get_system_set.time_start_time[5],  // 月
        pSend_data->s_get_system_set.time_start_time[4],  // 日
        pSend_data->s_get_system_set.time_start_time[3],  // 时
        pSend_data->s_get_system_set.time_start_time[2],  // 分
        (pSend_data->s_get_system_set.time_start_time[1] << 8) | pSend_data->s_get_system_set.time_start_time[0]  // 秒
    );
	
	//定时结束时间
	if (IS_VALID_YEAR(flash_dev_save.time_stop_time[6]) &&
    	IS_VALID_MONTH(flash_dev_save.time_stop_time[5]) &&
    	IS_VALID_DAY(flash_dev_save.time_stop_time[4]) &&
    	IS_VALID_HOUR(flash_dev_save.time_stop_time[3]) &&
    	IS_VALID_MINUTE(flash_dev_save.time_stop_time[2]) &&
    	IS_VALID_SECOND((flash_dev_save.time_stop_time[1] << 8) | flash_dev_save.time_stop_time[0])) 
	{
		memcpy(pSend_data->s_get_system_set.time_stop_time, flash_dev_save.time_stop_time, 7);
	}
	else {
		memset(pSend_data->s_get_system_set.time_stop_time, 0 , sizeof(pSend_data->s_get_system_set.time_stop_time));
	}
	SegPrintf("stop time: %02d-%02d-%02d %02d:%02d:%02d\r\n",
        pSend_data->s_get_system_set.time_stop_time[6],  // 年
        pSend_data->s_get_system_set.time_stop_time[5],  // 月
        pSend_data->s_get_system_set.time_stop_time[4],  // 日
        pSend_data->s_get_system_set.time_stop_time[3],  // 时
        pSend_data->s_get_system_set.time_stop_time[2],  // 分
        (pSend_data->s_get_system_set.time_stop_time[1] << 8) | pSend_data->s_get_system_set.time_stop_time[0]  // 秒	
    );
	SegPrintf("==================================================================\r\n\r\n");
}	

static void init_uart1_mutex(void)
{
    // 创建互斥信号量
    ble_xMutex = xSemaphoreCreateMutex();
    if (ble_xMutex == NULL) {
        // 创建信号量失败，进入死循环
        while (1);
    }	
}

/* 初始化任务 */
static void BlueFunctionAppTaskInit(void)
{
	init_uart1_mutex();
	xTaskCreate(BlueRecvFunctionAppTask, "BlueRecvFunctionAppTask", 1024, NULL, 3, &BlueRecvTask_handler);
	xTaskCreate(BlueSendFunctionAppTask, "BlueSendFunctionAppTask", 768, NULL, 3, &BlueSendTask_handler);
}

/* 定义任务功能体函数 */
void BlueFunctionAppInit(void)
{
	BlueFunctionAppTaskInit();
}

static void BlueRecvFunctionAppTask(void * pvParameters)
{
	while(1)
	{
		ts_uart1_data *p = NULL;
		BaseType_t event = uart1_message_queue_get((uint32_t *)&p, portMAX_DELAY); //等待消息
		if(event == pdTRUE)
		{
			lsd_ble_information_back(p->data);
		}
	}	
}

static void BlueSendFunctionAppTask(void * pvParameters)
{
	ble_para_inint();
	
	ptsGPIOOutputData pOutput = GetGPIOOutputData();
	pOutput->GPIOOutDataBit.BLE_RST = 0;
	vTaskDelay(50);
	pOutput->GPIOOutDataBit.BLE_RST = 1;
	vTaskDelay(50);
	
	//等待桩编码初始化完成，用于蓝牙名的设置
	vTaskDelay(1000);
	while(1)
	{
		ble_app_function_task();
		vTaskDelay(10);
	}	
}

struct LSD_ADV_DATA //接收到的广播数据的设备参数
{
	uint8_t adv_props;
	uint8_t addr_type;
	uint8_t dev_addr[6];
	int8_t rssi;
	uint8_t adv_data[100];
} lsd_adv_data[20];

static void save_cmd_tx_len(uint16_t len)
{
	cmd_tx_len = len;
}

static void clean_lsd_adv_data(void)
{
	for(int i=0;i<lsd_adv_data_num;i++)
	{
		lsd_adv_data[i].adv_props = 0;
		lsd_adv_data[i].addr_type = 0;
		lsd_adv_data[i].rssi = 0;
		memset(lsd_adv_data[i].dev_addr,0,6);
		memset(lsd_adv_data[i].adv_data,0,6);
	}
	lsd_adv_data_num = 0;
}

/**
 * @fn      lsd_ble_set_adv_en
 * @brief   开启/停止广播
 * @param   en - 开/关标志位  
 * @return  NULL
 */
void lsd_ble_set_adv_en(uint8_t en)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x00;
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = en;
	      
	save_cmd_tx_len(idx);  
}

void lsd_ble_set_scan_en(uint8_t en)
{
	uint8_t idx = 0;
	if(en)
	{
		clean_lsd_adv_data();
	}
	else
	{
		//循环扫描时，手动关闭扫描操作
	}
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = en;
	      
	save_cmd_tx_len(idx);  
}

/**
 * @fn      lsd_ble_connect_slave
 * @brief   连接从机设备
 * @param   type - 连接类型  
 * @param   mac_addr - 目标设备的MAC地址 
 * @return  NULL
 */
void lsd_ble_connect_slave(uint8_t type,uint8_t* mac_addr)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x02;
	cmd_tx_buf[idx++] = 0x07;

	cmd_tx_buf[idx++] = type;
	memcpy(cmd_tx_buf+idx, mac_addr,6);
	idx += 6;
	
	save_cmd_tx_len(idx);  
}

/**
 * @fn      lsd_ble_broadcast
 * @brief   设置广播数据
 * @param   广播数据 
 * @return  NULL
 */
//01 FC 32 0E 03 01 0B 03 03 60 FE 06 FF 73 6C 61 76 65
void lsd_ble_broadcast(uint8_t* broadcast)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	
#if 0
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x32;
	cmd_tx_buf[idx++] = 0x0E;
	cmd_tx_buf[idx++] = 0x03;
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0x0B;
	cmd_tx_buf[idx++] = 0x03;
	cmd_tx_buf[idx++] = 0x03;
	cmd_tx_buf[idx++] = 0x60;
	cmd_tx_buf[idx++] = 0xfe;
	cmd_tx_buf[idx++] = 0x06;
	cmd_tx_buf[idx++] = 0xff;
	cmd_tx_buf[idx++] = 0x73;
	cmd_tx_buf[idx++] = 0x6c;
	cmd_tx_buf[idx++] = 0x61;
	cmd_tx_buf[idx++] = 0x76;
	cmd_tx_buf[idx++] = 0x65;
#endif
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x32;
	cmd_tx_buf[idx++] = 0x15;
	cmd_tx_buf[idx++] = 0x03;
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0x12;
	cmd_tx_buf[idx++] = 0x11;    
	cmd_tx_buf[idx++] = 0xFF;
	memcpy(cmd_tx_buf+idx, broadcast, 16);
	idx += 16;
	save_cmd_tx_len(idx);  
}

/**
 * @fn      lsd_ble_disconnect
 * @brief   设备断开连接
 * @param   mac_addr - 目标设备的MAC地址 
 * @return  NULL
 */
void lsd_ble_disconnect(uint8_t* mac_addr)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x03;
	cmd_tx_buf[idx++] = 0x06;

	memcpy(cmd_tx_buf+idx, mac_addr,6);
	idx += 6;
	
	save_cmd_tx_len(idx);  
}

/**
 * @fn      lsd_ble_updata_connect_params
 * @brief   更新连接参数
 * @param   mac_addr[6B] - 表示设备地址
 * @param   min[1H] - 表示最小连接间隔，单位 1.25ms
 * @param   max[1H] - 表示最大连接间隔，单位 1.25ms
 * @param   latency[1H] - 表示从机潜伏数，单位 1
 * @param   timeout[1H] - 连接丢失监测超时时间，单位 10ms 
 * @return  NULL
 */
void lsd_ble_updata_connect_params(uint8_t* mac_addr,uint16_t min,uint16_t max,uint16_t latency,uint16_t timeout)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x04;
	cmd_tx_buf[idx++] = 0x0E;

	memcpy(cmd_tx_buf+idx, mac_addr,6);
	idx += 6;
	
	cmd_tx_buf[idx++] = min%256;
	cmd_tx_buf[idx++] = min/256;
	cmd_tx_buf[idx++] = max%256;
	cmd_tx_buf[idx++] = max/256;
	cmd_tx_buf[idx++] = latency%256;
	cmd_tx_buf[idx++] = latency/256;
	cmd_tx_buf[idx++] = timeout%256;
	cmd_tx_buf[idx++] = timeout/256;
	
	save_cmd_tx_len(idx);  
}

/**
 * @fn      lsd_ble_updata_dle
 * @brief   更新DLE
 * @param   mac_addr[6B] - 表示设备地址
 * @param   mto[1H] - 表示最大传输字节数
 * @param   mro[1H] - 表示最大接收字节数
 * @param   mtt[1H] - 表示最大传输时间，单位 1us
 * @param   mrt[1H] - 表示最大接收时间，单位 1us
 * @return  NULL
 */
void lsd_ble_updata_dle_param(uint8_t* mac_addr,uint16_t mto,uint16_t mro,uint16_t mtt,uint16_t mrt)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x05;
	cmd_tx_buf[idx++] = 0x0E;

	memcpy(cmd_tx_buf+idx, mac_addr,6);
	idx += 6;
	
	cmd_tx_buf[idx++] = mto%256;
	cmd_tx_buf[idx++] = mto/256;
	cmd_tx_buf[idx++] = mro%256;
	cmd_tx_buf[idx++] = mro/256;
	cmd_tx_buf[idx++] = mtt%256;
	cmd_tx_buf[idx++] = mtt/256;
	cmd_tx_buf[idx++] = mrt%256;
	cmd_tx_buf[idx++] = mrt/256;
	
	save_cmd_tx_len(idx);  
}

/**
 * @fn      lsd_ble_updata_phy
 * @brief   更新PHY
 * @param   mac_addr[6B] - 表示设备地址
 * @param   rxphy[1B] - 表示接收时的 PHY 符号率
 * @param   txphy[1B] - 表示发送时的 PHY 符号率
 * @return  NULL
 */
void lsd_ble_updata_phy_param(uint8_t* mac_addr,uint8_t rxphy,uint8_t txphy)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x06;
	cmd_tx_buf[idx++] = 0x08;

	memcpy(cmd_tx_buf+idx, mac_addr,6);
	idx += 6;
	
	cmd_tx_buf[idx++] = rxphy;
	cmd_tx_buf[idx++] = txphy;
	
	save_cmd_tx_len(idx);  
}

/**
 * @fn      lsd_ble_read_char
 * @brief   读特征值
 * @param   mac_addr[6B] - 表示设备地址
 * @param   uuid[1H] - 表示要读的特征通道的UUID
 * @return  NULL
 */
void lsd_ble_read_char(uint8_t *mac_addr, uint16_t uuid)
{
    uint8_t idx = 0;
		memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x12;
    cmd_tx_buf[idx++] = 0x00;//size cmd_tx_buf[3]
    memcpy(cmd_tx_buf+idx, mac_addr, 6);
    idx += 6;

    cmd_tx_buf[idx++] = uuid%256;
    cmd_tx_buf[idx++] = uuid/256;

    cmd_tx_buf[3] = idx - 4;
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_write_char_uuid
 * @brief   写特征值(UUID)
 * @param   mac_addr[6B] - 表示设备地址
 * @param   uuid[1H] - 表示要写的特征通道的UUID
 * @param   mode[1B] - 表示写的方式
 * @param   data_size[1B] - data区域的字节数
 * @param   data[nB] -  n字节data数据
 * @return  NULL
 */
void lsd_ble_write_char_uuid(uint8_t *mac_addr, uint16_t uuid, uint8_t mode, uint8_t data_size, uint8_t *data)
{
    uint8_t idx = 0;
		memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x13;
    cmd_tx_buf[idx++] = 0x00;//size cmd_tx_buf[3]
    memcpy(cmd_tx_buf+idx, mac_addr, 6);
    idx += 6;

    cmd_tx_buf[idx++] = uuid%256;
    cmd_tx_buf[idx++] = uuid/256;
    cmd_tx_buf[idx++] = mode;
    cmd_tx_buf[idx++] = data_size;
    memcpy(cmd_tx_buf+idx, data, data_size);
    idx += data_size;

    cmd_tx_buf[3] = idx - 4;
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_notify_en
 * @brief   使能Notify或Indicate
 * @param   mac_addr[6B] - 表示设备地址
 * @param   uuid[1H] - 表示要读的特征通道的UUID
 * @return  NULL
 */
void lsd_ble_notify_en(uint8_t *mac_addr, uint16_t uuid)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x15;
    cmd_tx_buf[idx++] = 0x00;//size cmd_tx_buf[3]
    memcpy(cmd_tx_buf+idx, mac_addr, 6);
    idx += 6;

    cmd_tx_buf[idx++] = uuid%256;
    cmd_tx_buf[idx++] = uuid/256;

    cmd_tx_buf[3] = idx - 4;
    save_cmd_tx_len(idx);   	 
}

/**
 * @fn      lsd_ble_inquire_realtime_status
 * @brief   查询实时状态
 * @param   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_realtime_status(uint8_t pid)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x20;
    cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = pid;
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_inquire_realtime_param
 * @brief   查询实时参数
 * @param   pid[1B] - 要查询的参数类型
 * @param   addr[6B] - 要查询的设备地址
 * @return  NULL
 */
void lsd_ble_inquire_realtime_param(uint8_t pid, uint8_t *addr)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x21;
    cmd_tx_buf[idx++] = 0x07;
	cmd_tx_buf[idx++] = pid;
    memcpy(cmd_tx_buf+idx, addr, 6);
    idx += 6;
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_static_param_pid0
 * @brief   设置pid为0的协议栈参数
 * @param   max_conn[1B] - 可连接的总设备数
 * @param   max_cent[1B] - 可作为主机的个数
 * @param   mtu_limit[1B] - 支持最大的mtu
 * @param   event_len[1H] - RF事件RF占用宽度
 * @return  NULL
 */
void lsd_ble_set_static_param_pid0(uint8_t max_conn, uint8_t max_cent, uint8_t mtu_limit, uint16_t event_len)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x30;
    cmd_tx_buf[idx++] = 0x00; //data_len
    cmd_tx_buf[idx++] = 0x00; //pid
    cmd_tx_buf[idx++] = max_conn;
    cmd_tx_buf[idx++] = max_cent;
	cmd_tx_buf[idx++] = mtu_limit;
    cmd_tx_buf[idx++] = event_len%256;
    cmd_tx_buf[idx++] = event_len/256;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_static_param_pid1
 * @brief   设置pid为1的协议栈参数
 * @param   max_conn[1B] - 可连接的总设备数
 * @param   max_cent[1B] - 可作为主机的个数
 * @return  NULL
 */
void lsd_ble_set_static_param_pid1(uint8_t max_conn, uint8_t max_cent)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x30;
    cmd_tx_buf[idx++] = 0x00; //data_len
    cmd_tx_buf[idx++] = 0x01; //pid
    cmd_tx_buf[idx++] = max_conn;
    cmd_tx_buf[idx++] = max_cent;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_static_param_pid1
 * @brief   设置pid为2的协议栈参数
 * @param   mtu_limit[1B] - 支持最大的mtu
 * @return  NULL
 */
void lsd_ble_set_static_param_pid2(uint8_t mtu_limit)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x30;
    cmd_tx_buf[idx++] = 0x00; //data_len
    cmd_tx_buf[idx++] = 0x02; //pid
    cmd_tx_buf[idx++] = mtu_limit;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_static_param_pid3
 * @brief   设置pid为3的协议栈参数
 * @param   event_len[1H] - RF事件RF占用宽度
 * @return  NULL
 */
void lsd_ble_set_static_param_pid3(uint16_t event_len)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x30;
    cmd_tx_buf[idx++] = 0x00; //data_len
    cmd_tx_buf[idx++] = 0x03; //pid
    cmd_tx_buf[idx++] = event_len%256;
    cmd_tx_buf[idx++] = event_len/256;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_inquire_static_param
 * @brief   查询协议栈参数
 * @brief   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_static_param(uint8_t pid)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x31;
    cmd_tx_buf[idx++] = 0x01; //data_len
    cmd_tx_buf[idx++] = pid;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_adv_param_pid0
 * @brief   设置pid为0的广播参数
 * @param   save[1B] - 是否掉电保存
 * @param   adv_intv[1H] - 广播间隔(单位625us)
 * @param   adv_phys[1B] - 广播的PHY符号率
 * @param   scan_req[1B] - 是否支持上报扫描请求事件
 * @param   adv_props[1B] - 广播属性
 * @param   adv_data_size[1B] - 广播数据字节数
 * @param   adv_data[B31] - 广播数据
 * @param   scan_rsp_size[1B] - 扫描响应字节数
 * @param   scan_rsp[B31] - 扫描响应数据
 * @return  NULL
 */
void lsd_ble_set_adv_param_pid0(uint8_t save, uint16_t adv_intv, uint8_t adv_phys, uint8_t scan_req, uint8_t adv_props, 
	uint8_t adv_data_size, uint8_t *adv_data, uint8_t scan_rsp_size, uint8_t *scan_rsp)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x32;
	cmd_tx_buf[idx++] = 0x00; //data_len
	cmd_tx_buf[idx++] = 0x00; //pid
	cmd_tx_buf[idx++] = save;
	cmd_tx_buf[idx++] = adv_intv%256;
	cmd_tx_buf[idx++] = adv_intv/256;
	cmd_tx_buf[idx++] = adv_phys;
	cmd_tx_buf[idx++] = scan_req;
	cmd_tx_buf[idx++] = adv_props;
	cmd_tx_buf[idx++] = adv_data_size;
	memcpy(cmd_tx_buf+idx, adv_data, adv_data_size);
	idx += 31;
	cmd_tx_buf[idx++] = scan_rsp_size;
	memcpy(cmd_tx_buf+idx, scan_rsp, scan_rsp_size);
	idx += 31;

	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_adv_param_pid1
 * @brief   设置pid为1的广播参数
 * @param   save[1B] - 是否掉电保存
 * @param   adv_intv[1H] - 广播间隔(单位625us)
 * @return  NULL
 */
void lsd_ble_set_adv_param_pid1(uint8_t save, uint16_t adv_intv)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x32;
	cmd_tx_buf[idx++] = 0x00; //data_len
	cmd_tx_buf[idx++] = 0x01; //pid
	cmd_tx_buf[idx++] = save;
	cmd_tx_buf[idx++] = adv_intv%256;
	cmd_tx_buf[idx++] = adv_intv/256;

	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_adv_param_pid2
 * @brief   设置pid为2的广播参数
 * @param   save[1B] - 是否掉电保存
 * @param   adv_phys[1B] - 广播的PHY符号率
 * @return  NULL
 */
void lsd_ble_set_adv_param_pid2(uint8_t save, uint8_t adv_phys)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x32;
	cmd_tx_buf[idx++] = 0x00; //data_len
	cmd_tx_buf[idx++] = 0x02; //pid
	cmd_tx_buf[idx++] = save;
	cmd_tx_buf[idx++] = adv_phys;

	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_adv_param_pid3
 * @brief   设置pid为3的广播参数
 * @param   save[1B] - 是否掉电保存
 * @param   scan_req[1B] - 是否支持上报扫描请求事件
 * @return  NULL
 */
void lsd_ble_set_adv_param_pid3(uint8_t save, uint8_t scan_req)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x32;
	cmd_tx_buf[idx++] = 0x00; //data_len
	cmd_tx_buf[idx++] = 0x03; //pid
	cmd_tx_buf[idx++] = save;
	cmd_tx_buf[idx++] = scan_req;

	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_adv_param_pid4
 * @brief   设置pid为4的广播参数
 * @param   save[1B] - 是否掉电保存
 * @param   adv_props[1B] - 广播属性
 * @return  NULL
 */
void lsd_ble_set_adv_param_pid4(uint8_t save, uint8_t adv_props)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x32;
	cmd_tx_buf[idx++] = 0x00; //data_len
	cmd_tx_buf[idx++] = 0x04; //pid
	cmd_tx_buf[idx++] = save;
	cmd_tx_buf[idx++] = adv_props;

	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_adv_param_pid5
 * @brief   设置pid为5的广播参数
 * @param   save[1B] - 是否掉电保存
 * @param   adv_data_size[1B] - 广播数据字节数
 * @param   adv_data[B31] - 广播数据
 * @return  NULL
 */
void lsd_ble_set_adv_param_pid5(uint8_t save, uint8_t adv_data_size, uint8_t *adv_data)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x32;
	cmd_tx_buf[idx++] = 0x00; //data_len
	cmd_tx_buf[idx++] = 0x05; //pid
	cmd_tx_buf[idx++] = save;
	cmd_tx_buf[idx++] = adv_data_size;
	memcpy(cmd_tx_buf+idx, adv_data, adv_data_size);
	idx += 31;

	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_adv_param_pid6
 * @brief   设置pid为6的广播参数
 * @param   save[1B] - 是否掉电保存
 * @param   scan_rsp_size[1B] - 扫描响应字节数
 * @param   scan_rsp[B31] - 扫描响应数据
 * @return  NULL
 */
void lsd_ble_set_adv_param_pid6(uint8_t save, uint8_t scan_rsp_size, uint8_t *scan_rsp)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x32;
	cmd_tx_buf[idx++] = 0x00; //data_len
	cmd_tx_buf[idx++] = 0x06; //pid
	cmd_tx_buf[idx++] = save;
	cmd_tx_buf[idx++] = scan_rsp_size;
	memcpy(cmd_tx_buf+idx, scan_rsp, scan_rsp_size);
	idx += 31;

	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_inquire_adv_param
 * @brief   查询广播参数
 * @brief   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_adv_param(uint8_t pid)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x33;
	cmd_tx_buf[idx++] = 0x01; //data_len
	cmd_tx_buf[idx++] = pid;

	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_scan_param_pid0
 * @brief   设置pid为0的扫描参数
 * @param   scan_intv[H] - 扫描间隔,单位 625us
 * @param   scan_duty[B] - 扫描窗口占空比取值0-100
 * @param   scan_active[B] - 扫描模式，0-被动扫描,不会获取
 * @param   scan_phy[B] - 扫描时使用的 PHY 符号率
 * @param   scan_chn[B] - 要扫描的信道，低三位分别表示 37，38，39信道
 * @param   scan_rssi[B] - RSSI 阈值
 * @param   scan_max_number[B] - 每次扫描任务可缓存的最大设备数
 * @param   scan_time[H] - 一次扫描任务持续的最长时间，单位 100ms
 * @param   scan_break[H] - 当执行连续扫描的时候，该参数指定空闲的时间
 * @param   scan_duplicate[B] - 指定在一次扫描任务中是否允许重复上报，0-不允许，1-允许
 * @param   scan_mode[B] - 扫描任务执行方式，0-单次扫描，1-连续扫描
 * @param   scan_find_size[B] - 查找的字节数
 * @param   scan_find_data[31B] - 要查找的内容，冗余部分补零
 * @return  NULL
 */
void lsd_ble_set_scan_param_pid0(uint16_t scan_intv,uint8_t scan_duty,uint8_t scan_active,uint8_t scan_phy, uint8_t scan_chn,   \
																			int8_t scan_rssi,uint8_t scan_max_number,uint16_t scan_time,uint16_t scan_break,               \
																			uint8_t scan_duplicate,uint8_t scan_mode,uint8_t scan_find_size,uint8_t * scan_find_data)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x34;
	cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x00;//pid
	cmd_tx_buf[idx++] = scan_intv%256;
	cmd_tx_buf[idx++] = scan_intv/256;
	cmd_tx_buf[idx++] = scan_duty;
	cmd_tx_buf[idx++] = scan_active;
	cmd_tx_buf[idx++] = scan_phy;
	cmd_tx_buf[idx++] = scan_chn;
	cmd_tx_buf[idx++] = scan_rssi;
	cmd_tx_buf[idx++] = scan_max_number;	
	cmd_tx_buf[idx++] = scan_time%256;
	cmd_tx_buf[idx++] = scan_time/256;
	cmd_tx_buf[idx++] = scan_break%256;
	cmd_tx_buf[idx++] = scan_break/256;
	cmd_tx_buf[idx++] = scan_duplicate;
	cmd_tx_buf[idx++] = scan_mode;
	cmd_tx_buf[idx++] = scan_find_size;
	memcpy(cmd_tx_buf+idx, scan_find_data, scan_find_size);
	idx += 31;	

	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx); 	
}

/**
 * @fn      lsd_ble_set_scan_param_pid1
 * @brief   设置pid为1的扫描参数
 * @param   scan_intv[H] - 扫描间隔,单位 625us
 * @param   scan_duty[B] - 扫描窗口占空比取值0-100
 * @return  NULL
 */
void lsd_ble_set_scan_param_pid1(uint16_t scan_intv,uint8_t scan_duty)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x34;
	cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x01;//pid
	cmd_tx_buf[idx++] = scan_intv%256;
	cmd_tx_buf[idx++] = scan_intv/256;
	cmd_tx_buf[idx++] = scan_duty;
	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx); 	
}

/**
 * @fn      lsd_ble_set_scan_param_pid2
 * @brief   设置pid为2的扫描参数
 * @param   scan_active[B] - 扫描模式，0-被动扫描,不会获取
 * @return  NULL
 */
void lsd_ble_set_scan_param_pid2(uint8_t scan_active)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x34;
	cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x02;//pid
	cmd_tx_buf[idx++] = scan_active;
	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx); 
}

/**
 * @fn      lsd_ble_set_scan_param_pid3
 * @brief   设置pid为3的扫描参数
 * @param   scan_phy[B] - 扫描时使用的 PHY 符号率
 * @return  NULL
 */
void lsd_ble_set_scan_param_pid3(uint8_t scan_phy)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x34;
	cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x03;//pid
	cmd_tx_buf[idx++] = scan_phy;
	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx); 
}

/**
 * @fn      lsd_ble_set_scan_param_pid4
 * @brief   设置pid为4的扫描参数
 * @param   scan_chn[B] - 要扫描的信道，低三位分别表示 37，38，39信道
 * @return  NULL
 */
void lsd_ble_set_scan_param_pid4(uint8_t scan_chn)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x34;
	cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x04;//pid
	cmd_tx_buf[idx++] = scan_chn;
	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx); 
}

/**
 * @fn      lsd_ble_set_scan_param_pid5
 * @brief   设置pid为5的扫描参数
 * @param   scan_rssi[B] - RSSI 阈值
 * @return  NULL
 */
void lsd_ble_set_scan_param_pid5(int8_t scan_rssi)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x34;
	cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x05;//pid
	cmd_tx_buf[idx++] = scan_rssi & 0xff;
	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx); 
}

/**
 * @fn      lsd_ble_set_scan_param_pid6
 * @brief   设置pid为6的扫描参数
 * @param   scan_max_number[B] - 每次扫描任务可缓存的最大设备数
 * @return  NULL
 */
void lsd_ble_set_scan_param_pid6(uint8_t scan_max_number)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x34;
	cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x06;//pid
	cmd_tx_buf[idx++] = scan_max_number;
	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx); 
}

/**
 * @fn      lsd_ble_set_scan_param_pid7
 * @brief   设置pid为7的扫描参数
 * @param   scan_time[H] - 一次扫描任务持续的最长时间，单位 100ms
 * @param   scan_break[H] - 当执行连续扫描的时候，该参数指定空闲的时间
 * @return  NULL
 */
void lsd_ble_set_scan_param_pid7(uint16_t scan_time,uint16_t scan_break)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x34;
	cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x07;//pid
	cmd_tx_buf[idx++] = scan_time%256;
	cmd_tx_buf[idx++] = scan_time/256;
	cmd_tx_buf[idx++] = scan_break%256;
	cmd_tx_buf[idx++] = scan_break/256;
	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx); 
}
/**
 * @fn      lsd_ble_set_scan_param_pid8
 * @brief   设置pid为8的扫描参数
 * @param   scan_duplicate[B] - 指定在一次扫描任务中是否允许重复上报，0-不允许，1-允许
 * @return  NULL
 */

void lsd_ble_set_scan_param_pid8(uint8_t scan_duplicate)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x34;
	cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x08;//pid
	cmd_tx_buf[idx++] = scan_duplicate;
	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx); 
}

/**
 * @fn      lsd_ble_set_scan_param_pid9
 * @brief   设置pid为9的扫描参数
 * @param   scan_mode[B] - 扫描任务执行方式，0-单次扫描，1-连续扫描
 * @return  NULL
 */

void lsd_ble_set_scan_param_pid9(uint8_t scan_mode)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x34;
	cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x09;//pid
	cmd_tx_buf[idx++] = scan_mode;
	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx); 
}

/**
 * @fn      lsd_ble_set_scan_param_pid10
 * @brief   设置pid为10的扫描参数
 * @param   scan_find_size[B] - 查找的字节数
 * @param   scan_find_data[31B] - 要查找的内容，冗余部分补零
 * @return  NULL
 */

void lsd_ble_set_scan_param_pid10(uint8_t scan_find_size,uint8_t * scan_find_data)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x34;
	cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x0A;//pid
	cmd_tx_buf[idx++] = scan_find_size;
	memcpy(cmd_tx_buf+idx, scan_find_data, scan_find_size);
	idx += 31;	
	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx); 
}

/**
 * @fn      lsd_ble_inquire_scan_param
 * @brief   查询扫描参数
 * @brief   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_scan_param(uint8_t pid)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x35;
    cmd_tx_buf[idx++] = 0x01; //data_len
    cmd_tx_buf[idx++] = pid;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_conn_param_pid0
 * @brief   设置pid为0的扫描参数
 * @param   scan_intv[1H] - 扫描间隔(单位 625us)
 * @param   scan_duty[1B] - 扫描窗口占空比
 * @return  scan_phy[1B] - 扫描时使用的 PHY 符号率
 * @param   conn_est_to[1H] - 连接失败监测超时
 * @param   citv_min[1H] - 初始最小连接
 * @param   citv_max[1H] - 初始最大连接间隔
 * @param   latency[1H] - 初始从机潜伏
 * @param   timeout[1H] - 初始连接丢失监测超时时间
 */
void lsd_ble_set_conn_param_pid0(uint16_t scan_intv,uint8_t scan_duty,uint8_t scan_phy,uint16_t conn_est_to
																			,uint16_t citv_min,uint16_t citv_max,uint16_t latency,uint16_t timeout)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x36;
    cmd_tx_buf[idx++] = 0x00; //data_len
    cmd_tx_buf[idx++] = 0x00; //pid
    cmd_tx_buf[idx++] = scan_intv%256;
    cmd_tx_buf[idx++] = scan_intv/256;
	cmd_tx_buf[idx++] = scan_duty;
	cmd_tx_buf[idx++] = scan_phy;
    cmd_tx_buf[idx++] = conn_est_to%256;
    cmd_tx_buf[idx++] = conn_est_to/256;
    cmd_tx_buf[idx++] = citv_min%256;
    cmd_tx_buf[idx++] = citv_min/256;
    cmd_tx_buf[idx++] = citv_max%256;
    cmd_tx_buf[idx++] = citv_max/256;
    cmd_tx_buf[idx++] = latency%256;
    cmd_tx_buf[idx++] = latency/256;
    cmd_tx_buf[idx++] = timeout%256;
    cmd_tx_buf[idx++] = timeout/256;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_conn_param_pid1
 * @brief   设置pid为1的扫描参数
 * @param   scan_intv[1H] - 扫描间隔(单位 625us)
 * @param   scan_duty[1B] - 扫描窗口占空比
 * @return  scan_phy[1B] - 扫描时使用的 PHY 符号率
 */
void lsd_ble_set_conn_param_pid1(uint16_t scan_intv,uint8_t scan_duty,uint8_t scan_phy)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x36;
    cmd_tx_buf[idx++] = 0x00; //data_len
    cmd_tx_buf[idx++] = 0x01; //pid
    cmd_tx_buf[idx++] = scan_intv%256;
    cmd_tx_buf[idx++] = scan_intv/256;
	cmd_tx_buf[idx++] = scan_duty;
	cmd_tx_buf[idx++] = scan_phy;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_conn_param_pid2
 * @brief   设置pid为2的扫描参数
 * @param   conn_est_to[1H] - 连接失败监测超时
 */
void lsd_ble_set_conn_param_pid2(uint16_t conn_est_to)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x36;
    cmd_tx_buf[idx++] = 0x00; //data_len
    cmd_tx_buf[idx++] = 0x02; //pid
    cmd_tx_buf[idx++] = conn_est_to%256;
    cmd_tx_buf[idx++] = conn_est_to/256;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_conn_param_pid3
 * @brief   设置pid为3的扫描参数
 * @param   citv_min[1H] - 初始最小连接
 * @param   citv_max[1H] - 初始最大连接间隔
 * @param   latency[1H] - 初始从机潜伏
 * @param   timeout[1H] - 初始连接丢失监测超时时间
 */
void lsd_ble_set_conn_param_pid3(uint16_t citv_min,uint16_t citv_max,uint16_t latency,uint16_t timeout)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x36;
    cmd_tx_buf[idx++] = 0x00; //data_len
    cmd_tx_buf[idx++] = 0x03; //pid
    cmd_tx_buf[idx++] = citv_min%256;
    cmd_tx_buf[idx++] = citv_min/256;
    cmd_tx_buf[idx++] = citv_max%256;
    cmd_tx_buf[idx++] = citv_max/256;
    cmd_tx_buf[idx++] = latency%256;
    cmd_tx_buf[idx++] = latency/256;
    cmd_tx_buf[idx++] = timeout%256;
    cmd_tx_buf[idx++] = timeout/256;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_inquire_conn_param
 * @brief   查询连接参数
 * @brief   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_conn_param(uint8_t pid)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x37;
    cmd_tx_buf[idx++] = 0x01; //data_len
    cmd_tx_buf[idx++] = pid;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_deviceName
 * @brief   设置设备名称
 * @brief   deviceName[nB] - 要设置的设备名称
 * @return  NULL
 */
void lsd_ble_set_deviceName(uint8_t name_len,char * deviceName)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x38;
    cmd_tx_buf[idx++] = 0x00;//data_len
	cmd_tx_buf[idx++] = 0x01;//pid
	memcpy(cmd_tx_buf+idx, deviceName, name_len);
	idx += name_len;	
   	cmd_tx_buf[3] = idx-4;
		
    save_cmd_tx_len(idx); 
}

/**
 * @fn      lsd_ble_inquire_deviceName
 * @brief   查询设备名称
 * @return  NULL
 */
void lsd_ble_inquire_deviceName(uint8_t pid)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x39;
    cmd_tx_buf[idx++] = 0x01;//data_len
	cmd_tx_buf[idx++] = pid;//pid
		
    save_cmd_tx_len(idx); 
}

/**
 * @fn      lsd_ble_set_server_param
 * @brief   设置server参数
 * @param   pid[B] - 参数id
 * @param   svc_number[B] - 自定义服务的数目
 * @param		svc_param_table - 自定义服务参数表
 * @return  无
 */
void lsd_ble_set_server_param(uint8_t pid,uint8_t svc_number,uint8_t * svc_param_table)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x3A;
	cmd_tx_buf[idx++] = 0x00; //len,cmd_tx_buf[3]
	cmd_tx_buf[idx++] = pid;
	cmd_tx_buf[idx++] = svc_number;
	
	memcpy(cmd_tx_buf+idx, svc_param_table+1, svc_param_table[0]);
	idx += svc_param_table[0];
	cmd_tx_buf[3] = idx - 4;
	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_svc_param
 * @brief   自定义服务参数表设置
 * @param   type[B] - svc_uuid的类型
 * @param   svc_uuid[16B] - 服务uuid
 * @param		number[B] - 设置的特征值数目
 * @param   char_param_table[nB] - 特征值参数表
 * @return  返回自定义服务参数表
 */
uint8_t * lsd_ble_set_svc_param(uint8_t type,uint8_t * svc_uuid,uint8_t number,uint8_t * char_param_table)
{
	static uint8_t svc_param[100];
	memset(svc_param,0,100);
	uint8_t idx = 0;
	svc_param[idx++] = 0x00;
	svc_param[idx++] = type;
	if(type == 0)
	{
		memcpy(svc_param+idx, svc_uuid, 2);
	}
	else
	{
		memcpy(svc_param+idx, svc_uuid, 16);
	}
	idx += 16;
	svc_param[idx++] = number;
	memcpy(svc_param+idx, char_param_table, number*6);
	idx += number*6;
	svc_param[0] = idx - 1;
	return svc_param;
}

/**
 * @fn      lsd_ble_set_char_param
 * @brief   设置特征值参数表
 * @param   uuid[2B] - 特征值uuid
 * @param   props[B] - 特征值的属性
 * @param		perms[B] - 特征值访问权限
 * @param   max_vl[B] - 该特征值的最大字节数
 * @param		desc_flag[B] - 是否需要添加特征值描述符
 * @return  返回特征值参数
 */
uint8_t * lsd_ble_set_char_param(uint16_t uuid, uint8_t props, uint8_t perms, uint8_t max_vl, uint8_t desc_flag)
{
	static uint8_t char_param[6];
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	uint8_t idx = 0;
	char_param[idx++] = uuid % 256;
	char_param[idx++] = uuid / 256;
	char_param[idx++] = props;
	char_param[idx++] = perms;
	char_param[idx++] = max_vl;
	char_param[idx++] = desc_flag;	
	
	return char_param;
}

/**
 * @fn      lsd_ble_inquire_server_param
 * @brief   查询server参数
 * @brief   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_server_param(uint8_t pid)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x3B;
    cmd_tx_buf[idx++] = 0x01; //data_len
    cmd_tx_buf[idx++] = pid;
	
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_peer_param
 * @brief   设置配对绑定信息
 * @brief   pid[1B] - 要设置的参数类型
 * @brief   save[1B] - 是否掉电保存
 * @brief   passcade[6B] - 配对码
 * @return  NULL
 */
void lsd_ble_set_peer_param(uint8_t pid,uint8_t save,uint8_t * passcade)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x3e;
    cmd_tx_buf[idx++] = 0x08;//data_len
	cmd_tx_buf[idx++] = pid;//pid
	cmd_tx_buf[idx++] = save;//save
	//memcpy(cmd_tx_buf+idx, passcade, 6);
	cmd_tx_buf[idx++] = passcade[5];
	cmd_tx_buf[idx++] = passcade[4];
	cmd_tx_buf[idx++] = passcade[3];
	cmd_tx_buf[idx++] = passcade[2];
	cmd_tx_buf[idx++] = passcade[1];
	cmd_tx_buf[idx++] = passcade[0];
	// idx += 6;	
   	cmd_tx_buf[3] = idx-4;
		
    save_cmd_tx_len(idx); 
}

/**
 * @fn      lsd_ble_inquire_peer_param
 * @brief   查询配对绑定信息
 * @brief   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_peer_param(uint8_t pid)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x3D;
    cmd_tx_buf[idx++] = 0x08;//data_len
	cmd_tx_buf[idx++] = 0x00;//pid
		
    save_cmd_tx_len(idx); 	
}

/**
 * @fn      lsd_ble_clear_peer_param
 * @brief   清除配对信息
 * @brief   pid[1B] - 参数类型
 * @return  NULL
 */
void lsd_ble_clear_peer_param(uint8_t pid, uint8_t save, uint8_t * passcade)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x3e;
    cmd_tx_buf[idx++] = 0x01;//data_len
	cmd_tx_buf[idx++] = pid;//pid
	memcpy(cmd_tx_buf+idx, passcade, 6);
	idx += 6;	
    save_cmd_tx_len(idx); 	
}

/**
 * @fn      lsd_ble_get_peer_param
 * @brief   获取配对信息
 * @brief   pid[1B] - 参数类型
 * @return  NULL
 */
void lsd_ble_get_peer_param(uint8_t pid)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x3f;
    cmd_tx_buf[idx++] = 0x01;//data_len
	cmd_tx_buf[idx++] = pid;//pid
    save_cmd_tx_len(idx); 	
}

// /**
//  * @fn      lsd_ble_set_serialport_param_pid0
//  * @brief   设置pid为0的串口参数
//  * @param   baud_rate[B] - 波特率 
//  * @param   pause_time[B] - 表示帧输出数据之间的空闲时间(单位：毫秒)
//  * @return  无
//  */
// void lsd_ble_set_serialport_param_pid0(uint8_t baud_rate,uint8_t pause_time)
// {
// 	uint8_t idx = 0;
// 	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
// 	cmd_tx_buf[idx++] = 0x01;
// 	cmd_tx_buf[idx++] = 0xFC;
// 	cmd_tx_buf[idx++] = 0x40;
// 	cmd_tx_buf[idx++] = 0x00; //len,cmd_tx_buf[3]
// 	cmd_tx_buf[idx++] = 0x00;
// 	cmd_tx_buf[idx++] = baud_rate;
// 	cmd_tx_buf[idx++] = pause_time;
	
// 	cmd_tx_buf[3] = idx - 4;
// 	save_cmd_tx_len(idx);   
// }

/**
 * @fn      lsd_ble_set_serialport_param_pid1
 * @brief   设置pid为1的串口参数
 * @param   baud_rate[B] - 波特率
 * @return  无
 */
void lsd_ble_set_serialport_param_pid1(uint8_t baud_rate)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x40;
	cmd_tx_buf[idx++] = 0x00; //len,cmd_tx_buf[3]
  cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = baud_rate;
	
	cmd_tx_buf[3] = idx - 4;
	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_serialport_param_pid2
 * @brief   设置pid为2的串口参数
 * @param   pause_time[B] - 帧输出数据之间的空闲时间
 * @return  无
 */
void lsd_ble_set_serialport_param_pid2(uint8_t pause_time)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x40;
	cmd_tx_buf[idx++] = 0x00; //len,cmd_tx_buf[3]
	cmd_tx_buf[idx++] = 0x02;
	cmd_tx_buf[idx++] = pause_time;
	
	cmd_tx_buf[3] = idx - 4;
	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_inquire_serialport_param
 * @brief   查询serialport参数
 * @brief   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_serialport_param(uint8_t pid)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x41;
    cmd_tx_buf[idx++] = 0x01; //data_len
    cmd_tx_buf[idx++] = pid;
	
    save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_doutDelay_param
 * @brief   设置串口延时参数
 * @brief   pid[1B] - 要设置的参数类型
 * @brief   dout_delay[1B] - 表示dout引脚拉低之后，隔多少ms后串口开始输出
 * @return  NULL
 */
void lsd_ble_set_doutDelay_param(uint8_t pid,uint8_t dout_delay)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x42;
	cmd_tx_buf[idx++] = 0x02; //data_len
	cmd_tx_buf[idx++] = pid;
	cmd_tx_buf[idx++] = dout_delay;

	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_inquire_doutDelay_param
 * @brief   查询串口延时参数
 * @brief   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_doutDelay_param(uint8_t pid)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x43;
	cmd_tx_buf[idx++] = 0x01; //data_len
	cmd_tx_buf[idx++] = pid;

	save_cmd_tx_len(idx);   	
}

/**
 * @fn      lsd_ble_set_txpwr_param
 * @brief   设置发送功率
 * @brief   pid[1B] - 要设置的参数类型
 * @param   tx_power[B] - 发送功率
 * @return  无
 */
void lsd_ble_set_txpwr_param(uint8_t pid,uint8_t tx_power)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x44;
	cmd_tx_buf[idx++] = 0x00; //len,cmd_tx_buf[3]
	cmd_tx_buf[idx++] = pid;
	cmd_tx_buf[idx++] = tx_power;

	cmd_tx_buf[3] = idx - 4;
	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_inquire_txpwr_param
 * @brief   查询发送功率
 * @brief   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_txpwr_param(uint8_t pid)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x45;
	cmd_tx_buf[idx++] = 0x01; //data_len
	cmd_tx_buf[idx++] = pid;

	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_set_macAddr
 * @brief   MAC地址设置
 * @brief   pid[1B] - 要设置的参数类型
 * @brief   mac_addr[6B] - 要设置的设备MAC地址
 * @return  NULL
 */
void lsd_ble_set_macAddr(uint8_t pid,uint8_t * mac_addr)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x46;
	cmd_tx_buf[idx++] = 0x07;//data_len
	cmd_tx_buf[idx++] = pid;//pid
	memcpy(cmd_tx_buf+idx, mac_addr, 6);
	idx += 6;

	save_cmd_tx_len(idx);
}

/**
 * @fn      lsd_ble_set_reconn_en
 * @brief   开启/关闭自动重连
 * @brief   en[1B] - 开启/关闭
 * @return  NULL
 */
void lsd_ble_set_reconn_en(uint8_t en)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x47;
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = en;

	save_cmd_tx_len(idx);	
}

/**
 * @fn      lsd_ble_set_reconn_macAddr
 * @brief   添加/删除重连设备MAC地址
 * @brief   pid[1B] - 要设置的参数类型
 * @brief   mac_addr[6B] - 要添加或删除重连设备的MAC地址
 * @return  NULL
 */
void lsd_ble_set_reconn_macAddr(uint8_t pid,uint8_t *mac_addr)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x48;
	cmd_tx_buf[idx++] = 0x07;//data_len
	cmd_tx_buf[idx++] = pid;//pid
	memcpy(cmd_tx_buf+idx, mac_addr, 6);
	idx += 6;

	save_cmd_tx_len(idx);
}

/**
 * @fn      lsd_ble_set_reconn_param0
 * @brief   设置pid为0的重连参数
 * @brief   reason[1B] - 需进行重连的断开原因
 * @brief   Reconn_scan_intv[H] - 表示自动发起重连的扫描间隔
 * @brief   Scan_work_time[1B] - 表示单次扫描时长
 * @return  NULL
 */
void lsd_ble_set_reconn_param0(uint8_t reason,uint16_t Reconn_scan_intv,uint8_t Scan_work_time)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x49;
	cmd_tx_buf[idx++] = 0x00;//len
	cmd_tx_buf[idx++] = 0x00;//pid
	cmd_tx_buf[idx++] = reason;
	cmd_tx_buf[idx++] = Reconn_scan_intv%256;
	cmd_tx_buf[idx++] = Reconn_scan_intv/256;
	cmd_tx_buf[idx++] = Scan_work_time;

	cmd_tx_buf[3] = idx - 4;

	save_cmd_tx_len(idx);
}

/**
 * @fn      lsd_ble_set_reconn_param1
 * @brief   设置pid为1的重连参数
 * @brief   reason[1B] - 需进行重连的断开原因
 * @return  NULL
 */
void lsd_ble_set_reconn_param1(uint8_t reason)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x49;
	cmd_tx_buf[idx++] = 0x00;//len
	cmd_tx_buf[idx++] = 0x01;//pid
	cmd_tx_buf[idx++] = reason;

	cmd_tx_buf[3] = idx - 4;

	save_cmd_tx_len(idx);	
}

/**
 * @fn      lsd_ble_set_reconn_param2
 * @brief   设置pid为2的重连参数
 * @brief   Reconn_scan_intv[H] - 表示自动发起重连的扫描间隔
 * @return  NULL
 */
void lsd_ble_set_reconn_param2(uint16_t Reconn_scan_intv)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x49;
	cmd_tx_buf[idx++] = 0x00;//len
	cmd_tx_buf[idx++] = 0x02;//pid
	cmd_tx_buf[idx++] = Reconn_scan_intv%256;
	cmd_tx_buf[idx++] = Reconn_scan_intv/256;

	cmd_tx_buf[3] = idx - 4;

	save_cmd_tx_len(idx);	
}

/**
 * @fn      lsd_ble_set_reconn_param3
 * @brief   设置pid为3的重连参数
 * @brief   Scan_work_time[1B] - 表示单次扫描时长
 * @return  NULL
 */
void lsd_ble_set_reconn_param3(uint8_t Scan_work_time)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x49;
	cmd_tx_buf[idx++] = 0x00;//len
	cmd_tx_buf[idx++] = 0x03;//pid
	cmd_tx_buf[idx++] = Scan_work_time;

	cmd_tx_buf[3] = idx - 4;

	save_cmd_tx_len(idx);	
}

/**
 * @fn      lsd_ble_inquire_reconn_param
 * @brief   查询重连参数
 * @brief   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_reconn_param(uint8_t pid)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x4A;
	cmd_tx_buf[idx++] = 0x01;//len
	cmd_tx_buf[idx++] = pid;

	save_cmd_tx_len(idx);
}

/**
 * @fn      lsd_ble_OTA_en
 * @brief   OTA 升级
 * @brief   mac_addr[6B] - 要升级设备的MAC地址
 * @return  NULL
 */
void lsd_ble_OTA_en(uint8_t *mac_addr)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0x4F;
	cmd_tx_buf[idx++] = 0x06;//len
	memcpy(cmd_tx_buf+idx, mac_addr, 6);
	idx += 6;

	save_cmd_tx_len(idx);
}
/**
 * @fn      lsd_ble_inquire_device_info
 * @brief   查询设备信息
 * @brief   pid[1B] - 要查询的参数类型
 * @return  NULL
 */
void lsd_ble_inquire_device_info(uint8_t pid)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0xF0;
	cmd_tx_buf[idx++] = 0x01; //data_len
	cmd_tx_buf[idx++] = pid;

	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx);   
}

/**
 * @fn      lsd_ble_reset_device
 * @brief   复位和恢复出厂设置
 * @brief   pid[1B] - 复位/恢复出厂设置
 * @return  NULL
 */
void lsd_ble_reset_device(uint8_t pid)
{
	uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
	cmd_tx_buf[idx++] = 0x01;
	cmd_tx_buf[idx++] = 0xFC;
	cmd_tx_buf[idx++] = 0xF1;
	cmd_tx_buf[idx++] = 0x01; //data_len
	cmd_tx_buf[idx++] = pid;

	cmd_tx_buf[3] = idx-4;

	save_cmd_tx_len(idx);   
}

void lsd_ble_set_uuid(uint16_t uuid, uint8_t pid)
{
    uint8_t idx = 0;
	memset(cmd_tx_buf,0,TXDATA_LEN_MAX);
    cmd_tx_buf[idx++] = 0x01;
    cmd_tx_buf[idx++] = 0xFC;
    cmd_tx_buf[idx++] = 0x3C;
    cmd_tx_buf[idx++] = 0x03; //data_len
    cmd_tx_buf[idx++] = pid;
	cmd_tx_buf[idx++] = uuid;
	cmd_tx_buf[idx++] = uuid >> 8;
	cmd_tx_buf[3] = idx-4;
	
    save_cmd_tx_len(idx);   
}

void ble_driver_cmd_send(uint8_t cmd ,uint8_t pid)
{
	int i;
	switch(cmd)
	{
		case 0x00:/******************打开/关闭广播*****************/
		{	
			if(pid>1)
			{		
				return;
			}
			switch(pid)
			{
				case 0:
					lsd_ble_set_adv_en(ADV_OFF);
					break;
				case 1:
					lsd_ble_set_adv_en(ADV_ON);
					break;
				default:
					break;		
			}
			break;
		}

		case 0x02:/*****************连接*****************/
		{
			uint8_t type = 0x00;
			uint8_t mac_addr[6] = {0x03,0x4F,0xE9,0x10,0xC7,0xC3};
			lsd_ble_connect_slave(type, mac_addr);
			break;
		}
		case 0x03:/***************断开已连接设备**************/
		{
			uint8_t mac_addr[6] = {0x03,0x4F,0xE9,0x10,0xC7,0xC3};
			lsd_ble_disconnect(mac_addr);
			break;
		}
		case 0x32:/***************设置广播**************/
		{
			uint8_t pile_num1[100] ="SN"; 		
			memcpy(pile_num1+2, gt_firmware_pile_para.pile_num, 14);
			lsd_ble_broadcast(pile_num1);
			break;
		}

		case 0x38:/*******************设置设备名称*****************/
		{
			char deviceName[100] = "sk_pile_";
			memcpy(deviceName+8, gt_firmware_pile_para.pile_num+7, 7); //桩编号后7位
			uint8_t name_len = strlen(deviceName);
			lsd_ble_set_deviceName(name_len,deviceName);
			break;
		}
		case 0x39:/*******************获取设备名称*****************/
		{
			lsd_ble_inquire_deviceName(0);
			break;
		}
		
		case 0x3c:/*******************设置UUID*****************/
		{
			if(pid > 2)
				return;
			switch(pid)
			{
				case 0:
					lsd_ble_set_uuid(0xFF00, pid);
					break;
				case 1:
					lsd_ble_set_uuid(0xFF01, pid); //写 TX
					break;
				case 2:
					lsd_ble_set_uuid(0xFF02, pid); //读 RX
					break;
				default:
					break;		
			}			
			break;
		}
		
		case 0x3e:/*******************设置配对信息*****************/
		{
			int count;
			uint8_t asciiValues[10]; // 最多处理10位数字
			flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();

			if(pid > 2)
				return;

			switch(pid)
			{
				case 0:
					if(get_ble_set_pin() == 2){
						asciiValues[0] = 0x30;
						asciiValues[1] = 0x30;
						asciiValues[2] = 0x30;
						asciiValues[3] = 0x30;
						asciiValues[4] = 0x30;
						asciiValues[5] = 0x30;
						lsd_ble_set_peer_param(pid, 0, asciiValues);
					}
					else {
						count = convertNumberToAsciiHex(flash_dev_save.blue_pin, asciiValues);
						SegPrintf("PIN: "); // 从最高位到最低位输出 ASCII 码值
						for (i = count - 1; i >= 0; i--) {
							SegPrintf("%02X ", asciiValues[i]);
						}
						SegPrintf("\r\n");
						lsd_ble_set_peer_param(pid, 1, asciiValues);
					}
					break;
				// case 2:
				// 	for(i=0;i<10;i++)
				// 	{
				// 		lsd_ble_clear_peer_param(pid, 1, pFlash_dev_save->blue_mac[i]);
				// 		vTaskDelay(300);
				// 	}
				// 	break;
				default:
					break;		
			}	

			break;
		}

		case 0x3F:
		{
			lsd_ble_get_peer_param(pid);
			break;
		}

		case 0xF0:/*******************获取设备MAC地址信息*****************/
		{
			if(pid>3)
			{
				return;
			}
			lsd_ble_inquire_device_info(pid);
			break;
		}
		
		case 0xF1:  //复位
		{
			if(pid>2)
			{
				return;
			}
			lsd_ble_reset_device(pid);
			
			break;
		}
		default:
			return;		
	}
	if(xSemaphoreTake(ble_xMutex, portMAX_DELAY) == pdTRUE)
		driver_uart1_write(cmd_tx_buf,cmd_tx_len);
	xSemaphoreGive(ble_xMutex);  // 发送完成后释放信号量
	// if(cmd == 0x18) {
	// 	SegPrintf("send: ");
	// 	for(i=0;i<cmd_tx_len;i++)
	// 	{
	// 		SegPrintf("%02x ",cmd_tx_buf[i]);
	// 	}
	// 	SegPrintf("\r\n");
	// }
}


//返回的状态指令
uint8_t back_cmd_sta_setname;
uint8_t back_cmd_sta_setuuid;
uint8_t back_cmd_sta_readmac;
uint8_t back_cmd_sta_breadcast;
uint8_t back_cmd_sta_getname;
uint8_t back_cmd_sta_broadcast;
uint8_t back_cmd_sta_match;

uint8_t send_buf[50];

//参数初始化
void ble_para_inint(void)
{
	//本机为从机的UUID
	blue_info_data.slave_device.server_uuid[0] = 0xFF;
	blue_info_data.slave_device.server_uuid[1] = 0x00;
	blue_info_data.slave_device.write_uuid[0] = 0xFF;
	blue_info_data.slave_device.write_uuid[1] = 0x02;
	blue_info_data.slave_device.read_uuid[0] = 0xFF;
	blue_info_data.slave_device.read_uuid[1] = 0x01;

	//本机连接的远程蓝牙mac地址
	blue_info_data.master_device.remote_mac_addr[0] = 0x2A;
	blue_info_data.master_device.remote_mac_addr[1] = 0xC5;
	blue_info_data.master_device.remote_mac_addr[2] = 0xCA;
	blue_info_data.master_device.remote_mac_addr[3] = 0x97;
	blue_info_data.master_device.remote_mac_addr[4] = 0x1B;
	blue_info_data.master_device.remote_mac_addr[5] = 0x30;
}

void lsd_ble_information_back(uint8_t *back_data)
{
	uint8_t param_cmd = back_data[2];
	uint8_t param_len = back_data[3];
	uint8_t param_status = back_data[4];
	
	if(back_data[0] == 0x04 && back_data[1] == 0xFC)
	{
		 if(param_cmd == LSD_EXPLAN_RECEIVEDATA) //收到数据
		 {
            LOG_PRINT_HEX(0, "RECV", back_data, param_len+4);
		 }

		switch(param_cmd)
		{
			case LSD_OPERATE_ADV:
			{
				if(!param_status)
				{
					back_cmd_sta_breadcast = 1;
				}
				else
				{
					back_cmd_sta_breadcast = 0;
				}
				break;
			}
			
			case LSD_DEVICENAME_SET:
			{
				if(!param_status)
				{
					back_cmd_sta_setname = 1;
				}
				else
				{
					back_cmd_sta_setname = 0;
				}
				break;
			}
			
			case LSD_DEVICENAME_INQUIRE:
			{
				if(!param_status)
				{
					back_cmd_sta_getname = 1;
					// SegPrintf("blename:");
					// for(i = 0; i< param_len-1; i++) {
					// 	SegPrintf("%c",back_data[6+i]);
					// }	
					// SegPrintf("\r\n");	
				}
				else
				{
					back_cmd_sta_getname = 0;
				}
				break;
			}
			
			case LSD_SERVERPARAM_SET_UUID:
			{
				if(!param_status)
				{
					back_cmd_sta_setuuid = 1;
				}
				else
				{
					back_cmd_sta_setuuid = 0;
				}
				break;
			}
			case LSD_DEVICEPARAM_INQUIRE: //设备MAC地址
			{
				if(param_status)
				{
					return;
				}	

				memcpy(blue_info_data.slave_device.local_mac_addr, back_data+6, 6);
				back_cmd_sta_readmac = 1;
				
				break;
			}
			case LSD_ADVPARAM_SET:
			{
				if(param_status)
				{
					return;
				}	
				back_cmd_sta_broadcast = 1;
				
				break;
			}
			
			case LSD_EXPLAN_CONNECTFINISH://0x84连接建立
			{
				//从机连接标志
				if(back_data[11] == 0x00) 
				{
					for (uint8_t i = 0; i < 6; i++)
					{
						blue_info_data.slave_device.remote_mac_addr[i] = back_data[i+5];
					}
					blue_info_data.slave_device.connect_flag = 1;
					
					LOG_PRINT(0, "INFO","slave_device_connect\r\n");
				}
				//主机连接标志
				else if(back_data[11] == 0x01) 
				{
					for (uint8_t i = 0; i < 6; i++)
					{
						blue_info_data.master_device.remote_mac_addr[i] = back_data[i+5];
					}
	//				blue_info_data.master_device.connect_flag = 1;
					LOG_PRINT(0, "INFO", "master_device_connect\r\n");
				}			
				break;
			}
			
			case LSD_EXPLAN_DISCOVERYFINISH:
			{
				blue_info_data.master_device.connect_flag = 1;
				// LOG_PRINT(0, "INFO", "master_device_connect\r\n");			
				break;
			}
			case LSD_EXPLAN_DISCONNECT:  //0x85断开连接
			{
				if(memcmp(back_data+5, blue_info_data.slave_device.remote_mac_addr, 6) == 0)
				{
					blue_info_data.slave_device.connect_flag = 0;
					ble_data_info.ble_card_authent_flag = 0;  //刷卡鉴权标志清0
					LOG_PRINT(0, "INFO", "slave_device_disconnect\r\n");
				}
				
				else if(memcmp(back_data+5, blue_info_data.master_device.remote_mac_addr, 6) == 0)
				{
					blue_info_data.master_device.connect_flag = 0;
					//lsd_match_status = 0;
					LOG_PRINT(0, "INFO", "master_device_disconnect\r\n");
				}
				break;
			}	

			case LSD_EXPLAN_RECEIVEDATA: //0x8C收到数据
			{	
				int index =0;
				//int i;  
				uint8_t *pBlue_iv = access_blue_iv();
			#if 1
				if(back_data[18] == 0x4d && back_data[21] == 0x0d ) //判断帧头
				{
					//index = 4; //多余的字节	
					return;
				}
				else{
					index = 0;
				}
			#endif
				int total_len = back_data[17] - index;  //蓝牙帧长度
				sk_bt_packet.tag = (back_data[18+index] << 8) | back_data[19+index];       //帧头
				sk_bt_packet.chekcsum = xor_checksum(&back_data[18+index], total_len -1); //计算校验
				if(sk_bt_packet.tag == 0x55AA) //判断帧头
				{
					if(sk_bt_packet.chekcsum == back_data[param_len + 3])  //校验成功
					{
						sk_bt_packet.opcode = back_data[20+index];   //功能码
						sk_bt_packet.enc_flag = back_data[21+index]; //是否加密
						sk_bt_packet.payload_len = (back_data[22+index] << 8) | back_data[23+index]; //数据长度

                        if (sk_bt_packet.payload_len > sizeof(sk_bt_packet.buf)) 
                        {
                            LOG_PRINT(0, "INFO", "ERROR: payload_len too large: %d > %zu\n", sk_bt_packet.payload_len, sizeof(sk_bt_packet.buf));
                            return;
                        }

						//memset(sk_bt_packet.buf, 0, sizeof(sk_bt_packet.buf));
						memcpy(sk_bt_packet.buf, &back_data[24+index], sk_bt_packet.payload_len); //数据
						if(sk_bt_packet.enc_flag == 1) //AES128加密
						{
							int de_len = sk_bt_packet.payload_len; //加密数据长度：比如15为16，17为32 （16的倍数）
							AES_Decrypt_CBC(sk_bt_packet.buf, sk_bt_packet.buf, de_len, pBlue_iv);//解密
							sk_bt_packet.payload_len = AES_delete_pkcs7Padding(sk_bt_packet.buf, de_len);// 删除 PKCS7 填充
							// memcpy(sk_bt_packet.buf, sk_bt_packet.buf, sk_bt_packet.payload_len); //保留有用数据
                            if (sk_bt_packet.payload_len > sizeof(sk_bt_packet.buf)) 
                            {
                                LOG_PRINT(0, "ERROR", "payload_len too large: %d > %zu\n", sk_bt_packet.payload_len, sizeof(sk_bt_packet.buf));
                                return;
                            }
							memset(sk_bt_packet.buf + sk_bt_packet.payload_len, 0, sizeof(sk_bt_packet.buf) - sk_bt_packet.payload_len);//后面的字节都是0
						}
						app_ble_function_recv_message(&sk_bt_packet); // 处理数据
					}
				}
			} 

			//主机 
			case LSD_OPERATE_CONNECT: //连接从机应答
			{
				if(!param_status)
				{
					blue_cmd_step.master_connect_ack = 1;
				}
				else
				{
					blue_cmd_step.master_connect_ack = 0;  //连接出错
				}
				
				break;
			}
			
			case LSD_ENABLE_NOTIFY:   //使能从机接收Notify 应答
			{
				if(!param_status)
				{
					blue_cmd_step.master_notify_ack = 1;
				}
				else
				{
					blue_cmd_step.master_notify_ack = 0;
				}			
				break;
			}
			case LSD_UPDATE_MTU:  //更新数据端MTU
			{
				if(!param_status)
				{
					blue_cmd_step.master_mtu_ack = 1;
				}
				else
				{
					blue_cmd_step.master_mtu_ack = 0;
				}			
				break;
			}
			
			case LSD_REALTIMESTATUS_INQUIRE:	//蓝牙连接状态
			{
				if(!param_status)
				{
					if(back_data[5] == 3) //连接状态pid
					{
						if(back_data[6] == 0) //连接状态为0，表示掉线
							blue_info_data.master_device.connect_flag = 0;
						;
					}
				}
				
				break;
			}
			case 0xE0:	//错误帧
			{
				LOG_PRINT(0, "INFO", "frame error\r\n");
				break;
			}
			case LSD_MATCH_STATUS:
			{
				if(back_data[5] == 00) {
					LOG_PRINT(0, "INFO", "match success\r\n");
                    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
                    pFlash_dev_save->pin_reset_flag = 0;
                    spi_flash_sector_erase(0x280000); 
                    vTaskDelay(200);
                    spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
					lsd_match_status = 1;
				}
				else {
					LOG_PRINT(0, "INFO", "match fail\r\n");
					lsd_match_status = 0;
				}
				break;
			}
			case 0x3e:
			{
				SEGGER_RTT_printf(0, "Command 3E status: %d\r\n", back_data[4]);
				if(back_data[4] == 00) {
					back_cmd_sta_match = 1;
				}
				break;
			}
			case 0x3f:
			{
				if(back_data[4] == 0x00) {
					SEGGER_RTT_printf(0, "PIN: ");
					for(int i = 0; i < (back_data[3]-2); i++) {
						SEGGER_RTT_printf(0, "%x ", back_data[6+i]);
					}
					SEGGER_RTT_printf(0, "\r\n");
				}
				break;
			}
			default:
				break;
		}		
	}
}

void ble_app_function_task(void)
{
	static uint16_t cnt_time = 0;
	static uint8_t step = 0;
	
	switch(step)
	{
		case 0:
		{
			SEGGER_RTT_printf(0,"ble reset\r\n");
			ble_driver_cmd_send(0xf1, 0);	     //复位模块
			vTaskDelay(1000);
			SEGGER_RTT_printf(0, "ble get macth code\r\n");	
			ble_driver_cmd_send(0x3f, 0);        //获取PIN码
			vTaskDelay(500);
			SEGGER_RTT_printf(0, "ble set macth code\r\n");	
			ble_driver_cmd_send(0x3e, 0);        //设置PIN码
			vTaskDelay(500);
			step++;
			break;
		}
		//设置蓝牙名称
		case 1:
		{
			SEGGER_RTT_printf(0,"ble reset\r\n");
			ble_driver_cmd_send(0xf1, 0);	//复位模块
			vTaskDelay(1000);
			ble_driver_cmd_send(0x38, 0);   //设置蓝牙名称
			step++;
			break;
		}
		//等待响应
		case 2:
		{
			cnt_time++;
			if(cnt_time == 1000)
			{
				cnt_time = 0;
				step--;
			}
			
			if(back_cmd_sta_setname == 1)
			{
				back_cmd_sta_setname = 0;
				step++;
				cnt_time = 0;
				SEGGER_RTT_printf(0,"ble set bleName ok\r\n");
			}
			break;
		}
		//获取蓝牙名称
		case 3:
		{
			ble_driver_cmd_send(0x39, 0);
			vTaskDelay(1000);
			step++;
			break;
		}
		//等待响应
		case 4:
		{
			cnt_time++;
			if(cnt_time == 500)
			{
				cnt_time = 0;
				step--;
			}
			
			if(back_cmd_sta_getname == 1)
			{
				back_cmd_sta_getname = 0;
				step++;
				cnt_time = 0;
				SEGGER_RTT_printf(0,"ble get bleName ok\r\n");
			}
			
			break;
		}
		
		//设置服务UUID
		case 5:
		{
			ble_driver_cmd_send(0x3c, 0);
			step++;
			break;
		}
		//等待响应
		case 6:
		{
			cnt_time++;
			if(cnt_time == 500)
			{
				cnt_time = 0;
				step--;
			}
			
			if(back_cmd_sta_setuuid == 1)
			{
				back_cmd_sta_setuuid = 0;
				step++;
				cnt_time = 0;
				SEGGER_RTT_printf(0,"ble server uuid ok\r\n");
			}
			
			break;
		}
		
		//设置写UUID
		case 7:
		{
			ble_driver_cmd_send(0x3c, 1);
			step++;
			break;
		}
		//等待响应
		case 8:
		{
			cnt_time++;
			if(cnt_time == 500)
			{
				cnt_time = 0;
				step--;
			}
			
			if(back_cmd_sta_setuuid == 1)
			{
				back_cmd_sta_setuuid = 0;
				step++;
				cnt_time = 0;
				SEGGER_RTT_printf(0,"ble write uuid ok\r\n");
			}
			break;
		}
		//设置读UUID
		case 9:
		{
			ble_driver_cmd_send(0x3c, 2);
			step++;
			break;
		}
		//等待响应
		case 10:
		{
			cnt_time++;
			if(cnt_time == 500)
			{
				cnt_time = 0;
				step--;
			}
			
			if(back_cmd_sta_setuuid == 1)
			{
				back_cmd_sta_setuuid = 0;
				step++;
				
				cnt_time = 0;
				SEGGER_RTT_printf(0,"ble read uuid ok\r\n");
			}
			break;
		}
		//查询MAC地址
		case 11:
		{
			ble_driver_cmd_send(0xf0, 0);
			step++;
			break;
		}
		//等待响应
		case 12:
		{
			cnt_time++;
			if(cnt_time == 500)
			{
				cnt_time = 0;
				step--;
			}
			
			if(back_cmd_sta_readmac == 1)
			{
				back_cmd_sta_readmac = 0;
				SegPrintf("mac: ");
				for(int i=0; i<6 ;i++)
				{
					SegPrintf("%02X ",blue_info_data.slave_device.local_mac_addr[i]);
				}
				step++;
				cnt_time = 0;
				SEGGER_RTT_printf(0,"ble mac addr ok\r\n");
			}
			break;			
		}
		//设置广播
		case 13:
		{
			ble_driver_cmd_send(0x32, 0);
			step++;
			break;
		}
		//等待响应
		case 14:
		{
			cnt_time++;
			if(cnt_time == 500)
			{
				cnt_time = 0;
				step--;
			}
			
			if(back_cmd_sta_broadcast == 1)
			{
				back_cmd_sta_broadcast = 0;
				step++;
				
				cnt_time = 0;
				SEGGER_RTT_printf(0,"ble set broadcast ok\r\n");
			}
			break;			
		}
		//开启广播
		case 15:
		{
			ble_driver_cmd_send(0x00, 1);
			step++;
			break;
		}
		//等待响应
		case 16:
		{
			cnt_time++;
			if(cnt_time == 500)
			{
				cnt_time = 0;
				step--;
			}
			
			if(back_cmd_sta_breadcast == 1)
			{
				back_cmd_sta_breadcast = 0;
				step++;
				
				cnt_time = 0;
				SEGGER_RTT_printf(0,"ble start broadcast ok\r\n");
			}
			break;			
		}
		
		//进入工作状态
		case 17:
		{
			int pin_value = get_ble_set_pin();
			if (pin_value == 1) {	
				vTaskDelay(500);     // 等待蓝牙上报完成

				//设置配对码
				SEGGER_RTT_printf(0, "ble set macth code\r\n");			
				ble_driver_cmd_send(0x3e, 0);
				vTaskDelay(500);  

				//复位模块
				SEGGER_RTT_printf(0,"ble reset\r\n");
				ble_driver_cmd_send(0xf1, 0);	 
				set_ble_set_pin(0);
			}
			else if (pin_value == 2) {  //PIN码为初始值123456
				vTaskDelay(500);        // 等待蓝牙上报完成

				//临时重置为000000
				SEGGER_RTT_printf(0, "ble set macth code:000000\r\n");
				ble_driver_cmd_send(0x3e, 0);  
				vTaskDelay(500);  
				
				//重置为默认值123456
				SEGGER_RTT_printf(0, "ble reset macth code\r\n");
				set_ble_set_pin(0);
				back_cmd_sta_match =0;
				ble_driver_cmd_send(0x3e, 0);  
				vTaskDelay(500);  

				//复位模块
				SEGGER_RTT_printf(0,"ble reset\r\n");
				ble_driver_cmd_send(0xf1, 0);	 
			}
			break;
		}
		default:
			break;
	}
}



