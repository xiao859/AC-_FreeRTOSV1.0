#ifndef __ERRFUNCTIONAPP_H
#define __ERRFUNCTIONAPP_H

#include <stdint.h>

#define ERR_LEN 8

// 继电器吸合延迟时间（根据实际继电器规格调整）
#define RELAY_PULL_IN_DELAY_MS     15   // 典型值15ms

// 交流信号检测超时计数（10ms周期 × 50次 = 500ms）
#define AC_SIGNAL_TIMEOUT_CNT      50

// 交流信号正常范围（基于1MHz定时器时钟）
#define AC_MIN_PERIOD_50HZ       18000  // 55Hz
#define AC_MAX_PERIOD_50HZ       22000  // 45Hz

/* 交流频率异常检测 */
#define AC_FREQ_MIN_HZ       45.0f    // 最低允许频率
#define AC_FREQ_MAX_HZ       55.0f    // 最高允许频率
#define AC_FREQ_TIMEOUT_MS   500      // 异常持续时间阈值

/* 粘连故障检测 */
#define STICKY_RELAY_TIMEOUT_MS     1000    // 粘连确认时间
#define MIN_AC_VOLTAGE             10000    // 最小有效交流电压(mV)

/* 继电器无法吸合故障 E015 */
#define CURRENT_THRESHOLD_MA      100   // 电流阈值100mA
#define SIGNAL_LOSS_THRESHOLD     77    // 信号丢失计数阈值
#define FIRST_CHECK_DELAY_MS      1000  // 首次检测延迟1s
#define PERIODIC_CHECK_DELAY_MS   300000 // 周期性检测间隔5min
#define RELAY_STABLE_DELAY_MS     1000    // 继电器稳定时间
#define SAMPLE_COUNT              100    // 采样次数

/* 充电完成状态码 */
#define CHG_COMPLETE_APP_STOP        0x40  // 64: APP远程停止
#define CHG_COMPLETE_SOC_FULL        0x41  // 65: SOC达到100%
#define CHG_COMPLETE_ENERGY_LIMIT    0x42  // 66: 充电电量满足设定
#define CHG_COMPLETE_COST_LIMIT      0x43  // 67: 充电金额满足设定
#define CHG_COMPLETE_TIME_LIMIT      0x44  // 68: 充电时间满足设定
#define CHG_COMPLETE_MANUAL_STOP     0x45  // 69: 手动停止充电
#define CHG_COMPLETE_VEHICLE_STOP    0x46  // 70: 车端停止充电
/* 0x47-0x49: 预留 */

/* 充电启动失败状态码 */
#define CHG_START_FAIL_SYSTEM_FAULT  0x4A  // 74: 充电桩控制系统故障
#define CHG_START_FAIL_PILOT_OFF     0x4B  // 75: 控制导引断开
#define CHG_START_FAIL_BREAKER_TRIP  0x4C  // 76: 断路器跳位
#define CHG_START_FAIL_METER_COMM    0x4D  // 77: 电表通信中断
#define CHG_START_FAIL_LOW_BALANCE   0x4E  // 78: 余额不足
#define CHG_START_FAIL_MODULE_FAULT  0x4F  // 79: 充电模块故障
#define CHG_START_FAIL_ESTOP         0x50  // 80: 急停开入
#define CHG_START_FAIL_SPD_FAULT     0x51  // 81: 防雷器异常
#define CHG_START_FAIL_BMS_NOT_READY 0x52  // 82: BMS未就绪
#define CHG_START_FAIL_TEMP_FAULT    0x53  // 83: 温度异常
#define CHG_START_FAIL_BAT_REVERSE   0x54  // 84: 电池反接故障
#define CHG_START_FAIL_LOCK_FAULT    0x55  // 85: 电子锁异常
#define CHG_START_FAIL_RELAY_FAIL    0x56  // 86: 合闸失败
#define CHG_START_FAIL_INSULATION    0x57  // 87: 绝缘异常
/* 0x58: 预留 */
#define CHG_START_FAIL_BHM_TIMEOUT   0x59  // 89: BMS握手报文超时
#define CHG_START_FAIL_BRM_TIMEOUT   0x5A  // 90: 车辆辨识报文超时
#define CHG_START_FAIL_BCP_TIMEOUT   0x5B  // 91: 电池参数报文超时
#define CHG_START_FAIL_BRO_TIMEOUT   0x5C  // 92: 充电准备报文超时
#define CHG_START_FAIL_BCS_TIMEOUT   0x5D  // 93: 充电状态报文超时
#define CHG_START_FAIL_BCL_TIMEOUT   0x5E  // 94: 充电要求报文超时
#define CHG_START_FAIL_BSM_TIMEOUT   0x5F  // 95: 状态信息报文超时
#define CHG_START_FAIL_VOLT_PROHIBIT 0x60  // 96: 电池电压不允许充电
#define CHG_START_FAIL_VOLT_MISMATCH 0x61  // 97: 实际电压与报文差距大
#define CHG_START_FAIL_STATUS_CHANGE 0x62  // 98: 充电机状态异常变化
#define CHG_START_FAIL_HOST_CFG_TIMEOUT 0x63  // 99: 主机配置报文超时
#define CHG_START_FAIL_CHARGER_NOT_READY 0x64  // 100: 充电机未准备就绪
/* 0x65-0x69: 预留 */

