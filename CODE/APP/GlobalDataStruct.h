#ifndef __GLOBAL_DATA_STRUCT
#define __GLOBAL_DATA_STRUCT

#include <stdint.h>
#include "driver_rtc.h"

typedef union {
	uint16_t GPIOOutDataByte;
	
	struct 
	{
		uint16_t RunLED: 1;			//板载运行指示灯
		uint16_t NetRST: 1;			//网络模块复位
		uint16_t KA_L: 1;           //继电器L
		uint16_t KA_N: 1;           //继电器N
		uint16_t ErrLED: 1;        	//灯板ERR
		uint16_t SING_REL: 1;       //信号继电器
		uint16_t BLE_RST: 1;        //蓝牙复位
        uint16_t SCP_DR: 1;         //短路保护继电器
	}GPIOOutDataBit;
}tsGPIOOutputData, *ptsGPIOOutputData;
extern tsGPIOOutputData GPIOOutputData;
ptsGPIOOutputData GetGPIOOutputData(void);

typedef union {
	uint16_t GPIOInputDataByte;
	
	struct 
	{
		uint16_t Stop: 1;		//急停输入
		uint16_t DiodeDetc: 1;  //二极管连续性检测
		uint16_t PortS3: 1;     //枪座S3开关检测
		uint16_t leak: 1;       //漏电
        uint16_t SCP: 1;        //短路
	}GPIOInputDataBit;
}tsGPIOInputData, *PtsGPIOInputData;
extern tsGPIOInputData GPIOInputData;
PtsGPIOInputData GetGPIOInputData(void);

typedef struct {
	uint32_t cp_value;
	float temp_value;
    float gun_temp_value;
	uint16_t pe_value;
}collect_value, *p_collect_value;
extern collect_value gt_collect_value;
p_collect_value get_collect_value(void);

typedef union {
	 uint32_t err_code_byte;
	 struct{
		uint32_t vol_out_err : 1;	    // 过压
		uint32_t vol_low_err : 1;	    // 欠压
		uint32_t cur_out_err : 1;	    // 过流故障
		uint32_t ac_relay_err : 1;	    // 粘连故障
        uint32_t relay_fail_err : 1;    // 继电器无法吸合
		uint32_t pe_err : 1;		    // 地线断开故障
		uint32_t stop_err : 1;		    // 急停故障
		uint32_t temp_err : 1;		    // 温度故障
		uint32_t guntemp_err : 1;	    // 枪温故障
        uint32_t cp_err : 1;            // CP总故障
        uint32_t cp_no_diode_err  : 1;   // E016: 无二极管故障
        uint32_t cp_ground_err    : 1;   // CP接地故障
        uint32_t cp_voltage_err   : 1;   // CP电压异常
        uint32_t ac_freq_err : 1;       // 交流频率异常
        uint32_t net_disconn_err : 1;   // 网络断连
		uint32_t meter_ic_err : 1;	    // 计量芯片故障
		uint32_t ac_hz_err : 1;		    // 交流频率故障
		uint32_t ac_protec_err : 1;     // 漏电保护
        uint32_t scp_err: 1;         //短路故障
        uint32_t ln_set_err: 1;      //零火反接
	}err_code_bit;
}err_code_data, *p_err_code_data;
extern err_code_data gt_err_code_data;
p_err_code_data get_err_code_data(void);

typedef union {
	 uint32_t net_err_code_byte;
	 struct{
        uint32_t net_disconn_err : 1;   // 网络断连
		uint32_t iot_err : 1;		    // 4G故障
	}net_err_code_bit;
}net_err_code_data, *p_net_err_code_data;
extern net_err_code_data gt_net_err_code_data;
p_net_err_code_data get_net_err_code_data(void);


typedef struct {
	ts_rtc_time rtc_time;  //当前的时间
	uint32_t rtc_s;        //当前的秒数
	ts_rtc_time rtc_set;      //设置时间
}sys_rtc_time, *p_sys_rtc_time;
extern sys_rtc_time gt_sys_rtc_time;

typedef enum {
    GUN_STATUS_GUNIDLE      = 0x00,// 充电枪状态：空闲
    GUN_STATUS_GUNIN        = 0x01,// 充电枪状态：已插入
    GUN_STATUS_GUNCHARGING  = 0x02,// 充电枪状态：充电中
    GUN_STATUS_GUNFAIL      = 0x03,// 充电枪状态：故障
    GUN_STATUS_GUNOUT       = 0x04,// 充电枪状态：已拔出
}gun_state;

p_sys_rtc_time get_sys_rtc_time(void);

