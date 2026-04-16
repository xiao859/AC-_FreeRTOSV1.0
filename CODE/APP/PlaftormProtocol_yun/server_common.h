#ifndef __SERVER_COMMON_H
#define __SERVER_COMMON_H


#include <stdint.h>
#include "driver_rtc.h"

#define SERVER_PROTOCOL_VER 0x10
//#define SW_VERSION "V4.1.60"
#define SW_VERSION "V1.0.0"

// #define INIT_RSA_KEY "GDfUObZeYT+zhjq1bG3pb4r5tLit7Mt07pbxu94KeFdFG91vcv3UJ+exG48ukKsaqMjfsmoFODMZK63yJEX/Tw=="// chaungwei
// #define INIT_RSA_KEY "jLxStYhZwnUzsGxTIlJqxVRX+suUYAioITMffPEm2pu/ywiw+2pyj51UtAYPJ9QCsFjParJ9InhGjZOcBuee3A=="// yun
#define INIT_RSA_KEY "SbRA2qZRo91sh0lkHQToh4CQCQSRugX82V7uMNhWd96+xn4hkKBVSnVU2/+2k4GJJg75dJ1Wxn6JALeFZwDGGQ=="//创维

#define SERVER_PACK_MAX_LEN                 255
#define SERVER_PACK_MIN_LEN                 8
#define SERVER_PACK_START_FLAG              0x68

#define CHARGER_SERIAL_LENGTH  7
#define TRADE_SERIAL_LENGTH    16

#define CHARGER_TYPE_DC  0
#define CHARGER_TYPE_AC  1

// 云快充V1.8.1
#define FRAME_TYPE_0X00        0x00//为空

//charger ---> server
#define FRAME_TYPE_0X01        0x01//充电桩登录认证
#define FRAME_TYPE_0X03        0x03//充电桩心跳包

#define FRAME_TYPE_0X05        0x05//计费模型验证请求
#define FRAME_TYPE_0X09        0x09//充电桩计费模型请求
#define FRAME_TYPE_0X13        0x13//上传实时监测数据
#define FRAME_TYPE_0X15        0x15//充电握手
#define FRAME_TYPE_0X17        0x17//参数配置
#define FRAME_TYPE_0X19        0x19//充电结束
#define FRAME_TYPE_0X1B        0x1B//错误报文
#define FRAME_TYPE_0X1D        0x1D//充电阶段BMS中止
#define FRAME_TYPE_0X21        0x21//充电阶段充电机中止
#define FRAME_TYPE_0X23        0x23//充电过程BMS需求、充电机输出
#define FRAME_TYPE_0X25        0x25//充电过程BMS信息
#define FRAME_TYPE_0XA5        0xA5//充电桩主动申请启动充电
#define FRAME_TYPE_0XA7        0xA7//远程启动命令回复
#define FRAME_TYPE_0X35        0x35//远程停机命令回复
#define FRAME_TYPE_0X3D        0x3D//交易记录
#define FRAME_TYPE_0X41        0x41//交易更新应答
#define FRAME_TYPE_0X43        0x43//卡数据同步应答
#define FRAME_TYPE_0X45        0x45//离线卡数据清除应答
#define FRAME_TYPE_0X47        0x47//离线卡数据查询应答
#define FRAME_TYPE_0X52        0x52//功率修改应答
#define FRAME_TYPE_0X55        0x55//对时设置应答
#define FRAME_TYPE_0X92        0x92//远程重启充电桩应答
#define FRAME_TYPE_0X94        0x94//远程升级下发应答
#define FRAME_TYPE_0X57        0x57//计费模型应答
#define FRAME_TYPE_0X59        0x59//默认最大功率下发应答

