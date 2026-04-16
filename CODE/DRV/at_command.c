#include "at_command.h"
#include "driver_uart2.h"
#include "CheryFunctionAPP.h"
#include "server_common.h"
#include "GlobalDataStruct.h"
#include <stdlib.h>

#include "Log.h"

#define MAX_BIN_PACKET 300
#define PACKET_HEADER 0x68
//16进制指令的前缀索引长度
#define AT_QIURC_LEN 23 

ring_buffer test_buffer;

bool server_disconect;

char cmd_buf[30];
char sta_buf[150];

char ota_data[500];
uint8_t ota_send_flag = 0;
uint16_t rx_len;

SERVER_PACK recv_pack;
uint8_t recv_data[300]; // 消息体数据
uint16_t recv_len;      // 消息体长度


// AT响应处理函数
static void process_at_response(uint8_t *buf, uint16_t len)
{
    buf[len] = '\0'; // 确保字符串终止

    if (strstr((char *)buf, "+QMTPUBEX: 0,1,0\r\n"))
    {
        strncpy(cmd_buf, (char *)buf, sizeof(cmd_buf) - 1);
    }
    else if (strstr((char *)buf, "RDY\r\n"))
    {
        strncpy(cmd_buf, (char *)buf, sizeof(cmd_buf) - 1);
    }
    else if (strstr((char *)buf, "ERROR\r\n"))
    {
        strncpy(cmd_buf, (char *)buf, sizeof(cmd_buf) - 1);
    }
    else if (strstr((char *)buf, "+CREG: 0,1\r\n"))
    {
        strncpy(sta_buf, (char *)buf, sizeof(sta_buf) - 1);
    }
    else if (strstr((char *)buf, "+QCCID: "))
    {
        strncpy(sta_buf, (char *)buf, sizeof(sta_buf) - 1);
    }
    else if (strstr((char *)buf, "+CSQ: "))
    {
        strncpy(sta_buf, (char *)buf, sizeof(sta_buf) - 1);
    }
    else if (strstr((char *)buf, "+QIURC: \"closed\",0"))
    {
        strncpy(sta_buf, (char *)buf, sizeof(sta_buf) - 1);
    }
    else if (strstr((char *)buf, "+QIOPEN: 0,0"))
    {
        strncpy(cmd_buf, (char *)buf, sizeof(cmd_buf) - 1);
    }
    else if (strstr((char *)buf, "CONNECT"))
    {
        strncpy(cmd_buf, (char *)buf, sizeof(cmd_buf) - 1);
    }
    else if (strstr((char *)buf, "+QHTTPPOST: 0,200"))
    {
        strncpy(cmd_buf, (char *)buf, sizeof(cmd_buf) - 1);
    }
    else if (strstr((char *)buf, "{"))
    {
        strncpy(sta_buf, (char *)buf, sizeof(sta_buf) - 1);
    }
    else if (strstr((char *)buf, "+QHTTPGET:"))
    {
        strncpy(sta_buf, (char *)buf, sizeof(sta_buf) - 1);
    }
    else if (strstr((char *)buf, "OK\r\n"))
    {
        strncpy(cmd_buf, (char *)buf, sizeof(cmd_buf) - 1);
    }

    // else if (strstr((char *)buf, ">"))
    // {
    //     strncpy(cmd_buf, (char *)buf, sizeof(cmd_buf) - 1);
    // }
    // else if (strstr((char *)buf, "SEND OK"))
    // {
    //     strncpy(cmd_buf, (char *)buf, sizeof(cmd_buf) - 1);
    // }
    // +QIURC 不需要特殊处理
}


