#ifndef __BLUE_COMMON_H
#define __BLUE_COMMON_H

#include <stdint.h>
#include "driver_rtc.h"

#define MAX_BT_PACKE_LEN 1024 
#define TRANSACT_LEN 16

// //位操作
#define SetBit(adata, offset)        ((adata) |= 1U << (offset))      // 置位
#define ResetBit(adata, offset)      ((adata) &= ~(1U << (offset)))   // 复位
#define GetBit(adata, offset)        (((adata) >> (offset)) & 0x01)   // 获取位

/* opcode命令定义  */
/* 连接与绑定类命令 */
#define SK_INVALID_BT_OPCODE     0x00  // 无效opcode
#define SK_BT_CONNECT_CMD        0x01  // 设备连接
#define SK_BT_ENC_REQUEST_CMD    0x02  // 密钥请求
#define SK_BT_ENC_TEST_CMD       0x03  // 加密测试
#define SK_BT_DEC_VERIFY_CMD     0x04  // 加密校验
#define SK_BT_TOREX_VERIFY_CMD   0x05  // 设备token校验
#define SK_BT_DEV_BAND_CMD       0x06  // 设备绑定与解绑
#define SK_BT_PERMISSION_CMD     0x07  // 通信权限控制/回复

/* 读取类命令 */
#define SK_BT_GET_DEV_INFO       0x10  // 获取设备信息
#define SK_BT_GET_NETROB_INFO    0x11  // 获取网络信息
#define SK_BT_GET_WORK_INFO      0x13  // 获取工作的信息（电压、电流、充电状态等）
#define SK_BT_GET_TIME_INFO      0x14  // 获取设备的当前时间
#define SK_BT_GET_BILL_INFO      0x15  // 获取设备当前的费率信息
#define SK_BT_GET_TRAIDE_INFO    0x16  // 查询订单信息
#define SK_BT_GET_SYS_SETTING    0x19  // 获取充电桩系统配置

/* 设置类命令 */
#define SK_BT_CLNETWORK          0x40  // 网络设置与切换网络
#define SK_BT_SET_TOP_INFO       0x41  // 增加或者切换TCP协议
#define SK_BT_SET_TIME_INFO      0x42  // 时间设置
#define SK_BT_SET_BILL_INFO      0x43  // 费率修改与设置
#define SK_BT_SET_CHAR_CMD       0x44  // 充电相关命令
#define SK_BT_SET_TRAIDE_INFO    0x45  // 订单设置
#define SK_BT_SETS_SETTING       0x48  // 设置充电桩系统配置
#define SK_BT_DEV_REST           0x49  // 恢复出厂设置

// 面板 LED 灯状态和错误码表格定义
#define NO_FAULT                 0x0000  // 无故障
#define EMERGENCY_STOP           0xE001  // 急停开关触发
#define LEAKAGE                  0xE002  // 漏电
#define OUTPUT_SHORT             0xE003  // 输出短路
#define OVER_TEMPERATURE         0xE004  // 过温
#define OVER_CURRENT             0xE005  // 过流
#define METER_CHIP_FAULT         0xE006  // 计量芯片故障
#define G_MODULE_FAULT           0xE007  // 4G 模块故障
#define GROUNDING_ABNORMAL       0xE011  // 接地异常
#define LOW_VOLTAGE              0xE012  // 电压偏低
#define HIGH_VOLTAGE             0xE013  // 电压过高
#define RELAY_STICK              0xE014  // 继电器粘连
#define RELAY_NO_SUCK            0xE015  // 继电器无法吸合
#define NO_DIODE                 0xE016  // 无二极管
#define CP_SHORT                 0xE017  // CP 短路
#define CP_VOLTAGE_ABNORMAL      0xE018  // CP 电压异常
#define AC_FREQUENCY_ABNORMAL    0xE01A  // 交流频率异常
#define NETWORK_DISCONNECT       0xE019  // 网络断连


/************** 蓝牙模块帧结构 **************/
/* 指令帧结构 */
typedef struct {
    uint8_t start_code[2];  // 固定值 {0x01, 0xFC}
    uint8_t cmd_id;         // 指令ID（1字节）
    uint8_t param_len;      // 参数长度（1字节）
    uint8_t *params;        // 可变长度参数
}__attribute__((packed)) CommandFrame;

/* 响应帧结构 */
typedef struct {
    uint8_t start_code[2];  // 固定值 {0x04, 0xFC}
    uint8_t cmd_id;         // 指令ID（1字节）
    uint8_t param_len;      // 状态+数据的长度（1字节）
    uint8_t status;         // 执行状态（1字节）
    uint8_t *data;          // 可变长度响应数据
}__attribute__((packed)) ResponseFrame;

/* 蓝牙数据包结构 */
typedef struct sk_bt_packet_s{
    uint16_t        tag;                    //帧头,固定值 0x55AA
    uint8_t         opcode;                 //命令 0x00~0xFF
    uint8_t         enc_flag;               //加密标志 0:不加密,1:AES_CBC_128,2:AES_CBC_256
    uint16_t        payload_len;            //数据长度 0x0000
    uint8_t         buf[MAX_BT_PACKE_LEN];  //数据
    uint8_t         chekcsum;               //校验(CRC)从帧头开始按字节异或 :帧头 ^ 版本^ 通信模型^ 通信计数^ 数据长度 ^ 数据
}__attribute__((packed)) sk_bt_packet_t;

/************** 连接与绑定类命令 **************/