//server ---> charger
#define FRAME_TYPE_0X02        0x02//登录认证应答
#define FRAME_TYPE_0X04        0x04//心跳包应答
#define FRAME_TYPE_0X06        0x06//计费模型验证请求应答
#define FRAME_TYPE_0X0A        0x0A//充电桩计费模型请求应答
#define FRAME_TYPE_0X12        0x12//读取实时监测数据
#define FRAME_TYPE_0XA6        0xA6//运营平台确认启动充电
#define FRAME_TYPE_0XA8        0xA8//运营平台远程控制启动
#define FRAME_TYPE_0X36        0x36//运营平台远程停机
#define FRAME_TYPE_0X40        0x40//交易记录确认
#define FRAME_TYPE_0X42        0x42//远程账户余额更新
#define FRAME_TYPE_0X44        0x44//离线卡数据同步
#define FRAME_TYPE_0X46        0x46//离线卡数据清除
#define FRAME_TYPE_0X48        0x48//离线卡数据查询
#define FRAME_TYPE_0X51        0x51//功率修改
#define FRAME_TYPE_0X56        0x56//对时设置
#define FRAME_TYPE_0X58        0x58//计算模型设置
#define FRAME_TYPE_0X60        0x60//默认最大功率下发
#define FRAME_TYPE_0X91        0x91//远程重启充电桩
#define FRAME_TYPE_0X93        0x93//远程升级下发

//创维新添加的
#define FRAME_TYPE_0X0B        0x0B//设备信息配置上报        充电桩->运营平台
#define FRAME_TYPE_0X0D        0X0D//充电桩心跳包(带信号强度) 充电桩->运营平台
#define FRAME_TYPE_0X0E        0X0E//电桩系统配置            运营平台->充电桩
#define FRAME_TYPE_0X0F        0X0F//电桩系统配置回复        充电桩->运营平台
#define FRAME_TYPE_0X95        0X95//桩重置设置回复          充电桩->运营平台
#define FRAME_TYPE_0X96        0X96//桩重置设置              运营平台->充电桩
#define FRAME_TYPE_0XAA        0XAA//运营平台远程控制启机     充电桩->运营平台




#define FRAME_TYPE_0X80        0x80


typedef struct{
    uint8_t start_flag;		//起始标志 1byte
    // uint16_t len;           //数据长度 2byte
    uint8_t len;            //数据长度 1byte
    uint16_t serial;        //序列号域
	// uint8_t send_time[7];   //发送时间
    uint8_t encrypt_flag;   //加密标志
    uint8_t frame_type;     //帧类型标志
    uint8_t *data;          //消息体
    uint16_t crc;           //帧校验
}SERVER_PACK;

typedef enum {
    SHARP    = 0x00, // 尖时段
    PEAK     = 0x01, // 峰时段
    SHOULDER = 0x03, // 平时段
    OFF_PEAK = 0x04, // 谷时段
}FEE_NUM;

typedef struct {
	uint32_t ele_ratio;	 //电费
	uint32_t ser_ratio;  //服务费
    uint8_t rate_type;   //费率类型
}ts_pile_ratio;

typedef struct{
    uint16_t fee_model_no;			//计费模型编号
	uint8_t ratio_num;              //费率数量
	ts_pile_ratio pile_ratio[4];   //费率服务费  
    uint8_t  loss_ratio;			//计损比例
    uint8_t fee_num[48];			//0x00：尖费率 0x01：峰费率 0x02：平费率 0x03：谷费率
}FEE_MODEL;



typedef enum {
	Y_NO_ERR = 0X0000,   			//无故障
	Y_VOL_OUT_ERR    = 0x02DE,    //过压
	Y_CUR_OUT_ERR    = 0x0303,    //过流故障
	Y_AC_RELAY_ERR   = 0x02C8,    //粘连故障
	Y_PE_ERR         = 0x031F,    //地线断开故障
	Y_STOP_ERR       = 0x02C3,    //急停故障
	Y_TEMP_ERR       = 0x02C9,    //温度故障
	Y_CP_ERR         = 0x0324,    //CP故障
	Y_AC_PROTEC_ERR  = 0x031E,    //漏电保护
	Y_DIOE_ERR       = 0x0322,    //二极管故障
}ERR_CODE;

