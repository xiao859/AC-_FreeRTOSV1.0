#ifndef __CHARGER_TO_SERVER_H
#define __CHARGER_TO_SERVER_H

#include <stdint.h>

#include "server_common.h"

// 费率类型定义
#define RATE_TYPE_PEAK    0x00   // 尖费率
#define RATE_TYPE_HIGH    0x01   // 峰费率
#define RATE_TYPE_NORMAL  0x02   // 平费率
#define RATE_TYPE_LOW     0x03   // 谷费率

static double period_temp_energy;


typedef union {
    uint16_t start_mode_byte;
    struct {
        uint16_t card_start : 1;          // Bit0: 刷卡启动
        uint16_t account_start : 1;       // Bit1: 账号启动
        uint16_t vin_start : 1;           // Bit2: VIN码启动
        uint16_t bluetooth_pin_start : 1; // Bit3: 蓝牙PIN码启动
        uint16_t bluetooth_cmd_start : 1; // Bit4: 蓝牙命令启动
        uint16_t qrcode_start : 1;        // Bit5: 扫码启动
        uint16_t plug_play_start : 1;     // Bit6: 即插即充启动
        uint16_t ibeacon_start : 1;       // Bit7: Ibeacon启动
        uint16_t cmd_start : 1;           // Bit8: 命令启动(如串口命令)
        uint16_t wifi_start : 1;          // Bit9: WIFI启动
        uint16_t reserved : 6;            // Bit15-10 (高位)
    } start_mode_bit;
} start_mode_data;
extern start_mode_data gt_start_mode_data;
extern start_mode_data gt_now_start_mode_data;
uint16_t get_start_mode_data(void);
uint16_t get_now_start_mode_data(void);

typedef union {
    uint16_t detection_status_byte;
    struct {
        uint16_t emergency_stop_detection : 1;    // Bit0: 急停检测
        uint16_t cp_voltage_detection : 1;        // Bit1: CP电压检测
        uint16_t diode_detection : 1;             // Bit2: 二极管检测
        uint16_t grounding_detection : 1;         // Bit3: 接地检测
        uint16_t short_circuit_detection : 1;     // Bit4: 短路检测
        uint16_t relay_stick_detection : 1;       // Bit5: 继电器粘连检测
        uint16_t relay_disconnect_detection : 1;  // Bit6: 继电器断开检测
        uint16_t over_temp_detection : 1;         // Bit7: 过温检测
        uint16_t reinsert_gun_detection : 1;      // Bit8: 重新插枪检测
    } detection_status_bit;
} detection_status_data, *p_detection_status_data;
extern detection_status_data gt_detection_status_data;
uint16_t get_detection_status_data(void);

typedef union {
    uint8_t comm_status_byte;
    struct {
        uint8_t g4_module : 1;          // Bit0: 4G模块
        uint8_t bluetooth : 1;          // Bit1: 蓝牙
        uint8_t wifi : 1;               // Bit2: WIFI
        uint8_t card_reader : 1;        // Bit3: 刷卡
    } comm_status_bit;
} comm_status_data, *p_comm_status_data;
extern comm_status_data gt_comm_status_data;
uint8_t get_comm_status_data(void);



void set_bill_ack_flag(uint8_t *trade_serial);
void charger_to_server_0X01(void);
void charger_to_server_0X03(uint8_t gun_index,uint8_t gun_status);
void charger_to_server_0X0D(uint8_t gun_index,uint8_t gun_status, uint8_t signal);
void charger_to_server_0X05(uint8_t num);
void charger_to_server_0X09(void);
void charger_to_server_0X13(uint8_t gun_index);
void charger_to_server_OTA_0X13(uint8_t gun_index);
void charger_to_server_0X19(uint8_t gun_index);
void charger_to_server_0X31(uint8_t gun_index,uint32_t card_id);
void charger_to_server_0X33(uint8_t gun_index,uint8_t result,uint8_t err_code);
void charger_to_server_0XA7(uint8_t gun_index,uint8_t result,uint8_t err_code, uint8_t *trade, uint16_t serial);
void charger_to_server_0X35(uint8_t gun_index, uint16_t serial);
void charger_to_server_0X41(uint32_t card_id,uint8_t result, uint16_t serial);
// void charger_to_server_0X4C(uint8_t *trade, uint8_t result, uint8_t err_code);
void charger_to_server_0X51(uint8_t result, uint16_t serial);
void charger_to_server_0X55(uint8_t *datatime, uint16_t serial);
void charger_to_server_0X57(uint8_t result);
void charger_to_server_0X59(uint8_t result, uint16_t serial);
void charger_to_server_0X91(uint8_t result, uint16_t serial);
void charger_to_server_0XA5(uint8_t gun_index, uint8_t *card_id, uint8_t start_mode);
// void charger_to_server_0X5A(uint8_t gun_index, uint8_t result);
void charger_to_server_0X93(uint8_t result, uint16_t serial);
// void charger_to_server_0X50(uint8_t gun_index, uint8_t fault_type, uint16_t fault_code, uint8_t *time);
// void charger_to_server_0X4B(uint8_t gun_index, uint8_t fault_type, uint16_t fault_code, uint8_t *time);

void charger_to_server_0X0B(uint8_t gun_index, uint8_t *card_id);
void charger_to_server_0X0F(uint8_t gun_index, uint32_t set_status, uint16_t serial);
void charger_to_server_0X95(uint8_t gun_index, uint32_t set_status, uint16_t serial);

void charger_to_server_ready_0XA7(uint8_t gun_index,uint8_t result,uint8_t err_code, uint8_t *trade);



void fault_set(void);
void fault_reset(void);

void updata_order_data(void);
void add_updata_order_data(void);
void updata_offline_order_data(void);


PACK_DATA_0X3D *get_order_data(void);
PACK_DATA_0X3D *get_add_order_data(void);
PACK_DATA_0X3D *get_ack_order_data(void);
PACK_DATA_0X3D *get_offline_order_data(void);


void send_order_data(void);
void send_add_order_data(void);
void send_ack_order_data(void);
void send_offline_order_data(void);
void sync_ack_order(void);

extern PACK_DATA_0X3D order_data;
extern PACK_DATA_0X3D offline_order_data; //离线订单数据

#endif

