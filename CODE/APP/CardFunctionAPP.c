#include "CardFunctionAPP.h"
#include "EVSFunctionAPP.h"
#include "BlueFunctionAPP.h"
#include "GlobalDataStruct.h"
#include "blue_to_charger.h"
#include "server_common.h"
#include "charger_data_struct.h"
#include "charger_to_server.h"
#include "LEDFunctionAPP.h"
#include "WSFuntionAPP.h"

#include "driver_uart7.h"
#include "driver_extflash.h"
#include "driver_intflash.h"

#include "md5_crc.h"
#include "Log.h"
#include <ctype.h>
#include "sys_config.h"

#define READ_PHYSICAL_CARD 1
#define READ_LOGICAL_CARD 2

TaskHandle_t CardTask_handler;

ts_card_data card_data;
uint8_t beep_succ[] = {0x01, 0x0F, 0x05, 0x01, 0xF4, 0x01, 0x2C, 0x01, 0xFD, 0xA2}; 			//刷卡成功 蜂鸣器
uint8_t beep_err[] = {0x01, 0x0F, 0x05, 0x03, 0x64, 0x00, 0x19, 0x00, 0x2E, 0x32};  			//刷卡失败 蜂鸣器

uint8_t read_physical_card[] = {0x01, 0x03, 0x07, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x3a, 0x14}; //读物理卡号
uint8_t read_logical_card[] = {0x01, 0x03, 0x07, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x05, 0xfa, 0x17}; //读加密卡号

// 刷卡有效标志 (1=有效)
volatile uint8_t g_card_valid_flag = 0;
// 刷卡无效标志 (1=无效)
volatile uint8_t g_card_invalid_flag = 0;

void MyMemcpy(uint8_t* buf1, uint8_t* buf2, uint16_t length)
{
    while (length--)
    {
        *(buf1++) = *(buf2++);
    }
}

bool MyMemcmp(uint8_t* str1, uint8_t* str2, uint16_t length)
{
    while (length--)
    {
        if (*(str1++) != *(str2++))
        {
            return false;
        }
    }

    return true;
}

void MyMemset(uint8_t* buf, uint8_t value, uint16_t length)
{
    while (length--)
    {
        *(buf++) = value;
    }
}

/**
 * @brief 将16字节MD5哈希转换为32字符十六进制字符串
 * @param md5 16字节MD5哈希数据
 * @param hex_str 输出的32字符十六进制字符串缓冲区
 */
void md5ToHexString(const uint8_t *md5, char *hex_str)
{
    for (int i = 0; i < 16; i++)
    {
        sprintf(hex_str + i * 2, "%02X", md5[i]);
    }

    hex_str[32] = '\0';
}

/**
 * @brief 从16字节MD5哈希生成10位卡号的BCD码
 * @param md5 16字节MD5哈希数据
 * @param bcd_output 输出的BCD码缓冲区（需至少5字节空间）
 * @return 成功返回0，失败返回-1
 */
int generateCardBCDFromMD5(const uint8_t *md5, uint8_t *bcd_output)
{
    // 检查输入参数有效性
    if (md5 == NULL || bcd_output == NULL)
    {
        return -1;
    }

    // 将MD5转换为十六进制字符串
    char hex_str[33];
    md5ToHexString(md5, hex_str);
    // 定义替换数字表
    const char digits[] = "0123456789";
    char card_number[11]; // 10位卡号 + 1位结束符

    // 提取前10个字符并处理
    for (int i = 0; i < 10; i++)
    {
        if (isdigit((unsigned char)hex_str[i]))
        {
            card_number[i] = hex_str[i];
        }
        else
        {
            card_number[i] = digits[i];
        }
    }

    // 添加字符串结束符
    card_number[10] = '\0';

    // 将卡号转换为BCD码
    for (int i = 0; i < 5; i++)
    {
        // 获取两个数字字符
        char high_nibble = card_number[2 * i];
        char low_nibble = card_number[2 * i + 1];
        // 转换为数字值
        uint8_t high_val = high_nibble - '0';
        uint8_t low_val = low_nibble - '0';
        // 组合成一个BCD字节 (高4位 + 低4位)
        bcd_output[i] = (high_val << 4) | low_val;
    }

    return 0;
}