/* 充电异常终止状态码 */
#define CHG_ABORT_SYSTEM_LOCK       0x6A  // 106: 系统闭锁
#define CHG_ABORT_PILOT_OFF         0x6B  // 107: 导引断开
#define CHG_ABORT_BREAKER_TRIP      0x6C  // 108: 断路器跳位
#define CHG_ABORT_METER_COMM        0x6D  // 109: 电表通信中断
#define CHG_ABORT_LOW_BALANCE       0x6E  // 110: 余额不足
#define CHG_ABORT_AC_PROTECTION     0x6F  // 111: 交流保护动作
#define CHG_ABORT_DC_PROTECTION     0x70  // 112: 直流保护动作
#define CHG_ABORT_MODULE_FAULT      0x71  // 113: 充电模块故障
#define CHG_ABORT_ESTOP             0x72  // 114: 急停开关
#define CHG_ABORT_SPD_FAULT         0x73  // 115: 防雷器异常
#define CHG_ABORT_TEMP_FAULT        0x74  // 116: 温度异常
#define CHG_ABORT_OUTPUT_FAULT      0x75  // 117: 输出异常
#define CHG_ABORT_NO_CURRENT        0x76  // 118: 充电无流
#define CHG_ABORT_LOCK_FAULT        0x77  // 119: 电子锁异常
/* 0x78: 预留 */
#define CHG_ABORT_VOLT_FAULT        0x79  // 121: 总充电电压异常
#define CHG_ABORT_CURRENT_FAULT     0x7A  // 122: 总充电电流异常
#define CHG_ABORT_CELL_VOLT_FAULT   0x7B  // 123: 单体充电电压异常
#define CHG_ABORT_BATT_OVERTEMP     0x7C  // 124: 电池组过温
#define CHG_ABORT_MAX_CELL_VOLT     0x7D  // 125: 最高单体电压异常
#define CHG_ABORT_MAX_BATT_TEMP     0x7E  // 126: 最高电池组过温
#define CHG_ABORT_BMV_CELL_VOLT     0x7F  // 127: BMV单体电压异常
#define CHG_ABORT_BMT_BATT_TEMP     0x80  // 128: BMT电池组过温
#define CHG_ABORT_BATT_STATUS_FAULT 0x81  // 129: 电池状态异常
#define CHG_ABORT_VEHICLE_PROHIBIT  0x82  // 130: 车辆禁止充电
#define CHG_ABORT_POWER_OFF         0x83  // 131: 充电桩断电
#define CHG_ABORT_BCS_TIMEOUT       0x84  // 132: 充电状态报文超时
#define CHG_ABORT_BCL_TIMEOUT       0x85  // 133: 充电要求报文超时
#define CHG_ABORT_BSM_TIMEOUT       0x86  // 134: 状态信息报文超时
#define CHG_ABORT_BST_TIMEOUT       0x87  // 135: 中止充电报文超时
#define CHG_ABORT_STATS_TIMEOUT     0x88  // 136: 充电统计报文超时
#define CHG_ABORT_CCS_TIMEOUT       0x89  // 137: CCS报文超时
#define CHG_ABORT_SERVER_DISCONNECT 0x8A  // 138: 网络断联
#define CHG_ABORT_GROUND_FAULT      0x8B  // 139: 接地故障
#define CHG_ABORT_LEAKAGE_FAULT     0x8C  // 140: 漏电故障
#define CHG_ABORT_CP_VOLT_FAULT     0x8D  // 141: CP电压异常
#define CHG_ABORT_CP_SHORT_FAULT    0x8E  // 142: CP短路异常
#define CHG_ABORT_AC_FREQ_FAULT     0x8F  // 143: 交流频率异常
/* 0x90: 预留 */


