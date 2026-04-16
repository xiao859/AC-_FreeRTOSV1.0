#ifndef __BLUE_TO_CHARGER_H
#define __BLUE_TO_CHARGER_H

#include "blue_common.h"

typedef union {
	uint16_t appDataByte;
	struct 
	{
		uint16_t encryption_is_ok: 1;			//解密成功
		uint16_t token_verif_is_ok: 1;			//校验成功
		
	}appDataBit;
}appData_t;
extern appData_t appData;

//接口声明
void ble_cmd_frame_type_0X01(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X02(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X03(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X04(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X05(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X06(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X10(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X13(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X16(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X19(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X42(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X44(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X45(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X48(sk_bt_packet_t *packet);
void ble_cmd_frame_type_0X49(sk_bt_packet_t *packet);
uint8_t get_order_number(void);
void set_order_number(uint8_t sn);
uint8_t get_ble_set_pin(void);
void set_ble_set_pin(uint8_t pin_reset);
uint8_t get_ble_reset_pin(void);
void set_ble_reset_pin(uint8_t pin_reset);
#endif