typedef struct{
	uint8_t rsa_key[88];                            //秘钥
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t charger_type;							//桩类型,0--DC,1--AC
    uint8_t gun_num;								//充电枪个数
    uint8_t protocol_ver[3];						//协议版本
    // uint8_t protocol_ver;						//协议版本
    uint8_t software_ver[8];						//程序版本
    uint8_t net_conn_type;							//网络链接类型,0：SIM卡,1:LAN,2：WAN,03:others,04:WIFI,05:蓝牙
    uint8_t sim[10];								//SIM卡
    uint8_t tele_factory;							//0x00,移动,02:电信,03:联通,04:其他
	uint8_t Token[7];
	// uint8_t phone_num[11];                          //手机号码
	// uint8_t supp_gprs_type;                         //支持网络制式
	// uint8_t curr_gprs_type;                         //当前网络制式
	// uint8_t longitude[4];                           //经度
	// uint8_t latitude[4];                            //纬度
}__attribute__ ((packed)) PACK_DATA_0X01;			//0x01 充电桩登陆认证

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t result;									//登陆结果
}__attribute__ ((packed)) PACK_DATA_0X02;			//0x02 充电桩登陆认证应答;

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t gun_index;								//枪号
    uint8_t gun_status;								//枪状态,0:正常,1:异常
}__attribute__ ((packed)) PACK_DATA_0X03;			//0x03 

/* 相较于0x03添加信号强度、网络流量 */
typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t gun_index;								//枪号
    uint8_t gun_status;								//枪状态,0:正常,1:异常
    uint8_t signal_strength;                        //信号强度 单位百分之
    uint32_t net_traffic;                       //网络流量 单位：KB
}__attribute__ ((packed)) PACK_DATA_0X0D;			//0x0D 

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t gun_index;								//枪号
    uint8_t ack;									//0
}__attribute__ ((packed)) PACK_DATA_0X04;			//0x04

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint16_t fee_model_no;							//计费模型编号
}__attribute__ ((packed)) PACK_DATA_0X05;			//05 计费模型验证请求

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint16_t fee_model_no;							//计费模型编号
    uint8_t result;									//0x00 桩计费模型与平台一致,0x01 桩计费模型与平台不一致
}__attribute__ ((packed)) PACK_DATA_0X06;			//06 计费模型验证请求

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
}__attribute__ ((packed)) PACK_DATA_0X09;			//0x09 计费模型请求

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
	uint8_t *model;
//    FEE_MODEL model;
}__attribute__ ((packed)) PACK_DATA_0X0A;			//0x0A

typedef struct{
    uint8_t trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t gun_index;		//枪编号
    uint8_t status;			//状态
    uint8_t gun_back;		//枪是否归位
    uint8_t gun_is_insert;	//是否插枪
    uint16_t out_voltage;	//输出电压,小数点后一位,待机置0
    uint16_t out_current;	//输出电流,小数点后一位,待机置0
    uint8_t gun_line_temp;	//枪线温度
    uint8_t gun_line_num[8];//枪线编码
    uint8_t soc;			//待机置零；交流桩置零
    uint8_t battery_temp;	//电池组最高温度.整形，偏移量-50 oC；待机置零；交流桩置零
    uint16_t charge_time;	//累计充电时间
    uint16_t remain_time;	//剩余时间
    uint32_t charge_energy;	//充电度数
    uint32_t loss_energy;	//计损充电度数
    uint32_t charge_money;	//已充金额
    uint16_t hard_fault;	//硬件故障
	// uint8_t pile_temp;      //桩体温度
	// uint8_t smoke_sta;      //烟感状态
	// uint8_t meter_value[5]; //电表示值
}__attribute__ ((packed)) PACK_DATA_0X13;	//0x13

typedef struct{
    uint8_t trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t gun_index;			//枪编号
    uint8_t bms_soc;			//
    uint16_t bms_vol_low;		//
    uint16_t bms_vol_high;  	//
    uint8_t bms_temp_low;		//
    uint8_t bms_temp_high;  	//
    uint16_t charge_time;		//电桩累计充电时间
    uint16_t out_energy;		//电桩输出能量
    uint32_t charger_motor_no;	//充电桩电机编号
}__attribute__ ((packed)) PACK_DATA_0X19;	//0x19

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t gun_index;		//枪编号
    uint8_t start_mode;		//启动方式,0x01刷卡启动,0x02,账号启动,0x03,VIN码启动,
    uint8_t password_flag;	//是否需要密码
    uint8_t card_no[8];		//账号或物理卡号
    uint8_t password[16];	//对用户输入的密码进行16位MD5加密,小写上传
    uint8_t vin[17];		//VIN码,非VIN码方式为0
}__attribute__ ((packed)) PACK_DATA_0XA5;	//0XA5	充电桩主动申请启动充电