typedef enum {
	STOP_ERR = 0,
	PROTEC_ERR,
    RELAY_ERR,
    CP_ERR,
	CUR_ERR,
	VOL_ERR,
	TEMP_ERR,
	PE_ERR,
}te_err_type;

// CP状态检测函数，返回详细状态而非简单值
typedef enum {
    CP_STATE_DISCONNECTED = 0,  // 12V: 未连接
    CP_STATE_CONNECTED_9V,      // 9V:  连接未充电
    CP_STATE_CONNECTED_6V,      // 6V:  充电中
    CP_STATE_NO_DIODE,          // 无二极管故障
    CP_STATE_GROUND_FAULT,      // CP接地故障
    CP_STATE_VOLTAGE_ABNORMAL,  // 电压异常
    CP_STATE_UNKNOWN
} CP_State_t;


typedef struct {
	uint8_t err_cnt;
	uint8_t last_err;
}ts_err_flag;

typedef struct {
    uint8_t over_voltage_count;     // 过压故障连续计数
    uint8_t low_voltage_count;      // 欠压故障连续计数
    uint8_t out_current_count;     // 过流故障连续计数
    uint8_t a;

    uint8_t over_voltage_reason;     // 过压故障事件
    uint8_t low_voltage_reason;      // 欠压故障事件
    uint8_t out_current_reason;     // 过流故障事件
    uint8_t b;

    uint32_t over_voltage_timer;     // 过压故障持续时间
    uint32_t low_voltage_timer;      // 欠压故障持续时间
    uint32_t out_current_timer;     // 过流故障持续时间

    uint32_t timer_t;   // 计时器
} charge_state_t, *pcharge_state_t;
// pcharge_state_t gt_charge_state(void);

typedef struct {
    uint32_t a;
    uint32_t b;      // 垫两个大值，防止溢出报错
    uint32_t c;
    uint32_t d;

    uint8_t voltage_count;         // 过欠压故障连续计数
    uint8_t out_current_count;     // 过流故障连续计数

    uint8_t over_voltage_reason;     // 过压故障事件
    uint8_t low_voltage_reason;      // 欠压故障事件
    uint8_t out_current_reason;     // 过流故障事件

    uint32_t over_voltage_timer;     // 过压故障持续时间
    uint32_t low_voltage_timer;      // 欠压故障持续时间
    uint32_t out_current_timer;     // 过流故障持续时间

    uint32_t timer_t;   // 计时器
    uint32_t timer_tt;   // 计时器1
} charge_stat_t, *pcharge_stat_t;
pcharge_stat_t gt_charge_state(void);


// 状态机定义
typedef enum {
    RELAY_CHECK_IDLE = 0,        // 准备状态
    RELAY_CHECK_FIRST_DELAY,     // 首次检测等待
    RELAY_CHECK_PERIODIC,        // 周期性检测
    RELAY_CHECK_FAULT            // 故障状态
} RelayCheckState;

// 定义故障类型枚举
typedef enum {
    FAULT_OVER_VLOTAGE,     // 过压
    FAULT_LOW_VOLTAGE,      // 欠压
} FaultType;



void ErrFunctionAppInit(void);
void reportFault(FaultType fault);



#endif