/* 加密类型枚举 */
typedef enum sk_enc_type_e {
    SK_NO_ENC = 0,      // 不加密
    SK_AES_128 = 1<<0,  // AES-128加密
    SK_AES_256 = 1<<1,  // AES-256加密
} sk_enc_type_t;

/* 密钥生成规则枚举 */
typedef enum sk_bt_key_type_e {
    SK_BT_ENC_DEFAULT = 0,  // 预置默认密钥
    SK_BT_ENC_ODD = 1,      // 奇数位替换
    SK_BT_ENC_EVEN = 2,     // 偶数位替换
} sk_bt_key_type_t;

/************** 网络通信 **************/

/* 网络类型枚举 */
typedef enum sk_bt_net_type_e {
    SK_BT_NET_4G = (1 << 1),        // 4G网络
    SK_BT_NET_WIFI = (1 << 2),      // WiFi网络
    SK_BT_NET_CABLE_NET = (1 << 3), // 有线网络
} sk_bt_net_type_t;

/* 网络命令枚举 */
typedef enum sk_network_cmd_e {
    SK_NETWORK_INVALID_CMD     = 0,  // 无效命令
    SK_NETWORK_ADD_CMD         = 0x01,  // 仅支持添加WiFi信息
    SK_NETWORK_CH_CMD          = 0x02,  // 更改网络类型或切换WiFi
    SK_NETWORK_DEL_CMD         = 0x03,  // 仅支持删除WiFi配置
    SK_NETWORK_CONNECT_CMD     = 0x04,  // 连接4G或WiFi网络
    SK_NETWORK_DISCONNECT_CMD  = 0x05,  // 断开4G或WiFi连接
    SK_NETWORK_SET_IP_DNS_CMD  = 0x06   // 设置WiFi/有线网络的IP、网关和DNS地址
} sk_network_cmd_t;

/************** 充电控制 **************/

/* 启动方式 */
typedef enum sk_charge_pile_start_mode_e {
    SK_CH_PILE_INVALID_START = 0,    // 无效启动
    SK_CH_PILE_START_BY_CARD = 1,    // 刷卡启动
    SK_CH_PILE_START_BY_ACCOUNT = 2, // 账号启动
    SK_CH_PILE_START_BY_VIN = 3,     // VIN码启动
    SK_CH_PILE_START_BY_BLE = 4,     // 蓝牙PIN启动
    SK_CH_PILE_START_BY_APP = 5,     // APP启动
    SK_CH_PILE_START_BY_INPUT = 6,   // 即插即充
    SK_CH_PILE_START_BY_CMD = 7,     // 命令启动
    SK_CH_PILE_START_BY_BT_CMD = 8,  // 蓝牙命令启动
    SK_CH_PILE_START_BY_IBEACON = 9  // iBeacon启动
} sk_charge_pile_start_mode_t;

/* 蓝牙充电设置类型枚举 */
typedef enum sk_bt_set_charge_type_e {
    SK_BT_CHARGE_STOP            = 0,  // 停止充电
    SK_BT_TEST_CHARGE_START      = 1,  // 测试充电启动
    SK_BT_CARD_CHARGE_START      = 2,  // 刷卡启动充电
    SK_BT_ACCOUNT_CHARGE_START   = 3,  // 账户启动充电
    SK_BT_VIN_CHARGE_START       = 4,  // VIN码启动充电
    SK_BT_BLE_CHARGE_START       = 5,  // BLE自动连接启动充电
    SK_BT_BT_CMD_CHARGE_START    = 6   // 蓝牙命令手动启动充电
} sk_bt_set_charge_type_t;

/* 充电扩展数据结构体 */
typedef struct sk_ch_extern_s {
    uint8_t need_psd;   // 是否需要密码
    uint8_t card_no[8]; // 卡号或账号
    uint8_t psd[16];    // 密码
    uint8_t vin[17];    // VIN码
}__attribute__((packed)) sk_ch_extern_t;

/* 手动充电启动参数结构体 */
typedef struct sk_charge_manu_start_s {
    uint8_t  set_cmd;            // 充电设置命令类型 (sk_bt_set_charge_type_t)
    uint8_t  gun_no;             // 枪号为 0 时,stop 可以停止全部
    uint32_t account_balance;    // 账户余额
    uint16_t allow_max_pwr;      // 本次充电当前允许的最大功率
    uint16_t charge_time;        // 指定本次充电时间长度,单位分钟
    uint32_t account;            // 指定本次充电的金额
    uint16_t consum;             // 指定本次充电的电量,单位 KW/H(度)
    uint8_t  start_type;         // 0 正常模式,1 兼容模式
    uint16_t delay_start_time;   // 延时启动时间 单位分钟
    uint8_t  start_time[7];      // 定时启动时间若无则为 0
    uint8_t  stop_time[7];       // 定时结束时间若无则为 0
    uint32_t rever;              // 保留
    sk_ch_extern_t externn;       // 扩展数据(当设置类型为:刷卡、账号启动和 VIN 码启动时)
}__attribute__((packed)) sk_charge_manu_start_t;

/************** 设备能力检测 **************/