// 处理二进制协议包
static void process_binary_packet(uint8_t *buf, uint16_t len)
{
#if 1
    // SEGGER_RTT_printf(0, "revc-> ");
    // for(int i = 0; i < len; i++) {
    //     SEGGER_RTT_printf(0, "%02X  ", buf[i]);
    // }
    // SEGGER_RTT_printf(0, "\r\n");
    LOG_PRINT_HEX(1, "REVC", buf, len);
#endif

    // 跳过包头和长度字段 (0x68 + 1字节长度)
    uint8_t *data_start = buf + 2;
    uint16_t data_len = buf[1];

    // 计算CRC (不包括包头和CRC字段)
    uint16_t calc_crc = calc_crc16(data_start, data_len);
    uint16_t received_crc = (buf[len - 2] << 8) | buf[len - 1];

    if (calc_crc == received_crc)
    {
        if (unpack_server_data(buf, len, &recv_pack) == 1)
        {
            // 解密
            decrypt_data(&recv_pack, recv_data, &recv_len);
            // 处理
            app_yun_function_recv_message(&recv_pack);
        }
    }
    else
    {
        SEGGER_RTT_TerminalOut(1, "!!!!!!!!!!!!! CRC ERR !!!!!!!!!!!!!\r\n");
    }
    // CRC校验失败可添加日志
}

// 更简洁的版本
int find_at_response_simple(const char *data, int len) 
{
    const char *pattern = "\r\nOK\r\n\r\n+QHTTPREAD: 0\r\n";
    int pattern_len = 23;
    
    if (len < pattern_len) return -1;
    
    // 从数据的最后开始比较
    if (memcmp(data + len - pattern_len, pattern, pattern_len) == 0) 
    {
        return len - pattern_len; // 返回结束标志开始的位置
    }
    
    return -1;
}

void at_recv_parser(uint8_t *back_data, uint16_t len)
{
    uint8_t buf[MAX_BIN_PACKET] = {0};  // 改为静态变量保持状态
    uint16_t buf_index = 0;
	bool in_binary_packet = false;
    uint16_t packet_len = 0;

    static uint8_t pack_buf_num = 0;
    static uint16_t pack_buf_len = 0;
    
    init_aes_cbc_key();  // 移到合适位置，确保只初始化一次

    if (ota_send_flag == 1)
    {
        if (len > 4 && back_data[len - 2] == '\r' && back_data[len - 1] == '\n')
        {
            pack_buf_num++;
            memcpy(&ota_data[pack_buf_len], back_data, len);
            pack_buf_len += len;
            if (pack_buf_num >= 2 )
            {
                pack_buf_len = pack_buf_len - 1;
				if (pack_buf_len > 34 && (ota_data[pack_buf_len-20] == 'O' ) && (ota_data[pack_buf_len-19] == 'K' ) && (ota_data[pack_buf_len-18] == '\r') && (ota_data[pack_buf_len-17] == '\n')
                                      && (ota_data[pack_buf_len-16] == '\r') && (ota_data[pack_buf_len-15] == '\n') && (ota_data[pack_buf_len-14] == '+' ) && (ota_data[pack_buf_len-13] == 'Q' )
                                      && (ota_data[pack_buf_len-12] == 'H' ) && (ota_data[pack_buf_len-11] == 'T' ) && (ota_data[pack_buf_len-10] == 'T' ) && (ota_data[pack_buf_len-9 ] == 'P' )
                                      && (ota_data[pack_buf_len-8 ] == 'R' ) && (ota_data[pack_buf_len-7 ] == 'E' ) && (ota_data[pack_buf_len-6 ] == 'A' ) && (ota_data[pack_buf_len-5 ] == 'D' )
                                      && (ota_data[pack_buf_len-4 ] == ':' ) && (ota_data[pack_buf_len-3 ] == ' ' ) && (ota_data[pack_buf_len-2 ] == '0' ) && (ota_data[pack_buf_len-1 ] == '\r')
                                      && (ota_data[pack_buf_len   ] == '\n'))
				{	
                    ota_send_flag = 0;
                }
                else
                {
                    ota_send_flag = 2;
                }
                pack_buf_num = 0;
                pack_buf_len = 0;

            }
        }
    }
    else
    {
        for (uint16_t i = 0; i < len; i++)
        {
            uint8_t current_byte = back_data[i];
            
            // 处理缓冲区溢出
            if (buf_index >= MAX_BIN_PACKET)
            {
                buf_index = 0;
                in_binary_packet = false;
                continue;
            }
            
            buf[buf_index] = current_byte;
            
            // 文本模式处理
            if (!in_binary_packet)
            {
                // 检测回车换行
                if (buf_index > 2 && buf[buf_index - 1] == '\r' && buf[buf_index] == '\n')
                {
                    process_at_response(buf, buf_index + 1);
                    buf_index = 0;
                    continue;
                }
                
                // 检测二进制包头
                if (buf[0] == PACKET_HEADER)
                {
                    in_binary_packet = true;
                }
                
                buf_index++;
            }
            // 二进制模式处理
            else
            {
                buf_index++;
                
                // 等待长度字段
                if (buf_index < 2) continue;
                
                // 获取包长度（假设第二个字节是长度）
                if (buf_index == 2)
                {
                    packet_len = buf[1] + 4;
                    if (packet_len < 4 || packet_len > MAX_BIN_PACKET)
                    {
                        // 无效包，重置
                        buf_index = 0;
                        in_binary_packet = false;
                        continue;
                    }
                }
                
                // 检查是否收到完整包
                if (buf_index == packet_len)
                {
                    process_binary_packet(buf, packet_len);
                    
                    // 处理粘包：移动剩余数据到缓冲区开头
                    uint16_t remaining = len - i - 1;
                    
                    if (remaining > 0)
                    {
                        buf_index = 0;                 
                    }
                    else
                    {
                        in_binary_packet = false;
                        break;
                    }
                }
            } 
        }  
    }
}


