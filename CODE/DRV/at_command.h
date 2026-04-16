#ifndef __AT_COMMAND_H
#define __AT_COMMAND_H

#include "ring_buffer.h"

#include <stdint.h>
#include <stdbool.h>

#include "FreeRTOS.h"
#include "task.h"

#define AT_RESP_LEN 800

extern ring_buffer test_buffer;
extern uint8_t ota_send_flag;

// void at_recv_parser(void);
void at_recv_parser(uint8_t *back_data, uint16_t len);
int at_send_cmd(char *sbuf, char *resp, char *cbuf, int timeout);
int at_find_cmd(char *cbuf, char *resp, int timeout);
int at_send_data(char *cbuf, char *data, uint16_t len);
uint8_t get_signal_strength(void);



extern char cmd_buf[30];
extern char sta_buf[150];
extern char ota_data[500];

extern bool server_disconect;



#endif