typedef struct{
    uint8_t trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t gun_index;			//枪编号
    uint8_t logic_card_no[8];	//逻辑卡号
    uint32_t remain_money;		//账户余额
    uint16_t max_power;         //最大功率
    uint8_t result;				//鉴权成功标志,0失败,1成功
    uint8_t err_code;			//失败原因,0x01账户不存在,0x02账户冻结,0x03余额不足,0x04未结账记录,0x05桩停用
								//0x06账户不能在此桩充电,0x07密码错误,0x08电站电容不足,0x09VIN码不存在,
								//0x0A该桩存在未结账记录,0x0B该桩不支持刷卡
}__attribute__ ((packed)) PACK_DATA_0XA6;	//0xA6	运营平台确定启动充电

// typedef struct{
//     uint8_t trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
//     uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
//     uint8_t gun_index;		//枪编号
//     uint8_t result;			//启动结果
//     uint8_t err_code;		//失败原因
// }__attribute__ ((packed)) PACK_DATA_0xA7;	//0xA7	远程启动充电命令回复

typedef struct{
    uint8_t trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t gun_index;			//枪编号
    uint8_t logic_cardid[8];	//逻辑卡号
    uint8_t phy_cardid[8];		//物理卡号
    uint32_t remain_money;		//账户余额,0.01元
}__attribute__ ((packed)) PACK_DATA_0X34;	//0x34


typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t gun_index;	//枪编号
    uint8_t reseut;		//停止结果,0x00失败 0x01成功
    uint8_t err_code;	//失败原因,0x0无
}__attribute__ ((packed)) PACK_DATA_0X35;	//0x35

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];//桩编号
    uint8_t gun_index;//枪编号
}__attribute__ ((packed)) PACK_DATA_0X36;	//0x36


typedef struct {
	uint32_t rate_cell_price;  //时段单价
	uint32_t rate_ele;         //时段电量
	uint32_t loss_ele;         //计损电量
	uint32_t rate_price;       //金额
}ts_peroid_rate_data;

typedef struct {
	uint32_t rate_cell_price;  //时段单价
	uint32_t rate_ele;         //时段电量
	uint32_t loss_ele;         //计损电量
	uint32_t rate_price;       //金额
}ts_temp_rate_data;


typedef struct{
    uint8_t trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t gun_index;			//枪编号
    uint8_t start_time[7];		//开始时间
    uint8_t end_time[7];		//结束时间
	uint8_t meter_num[6];       //电表表号
	uint8_t meter_key[34];      //电表密文
	uint8_t meter_protol[2];    //电表协议版本号
	uint8_t key_type;           //加密方式
    ts_peroid_rate_data peroid_rate_data[4]; //尖峰平谷
	uint8_t meter_start_value[5];     //电表总起始值
	uint8_t meter_end_value[5];       //电表总终止值
	uint32_t total_energy;		//总电量
    uint32_t loss_total_energy;	//计损总电量
	uint32_t consumption;		//消费金额
	uint8_t vin[17];            //电动汽车VIN码
    uint8_t trade_flag;			//交易标识
    uint8_t trade_data[7];		//交易日期
	uint8_t stop_reason;		//停止原因
	uint8_t phy_cardid[8];		//物理卡
	
	
	uint32_t period_ele[48];
	
	uint16_t write_flag;
}PACK_DATA_0X3D;//0x3D		//交易记录

typedef struct{
    uint8_t trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
    uint8_t result;									//0x00上传成功，0x01非法账单
}__attribute__ ((packed)) PACK_DATA_0X40;			//交易记录确认

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t phy_cardid[8];							//物理卡号
    uint8_t result;									//0:修改成功,1:设备编码错误,2:卡号错误
}__attribute__ ((packed)) PACK_DATA_0X41;			//余额更新应答

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t gun_index;								//枪编号
    uint8_t phy_cardid[8];							//物理卡号
    uint32_t remain_money;							//修复后的余额
}__attribute__ ((packed)) PACK_DATA_0X42;			//余额更新

typedef struct{
    uint8_t trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t gun_index;		//枪编号
}__attribute__ ((packed)) PACK_DATA_0X4D;	//0x4D