#if 0
void at_recv_parser(uint8_t *back_data, uint16_t len)
{
    uint8_t buf[MAX_BIN_PACKET] = {0};  // 改为静态变量保持状态
    uint16_t buf_index = 0;
	bool in_binary_packet = false;
    uint16_t packet_len = 0;

    static uint8_t pack_buf_num = 0;
    static uint16_t pack_buf_len = 0;
    
    init_aes_cbc_key();  // 移到合适位置，确保只初始化一次

    if (ota_send_flag == 1)
    {
        if (len > 4 && back_data[len - 2] == '\r' && back_data[len - 1] == '\n')
        {
            pack_buf_num++;
            memcpy(&ota_data[pack_buf_len], back_data, len);
            pack_buf_len += len;
            if (pack_buf_num >= 2 )
            {
                pack_buf_len = pack_buf_len - 1;
				if (pack_buf_len > 34 && (ota_data[pack_buf_len-20] == 'O' ) && (ota_data[pack_buf_len-19] == 'K' ) && (ota_data[pack_buf_len-18] == '\r') && (ota_data[pack_buf_len-17] == '\n')
                                       && (ota_data[pack_buf_len-16] == '\r') && (ota_data[pack_buf_len-15] == '\n') && (ota_data[pack_buf_len-14] == '+' ) && (ota_data[pack_buf_len-13] == 'Q' )
                                       && (ota_data[pack_buf_len-12] == 'H' ) && (ota_data[pack_buf_len-11] == 'T' ) && (ota_data[pack_buf_len-10] == 'T' ) && (ota_data[pack_buf_len-9 ] == 'P' )
                                       && (ota_data[pack_buf_len-8 ] == 'R' ) && (ota_data[pack_buf_len-7 ] == 'E' ) && (ota_data[pack_buf_len-6 ] == 'A' ) && (ota_data[pack_buf_len-5 ] == 'D' )
                                       && (ota_data[pack_buf_len-4 ] == ':' ) && (ota_data[pack_buf_len-3 ] == ' ' ) && (ota_data[pack_buf_len-2 ] == '0' ) && (ota_data[pack_buf_len-1 ] == '\r')
                                       && (ota_data[pack_buf_len   ] == '\n'))
				{	
                    ota_send_flag = 0;
                }
                else
                {
                    ota_send_flag = 2;
                }
                pack_buf_num = 0;
                pack_buf_len = 0;

            }
        }
    }
    else
    {
        for (uint16_t i = 0; i < len; i++)
        {
            uint8_t current_byte = back_data[i];
            
            // 处理缓冲区溢出
            if (buf_index >= MAX_BIN_PACKET)
            {
                buf_index = 0;
                in_binary_packet = false;
                continue;
            }
            
            buf[buf_index] = current_byte;
            
            // 文本模式处理
            if (!in_binary_packet)
            {
                // 检测回车换行
                if (buf_index > 2 && buf[buf_index - 1] == '\r' && buf[buf_index] == '\n')
                {
                    process_at_response(buf, buf_index + 1);
                    buf_index = 0;
                    continue;
                }
                
                // 检测二进制包头
                if (buf[0] == PACKET_HEADER)
                {
                    in_binary_packet = true;
                }
                
                buf_index++;
            }
            // 二进制模式处理
            else
            {
                buf_index++;
                
                // 等待长度字段
                if (buf_index < 2) continue;
                
                // 获取包长度（假设第二个字节是长度）
                if (buf_index == 2)
                {
                    packet_len = buf[1] + 4;
                    if (packet_len < 4 || packet_len > MAX_BIN_PACKET)
                    {
                        // 无效包，重置
                        buf_index = 0;
                        in_binary_packet = false;
                        continue;
                    }
                }
                
                // 检查是否收到完整包
                if (buf_index == packet_len)
                {
                    process_binary_packet(buf, packet_len);
                    
                    // 处理粘包：移动剩余数据到缓冲区开头
                    uint16_t remaining = len - i - 1;
                    
                    if (remaining > 0)
                    {
                        // 将剩余数据复制到缓冲区开头
                        memmove(buf, &back_data[i + 1], remaining);
                        buf_index = remaining;
                        i = 0;  // 跳过已处理的数据
                        
                        // 检查新数据是否以包头开始
                        in_binary_packet = (buf[0] == PACKET_HEADER);
                    }
                    else
                    {
                        buf_index = 0;
                        in_binary_packet = false;
                    }
                }
            } 
        }  
    }
}