typedef struct {
	uint8_t crtl;  //1：充电  2：断电
	uint8_t sta;   //0：待机  1：充电  2：维护 3：故障
	uint8_t port_sta; //0x00：空闲，0x01：插枪状态  0x02：充电  0x03：故障  0x04: 枪未归位(没有) 枪状态 
	uint8_t online; //0：未连接   1： 已连接
	uint8_t ele_first_flag;   //第一次上电
	uint8_t port_sta_a; //端口状态 1:启动 2：充电运行 3：停止 4：故障 5：暂停 6: 待机 7：预约中
	gun_state gun_sta; //枪状态
}charge_manger, *p_charge_manger;
extern charge_manger gt_charge_manger;
p_charge_manger get_charge_manger(void);

//升级参数
typedef struct {
	uint8_t load_flag[4];  	//4个字节
	char ftp_ip[20];    	//ip地址  
	uint8_t ftp_port[4];   	//端口号
	char user_name[16];  	//用户名
	char passwd[16];     	//用户名
	char file_path[32];     //文件路径
    uint32_t file_size;      //文件大小
}ts_bootload_para, *pts_bootload_para;
extern ts_bootload_para bootload_para;
pts_bootload_para get_bootload_para(void);

typedef struct{
    uint32_t cnt_reset;         // 系统复位次数
    uint32_t cnt_runtime;       // 电桩开机运行时长
    uint32_t cnt_ctime;         // 电桩累计充电时长
    float cnt_energy;           // 电桩累计充电电量	从flash读取
    uint32_t c_count;           // 电桩累计充电次数
    uint32_t flash_flag;        // 写标志
    uint32_t start_book_time_s; // 预约开始时间的时分秒
    uint32_t end_book_time_s;   // 预约结束时间的时分秒
} ts_exitflash_para;
extern ts_exitflash_para exitflash_para;

// typedef struct{
// 	float temp_value;
// } ts_exitflash_err;
// extern ts_exitflash_err exitflash_err[1024];


typedef struct {
    char pile_num[20+1];
	char ip_addr[32+1];
	uint8_t ip_addr_flag;
	uint16_t port;
	uint8_t port_flag;
	uint8_t pnp_mode;
	uint8_t pnp_flag;
	uint8_t ret[3];
}firmware_pile_para;
extern firmware_pile_para gt_firmware_pile_para;

//比亚迪需要的数据类型
typedef enum {
	DEV_START = 1,              //设备启动
	DEV_CHARGE,                 //设备充电
	DEV_STOP,                   //设备停止
	DEV_FAULT,                  //设备故障
	DEV_PAUSE,                  //设备暂停(故障恢复中)
	DEV_IDLE,                   //设备空闲
	DEV_BOOK,                   //预约中
	
}te_dev_status;

//typedef enum {
//	CHARGE_START_MODE_CARD1 = 1,  //刷卡启动
//	CHARGE_START_MODE_APP1 = 3,   //APP启动
//}teChargeStartMode;

typedef enum {
	POST_CART_STOP = 1,		//刷卡停止
	CAR_ACTIVE_STOP,		//车辆主动停止
	NET_REMOTE_STOP,        //网络远程停止
	DEV_FAULT_STOP,         //设备故障停止
	PULL_GUN_STOP,          //拔枪停止
	BLUE_CTRL_STOP,         //蓝牙停止
	BOOK_TIME_STOP,         //预约时间到停止
	BOOK_EVENT_STOP,        //预约停止
}te_stop_reason;