typedef struct{
    uint8_t trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
	uint8_t gun_index;								//枪编号
    uint8_t result;                                 //设置结果 0x00成功  0x01失败
	uint8_t err_code;	                            //失败原因,0x0无 0x01无交易记录 0x02交易记录正在充电中
}__attribute__ ((packed)) PACK_DATA_0X4C;			//0x91	二维码设置应答

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
	uint8_t gun_index;								//枪编号
	uint16_t pow_max;                               //最大允许功率
	uint8_t cmd_prio;                               //指令优先级
	uint16_t limit_time;                            //限制时间
}__attribute__ ((packed)) PACK_DATA_0X52;           //功率修改

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
	uint8_t gun_index;								//枪编号
	uint8_t result;                                 //设置结果 0x00失败  0x01成功
}__attribute__ ((packed)) PACK_DATA_0X51;           //功率修改应答


typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t current_time[7];						//当前时间
}__attribute__ ((packed)) PACK_DATA_0X55;           //对时设置应答

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t current_time[7];                        //当前时间
}__attribute__ ((packed)) PACK_DATA_0X56;           //对时设置

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t result;									//设置结果
}__attribute__ ((packed)) PACK_DATA_0X57;			//0x57	计费模型应答

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
	uint8_t *model;
//    FEE_MODEL model;
}__attribute__ ((packed)) PACK_DATA_0X58;			//0x58	计费模型设置

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
	uint8_t gun_index;								//枪编号
    uint8_t result;                                 //设置结果 0x00失败  0x01成功
}__attribute__ ((packed)) PACK_DATA_0X59;			//0x59	默认最大功率下发应答

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t gun_index;								//枪编号
    uint16_t pow_max;                               //默认最大功率
    uint8_t start_time[7];		                    //开始时间
    uint8_t end_time[7];		                    //结束时间
}__attribute__ ((packed)) PACK_DATA_0X60;			//0x60	默认最大功率下发

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t ctrl;
}__attribute__ ((packed)) PACK_DATA_0X92;			//0x92	远程重启

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t result;
}__attribute__ ((packed)) PACK_DATA_0X91;			//0x91	远程重启应答

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
	uint8_t gun_index;								//枪编号
	uint8_t qr_type;                                //二维码码制
	uint8_t qr_len;                                 //二维码长度
	uint8_t qr_data[150];                           //二维码数据
}__attribute__ ((packed)) PACK_DATA_0X5B;			//0x5B	二维码设置

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
	uint8_t gun_index;								//枪编号
    uint8_t result;                                 //设置结果 0x00失败  0x01成功
}__attribute__ ((packed)) PACK_DATA_0X5A;			//0x91	二维码设置应答

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
	uint8_t pile_type;                              //桩型号
	uint16_t pile_pow;                              //桩功率
	char ftp_addr[16];                              //服务器地址
	uint16_t ftp_port;                              //服务器端口号
	char username[16];                              //用户名
	char passwd[16];                                //密码
	char file_path[32];                             //文件路径
	uint8_t ctrl_type;                              //执行控制
	uint8_t timeout;                                //超时时间
}__attribute__ ((packed)) PACK_DATA_0X94;			//0x94	远程升级

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t result;                                 //设置结果 0x00失败  0x01编号错误 2程序与桩型号不符 3下载更新文件超时
}__attribute__ ((packed)) PACK_DATA_0X93;			//0x91	远程更新设置应答

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t gun_index;								//枪编号
	uint8_t fault_type;                             //故障类型
	uint16_t fault_code;                            //故障编码
	uint8_t fault_time[7];                          //故障发送时间
}__attribute__ ((packed)) PACK_DATA_0X50;			//0x50	设备故障上送

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t gun_index;								//枪编号
	uint8_t ack_flag;                               //确认接收标记 0x00上传成功， 0x01非法故障
}__attribute__ ((packed)) PACK_DATA_0X49;			//0x50	设备故障上送回复确认

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t gun_index;								//枪编号
	uint8_t fault_type;                             //故障类型
	uint16_t fault_code;                            //故障编码
	uint8_t fault_time[7];                          //故障复位时间
}__attribute__ ((packed)) PACK_DATA_0X4B;			//0x4B	设备故障上送