/* 硬件检测能力 */
typedef enum sk_ctl_hw_check_e {
    SK_CTL_EM_STOP_CHECK_ENABLE = (1 << 0),  // 急停开关检测
    SK_CTL_CP_CHECK_ENABLE = (1 << 1),       // CP电压检测
    SK_CTL_DIODE_CHECK_ENABLE = (1 << 2),    // 二极管检测
    SK_CTL_PE_CHECK_ENABLE = (1 << 3),       // 接地检测
    SK_CTL_SHORT_CUT_CHECK_ENABLE = (1 << 4),// 输出短路检测
    SK_CTL_RELAY_STICKING_CHECK_ENABLE = (1 << 5), // 继电器粘连检测
    SK_CTL_RELAY_CTL_CHECK_ENABLE = (1 << 6),// 继电器闭合检测
    SK_CTL_TEMP_CHECK_ENABLE = (1 << 7),     // 温度检测
    SK_CTL_GUN_NEED_REINSER = (1 << 8),      // 需重新插枪检测
    SK_CTL_BL_CHECK_ENABLE = (1 << 9)        // 计量芯片检测
} sk_ctl_hw_check_t;

/* 充电能力 */
typedef enum sk_charge_pile_cap_e {
    SK_CH_PILE_SUP_BY_CARD = (1 << 0),     // 支持刷卡启动
    SK_CH_PILE_SUP_BY_ACCOUNT = (1 << 1),  // 支持账号启动
    SK_CH_PILE_SUP_BY_VIN = (1 << 2),      // 支持VIN码启动
    SK_CH_PILE_SUP_BY_BLE = (1 << 3),      // 支持蓝牙PIN启动
    SK_CH_PILE_SUP_BY_BT_CMD = (1 << 4),   // 支持蓝牙命令启动
    SK_CH_PILE_SUP_BY_APP = (1 << 5),      // 支持APP启动
    SK_CH_PILE_SUP_BY_INPUT = (1 << 6),    // 支持即插即充
    SK_CH_PILE_SUP_BY_IBEACON = (1 << 7),  // 支持iBeacon启动
    SK_CH_PILE_SUP_BY_CMD = (1 << 8),      // 支持命令启动
    SK_CH_PILE_SUP_BY_WIFI = (1 << 9)      // 支持WiFi直连启动
} sk_charge_pile_cap_t;


/* 硬件功能模块支持方式 */
typedef enum sk_hardware_module_cap_e {
    SK_HW_SUP_4G_MODULE = (1 << 0),    // 支持4G模块
    SK_HW_SUP_BLUETOOTH = (1 << 1),    // 支持蓝牙
    SK_HW_SUP_WIFI = (1 << 2),        // 支持WiFi
    SK_HW_SUP_CARD = (1 << 3)        // 支持刷卡
} sk_hardware_module_cap_t;

/* 异常触发是否需要重启的枚举类型 */
typedef enum {
    RESTART_ON_GROUND_FAULT = (1 << 0),      // 漏电触发
    RESTART_ON_STICKING = (1 << 1),         // 粘连触发
    RESTART_ON_CONTROL_FAILURE = (1 << 2),  // 控制失败触发
    RESTART_ON_VOLTAGE_ISSUE = (1 << 3),    // 过压或欠压触发
    RESTART_ON_OVERCURRENT = (1 << 4),      // 过流触发
    RESTART_ON_SHORT_CIRCUIT = (1 << 5)     // 短路触发
} sk_restart_needed_exception_t;


// 定义 CP56Time2a 时间格式的结构体
typedef struct {
    uint16_t milliseconds;   // 毫秒 (D15-D0)
    uint8_t minutes;         // 分钟 (D5-D0)
    uint8_t hours;           // 小时 (D4-D0)
    uint8_t dayOfWeek;       // 星期几 (D7)
    uint8_t dayOfMonth;      // 月份中的第几天 (D4-D0)
    uint8_t month;           // 月份 (D3-D0)
    uint8_t year;            // 年份 (D6-D0)
} sk_CP56Time2a_t;

/************** 费率管理 **************/

/* 费率信息 */
/* 注意下面的费率都是保留 5 位小数,也就是实质的数值需要除以 100000 */
typedef struct sk_charge_bill_model_s
{
    uint16_t bill_model_code;        // 计费模型编号（2字节）
    uint32_t top_bill_rate;          // 尖峰时段电费费率（4字节）
    uint32_t top_server_rate;        // 尖峰时段服务费费率（4字节）
    uint32_t peak_bill_rate;         // 高峰时段电费费率（4字节）
    uint32_t peak_server_rate;       // 高峰时段服务费费率（4字节）
    uint32_t flat_bill_rate;         // 平时段电费费率（4字节）
    uint32_t flat_server_rate;       // 平时段服务费费率（4字节）
    uint32_t valley_bill_rate;       // 低谷时段电费费率（4字节）
    uint32_t valley_server_rate;     // 低谷时段服务费费率（4字节）
    uint8_t loss_cal_ratio;          // 计损比例（1字节）
    uint8_t time_rate_num[48];       // 24小时时段费率号数组（48字节）
} __attribute__((packed)) sk_charge_bill_model_t;

/************** 订单管理 **************/

/* 蓝牙交易查询类型枚举 */
typedef enum sk_bt_trade_check_type_e {
    SK_BT_GET_BY_TRADE_ID      = 0,  // 通过交易流水号获取交易信息
    SK_BT_GET_BY_TRADE_TIME    = 1,  // 通过日期和时间获取交易信息
    SK_BT_GET_BY_DIFF_TIME     = 2,  // 通过起始时间到结束时间获取交易信息
    SK_BT_GET_BY_UN_FINISH     = 3   // 获取未完成的交易信息
}__attribute__((packed)) sk_bt_trade_check_type_t;

