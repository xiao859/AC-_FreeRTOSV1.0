#ifndef __SERVER_TO_CHARGER_H
#define __SERVER_TO_CHARGER_H

#include "server_common.h"

uint8_t on_cmd_frame_type_0X02(SERVER_PACK *pack);
void on_cmd_frame_type_0X04(SERVER_PACK *pack);
uint8_t on_cmd_frame_type_0X06(SERVER_PACK *pack);
void on_cmd_frame_type_0X0A(SERVER_PACK *pack);
void on_cmd_frame_type_0XA8(SERVER_PACK *pack);
void on_cmd_frame_type_0X34(SERVER_PACK *pack);
void on_cmd_frame_type_0XA6(SERVER_PACK *pack);
void on_cmd_frame_type_0X36(SERVER_PACK *pack);
uint8_t on_cmd_frame_type_0X40(SERVER_PACK *pack);
void on_cmd_frame_type_0X42(SERVER_PACK *pack);
void on_cmd_frame_type_0X4D(SERVER_PACK *pack);
void on_cmd_frame_type_0X52(SERVER_PACK *pack);
void on_cmd_frame_type_0X56(SERVER_PACK *pack);
uint8_t on_cmd_frame_type_0X58(SERVER_PACK *pack);
void on_cmd_frame_type_0X60(SERVER_PACK *pack);
void on_cmd_frame_type_0X92(SERVER_PACK *pack);
void on_cmd_frame_type_0XAA(SERVER_PACK *pack);
void on_cmd_frame_type_0X5B(SERVER_PACK *pack);
void on_cmd_frame_type_0X94(SERVER_PACK *pack);
void on_cmd_frame_type_0X0E(SERVER_PACK *pack);
void on_cmd_frame_type_0X96(SERVER_PACK *pack);




#endif