/* 定义任务功能体函数 */
static void CardFunctionAppTask(void * pvParameters);
static void CardFunctionAppFunction(void);

/* 初始化任务 */
static void CardFunctionAppTaskInit(void)
{
    xTaskCreate(CardFunctionAppTask, "CardFunctionAppTask", 256, NULL, 14, &CardTask_handler);
}

void CardFunctionAppInit(void)
{
    CardFunctionAppTaskInit();
}

uint8_t pile_num_md5[16];

static void CardFunctionAppTask(void * pvParameters)
{
    vTaskDelay(1000);
    uint8_t output[5];
    MD5_CTX CardMd5Ctrl;
    MD5Init(&CardMd5Ctrl);
#ifdef  TEST_TOKEN
    MD5Update(&CardMd5Ctrl, charge_data_info.pile_num, 20);//test paramenter is 20
#else
#if PROJECT_TYPE
    MD5Update(&CardMd5Ctrl, charge_data_info.pile_num, 14);//test paramenter is 20
#else
    MD5Update(&CardMd5Ctrl, charge_data_info.pile_num, 20);
#endif
#endif
    MD5Final(&CardMd5Ctrl, pile_num_md5);

    //将 MD5 哈希值 pile_num_md5 转换为逻辑卡号，并存储在 output 中
    if (generateCardBCDFromMD5(pile_num_md5, output) == 0)
    {
        memcpy(charge_data_info.logic_cardnum, output, sizeof(output));

        if ((charge_data_info.logic_cardnum[0] & 0xf0) == 0)
        {
            charge_data_info.logic_cardnum[0] |= 0x40;
        }

        if ((charge_data_info.logic_cardnum[4] & 0x0f) == 0)
        {
            charge_data_info.logic_cardnum[4] |= 0x02;
        }

        // if ((charge_data_info.logic_cardnum[8 - 1] & 0x0f) == 0)
        // {
        //     charge_data_info.logic_cardnum[8 - 1] |= 0x02;
        // }
    }

    vTaskDelay(6000);

    while (1)
    {
        CardFunctionAppFunction();
        vTaskDelay(200);
    }
}


uint8_t physical_card_buf[16];  //物理卡号
static uint8_t logical_card_buf[16];   //逻辑卡号

uint16_t pnp_timeout = 0;
uint16_t mode_timeout = 0;
uint8_t cnt_aver = 0;

static void card_ctrl_process(void);
static int8_t read_card_operate(uint16_t timeout, uint8_t *data, uint8_t index);

static void CardFunctionAppFunction(void)
{
    card_ctrl_process();
}

static int8_t old_ret = -1; //记录上一次的刷卡状态
// static uint32_t first_reset_time = 0;
// static int reset_num = 0;

uint8_t mastercard[16] = {0xdd,0x9e,0x1c,0x62,0x44,0x3a,0xda,0xca,0x68,0x96,0xd2,0x94,0x8c,0x80,0x3e,0x2a};//{0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