typedef struct {
	uint8_t pile_num[20]; 		//充电桩编号
	uint8_t imsi[15];
	uint8_t ccid[20];
	uint8_t dev_port_status;    //设备状态
	uint8_t connect_flag;       //0: 未连接 1：连接 2：掉线
	uint8_t pnp_mode_flag;      //0：正常模式   1：即插即用模式
    uint8_t card_mode_flag;     //0：刷卡关   1：刷卡开
	uint8_t pnp_ble_mode_flag;       //蓝牙即插即用模式
	uint8_t order_num[10];      //订单号
	uint8_t server_uuid[6];     //服务器下发的uuid
	uint8_t server_uuid_book[6];//服务器下发的预约uuid
	uint8_t card_num[8];        //卡号
    uint8_t logic_cardnum[8];	//逻辑卡号
    uint8_t phy_cardnum[8];		//物理卡号
	uint8_t start_type;         //启动类型
	uint8_t start_time[6];		//启动时间
	uint8_t current_time[6];	//当前时间
	uint8_t end_time[6];    	//结束时间
	uint32_t duration;          //充电时长
	uint64_t start_power;       //启动电量
	uint64_t current_power;     //当前电量
	uint64_t end_power;         //结束电量
	uint16_t demand_cur;        //平台需求电流
	uint32_t demand_pow;        //平台需求功率
	uint16_t output_vol;        //输出电压
	uint16_t output_cur;        //输出电流
	uint32_t fault_code;        //故障码
	uint32_t order_fault_code;  //订单故障码
	uint8_t  temp;              //温度
	uint16_t power;             //功率
	uint8_t vin[17];            //车辆VIN码
	uint8_t stop_reason;        //停止原因
	uint32_t payment_amount;    //消费总金额
	uint32_t port_num;          //插枪次数
	uint32_t start_time_s; 
	uint32_t end_time_s;

    uint8_t curr_set_flag;    //设置需求电流后涓流充电不响应
	uint8_t cp_err_relay_flag;    //cp故障立马断开继电器，为了互操考虑
    
    uint16_t charging_duration;             // 充电时长
    uint32_t charging_amount;               // 充电金额
    uint16_t charging_energy;               // 充电电量 (单位：kWh)
    uint8_t  stop_on_disconnect;            // 断连停充 (布尔标志)
    uint16_t network_loss_timeout;          // 断网停充超时时间 (单位：分钟)
    uint8_t  start_method;                  // 启动方式 (枚举类型更佳)
    uint16_t delay_start;                   // 延迟启动时间 (单位：分钟)
    uint8_t timer_mode;                     // 定时生效时间

	uint32_t pow_start_time;   //功率起始时间
	uint32_t pow_end_time;     //功率结束时间
    uint16_t default_demand_cur;        //默认平台需求电流
	uint32_t default_demand_pow;        //默认平台需求功率
    uint8_t default_power_flag;         //默认平台需求功率标志

    uint8_t result_flag;                //鉴权标志
    uint8_t card_data_flag;             //刷卡标志
    uint8_t blue_flag;                  //蓝牙启动标志
    uint8_t blue_no_sense_flag;         //蓝牙无感标志
    
	uint32_t book_start_time;   //预约起始时间
	uint32_t book_end_time;     //预约结束时间
    uint8_t right_now_start;    //立即启动标志
	uint8_t book_flag; 		    //0：无预约 1：预约
    
	uint8_t is_insert;          //是否插枪
    uint8_t operate_type;       // 桩运营类型
	char qr_code[100];

    uint8_t app_real_start_flag; //创维补充协议中的定时真正启动回复标志
    uint8_t offline_start_flag;  //离线启动标志
    uint8_t charging_offline_flag;  //充电中断连标志
	
	float start_Account_balance;
	float start_ele_limit;
    uint32_t progress; //升级的灯的进度

    uint8_t net_bind_flag; //云平台绑定标志
    uint8_t net_bind_state; //云平台绑定状态 1：绑定 2：未绑定

    uint8_t mastercard_flag; // 万能卡标志
    uint8_t pnp_mode_send_flag; // 刷卡切换即插即充发送标志 
    uint8_t temp_err_flag_board;      //板载温度故障标志
    uint8_t temp_err_flag_gun;        //枪线温度故障标志

    uint8_t check_the_time;     //对时标志
    uint8_t first_heart_flag;
}ts_charge_data_info;
extern ts_charge_data_info charge_data_info;

typedef struct {
	uint8_t ble_car_connect_sta;  	//0: 未连接 1：完全连接
	uint8_t ble_car_in_gun_flag;  	//抢座插枪标志
	uint8_t ble_car_out_gun_flag; 	//抢座拔枪标志
	uint8_t ble_card_authent_flag; 	//蓝牙刷卡鉴权标志
	uint8_t key_vi[16];
}ts_ble_data_info;
extern ts_ble_data_info ble_data_info;

typedef struct {
    uint8_t upgrading;                  //升级中
	uint8_t charging_with_current;      //充电中（有电流输出）	
	uint8_t charging_without_current;  	//充电中（无电流输出）
	uint8_t gun_connected_s2;           //插枪连接S2
	uint8_t gun_connected; 	            //插枪断开S2
	uint8_t card_valid;                 //刷卡有效
	uint8_t card_invalid;               //无效卡
    uint8_t is_unwritten_id;            //无桩编码
    uint8_t net_bind_success;
    uint8_t net_bind_fail;
}ts_power_state_info;
extern ts_power_state_info power_state;



/******************绑定相关存储数据********************/
typedef struct {
	uint32_t save_time;
	uint32_t save_flag;
	uint8_t vin_code[17];	//VIN码
	uint8_t mac_addr[6];    //MAC地址
	uint8_t key_len;        //密码长度
	uint8_t key_data[32];   //密码数据
}ts_car_bingding_info;
typedef struct {
	uint8_t check_code[15];		//校验码
	ts_car_bingding_info car_bingding_info[3];  //绑定信息最多为三辆车
}ts_ble_save_data;
extern ts_ble_save_data ble_save_data;
/*******************************************/
extern uint8_t leak_init_flag;
extern uint8_t pe_init_flag;

/*******************************************/
/* OTA相关 */
typedef enum{
	OTA_SUCCESS = 1 ,
	OTA_FAULT,
}E_RESULT;



#endif