typedef struct{
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编码
    uint8_t gun_index;								//枪编号
	uint8_t ack_flag;                               //确认接收标记 0x00上传成功， 0x01非法故障
}__attribute__ ((packed)) PACK_DATA_0X4A;			//0x50	设备故障上送回复确认



//启动命令
typedef struct{
    uint8_t trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t gun_index;		//枪编号
    uint8_t result;			//启动结果
    uint8_t err_code;		//失败原因
}__attribute__ ((packed)) PACK_DATA_0XA7;	//0xA7	远程启动充电命令回复

typedef struct{
    uint8_t trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t gun_index;			//枪编号
    uint8_t logic_cardid[8];	//逻辑卡号
    uint8_t phy_cardid[8];		//物理卡号
    uint32_t remain_money;		//账户余额,0.01元
	uint16_t max_power;         //最大功率
	// uint8_t soc_limit;          //SOC限制
	// uint32_t ch_ele_limit;      //充电电量限制
}__attribute__ ((packed)) PACK_DATA_0XA8;	//0xA8

typedef struct{
    uint8_t  trade_serial[TRADE_SERIAL_LENGTH];		//交易流水号
    uint8_t  charger_serial[CHARGER_SERIAL_LENGTH];	//桩编号
    uint8_t  gun_index;			//枪编号
    uint8_t  logic_cardid[8];	//逻辑卡号
    uint8_t  phy_cardid[8];		//物理卡号
    float remain_money;		//账户余额,0.01元
	uint16_t max_power;         //最大功率
    uint16_t charging_duration;             // 充电时长
    uint32_t charging_amount;               // 充电金额
    uint16_t charging_energy;               // 充电电量 (单位：kWh)
    uint8_t  stop_on_disconnect;            // 断连停充 (布尔标志)
    uint16_t network_loss_timeout;          // 断网停充超时时间 (单位：分钟)
    uint8_t  start_method;                  // 启动方式 (枚举类型更佳)
    uint16_t delay_start;                   // 延迟启动时间 (单位：分钟)
    uint8_t  start_time[7];                 // 定时开始时间
    uint8_t  end_time[7];                   // 定时结束时间 
    uint8_t  reserved[4];                   // 预留 (数组形式更通用)
}__attribute__ ((packed)) PACK_DATA_0XAA;	//0xAA

typedef struct {
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];          // 桩编码，BCD码，不足7位补0
    uint8_t gun_index;                  // 枪号，BCD码，0表示所有枪
    uint8_t operate_type;               // 桩运营类型，BIN码
    uint16_t power;                     // 电桩功率，单位0.1KW，BIN码
    uint8_t module_type;                // 4G模组类型，BIN码
    uint16_t support_start_methods;     // 桩支持的启动能力，BIN码，位表示
    uint16_t current_start_methods;     // 当前使用的启动方式，BIN码
    uint16_t support_detect_methods;    // 硬件支持的检测能力，BIN码
    uint16_t current_detect_methods;    // 当前使用的检测方式，BIN码
    uint8_t support_modules;            // 硬件功能模块支持方式，BIN码
    uint8_t current_modules;            // 当前使用的硬件模块，BIN码
    uint8_t restart_triggers;           // 异常触发是否需要重启，BIN码
    uint8_t connect_type;               // 连接方式，BIN码
    uint8_t max_current;                // 最大电流设置，单位1A，BIN码
    uint8_t compat_start_mode;          // 兼容启动方式，BIN码
    uint16_t delay_start_time;          // 延迟启动时间，单位分钟，BIN码
    uint8_t timer_mode;                 // 定时生效方式，BIN码
    uint8_t timer_start[7];               // 定时开始时间，CP56Time2a格式
    uint8_t timer_end[7];                 // 定时结束时间，CP56Time2a格式
    uint8_t stop_on_disconnect;         // 断网停充功能开启，BIN码
    uint16_t network_loss_timeout;      // 断网超时时间，单位分钟，BIN码
    uint8_t relay_stop_temp;            // 继电器停充温度，单位度，BIN码
    uint8_t relay_half_power_temp;      // 继电器降半功率温度，单位度，BIN码
    uint8_t relay_full_power_temp;      // 继电器恢复全功率温度，单位度，BIN码
    uint8_t gun_stop_temp;              // 枪头停充温度，单位度，BIN码
    uint8_t gun_half_power_temp;        // 枪头降半功率温度，单位度，BIN码
    uint8_t gun_full_power_temp;        // 枪头恢复全功率温度，单位度，BIN码
    uint8_t gun_cutoff_temp;            // 枪头温升截止温度，单位度，BIN码
    uint8_t cp_positive_range;          // CP正电压范围，单位0.1V，BIN码
    uint8_t cp_negative_range;          // CP负压范围，单位0.1V，BIN码
    uint8_t bluetooth_use_pwd;          // 蓝牙是否使用密码，BIN码
    uint8_t bind_card_count;            // 绑定卡数量，BIN码
    uint8_t vin_count;                  // VIN码数量，BIN码
    uint8_t card_len;                   // 卡号长度，BIN码
    uint8_t card1[8];                   // 卡号1，BIN码
    // uint8_t card2[8];                   // 卡号2，BIN码
    // uint8_t card3[8];                   // 卡号3，BIN码
    // uint8_t card4[8];                   // 卡号4，BIN码
    // uint8_t vin1[17];                   // VIN码1，ASCII码
    // uint8_t vin2[17];                   // VIN码2，ASCII码
} __attribute__((packed)) PACK_DATA_0X0B; //设备信息配置上报（充电桩 → 运营平台）