static void card_ctrl_process(void)
{
    static uint8_t reset_num = 0;
    g_card_valid_flag = 0;
    g_card_invalid_flag = 0;
    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
    send_data_t *pSend_data = access_send_data();
    p_err_code_data p_err = get_err_code_data();
    int8_t ret = read_card_operate(400, logical_card_buf, READ_LOGICAL_CARD);

    if (p_err->err_code_bit.stop_err == 0)
    {
        led_flag_info.compatibility_start_mode = 0;
        led_flag_info.pe_mode = 0;

        if (mode_timeout < 25)
        {
            if (reset_num == 1)
            {
                charge_data_info.net_bind_flag = 1;
            }

            if (reset_num == 3)
            {
                set_ble_set_pin(1);
                pFlash_dev_save->blue_pin = 123456;
                spi_flash_sector_erase(0x280000);
                vTaskDelay(200);
                spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
                vTaskDelay(5000);
                // pFlash_dev_save->bind = 0;                    //解绑
                // memset(pFlash_dev_save->blue_uid, 0, 16);     //UID重置为0
            }

            if (reset_num == 5)
            {
                set_ble_set_pin(2);
                // spi_flash_all_erase();
                // vTaskDelay(200);
                pFlash_dev_save->blue_pin = 123456;
                pFlash_dev_save->bind = 0;                    //解绑
                memset(pFlash_dev_save->blue_uid, 0, 16);     //UID重置为0
                pFlash_dev_save->current_start_type = 0x0001;
                pFlash_dev_save->compatibility_start_mode = 0;
                pFlash_dev_save->connect_type = 0;
                pFlash_dev_save->max_current_set = 32;
                pFlash_dev_save->detect_methods = 0x01FF;
                memset(pFlash_dev_save->time_start_time, 0, 7);
                memset(pFlash_dev_save->time_stop_time, 0, 7);
                pFlash_dev_save->timed_effective_method = 0;
                spi_flash_sector_erase(0);
                vTaskDelay(1000);
                spi_flash_sector_erase(0x280000);
                vTaskDelay(200);
                spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
                vTaskDelay(5000);
                NVIC_SystemReset();
            }
        }
        else if (mode_timeout >= 25)
        {
            if (mode_timeout <= 50)//二极管兼容切换
            {
                if (pFlash_dev_save->compatibility_start_mode != 2)
                {
                    pFlash_dev_save->compatibility_start_mode = 2;//兼容模式开启
                    pSend_data->s_get_system_set.compatibility_start_mode = pFlash_dev_save->compatibility_start_mode;
                    spi_flash_sector_erase(0x280000);
                    vTaskDelay(200);
                    spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
                    vTaskDelay(200);
                    charge_data_info.pnp_mode_send_flag = 1; // 发送0x0B
                }
            }
            else if (mode_timeout <= 100) //接地兼容切换
            {
                if ((pFlash_dev_save->detect_methods & 0x0008) != 0)
                {
                    pFlash_dev_save->detect_methods &= ~(1 << 3);//将detect_methods的bit3置0
                    pSend_data->s_get_system_set.current_hardware_detection = pFlash_dev_save->detect_methods;
                    spi_flash_sector_erase(0x280000);
                    vTaskDelay(200);
                    spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
                    vTaskDelay(200);
                    charge_data_info.pnp_mode_send_flag = 1; // 发送0x0B
                }
            }
        }

        reset_num = 0;
        mode_timeout = 0;
    }

    if (ret == -1)
    {
        old_ret = -1;
        pnp_timeout = 0;
        return;
    }
    else
    {
        if (old_ret == ret)
        {
            /* 鉴权功能,即插即充 */
            if ((charge_data_info.dev_port_status != DEV_CHARGE) && memcmp(logical_card_buf, pile_num_md5, 16) == 0) //空闲
            {
                if (p_err->err_code_bit.stop_err == 1)// 只有当按下急停时刷卡才计数
                {
                    mode_timeout++;
                }

                pnp_timeout++;

                if (pnp_timeout >= 150 && p_err->err_code_bit.stop_err != 1)
                {
                    pnp_timeout = 0;
                    charge_data_info.pnp_mode_flag = !charge_data_info.pnp_mode_flag;
                    gt_firmware_pile_para.pnp_mode = charge_data_info.pnp_mode_flag;
                    gt_firmware_pile_para.pnp_flag = 0x5a;
                    gt_now_start_mode_data.start_mode_bit.plug_play_start = charge_data_info.pnp_mode_flag;
                    charge_data_info.pnp_mode_send_flag = 1; // 发送0x0B
                    pFlash_dev_save->current_start_type = gt_now_start_mode_data.start_mode_byte;
                    pSend_data->s_get_system_set.current_start_type = pFlash_dev_save->current_start_type;
                    internal_flash_erase_page(0x0803F000);
                    vTaskDelay(200);
                    internal_flash_write(0x0803F000, (uint32_t*)&gt_firmware_pile_para, sizeof(firmware_pile_para));
                    vTaskDelay(200);
                    spi_flash_sector_erase(0x280000);
                    vTaskDelay(200);
                    spi_flash_buffer_write((uint8_t *)pFlash_dev_save, 0x280000, sizeof(flash_dev_save_t)); //保存设置到flash
                    vTaskDelay(200);
                    driver_uart7_write(beep_succ, sizeof(beep_succ));
                    vTaskDelay(3000);
                }

                if (mode_timeout >= 25 && mode_timeout <= 50)//二极管兼容切换
                {
                    led_flag_info.compatibility_start_mode = 1;
                }

                if (mode_timeout >= 50 && mode_timeout <= 100) //接地兼容切换
                {
                    led_flag_info.pe_mode = 1;
                }

                return;
            }

            return;
        }
        else
        {
            old_ret = ret;
        }
    }

    if (memcmp(logical_card_buf, mastercard, 16) == 0)
    {
        g_card_valid_flag = 1;
        driver_uart7_write(beep_succ, sizeof(beep_succ));
        vTaskDelay(2000);
        g_card_valid_flag = 0;

        if (p_err->err_code_bit.stop_err)
        {
            reset_num++;
            return;
        }

        // 4g模式下的刷卡充电功能
        if ((charge_data_info.dev_port_status == DEV_IDLE)  || (charge_data_info.dev_port_status == DEV_STOP)
                || (charge_data_info.dev_port_status == DEV_BOOK))
        {
            charge_data_info.mastercard_flag = 1;
            set_charge_mode(CHARGE_START_MODE_CARD);
            uint16_t param = 5000;//charge_data_info.default_demand_cur;  // 使用默认电流（单位1A）
            Protocol_SendControlRequest(1, param);  // action=2 表示限电流启动充电
            return;
        }
        else if (charge_data_info.dev_port_status == DEV_CHARGE)
        {
            set_charge_stop_mode(1, STOP_CGARGE_AS_HAND);
            Protocol_SendControlRequest(0, 0);  // 停止充电
            SEGGER_RTT_printf(0, "Mastercard stop charge, send control request: action=0\r\n");
            return;
        }
    }

    // 判断是否为对应卡
    if (memcmp(logical_card_buf, pile_num_md5, 16) != 0)
    {
        driver_uart7_write(beep_err, sizeof(beep_err));
        g_card_invalid_flag = 1;
        vTaskDelay(2000);
        return;
    }

    // 刷卡成功
    g_card_valid_flag = 1;
    driver_uart7_write(beep_succ, sizeof(beep_succ));
    vTaskDelay(2000);
    g_card_valid_flag = 0;

    if (p_err->err_code_bit.stop_err)
    {
        reset_num++;
        return;
    }

    /*******************************************/
    // 当在绑定中关闭刷卡功能后，执行此逻辑
    /*******************************************/
    if (charge_data_info.card_mode_flag == 0 && pFlash_dev_save->bind == 1)
    {
        return;
    }

    // 4g模式下的刷卡充电功能
    if ((charge_data_info.dev_port_status == DEV_IDLE)  || (charge_data_info.dev_port_status == DEV_STOP
            || (charge_data_info.dev_port_status == DEV_BOOK)))
    {
        set_charge_mode(CHARGE_START_MODE_CARD);
    }
    else if (charge_data_info.dev_port_status == DEV_CHARGE)
    {
        set_charge_stop_mode(1, STOP_CGARGE_AS_HAND);
    }

    /*****************/
    // MD5_CTX CardMd5Ctrl;
    // MD5Init(&CardMd5Ctrl);
    // MD5Update(&CardMd5Ctrl, charge_data_info.pile_num, 20);
    // MD5Final(&CardMd5Ctrl, pile_num_md5);
    // memcpy(pile_num_md5, logical_card_buf, sizeof(pile_num_md5));
    // if(ret == 0)
    // {
    // 	if(memcmp(logical_card_buf, pile_num_md5, 16) != 0)
    // 	{
    // 		driver_uart7_write(beep_err, sizeof(beep_err));
    //         g_card_invalid_flag = 1;
    // 		vTaskDelay(1000);
    // 		return;
    // 	}
    //     g_card_valid_flag = 1;
    //     // 4g模式下的刷卡充电功能
    // 	if((charge_data_info.dev_port_status == DEV_IDLE) || (charge_data_info.dev_port_status == DEV_BOOK) ||
    // 	   (charge_data_info.dev_port_status == DEV_STOP))
    // 	{
    // 		gt_evs_ctrl.evs_event.event_ctrl_flag = 1; 		//启动事件
    // 		gt_evs_ctrl.evs_event.event_start_type = 1; 	//启动方式为刷卡
    // 	}
    // 	else if(charge_data_info.dev_port_status == DEV_CHARGE)
    // 	{
    // 		gt_evs_ctrl.evs_event.event_ctrl_flag = 3; 		//停止事件
    // 		gt_evs_ctrl.evs_event.event_stop_reason	 = POST_CART_STOP; 	//停止原因为刷卡
    // 	}
    // 	driver_uart7_write(beep_succ, sizeof(beep_succ));
    // 	vTaskDelay(1000);
    // 	/* 鉴权功能 */
    // 	if(charge_data_info.dev_port_status == DEV_IDLE) //空闲
    // 	{
    // 		pnp_timeout++;
    // 		if(pnp_timeout >= 60)
    // 		{
    // 			pnp_timeout = 0;
    // 			charge_data_info.pnp_mode_flag = !charge_data_info.pnp_mode_flag;
    //             gt_firmware_pile_para.pnp_mode = charge_data_info.pnp_mode_flag;
    //             gt_firmware_pile_para.pnp_flag = 0x5a;
    //             internal_flash_erase_page(0x0803F000);
    //             vTaskDelay(200);
    //             internal_flash_write(0x0803F000, (uint32_t*)&gt_firmware_pile_para, sizeof(firmware_pile_para));
    //             vTaskDelay(200);
    // 			driver_uart7_write(beep_succ, sizeof(beep_succ));
    // 			vTaskDelay(3000);
    // 		}
    // 		return;
    // 	}
    // 	//充电功能
    // 	if((charge_data_info.dev_port_status == DEV_START) || (charge_data_info.dev_port_status == DEV_BOOK) ||
    // 	   (charge_data_info.dev_port_status == DEV_STOP))
    // 	{
    // 		gt_evs_ctrl.evs_event.event_ctrl_flag = 1; 		//启动事件
    // 		gt_evs_ctrl.evs_event.event_start_type = 1; 	//启动方式为刷卡
    // 	}
    // 	else if(charge_data_info.dev_port_status == DEV_CHARGE)
    // 	{
    // 		gt_evs_ctrl.evs_event.event_ctrl_flag = 3; 		//停止事件
    // 		gt_evs_ctrl.evs_event.event_stop_reason	 = POST_CART_STOP; 	//停止原因为刷卡
    // 	}
    // }
    // 	// 刷卡滤波
    // cnt_aver++;
    // if(cnt_aver >= 5)
    // {
    // 	cnt_aver = 0;
    // 	pnp_timeout = 0;
    //     charge_data_info.card_data_flag = 0;
    // }
}


static int8_t read_card_operate(uint16_t timeout, uint8_t *data, uint8_t index)
{
    uart7_data.flag = 0;
    driver_uart7_write(read_logical_card, sizeof(read_logical_card));

    while (timeout > 0)
    {
        timeout--;

        if (uart7_data.flag == 1)
        {
            uart7_data.flag = 0;

            if ((uart7_data.length == 22) && (uart7_data.data[1] == 3) && (uart7_data.data[3] == 0))
            {
                MyMemcpy(data, uart7_data.data + 4, 16);
                return 0;
            }
            else if ((uart7_data.length == 6) && (uart7_data.data[1] == 3))
            {
                if (uart7_data.data[3] == 2)
                {
                    return 1;
                }
            }

            break;
        }

        vTaskDelay(1);
    }

    return -1;
}