/* 蓝牙交易命令类型枚举 */
typedef enum sk_bt_trade_cmd_type_e {
    SK_BT_INVALID_TRADE_CMD  = 0,  // 无效交易命令
    SK_BT_UPLOAD_TRADE_CMD   = 1,  // 上传交易命令
    SK_BT_REST_TRADE_CMD     = 0x10  // 重置所有交易列表
}__attribute__((packed)) sk_bt_trade_cmd_type_t;

/* 交易头结构 */
typedef struct sk_trade_head_s {
    uint8_t trade_sn[16];  // 交易流水号(BCD)
    uint8_t pile_sn[7];    // 桩编号(BCD)
    uint8_t gun_no;        // 枪号
} __attribute__((packed)) sk_trade_head_t;

/* 交易记录结构 */
typedef struct sk_charge_trade_record_s {
    sk_trade_head_t head;       // 交易头信息
    uint8_t  start_time[7];     // 开始时间
    uint8_t  stop_time[7];      // 结束时间
    uint8_t  meter_num[6];      // 电表表号
    uint8_t  meter_cipher[34];  // 电表密文
    uint16_t meter_pro_ver;     // 电表协议版本号
    uint8_t  enc_type;          // 加密方式
    uint32_t top_price;         // 尖单价
    uint32_t top_pwr;           // 尖电量
    uint32_t loss_tip_pwr;      // 计损尖电量
    uint32_t tip_amount;        // 尖金额
    uint32_t peak_price;        // 峰单价
    uint32_t peak_pwr;          // 峰电量
    uint32_t loss_peak_pwr;     // 计损峰电量
    uint32_t peak_amount;       // 峰金额
    uint32_t flat_price;        // 平单价
    uint32_t flat_pwr;          // 平电量
    uint32_t loss_flat_pwr;     // 计损平电量
    uint32_t flat_amount;       // 平金额
    uint32_t valley_price;      // 谷单价
    uint32_t valley_pwr;        // 谷电量
    uint32_t loss_valley_pwr;   // 计损谷电量
    uint32_t valley_amount;     // 谷金额
    uint8_t  total_meter_start[5]; // 电表总起值
    uint8_t  total_meter_stop[5];  // 电表总止值
    uint32_t total_pwr;         // 总电量
    uint32_t loss_total_pwr;    // 计损总电量
    uint32_t consum_amount;     // 消费金额
    uint8_t  vin_code[17];      // 电动汽车唯一标识
    uint8_t  trade_flag;        // 交易标识
    uint8_t  trade_date[7];     // 交易日期、时间
    uint32_t stop_reason;       // 停止原因
    uint8_t  phy_card_no[8];    // 物理卡号
} __attribute__((packed)) sk_charge_trade_record_t;

/* 交易查询参数 */
typedef struct sk_bt_check_trade_info_s {
    uint8_t check_type;   // 查询类型(sk_bt_trade_check_type_t)
    uint8_t gun_no;       // 枪号(0:全部, 1:枪1, 2:枪2)
    uint8_t trade_len;    // 交易号长度(支持部分交易号，最小为最后2字节)
    uint8_t trade_sn[16]; // 交易号或UTC时间
}__attribute__((packed)) sk_bt_check_trade_info_t;

/* 交易响应结构 */
typedef struct sk_bt_trade_respone_s {
    uint8_t check_type;           // 查询类型(sk_bt_trade_check_type_t)
    uint8_t total_list;            // 总记录数
    uint8_t now_list;              // 当前返回的记录序号
    uint8_t gun_no;                // 枪号(0:全部, 1:枪1, 2:枪2)
    uint8_t trade_status;          // 交易状态
    sk_charge_trade_record_t trade; // 交易记录（当前使用的TCP列表类型ID 0-N）
}__attribute__((packed)) sk_bt_trade_respone_t;

/* 交易列表项 */
typedef struct sk_bt_trade_list_s {
    uint32_t timestamp;  // 交易时间戳
    uint8_t trade_sn[16]; // 交易流水号
}__attribute__((packed)) sk_bt_trade_list_t;

/* 交易列表响应 */
typedef struct sk_bt_trade_respone1_s {
    uint8_t check_type;            // 查询类型(sk_bt_trade_check_type_t)
    uint8_t total_list;            // 总记录数
    uint8_t now_list;              // 当前返回的记录序号
    uint8_t gun_no;                // 枪号(0:全部, 1:枪1, 2:枪2)
    sk_bt_trade_list_t list[10];   // 交易列表（当前使用的TCP列表类型ID 0-N）
}__attribute__((packed)) sk_bt_trade_respone1_t;

/* 交易设置命令 */
typedef struct sk_bt_set_trade_cmd_s {
    uint8_t set_type;      // 设置类型(sk_bt_trade_check_type_t)
    uint8_t cmd_type;      // 命令类型：0x01重新上传，0x10全部重置
    uint8_t trade_len;     // 交易号长度（支持部分交易号，最小为最后2个字节）
    uint8_t trade_sn[TRANSACT_LEN];  // 交易流水号
}__attribute__((packed)) sk_bt_set_trade_cmd_t;

/************** 设备状态与配置 **************/

/* 设备系统时间 */
typedef struct sk_utc_time_s
{
    uint16_t year;   // 年份（16位无符号整数）
    uint8_t mon;     // 月份（1-12）
    uint8_t day;     // 日期（1-31）
    uint8_t hour;    // 小时（0-23）
    uint8_t minute;  // 分钟（0-59）
    uint8_t second;  // 秒（0-59）
    uint8_t week;    // 星期（0-6，通常0=周日）
} __attribute__((packed)) sk_utc_time_t;