typedef struct {
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];          // 桩编码，BCD码
    uint8_t gun_index;                  // 枪号，BIN码，0表示所有枪
    uint8_t operate_type;               // 桩运营类型，BIN码
    uint16_t start_methods;             // 桩使用的启动方式，BIN码
    uint16_t detect_methods;            // 硬件使用的检测方式，BIN码
    uint8_t module_setting;             // 硬件功能模块设置，BIN码
    uint8_t restart_triggers;           // 异常触发是否需要重启，BIN码
    uint8_t connect_type;               // 连接方式，BIN码
    uint8_t max_current;                // 最大电流设置，BIN码
    uint8_t compat_start_mode;          // 兼容启动方式，BIN码
    uint16_t delay_start_time;          // 延迟启动时间，BIN码
    uint8_t timer_mode;                 // 定时生效方式，BIN码
    uint8_t timer_start[7];             // 定时开始时间，CP56Time2a格式
    uint8_t timer_end[7];               // 定时结束时间，CP56Time2a格式
    uint8_t relay_stop_temp;            // 继电器停充温度，BIN码
    uint8_t relay_half_power_temp;      // 继电器降半功率温度，BIN码
    uint8_t relay_full_power_temp;      // 继电器恢复全功率温度，BIN码
    uint8_t gun_stop_temp;              // 枪头停充温度，BIN码
    uint8_t gun_half_power_temp;        // 枪头降半功率温度，BIN码
    uint8_t gun_full_power_temp;        // 枪头恢复全功率温度，BIN码
    uint8_t gun_cutoff_temp;            // 枪头温升截止温度，BIN码
    uint8_t cp_positive_range;          // CP正电压范围，BIN码
    uint8_t cp_negative_range;          // CP负压范围，BIN码
    uint8_t bluetooth_use_pwd;          // 蓝牙是否使用密码，BIN码
    uint8_t bluetooth_reset;            // 蓝牙密码重置/清除，BIN码
    uint32_t bluetooth_pin;             // 蓝牙PIN码，BCD码
    uint8_t bind_card_count;            // 绑定卡数量，BIN码
    uint8_t vin_count;                  // VIN码数量，BIN码
    uint8_t card_len;                   // 卡号有效长度，BIN码
    uint8_t card1[8];                   // 卡号1，BIN码
    uint8_t card2[8];                   // 卡号2，BIN码
    uint8_t card3[8];                   // 卡号3，BIN码
    uint8_t card4[8];                   // 卡号4，BIN码
    uint8_t vin1[17];                   // VIN码1，ASCII码
    uint8_t vin2[17];                   // VIN码2，ASCII码
    // ... 可根据需要继续扩展 VIN3, VIN4 等
} __attribute__((packed)) PACK_DATA_0X0E; //0x0E — 电桩系统配置（运营平台 → 充电桩）