#endif

int at_send_cmd(char *sbuf, char *resp, char *cbuf, int timeout)
{
    printf("%s\r\n", sbuf);
    SEGGER_RTT_TerminalOut(1, "send-> ");
    SEGGER_RTT_TerminalOut(1, sbuf);

    while (timeout > 0)
    {
        if (strstr(cbuf, resp))
        {
            SEGGER_RTT_TerminalOut(1, "revc-> ");
            SEGGER_RTT_TerminalOut(1, cbuf);
            return 0;
        }
        timeout--;
        vTaskDelay(1);
        driver_wdg_feed();
    }

    return -1;
}

int at_find_cmd(char *cbuf, char *resp, int timeout)
{
    while (timeout > 0)
    {
        if (strstr(cbuf, resp))
        {
            SEGGER_RTT_TerminalOut(1, "revc-> ");
            SEGGER_RTT_TerminalOut(1, cbuf);
            return 0;
        }
        timeout--;
        vTaskDelay(1);
    }

    return -1;
}


uint8_t get_signal_strength(void)
{
    char csq[3] = {0};
	int8_t csq_value = 0;
			
    if(at_send_cmd("AT+CSQ\r\n", "+CSQ: ", sta_buf, 2000) == 0)
    {
        memcpy(csq, sta_buf + 8, 2);
        
        csq_value = atoi(csq);
    //     if(csq_value != 99)
    //     {
    //         timeout_cnt = 0;
    //         g_t_net_data_info.net_step_sta++;
    //     }
    //     else
    //         vTaskDelay(1000);
    }
    return csq_value;
}