/* 充电电压数据结构 */
typedef struct sk_dev_vc_info_s
{
    uint16_t volt;    //support volt
    uint16_t cur;    //support current
}__attribute__((packed)) sk_dev_vc_info_t;

/* 充电设备能力结构体 */
typedef struct sk_charge_dev_cap_s
{
    uint8_t dev_type;       // 设备类型：0=7KW交流充电桩，1=直流充电桩
    uint8_t gun_num;        // 充电枪数量
    uint16_t max_pwr;       // 最大功率（单位：瓦时，如7000=7KW）
    uint16_t max_cur;       // 默认最大电流（单位：A，如32A）
    uint16_t max_volt;      // 默认最大电压（单位：V，如250V）
    uint8_t norm_num;       // 电压电流组合数量
    sk_dev_vc_info_t vc[6]; // 电压电流组合数组（最多6组）
}__attribute__((packed)) sk_charge_dev_cap_t;

/* 断连停充信息 */
typedef struct sk_charge_disconnect_info_s {
    uint8_t enable_stop;    // 是否断连停充：0=否, 1=是
    uint16_t timeout;       // 断连停充超时时间（分钟）
} __attribute__((packed)) sk_charge_disconnect_info_t;

/* 详细枪信息 */
typedef struct sk_gun_info_s {
    uint8_t status;           // 充电状态（数值对应状态枚举）
    uint8_t gun_in_home;      // 枪是否归位：0=否, 1=是
    uint8_t gun_insert;       // 是否插枪：0=否, 1=是
    uint16_t out_volt;        // 输出电压（V）
    uint16_t out_cur;         // 输出电流（A）
    uint8_t gun_tem;          // 枪线温度（0=-50℃，带-50偏移）
    uint8_t gun_sn[8];        // 枪线序列号（8字节）
    uint8_t sos;              // 待机置零标志（交流桩置零）
    uint8_t bat_maxtem;       // 电池组最高温度（℃）
    uint16_t total_char_time; // 累计充电时间（分钟）
    uint16_t remain_char_time;// 剩余充电时间（分钟）
    uint32_t char_consum;     // 充电度数（0.01kWh）
    uint32_t lost_consum;     // 计损充电度数（0.01kWh）
    uint32_t paid_amount;     // 已充金额（分）
    uint16_t hard_error;      // 硬件故障码
} __attribute__((packed)) sk_gun_info_t;

/* 枪状态信息 */
typedef struct sk_bt_gun_info_s {
    uint8_t cp_volt;        // CP电压 (0/6/9/12V)*10（实际值需除以10）
    uint8_t cc_volt;        // CC电压（暂未使用）
    uint8_t gun_re_inser;   // 枪是否重新插入：0=否, 1=是
    uint8_t start_type;     // 启动类型（对应sk_charge_pile_start_mode_t）
    uint8_t car_status;     // 车辆状态：0=断开, 1=连接
    uint16_t charge_cap;    // 支持的启动能力（位掩码）
    sk_gun_info_t gun; // 详细枪信息
}__attribute__((packed)) sk_bt_gun_info_t;

/* 设备工作信息 */
typedef struct sk_bt_dev_work_info_s {
    uint8_t check_type;                 // 检查类型（默认0）
    sk_charge_dev_cap_t cap;            // 设备能力（之前定义的支持参数）
    uint8_t pet_dct;                    // 接地状态：0=断开, 1=接通
    uint8_t temp[4];                    // 温度值（L/L1, N, L2, L3），0=-50℃（带-50偏移）
    uint8_t is_enable_re_inser;         // 结束充电后是否允许重新插枪
    uint8_t bt_status;                  // 蓝牙状态：0=断开, 1=连接
    uint16_t disp_status;               // 面板LED状态和错误码
    uint16_t hw_check_cap;              // 硬件检测功能（位掩码）
    uint16_t pile_start_cap;            // 支持的充电启动方式（位掩码）
    uint16_t reverse;                   // 保留字段
    sk_charge_disconnect_info_t disc;   // 断连停充信息
    sk_bt_gun_info_t gun[2];            // 双枪信息（索引0=枪1, 1=枪2）
}__attribute__((packed)) sk_bt_dev_work_info_t;

//时间设置类型
typedef enum sk_bt_set_time_type_e
{
	SK_BT_TIME_UTC = 0,
	SK_BT_TIME_TIMESTAMP =1,
}sk_bt_set_time_type_t;	


typedef enum {
    OFFLINE = 0,   // 离线
    FAULT,         // 故障
    IDLE,          // 空闲
    CHARGING,      // 充电
    CHARGING_PAUSE,// 充电暂停
    MAINTENANCE,   // 维护
    RESERVATION    // 预约
}sk_charging_pile_status_t;


/* 连接命令 APP->BLE */
typedef struct  { 
	uint8_t version[3];    			//版本号
	uint8_t crc_version;   			//CRC版本
	sk_enc_type_t sk_enc_type;      //加密方式
	uint8_t app_type;     		    //app类型
}__attribute__((packed)) r_connect_info_t;

/* 连接命令 BLE->APP*/
typedef struct  { 
	uint8_t version[3];    		//版本号
	uint8_t crc_version;   		//CRC版本
	sk_enc_type_t sk_enc_type;  //加密方式
	uint8_t pin_type;     		//PIN类型
	uint8_t dev_type;     		//设备类型
	uint8_t manufacturer_type;  //设备厂家类型
}__attribute__((packed)) s_connect_info_t;