typedef struct {
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];  // 桩编码，BCD码
    uint8_t gun_index;          // 枪号，BIN码
    uint8_t set_status;         // 设置状态，0x00失败，0x01成功
} __attribute__((packed)) PACK_DATA_0X0F; //电桩系统配置回复（充电桩 → 运营平台）

typedef struct {
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];  // 桩编码，BCD码
    uint8_t set_status;         // 设置状态，0x00失败，0x01成功
} __attribute__((packed)) PACK_DATA_0X95; //桩重置设置回复（充电桩 → 运营平台）

typedef struct {
    uint8_t charger_serial[CHARGER_SERIAL_LENGTH];  // 桩编码，BCD码
    uint8_t reset_type;         // 重置类型，BIN码，位表示
} __attribute__((packed)) PACK_DATA_0X96; //桩重置设置（运营平台 → 充电桩）

#pragma pack(1)
typedef volatile union
{
    uint64_t time;			// 低7字节是七个八位位组二进制时间	
    struct
    {
        uint16_t msec;
        uint8_t min		: 6;
        uint8_t res1	: 1;
        uint8_t iv 		: 1;
        uint8_t hour 	: 5;
        uint8_t res2 	: 2;
        uint8_t su 		: 1;
        uint8_t mday 	: 5;
        uint8_t wday 	: 3;
        uint8_t month   : 4;
        uint8_t res3 	: 4;
        uint8_t year 	: 7;
        uint8_t res4 	: 1;
    }Compts;
}st_cp56time2a;
#pragma pack()

/* 应用功能处理 */
typedef enum
{
	YUN_DATA_INIT = 0,
	YUN_LOGIC_AUTHEN = 1,	 //充电桩登录认证
}YUN_STAGE_TYPE_STEP;


typedef struct {
	uint8_t start_event_send_flag;	//启动事件发送标志
	uint8_t charge_event_send_flag; //充电事件发送标志
	uint8_t stop_event_send_flag;   //停止事件发生发送标志
	uint8_t order_record_send_flag; //订单记录发送标志
	uint8_t para_set_ack_flag;      //参数设置应答标志
	
    uint8_t add_order_record_send_flag; //补单
	
	uint8_t ctrl_cmd_ack;           //控制命令应答
	uint8_t ctrl_cmd_ack_res;       //控制命令应答结果
	uint8_t ctrl_cmd_ack_uuid[6];
}ts_yun_cmd_ctrl;
extern ts_yun_cmd_ctrl yun_cmd_ctrl;

void reset_heart_beat_cnt(void);
void increase_heart_beat_cnt(void);
uint32_t get_heart_beat_cnt(void);

bool is_all_zero(uint8_t arr[], size_t size);


void set_charger_serial(uint8_t *serial);

	
extern void set_trade_serial(uint8_t idx,uint8_t *serial);
extern void load_trade_serial(uint8_t idx,uint8_t *serial);
extern void build_offline_trade_serial(uint8_t idx);
extern void load_charger_serial(uint8_t *serial);
uint8_t is_my_charger_serial(uint8_t *serial);
uint8_t unpack_server_data(uint8_t *buf,uint16_t len,SERVER_PACK *pack);
extern void pack_and_send_server_data(uint8_t type,uint8_t encrypt,uint16_t serial,uint8_t *pdata,uint16_t len);
void get_cp56time_from_datetime(uint8_t *buff, uint8_t *datetime);
void datatime_to_cp56time2a(uint8_t *buff, ts_rtc_time *time);
void cp56time2a_to_datatime(uint8_t *buff, ts_rtc_time *rtc_time);
void update_current_fee_model(uint8_t *data);
void load_fee_model(void);
void copy_fee_model_to_meter(void);
FEE_MODEL *get_setting_fee_model(void);

void app_yun_function_send_message(void);
void reset_send_step_flag(void);
void app_yun_function_recv_message(SERVER_PACK *pack);
void init_aes_cbc_key(void);
void decrypt_data(SERVER_PACK *pack, uint8_t *data, uint16_t *len);

uint16_t calc_crc16(uint8_t * pData, uint16_t len);

void start_event_init_data(void);
void charge_event_current_data(void);
void stop_event_init_data(void);

void start_methods(void);
void reset_start_flag(void);
void init_pack_send_mutex(void);



#endif