/* 加密申请命令  APP->BLE*/
typedef struct  { 
	sk_enc_type_t sk_enc_type;    		//加密方式
	sk_bt_key_type_t sk_bt_key_type;	//秘钥方式
	uint8_t sk_bt_key[16];              //秘钥
}__attribute__((packed)) r_encryption_info_t;

/* 加密申请命令  BLE->APP*/
typedef struct  { 
	sk_enc_type_t sk_enc_type;    		//加密方式
	sk_bt_key_type_t sk_bt_key_type;	//秘钥方式
	uint8_t sk_bt_key[16];              //秘钥
}__attribute__((packed)) s_encryption_info_t;

/* 加密测试 APP->BLE*/
typedef struct  { 
	sk_enc_type_t sk_enc_type;    		//加密方式
	uint8_t test_data[32];              //加密数据
}__attribute__((packed)) r_encryption_test_t;

/* 加密测试  BLE->APP*/
typedef struct  { 
	sk_enc_type_t sk_enc_type;    		//加密方式
	uint8_t test_data[12];              //加密数据
}__attribute__((packed)) s_encryption_test_t;

/* 解密校验  APP->BLE*/
typedef struct  { 
	sk_enc_type_t sk_enc_type;    		//加密方式
	uint8_t decryption_status;          //加密状态
}__attribute__((packed)) r_decryption_verif_t;

/* 解密校验   BLE->APP*/
typedef struct  { 
	sk_enc_type_t sk_enc_type;    		//加密方式
	uint8_t decryption_status;          //加密状态
}__attribute__((packed)) s_decryption_verif_t;

/* token校验  APP->BLE*/
typedef struct  { 
	uint8_t reserved;    			    //保留
	uint8_t token_data[8];              //token
    uint8_t Fixed_data[5+1];            //固定字符 "sk_token"
}__attribute__((packed)) r_token_verif_t;

/* token校验  BLE->APP*/
typedef struct  { 
	uint8_t reserved;    			    //保留
	uint8_t verif_status;               //校验状态
}__attribute__((packed)) s_token_verif_t;

/* 设备绑定  APP->BLE*/
typedef struct  { 
	uint8_t command_type;    		   //命令类型
	uint8_t UID[16];                   //UID
}__attribute__((packed)) r_dev_bind_t;

/* 设备绑定  BLE->APP*/
typedef struct  { 
	uint8_t command_type;    		   //命令类型
	uint8_t status;                    //状态
}__attribute__((packed)) s_dev_bind_t;

/* 权限控制  APP->BLE*/
typedef struct  { 
	uint8_t command_type;    		   //命令类型
	uint8_t subcommand1;               //子命令1
	uint8_t subcommand2;               //子命令2
	uint8_t permission;                //权限
}__attribute__((packed)) r_permission_ctrl_t;

/* 权限控制  BLE->APP*/
typedef struct  { 
	uint8_t command_type;    		   //命令类型
	uint8_t subcommand1;               //子命令1
	uint8_t subcommand2;               //子命令2
	uint8_t permission;                //权限
	uint8_t current_permission[8];     //当前权限
}__attribute__((packed)) s_permission_ctrl_t;


/* 查询设备信息  APP->BLE*/
typedef struct  { 
	uint8_t command;    		      //数据
}__attribute__((packed)) r_inquiry_t;

/* 查询设备信息  BLE->APP*/
typedef struct  { 
	uint8_t data1;    		          //默认0
	uint8_t dataN[1024];    		  //数据                          
}__attribute__((packed)) s_inquiry_t;

/* 查询网络  APP->BLE*/
typedef struct  { 
	uint8_t type;    	              //指定类型 00是当前使用	      
}__attribute__((packed)) r_inquiry_net_t;

/* 查询网络  BLE->APP*/
typedef struct  { 
	uint8_t check_type;    		      //查询方式
	uint8_t net_type;                 //支持的网络类型
	uint8_t current_net_type;         //当前网络类型
	uint8_t signal_strength;          //信号强度
	uint8_t connect_status;           //连接状态
}__attribute__((packed)) s_inquiry_net_t;


/* 查询订单 APP->BLE*/
typedef struct  { 
	sk_bt_trade_check_type_t type;    	              //查询类型   
    uint8_t gunnum;                                   //枪号   
    uint8_t order_len;                                //订单号或时间长度
    uint8_t order_data[16];                           //订单号/时间
}__attribute__((packed)) r_inquiry_order_t;

/* 查询订单  BLE->APP*/
typedef struct  { 
    sk_bt_trade_check_type_t type;    	              //查询类型   
    uint8_t total_list;                               //总记录数
    uint8_t now_list;                                 //当前返回的记录序号
    uint8_t gunnum;                                   //枪号
    uint8_t status;                                   //订单状态
    sk_charge_trade_record_t trade;                  //订单信息
}__attribute__((packed)) s_inquiry_order_t;

/* 获取设备系统时间 APP->BLE*/
typedef struct  { 
	uint8_t reserved;    			    //查询类型（保留）
}__attribute__((packed)) r_get_systime_t;

/* 获取设备系统时间 BLE->APP*/
typedef struct  { 
	uint8_t check_type;    			    //预留
	sk_utc_time_t sk_utc_time;          //事件
}__attribute__((packed)) s_get_systime_t;

/* 获取费率信息 APP->BLE*/
typedef struct  { 
	uint8_t check_type;    			    //预留
}__attribute__((packed)) r_get_rate_t;

/* 获取费率信息 BLE->APP*/
typedef struct  { 
	uint8_t check_type;    			    //查询类型（预留）
	sk_charge_bill_model_t sk_charge_bill_model;
}__attribute__((packed)) s_get_rate_t;


/* 获取系统配置信息 BLE->APP*/
typedef struct  { 
	uint8_t gunnum;    			                //枪号
    uint8_t pile_type;                          //桩类型  0 未设置。1 商用，2 家用
    uint16_t pile_Power;                        //桩功率 单位 0.1KW（放大 10 倍）如 35 表示 3.5KW 
    uint8_t module_type;                        //模块类型 //0:无 4G，1:ECM600（移远模组）2:ML307(中移模组) 3:LE270（广和通） 4:其它
    uint16_t start_type;                        //启动类型
    uint16_t current_start_type;                //当前启动类型

    //Bit0：刷卡启动；Bit1：账号启动； Bit2：VIN 码启动； Bit3：蓝牙 PIN 码启动；Bit4：蓝牙命令启动
    //Bit5：扫码启动；Bit6：即插即充启动；Bit7：Ibeacon 启动；Bit8：命令启动（如串口命令）；Bit9：WIFI 启动
    uint16_t hardware_detection;                //硬件支持的检测能力

    //Bit0：急停检测； Bit1：CP 电压检测；Bit2：二极管检测；Bit3：接地检测；Bit4：短路检测；
    //Bit5：继电器粘连检测；Bit6：继电器断开检测；Bit7：过温检测；Bit8：重新插枪检测
    uint16_t current_hardware_detection;        //当前使用的检测方式

    //Bit0：4G 模块；Bit1：蓝牙；Bit2：WIFI；Bit3：刷卡
    uint8_t Hardware_features;                //硬件功能模块支持方式
    uint8_t current_hardware_features;        //当前使用在硬件模块

    //Bit0：漏电触发；Bit1：粘连触发；Bit2：控制失败触发；Bit3：过压或欠压触发；Bit4：过流触发；Bit5：短路触发；
    uint8_t restart_needed_exception;        //异常触发是否需要重启

    uint8_t connect_type;               //连接方式 0：未设置，1：云平台，2，蓝牙直连（有网络的默认 1，无网络默认 2)
    uint8_t max_current_set;            //最大电流设置
    uint8_t compatibility_start_mode;   //兼容启动方式
    uint16_t delayed_start_time;        //延时启动时间
    uint8_t timed_effective_method;    //定时生效方式
    uint8_t time_start_time[7];         //定时开始时间
    uint8_t time_stop_time[7];          //定时结束时间
    uint8_t network_unconnect_charging_stop;//断网停充功能开启
    uint16_t network_unconnect_timeout;    //断网超时时间
    uint8_t relay_stop_charging_tempe;    //继电器停充温度
    uint8_t relay_half_power_tempe;       //继电器降半功率温度
    uint8_t relay_full_power_tempe;       //继电器恢复全功率温度
    uint8_t gun_stop_charging_tempe;       //枪头停充温度
    uint8_t gun_half_power_tempe;       //枪头降半功率温度
    uint8_t gun_full_power_tempe;       //枪头恢复全功率温度
    uint8_t gun_maxstoptempe;           //枪头温升截止温度
    uint8_t cp_positive_voltage_range;           //CP正电压范围
    uint8_t cp_negative_voltage_range;           //CP负电压范围
    uint8_t ble_use_password;              //蓝牙是否使用密码
    uint8_t bound_cards_num;               //绑卡数量
    uint8_t VIN_codes_num;                 //VIN 码数量
    uint8_t card_number_length;             //卡号长度
    uint8_t card1[8];                       //卡1
    uint8_t card2[8];                       //卡2
    uint8_t card3[8];                       //卡3
    uint8_t card4[8];                       //卡4
    uint8_t VIN1[17];                       //VIN1
    uint8_t VIN2[17];                       //VIN2
    uint8_t VIN3[17];                       //VIN3
    uint8_t VIN4[17];                       //VIN4
    uint8_t VIN5[17];                       //VIN5
}__attribute__((packed)) s_get_system_set_t;

/************************************** 设置类命令 ***************************************/
/* 网络设置命令 APP->BLE*/
typedef struct  { 
	sk_network_cmd_t net_cmd;    	    //命令类型
	sk_bt_net_type_t sk_bt_net_type;    //设置的网路类型
	uint16_t timeout;                   //超时时间
	uint8_t wifi_info[256];		        //wifi信息（4G和有线无该项）
}__attribute__((packed)) r_net_set_t;

/* 网络设置命令 BLE->APP*/
typedef struct  { 
	sk_network_cmd_t net_cmd;    	    //命令类型
	sk_bt_net_type_t sk_bt_net_type;    //设置的网路类型
	uint8_t execution_status;           //执行状态
}__attribute__((packed)) s_net_set_t;

/* 设置系统时间 APP->BLE*/
typedef struct  { 
	sk_bt_set_time_type_t sk_bt_set_time_type;   //命令类型 	    		
	sk_utc_time_t sk_utc_time;    		         //时间
}__attribute__((packed)) r_set_systime_t;

/* 设置系统时间 BLE->APP*/
typedef struct  { 
	uint8_t cmd_type;    	    		//命令类型
	uint8_t execution_status;    		//执行状态
}__attribute__((packed)) s_set_systime_t;

/* 设置费率信息 APP->BLE*/
typedef struct  { 
 	uint8_t set_type;                               //设置类型（预留）	
	sk_charge_bill_model_t sk_charge_bill_model;    //费率
}__attribute__((packed)) r_set_rate_t;

/* 设置费率信息 BLE->APP*/
typedef struct  { 
	uint8_t cmd_type;    	    		//设置类型（预留）
	uint8_t execution_status;    		//执行状态
}__attribute__((packed)) s_set_rate_t;

/* 设置订单信息 APP->BLE*/
typedef struct  { 
 	sk_bt_trade_check_type_t sk_bt_trade_check_type;    //输入类型
	uint8_t opertion_type;                              //操作类型
	uint8_t order_len;                                  //订单号或时间长度
	uint8_t order_data[16];                             //订单号/时间
}__attribute__((packed)) r_set_order_t;

/* 设置订单信息 BLE->APP*/
typedef struct  { 
	uint8_t set_type;                   //设置类型
	uint8_t execution_status;    		//执行状态
}__attribute__((packed)) s_set_order_t;

/* 恢复出厂设置 APP->BLE*/
typedef struct  { 
	uint8_t reset_type;                              //重置类型
}__attribute__((packed)) r_factory_reset_t;

/* 订单设置 APP->BLE*/
typedef struct  { 
	uint8_t type;                              //类型
}__attribute__((packed)) r_set_trade_info_t;

/************************************** 充电类命令 ***************************************/
/*  APP->BLE*/
typedef struct {
    sk_bt_set_charge_type_t charge_type;                          // 设置类型，1字节
    uint8_t gun_no;                               // 枪号，1字节
    uint32_t account_balance;                      // 账户余额，4字节
    uint16_t max_power;                            // 允许最大功率，2字节
    uint16_t charge_duration;                      // 充电时长，2字节
    uint32_t charge_amount;                        // 充电金额，4字节
    uint32_t charge_energy;                       // 充电电量，4字节
    uint8_t start_mode;                           // 兼容方式启动，1字节
    uint16_t delay_start;                         // 延时启动，2字节
    uint8_t start_time[7];                        // 定时开始时间，7字节
    uint8_t stop_time[7];                         // 定时结束时间，7字节
    uint8_t reserved[4];                          // 预留，4字节
    uint8_t password_required;                     // 是否需要密码，1字节
    uint8_t account_or_card_number[8];          // 账号或者物理卡号，8字节
    uint8_t password[16];                      // 密码，16字节
    uint8_t vin_code[17];                      // VIN码，17字节
} __attribute__((packed)) r_charge_setting_t;

/*  APP->BLE*/
typedef struct {
    sk_bt_set_charge_type_t charge_type;           // 设置类型，1字节
     uint8_t status;                               // 执行状态
} __attribute__((packed)) s_charge_setting_t;

/*  APP->BLE*/
typedef struct  { 
	r_connect_info_t r_connect_info;        //连接命令
	r_encryption_info_t r_encryption_info;  //秘钥申请
	r_encryption_test_t r_encryption_test;  //加密测试
	r_decryption_verif_t r_decryption_verif;//解密验证
	r_token_verif_t r_token_verif;          //token校验
	r_permission_ctrl_t r_permission_ctrl;  //权限控制
	r_dev_bind_t r_dev_bind;                //设备绑定
	r_inquiry_t r_inquiry;                  //查询设备信息
    r_set_systime_t r_set_systime;          //设置系统时间
    r_inquiry_order_t r_inquiry_order;      //查询订单
    r_factory_reset_t r_factory_reset;      //恢复出厂设置
    r_charge_setting_t r_charge_setting;    //充电命令
    r_set_trade_info_t r_set_trade_info;    //订单设置
}__attribute__((packed)) rev_data_t;

/*  BLE->APP*/
typedef struct  { 
	s_connect_info_t s_connect_info;        //连接命令
	s_encryption_info_t s_encryption_info;  //秘钥申请
	s_encryption_test_t s_encryption_test;  //加密测试
	s_decryption_verif_t s_decryption_verif;//解密验证
	s_token_verif_t s_token_verif;          //token校验
	s_permission_ctrl_t s_permission_ctrl;  //权限控制
	s_dev_bind_t s_dev_bind;                //设备绑定
	s_inquiry_t s_inquiry;                  //查询设备信息
    s_set_systime_t s_set_systime;          //设置系统时间
    sk_bt_dev_work_info_t dev_work_info;    //设备工作信息
    s_inquiry_order_t s_inquiry_order;      //查询订单
    s_get_system_set_t s_get_system_set;    //系统配置
    s_charge_setting_t s_charge_setting;    //充电命令
}__attribute__((packed)) send_data_t;

//变量声明
// extern rev_data_t rev_data;
// extern send_data_t send_data;
// extern uint8_t blue_key[16];
// extern uint8_t blue_iv[16];

//接口声明
unsigned char xor_checksum(unsigned char *ptr, int len);
void app_ble_function_send_message(void);
void app_ble_function_recv_message(sk_bt_packet_t *packet);
void ble_pack_data_send( uint8_t *mac_addr, uint8_t opcode, uint8_t enc_flag, uint8_t *data, uint16_t len);
void print_word_binary(uint16_t value);
uint8_t combine_two_bytes_to_one(uint8_t first_byte, uint8_t second_byte);
void compress_piling_number(uint8_t *piling_number, uint8_t *compressed_number);
uint8_t *access_blue_iv(void);
uint8_t *access_blue_key(void);
extern send_data_t *access_send_data(void);
extern rev_data_t *access_rev_data(void);
#endif
