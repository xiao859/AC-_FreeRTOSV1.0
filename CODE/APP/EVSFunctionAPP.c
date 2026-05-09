#include "EVSFunctionAPP.h"
#include "GlobalDataStruct.h"
#include "driver_adc.h"
#include "driver_pwm.h"
#include "driver_extflash.h"
#include "server_common.h"
#include "MeterFunctionAPP.h"
#include "ERRFunctionAPP.h"
#include "charger_data_struct.h"
#include "driver_gpio.h"
#include "BlueFunctionAPP.h"
#include "LEDFunctionAPP.h"
#include "Log.h"
#include "WSFuntionAPP.h"

#include "sys_config.h"

#define EXCLUDED_FAULTS_MASK ((1 << 0) | (1 << 1) | (1 << 2))  // 对应 vol_out_err, vol_low_err, cur_out_err
// 用于刨除过压欠压过流的bit

static void cp_value_task(void);    //cp电压采集
static void charing_ka_task(void);


TaskHandle_t EVSTask_handler;

static void evs_ctrl_process(void);

evs_ctrl gt_evs_ctrl;
evs_state gt_evs_state;

uint8_t charge_cnt_flag;

uint16_t cur_temp = 0;

static uint8_t ka_ouput_flag = 0;

uint16_t get_pwm_value(uint16_t value)
{
    uint16_t temp = 0;

    if ((value == 0) || (value == 100))
    {
        return 1000;
    }

    temp = value * 100 / 6;
#ifdef	POWER35KW

    if (temp > 266)
    {
        temp = 266;
    }

#else

    if (temp > 533)
    {
        temp = 533;
    }

#endif
    return temp;
}
/****************************************************************/
/* 预约充电逻辑 */
// 检查预约开始函数
static int8_t check_booking_conditions(void)
{
    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
    uint32_t current_ts = gt_sys_rtc_time.rtc_s;
    uint32_t target_ts = charge_data_info.book_start_time;

    // 没有预约直接返回
    if (charge_data_info.book_flag != 1)
    {
        charge_data_info.dev_port_status = DEV_IDLE;
        led_flag_info.book_flag = 0; // 预约灯语关
        return 0;
    }

    // 开始时间和结束时间相等时直接返回
    if (exitflash_para.start_book_time_s == exitflash_para.end_book_time_s)
    {
        charge_data_info.dev_port_status = DEV_IDLE;
        led_flag_info.book_flag = 0; // 预约灯语关
        return 0;
    }

    // 没有对时直接返回
    if (charge_data_info.check_the_time == 0)
    {
        charge_data_info.dev_port_status = DEV_IDLE;
        led_flag_info.book_flag = 0; // 预约灯语关
        return 0;
    }

    // 立即启动时直接返回
    if (charge_data_info.right_now_start == 1)
    {
        led_flag_info.book_flag = 0; // 预约灯语关
        return 0;
    }

    // 计算实际启动时间（考虑延迟）
    if (charge_data_info.delay_start > 0)
    {
        target_ts += (charge_data_info.delay_start * 60);
    }

    // 单次预约逻辑
    if (pFlash_dev_save->timed_effective_method == 1)
    {
        // 检查是否到达预约时间
        if (current_ts >= target_ts && target_ts != 0)
        {
            charge_data_info.dev_port_status = DEV_IDLE; // 预约时间内状态为非预约
            return 1;
        }
        else
        {
            charge_data_info.dev_port_status = DEV_BOOK; // 预约时间外状态为预约
            return -1;
        }
    }
    // 每天重复预约逻辑
    else if (pFlash_dev_save->timed_effective_method == 2)
    {
        // 获取当天已过去秒数
        uint32_t today_base_ts = get_today_time_seconds(0, 0, 0); // 当天0点时间戳
        uint32_t current_seconds_in_day = current_ts - today_base_ts;
        uint32_t start_book_time_s = exitflash_para.start_book_time_s;
        uint32_t end_book_time_s = exitflash_para.end_book_time_s;
        bool is_in_booking_time = false;

        // 跨天情况处理：结束时间 < 开始时间（如20:00开始，07:00结束）
        if (end_book_time_s < start_book_time_s)
        {
            // 当前时间在开始时间之后（晚上时段）或者在结束时间之前（早上时段）
            if (current_seconds_in_day >= start_book_time_s || current_seconds_in_day <= end_book_time_s)
            {
                is_in_booking_time = true;
            }
        }
        else
        {
            // 正常情况：结束时间 >= 开始时间
            // 检查是否到达当天预约时间，并且要小于当天结束时间
            if (current_seconds_in_day >= start_book_time_s && current_seconds_in_day <= end_book_time_s)
            {
                is_in_booking_time = true;
            }
        }

        if (is_in_booking_time)
        {
            charge_data_info.dev_port_status = DEV_IDLE; // 预约时间内状态为非预约
            return 1;
        }
        else
        {
            charge_data_info.dev_port_status = DEV_BOOK; // 预约时间外状态为预约
            return -1;
        }
    }

    // 默认情况
    charge_data_info.dev_port_status = DEV_IDLE;
    return 0;
}

// 检查预约结束函数
static int8_t check_booking_end_conditions(void)
{
    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
    uint32_t current_ts = gt_sys_rtc_time.rtc_s;
    uint32_t target_end_ts = charge_data_info.book_end_time;

    // 当立即启动标志为1时或无预约或未进行对时，直接返回不结束
    // 立即启动标志只生效一次
    if (charge_data_info.right_now_start == 1 || charge_data_info.book_flag != 1 || charge_data_info.check_the_time == 0)
    {
        return 0;
    }

    // 单次预约结束逻辑
    if (pFlash_dev_save->timed_effective_method == 1)
    {
        // 检查是否到达单次预约结束时间
        if (current_ts >= target_end_ts)
        {
            return 1; // 需要结束充电
        }
    }
    // 每天重复预约结束逻辑
    else if (pFlash_dev_save->timed_effective_method == 2)
    {
        // 获取当天已过去秒数
        uint32_t today_base_ts = get_today_time_seconds(0, 0, 0); // 当天0点时间戳
        uint32_t current_seconds_in_day = current_ts - today_base_ts;
        uint32_t start_book_time_s = exitflash_para.start_book_time_s;
        uint32_t end_book_time_s = exitflash_para.end_book_time_s;

        // 跨天情况处理
        if (end_book_time_s < start_book_time_s)
        {
            // 只有在早上时段且超过结束时间，并且不在晚上开始时段才结束
            if (current_seconds_in_day > end_book_time_s && current_seconds_in_day < start_book_time_s)
            {
                return 1; // 需要结束充电
            }
        }
        else
        {
            // 正常情况：检查是否到达当天预约结束时间
            if (current_seconds_in_day > end_book_time_s)
            {
                return 1; // 需要结束充电
            }
        }
    }

    return 0; // 不需要结束充电
}

// 启动标志函数
static int8_t set_charge_start(void)
{
    if (charge_data_info.result_flag == 1 || (charge_data_info.connect_flag == 0
            && gt_evs_ctrl.evs_event.event_start_type != 0) || charge_data_info.mastercard_flag == 1)
    {
        if (charge_data_info.connect_flag == 0 || charge_data_info.mastercard_flag == 1)
        {
            charge_data_info.offline_start_flag = 1;
        }

        uint32_t timeaaa = xTaskGetTickCount();
        SEGGER_RTT_printf(0,
                          "TIME: %d|Error: gordon set_charge_start charge_data_info.result_flag:%d charge_data_info.connect_flag:%d gt_evs_ctrl.evs_event.event_start_type:%d charge_data_info.mastercard_flag:%d\r\n",
                          timeaaa, charge_data_info.result_flag, charge_data_info.connect_flag, gt_evs_ctrl.evs_event.event_start_type,
                          charge_data_info.mastercard_flag);
        set_charge_start_mode(1, gt_evs_ctrl.evs_event.event_start_type);
        charge_data_info.result_flag = 0;
        charge_data_info.mastercard_flag = 0;
        return 0;
    }

    return -1;
}


// app真正启动标志函数
static int8_t set_charge_app_real_start(void)
{
    if (gt_evs_ctrl.evs_event.event_start_type == CHARGE_START_MODE_APP)
    {
        charge_data_info.app_real_start_flag = 1;
        vTaskDelay(10);
        set_charge_start_mode(1, CHARGE_START_MODE_APP);
        return 0;
    }

    return -1;
}

bool gt_start_mode_sent = false;

// 获取启动事件
static void gt_charge_start_mode(void)
{
    if (gt_start_mode_sent)
    {
        return;
    }

    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();

    if (charge_data_info.pnp_mode_flag == 1)
    {
        set_charge_mode(CHARGE_START_MODE_PNP);
        gt_start_mode_sent = true;
    }
    else if ((blue_info_data.slave_device.connect_flag) &&  //蓝牙连接
             (pFlash_dev_save->current_start_type & 0x0008) &&  //无感打开
             (pFlash_dev_save->bind == 1))  //设备绑定
    {
        set_charge_mode(CHARGE_START_MODE_BLUE_NO_SENSE);
        gt_start_mode_sent = true;
    }
}

void reset_start_mode(void)
{
    gt_start_mode_sent = false;
}

/****************************************************************/

// 短路保护逻辑 短路：0  正常：1
uint8_t short_circuit_protect(void)
{
    static uint16_t cnt = 0;
    ptsGPIOOutputData pOutput = GetGPIOOutputData();
    PtsGPIOInputData pInput = GetGPIOInputData();
    pOutput->GPIOOutDataBit.KA_L = pOutput->GPIOOutDataBit.KA_N = 0;
    uint32_t timeaaa = xTaskGetTickCount();
    SEGGER_RTT_printf(0, "TIME: %d|Error: short_circuit_protect: The KA_LN to opens, KA_N:%d\r\n", timeaaa,
                      pOutput->GPIOOutDataBit.KA_N);
    driver_gpio_write(&pOutput->GPIOOutDataByte);
    ka_ouput_flag = 0;
    vTaskDelay(1500);
    pOutput->GPIOOutDataBit.SCP_DR = 1; //打开短路保护继电器
    timeaaa = xTaskGetTickCount();
    SEGGER_RTT_printf(0, "TIME: %d|Error: short_circuit_protect: The SCP_DR is pull-in, SCP_DR:%d\r\n", timeaaa,
                      pOutput->GPIOOutDataBit.SCP_DR);
    driver_gpio_write(&pOutput->GPIOOutDataByte);
    vTaskDelay(500);
    driver_gpio_read(&pInput->GPIOInputDataByte);

    if (pInput->GPIOInputDataBit.SCP == 0) //出现故障
    {
        cnt++;

        if (cnt >= 2)
        {
            pOutput->GPIOOutDataBit.SCP_DR = 0; //关闭短路保护继电器
            driver_gpio_write(&pOutput->GPIOOutDataByte);
            vTaskDelay(200);
            return 0;
        }
    }

    if (pInput->GPIOInputDataBit.SCP == 1) //未出现故障
    {
        cnt = 0;
        pOutput->GPIOOutDataBit.SCP_DR = 0;
        driver_gpio_write(&pOutput->GPIOOutDataByte);
        vTaskDelay(1000);
        return 1;
    }
}

/*****************************************************************************/
static void cp_value_task(void)
{
    p_collect_value p = get_collect_value();
    p->cp_value = get_cp_value(get_pwm_value(charge_data_info.demand_cur));

    if (p->temp_value >= 50)
    {
        p->cp_value = p->cp_value - 600;
    }
}

/* 充电控制 */
static void charing_ka_task(void)
{
    p_charge_manger p = get_charge_manger();
    ptsGPIOOutputData pOutput = GetGPIOOutputData();

    // 校准时候关闭继电器控制
    // 信号继电器不充电时吸合，位于充电继电器中间好测粘连，还有利于绝缘检测
    if (gt_meter_info.cal_realyopen_flag != 1)
    {
        if (p->crtl == 0x01)
        {
            if (0 == ka_ouput_flag)
            {
                pOutput->GPIOOutDataBit.SCP_DR = 0;
                uint32_t timeaaa = xTaskGetTickCount();
                SEGGER_RTT_printf(0, "TIME: %d|Error: KA_L and KA_N to opens SCP_DR\r\n", timeaaa);
                driver_gpio_write(&pOutput->GPIOOutDataByte);
                vTaskDelay(1500);
                timeaaa = xTaskGetTickCount();
                SEGGER_RTT_printf(0, "TIME: %d|Error: KA_L and KA_N is pull-in\r\n", timeaaa);
            }

            ka_ouput_flag = 1;
            pOutput->GPIOOutDataBit.KA_L = pOutput->GPIOOutDataBit.KA_N = 1;
            driver_gpio_write(&pOutput->GPIOOutDataByte);
        }
        else if ((p->crtl == 0x00) || (cperr_relay_flag == 1))
        {
            p->crtl = 0x00;
            cperr_relay_flag = 0;
            pOutput->GPIOOutDataBit.KA_L = pOutput->GPIOOutDataBit.KA_N = 0;
            pOutput->GPIOOutDataBit.SING_REL = 1;

            if (ka_ouput_flag == 1)
            {
                uint32_t timeaaa = xTaskGetTickCount();
                SEGGER_RTT_printf(0, "TIME: %d|Error: KA_L and KA_N is opens\r\n", timeaaa);
            }

            ka_ouput_flag = 0;
            driver_gpio_write(&pOutput->GPIOOutDataByte);
        }
    }
}



/*****************************************************************************/
/* 定义任务功能体函数 */
static void EVSFunctionAppTask(void * pvParameters);
static void EVSFunctionAppFunction(void);

/* 初始化任务 */
static void EVSFunctionAppTaskInit(void)
{
    xTaskCreate(EVSFunctionAppTask, "EVSFunctionAppTask", 1024, NULL, 12, &EVSTask_handler);
}

void EVSFunctionAppInit(void)
{
    EVSFunctionAppTaskInit();
}

static void EVSFunctionAppTask(void * pvParameters)
{
    spi_flash_buffer_read((uint8_t *)&cp_fix_save, 0x310000, sizeof(cp_fix_save_t));

    while (1)
    {
        //driver_pwm_value(get_pwm_value(charge_data_info.demand_cur));	//发送pwm
        EVSFunctionAppFunction();
        //cp_value_task();
        charing_ka_task();
        vTaskDelay(5);
    }
}

static void EVSFunctionAppFunction(void)
{
    evs_ctrl_process();
}
/*******************************************************************************/
uint8_t get_cp_state(void)
{
    p_collect_value p = get_collect_value();

    if ((p->cp_value > MIN12V) && (p->cp_value < MAX12V))
    {
        return 0;
    }
    else if ((p->cp_value > MIN9V) && (p->cp_value < MAX9V))
    {
        return 1;
    }
    else if ((p->cp_value > MIN6V) && (p->cp_value < MAX6V))
    {
        return 2;
    }
    else
    {
        return 0xff;
    }
}

uint8_t is_operation_failed(void)
{
    p_err_code_data p_err = get_err_code_data();

    // 故障上传故障状态
    if (p_err->err_code_byte != 0)
    {
        //gt_charge_manger.gun_sta = GUN_STATUS_GUNFAIL;
        charge_data_info.dev_port_status = DEV_FAULT;
        return 1;
    }

    return 0;
}

chargeStopState_type chargeStopState = {0};

/*
 * 0:无停止事件，1：9V或超时，-1：故障停止或其他停止事件
 */
int8_t processChargeStopCheck(void)
{
    if (!chargeStopState.is_checking) // 处理事件，-1为异常事件，1为正常事件
    {
        // 检查是否需要开始检查
        if (gt_evs_ctrl.evs_event.event_stop_reason == STOP_CHARGE_AS_APP  ||
                gt_evs_ctrl.evs_event.event_stop_reason == STOP_CGARGE_AS_TIME ||
                gt_evs_ctrl.evs_event.event_stop_reason == STOP_CGARGE_AS_HAND ||
                gt_evs_ctrl.evs_event.event_stop_reason == STOP_CGARGE_AS_SOC  ||
                gt_evs_ctrl.evs_event.event_stop_reason == CHG_START_FAIL_PILOT_OFF)
        {
            chargeStopState.is_checking = 1;
            chargeStopState.counter = 0;
            chargeStopState.last_check_time = xTaskGetTickCount();
        }
        else if (gt_evs_ctrl.evs_event.event_stop_reason == 0)
        {
            return 0;
        }
        else
        {
            return -1;
        }
    }
    else
    {
        // 正在进行检查
        TickType_t current_time = xTaskGetTickCount();

        if (current_time - chargeStopState.last_check_time >= pdMS_TO_TICKS(10))
        {
            chargeStopState.last_check_time = current_time;
            chargeStopState.counter++;

            if (get_cp_state() != 2 || chargeStopState.counter >= 430)
            {
                // 检查完成
                chargeStopState.is_checking = 0;
                return 1;
                // 执行后续操作
            }
        }
    }

    return 0;
}
/*****************************************************************************/
/* 蓝牙无感/即插即充拔枪恢复判断函数 */
static uint8_t recovery_flag = 0;

//设置接口
void set_recovery_flag(uint8_t flag)
{
    if (flag <= 1)
    {
        recovery_flag = flag;
    }
}

static void recovery_judgment_check(void)
{
    if (recovery_flag == 1)
    {
        if (get_cp_state() == 0) //拔枪恢复
        {
            reset_start_mode();
            recovery_flag = 0;
        }
        else
        {
            gt_start_mode_sent = true; //不允许允许蓝牙无感/即插即充使用
        }
    }
    else
    {
        if (get_cp_state() == 0) //拔枪恢复
        {
            reset_start_mode();
            recovery_flag = 0;
        }
    }
}

/*****************************************************************************/
/* 网络连接检测 */
static uint8_t wait_for_network_if_needed(void)
{
    static uint32_t wait_start_time = 0;
    static uint8_t is_waiting = 0;

    // 如果网络已连接，无需等待
    if (charge_data_info.first_heart_flag == 1)
    {
        is_waiting = 0;
        return 1; // 网络已连接
    }

    // 如果需要等待但还未开始，设置等待标志和开始时间
    if (is_waiting == 0)
    {
        is_waiting = 1;
        wait_start_time = xTaskGetTickCount();
    }

    // 如果在等待中
    if (is_waiting == 1)
    {
        uint32_t current_time = xTaskGetTickCount();
        uint32_t elapsed_time = (current_time - wait_start_time);

        // 检查是否超时（30秒）
        if (elapsed_time >= 30000)
        {
            elapsed_time = 30000;
            return 0; // 超时，继续
        }

        return 2; // 仍在等待
    }

    return 0; // 未在等待
}

/*****************************************************************************/
static void evs_ctrl_process(void)
{
    p_err_code_data p_err = get_err_code_data();
    PtsGPIOInputData pInput = GetGPIOInputData();
    ptsGPIOOutputData pOutput = GetGPIOOutputData();
    pcharge_stat_t charge_sta = gt_charge_state();
    static uint32_t car_stop_timeout = 0;
    static uint32_t car_stop_timeout2 = 0;
    static uint16_t dioecnt = 0;
    static uint32_t pause_stop_timeout = 0;
    static uint32_t startcnt = 0;
    flash_dev_save_t *pFlash_dev_save = access_flash_dev_save();
    // 用于接收CP处于哪一步
    uint8_t cp_state = 0;
    // 控制步骤
    static evs_state step_sta = {EVS_STEP_DVICEIDLE};

    if (step_sta != EVS_STEP_SHORTTEST)
    {
        pOutput->GPIOOutDataBit.SCP_DR = 0;
        driver_gpio_write(&pOutput->GPIOOutDataByte);
    }

    //	//插枪判断
    //	if((get_cp_state() == 1) || (get_cp_state() == 2))
    //	{
    //		charge_data_info.is_insert = 1;
    //	}
    //	else if (get_cp_state() == 0xff)
    //    {
    //		// LOG_PRINT("INFO","evs cp err\r\n");
    //    }
    //    else
    //    {
    //        charge_data_info.is_insert = 0;
    //    }
    recovery_judgment_check();
#if (PROJECT_TYPE == 0)

    // 检查是否需要等待网络连接,只在上电后检查一次
    if (charge_data_info.dev_port_status != DEV_CHARGE)
    {
        uint8_t wait_result = wait_for_network_if_needed();

        if (wait_result == 2)
        {
            // 仍在等待中，直接返回，不进行后续状态切换
            return;
        }
    }

#endif

    // if (evs_state_machine(step_sta) == 1)
    // {
    //     startcnt++;
    //     if (startcnt >= 212)//1.5s
    //     {
    //         startcnt = 0;
    //     }
    //     else
    //     {
    //         return;
    //     }
    // }

    switch (step_sta)
    {
    // 空闲状态
    case EVS_STEP_DVICEIDLE:
    {
        //            if (charge_data_info.is_insert == 1)
        //            {
        //                step_sta = EVS_STEP_INSERTGUN;
        //            }
        if (ws_heart_status == WS_STATUS_READY)
        {
            step_sta = EVS_STEP_INSERTGUN;
        }

        if (is_operation_failed() == 1)
        {
        }
        else
        {
            charge_data_info.dev_port_status = DEV_IDLE; //空闲
        }

        if (pFlash_dev_save->timed_effective_method == 2) //如果每天标志存在，且在预约时间段之外就将预约标志打开
        {
            charge_data_info.book_flag = 1;
        }

        // 枪和桩都是空闲状态
        // reset_start_mode();
        reset_start_flag();
        charge_data_info.duration = 0;
        charge_data_info.result_flag = 0;
        charge_data_info.mastercard_flag = 0;
        gt_evs_ctrl.evs_event.event_ctrl_flag = 0;
        gt_evs_ctrl.evs_event.event_start_type = 0;
        gt_evs_ctrl.evs_event.event_stop_reason = 0;
        gt_charge_manger.gun_sta = GUN_STATUS_GUNIDLE;
        break;
    }

    // 12V - 9V 插枪
    case EVS_STEP_INSERTGUN:
    {
        int8_t check_book_flag = 0;
        gt_charge_manger.gun_sta = GUN_STATUS_GUNIN;

        //        cp_state = get_cp_state();

        //        // 回到桩空闲状态
        //        if (cp_state == 0)
        //        {
        //            step_sta = EVS_STEP_DVICEIDLE;
        //            return;
        //        }

        // 判断故障
        if (is_operation_failed() == 1)
        {
            gt_evs_ctrl.evs_event.event_stop_reason = DEV_FAULT_STOP;
            driver_pwm_value(get_pwm_value(100));
            // 关继电器
            gt_charge_manger.crtl = 0;
            step_sta = EVS_STEP_TAKEGUN; // 跳转至拔枪状态
            Protocol_SendControlRequest(0, 0);  // 停止充电
            SEGGER_RTT_printf(0, "Mastercard stop charge, send control request: action=0\r\n");
            return;
        }

        check_book_flag = check_booking_conditions();
        //获取启动事件
        gt_charge_start_mode();

        if (check_book_flag == 1 || check_book_flag == 0)// 1:到达预约时间 0:无预约
        {
            //启动方式
            start_methods(); // 有预约时，当预约时间到才发主动启动

            if (check_book_flag == 1)
            {
                set_charge_app_real_start();
            }

            set_charge_start();
        }

        if (ws_heart_status == WS_STATUS_CHARG)//(gt_evs_ctrl.evs_event.event_ctrl_flag == 1)control_request_state
        {
            charge_data_info.dev_port_status = DEV_START; //启动中
            gt_evs_ctrl.evs_event.event_ctrl_flag = 0;
            led_flag_info.book_flag = 0; // 预约灯语关
            step_sta = EVS_STEP_RELAYTEST;
            start_event_init_data();
            return;
        }

        break;
    }

    //检测是否有继电器粘连
    case EVS_STEP_RELAYTEST:
    {
        //        cp_state = get_cp_state();

        //        if (cp_state == 0) // 12V
        //        {
        //            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_PILOT_OFF;
        //            driver_pwm_value(get_pwm_value(100));
        //            // 关继电器
        //            gt_charge_manger.crtl = 0;
        //            step_sta = EVS_STEP_CHARGSTOP; // 跳转至停止状态
        //            return;
        //        }
        if (is_operation_failed() == 1)
        {
            gt_evs_ctrl.evs_event.event_stop_reason = DEV_FAULT_STOP;
            driver_pwm_value(get_pwm_value(100));
            // 关继电器
            gt_charge_manger.crtl = 0;
            step_sta = EVS_STEP_CHARGSTOP; // 跳转至停止状态
            Protocol_SendControlRequest(0, 0);  // 停止充电
            SEGGER_RTT_printf(0, "Mastercard stop charge, send control request: action=0\r\n");
            return;
        }

        static uint8_t relay_err_cnt = 0;

        if (p_err->err_code_bit.ac_relay_err == 0) // 无粘连
        {
            relay_err_cnt++;

            if (relay_err_cnt >= 50)
            {
                relay_err_cnt = 0;
                vTaskDelay(1000);
#if (HARDWARE_CONFIG == 1 )
                step_sta = EVS_STEP_SHORTTEST;
#else
                step_sta = EVS_STEP_DIODETEST;
#endif
            }
        }
        else
        {
            relay_err_cnt = 0;
            driver_pwm_value(get_pwm_value(100));
            gt_charge_manger.crtl = 0;
            charge_data_info.dev_port_status = DEV_PAUSE; //故障
            step_sta = EVS_STEP_CHARGSTOP; // 跳转至停止状态
            return;
        }

        break;
    }

    //检测是否有短路故障
    case EVS_STEP_SHORTTEST:
    {
        //        // 拔枪停止
        //        cp_state = get_cp_state();

        //        if (cp_state == 0) // 12V
        //        {
        //            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_PILOT_OFF;
        //            driver_pwm_value(get_pwm_value(100));
        //            // 关继电器
        //            gt_charge_manger.crtl = 0;
        //            step_sta = EVS_STEP_CHARGSTOP; // 跳转至停止状态
        //            return;
        //        }
        if (is_operation_failed() == 1)
        {
            gt_evs_ctrl.evs_event.event_stop_reason = DEV_FAULT_STOP;
            driver_pwm_value(get_pwm_value(100));
            // 关继电器
            gt_charge_manger.crtl = 0;
            step_sta = EVS_STEP_CHARGSTOP; // 跳转至停止状态
            Protocol_SendControlRequest(0, 0);  // 停止充电
            SEGGER_RTT_printf(0, "Mastercard stop charge, send control request: action=0\r\n");
            return;
        }

        uint8_t short_ciur_ret = 0;
        short_ciur_ret = short_circuit_protect();

        if (short_ciur_ret == 1)
        {
            pOutput->GPIOOutDataBit.SCP_DR = 0;
            driver_gpio_write(&pOutput->GPIOOutDataByte);
            vTaskDelay(2000);

            if (pFlash_dev_save->compatibility_start_mode == 2)
            {
                step_sta = EVS_STEP_CHARGING;
            }
            else
            {
                step_sta = EVS_STEP_DIODETEST; //未出现短路故障
            }

            break;
        }
        else if (short_ciur_ret == 0)
        {
            driver_pwm_value(get_pwm_value(100));
            // 关继电器
            gt_charge_manger.crtl = 0;
            step_sta = EVS_STEP_CHARGSTOP; // 跳转至停止状态
            charge_data_info.dev_port_status = DEV_PAUSE; //故障
            pOutput->GPIOOutDataBit.SCP_DR = 0;
            driver_gpio_write(&pOutput->GPIOOutDataByte);
            vTaskDelay(1000);
            p_err->err_code_bit.scp_err = 1;//发生短路故障
            return;
        }

        break;
    }

    //检测车端是否有二极管
    case EVS_STEP_DIODETEST:
    {
        //        cp_state = get_cp_state();

        //        if (cp_state == 0) // 12V
        //        {
        //            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_PILOT_OFF;
        //            driver_pwm_value(get_pwm_value(100));
        //            // 关继电器
        //            gt_charge_manger.crtl = 0;
        //            step_sta = EVS_STEP_CHARGSTOP; // 跳转至停止状态
        //            return;
        //        }
        if (is_operation_failed() == 1)
        {
            gt_evs_ctrl.evs_event.event_stop_reason = DEV_FAULT_STOP;
            driver_pwm_value(get_pwm_value(100));
            // 关继电器
            gt_charge_manger.crtl = 0;
            step_sta = EVS_STEP_CHARGSTOP; // 跳转至停止状态
            Protocol_SendControlRequest(0, 0);  // 停止充电
            SEGGER_RTT_printf(0, "Mastercard stop charge, send control request: action=0\r\n");
            return;
        }

        //主动停止 停止触发事件需要对应启动方式
        if (gt_evs_ctrl.evs_event.event_ctrl_flag == 3)
        {
            //停止原因为主动停止/故障停止事件中
            step_sta = EVS_STEP_CHARGSTOP;
            return;
        }

//        if ((get_cp_state() == 2) || (get_cp_state() == 1))
//        {
//            driver_pwm_value(get_pwm_value(charge_data_info.demand_cur));	//发送pwm

//            //发PWM,判断是否有二极管存在
//            if (pInput->GPIOInputDataBit.DiodeDetc == 0)
//            {
//                dioecnt++;

//                if (dioecnt >= 500)
//                {
//                    dioecnt = 0;
//                    p_err->err_code_bit.cp_no_diode_err = 1;
//                    gt_evs_ctrl.evs_event.event_stop_reason = DEV_FAULT_STOP;
//                    charge_data_info.dev_port_status = DEV_PAUSE; //故障
//                    step_sta = EVS_STEP_CHARGSTOP;
//                    return;
//                }
//            }

//            if (GPIOInputData.GPIOInputDataBit.DiodeDetc == 1)
//            {
//                dioecnt = 0;
//                self_check_done = 2;
                step_sta = EVS_STEP_CHARGING;
//            }
//        }

        break;
    }

    // 充电状态 不代表实际是6V
    case EVS_STEP_CHARGING:
    {
        //        cp_state = get_cp_state();

        //        if (cp_state == 0) // 12V
        //        {
        //            driver_pwm_value(get_pwm_value(100));
        //            // 关继电器
        //            gt_charge_manger.crtl = 0;
        //            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_PILOT_OFF;
        //            step_sta = EVS_STEP_CHARGSTOP; // 跳转至停止状态
        //            return;
        //        }

        // 默认最大功率设置
        if (charge_data_info.default_power_flag == 1)
        {
            if (charge_data_info.pow_start_time > 0)
            {
                if (gt_sys_rtc_time.rtc_s >= charge_data_info.pow_start_time)
                {
                    cur_temp = charge_data_info.demand_cur;
                    charge_data_info.demand_cur = charge_data_info.default_demand_cur;
                }
            }

            if (charge_data_info.pow_end_time > 0)
            {
                if (gt_sys_rtc_time.rtc_s >= charge_data_info.pow_end_time)
                {
                    charge_data_info.demand_cur = cur_temp;
                    cur_temp = 0;
                    charge_data_info.default_power_flag = 0;
                }
            }
        }

        //主动停止 停止触发事件需要对应启动方式
        if (gt_evs_ctrl.evs_event.event_ctrl_flag == 3)
        {
            //停止原因为主动停止/故障停止事件中
            step_sta = EVS_STEP_CHARGSTOP;
            return;
        }

        //minipice主动停止
        if (ws_err_code != WS_ERR_IDLE)
        {
            //停止原因为主动停止/故障停止事件中
            step_sta = EVS_STEP_CHARGSTOP;
            return;
        }

        //     //余额不足停止
        //     if(gt_meter_info.amt >= (charge_data_info.start_Account_balance - 0.5f))
        //     {
        //         step_sta = EVS_STEP_CHARGSTOP;

        //         gt_evs_ctrl.evs_event.event_stop_reason = STOP_CGARGE_AS_LOW_MONEY;
        //         return;

        //电量到停
        // if(charge_data_info.start_ele_limit > 0)
        if (charge_data_info.charging_energy > 0)
        {
            if (gt_meter_info.pq >=  charge_data_info.charging_energy)
                // if(gt_meter_info.pq >=  charge_data_info.start_ele_limit)
            {
                step_sta = EVS_STEP_CHARGSTOP;
                gt_evs_ctrl.evs_event.event_stop_reason = STOP_CGARGE_AS_LOW_ELE;
                return;
            }
        }

        // 指定充电时长
        if (charge_data_info.charging_duration > 0)
        {
            uint32_t current_ts = gt_sys_rtc_time.rtc_s;
            uint32_t elasped = current_ts - charge_data_info.start_time_s;

            if (elasped >= charge_data_info.charging_duration)
            {
                step_sta = EVS_STEP_CHARGSTOP;
                gt_evs_ctrl.evs_event.event_stop_reason = STOP_CGARGE_AS_TIME;
                return;
            }
        }

        // 预约时间停止
        if (check_booking_end_conditions() == 1)
        {
            step_sta = EVS_STEP_CHARGSTOP;
            gt_evs_ctrl.evs_event.event_stop_reason = STOP_CGARGE_AS_TIME;
            return;
        }

        // // 预约时间停止
        // if (charge_data_info.book_end_time != 0)
        // {
        //     if (gt_sys_rtc_time.rtc_s >= charge_data_info.book_end_time)
        //     {
        //         step_sta = EVS_STEP_CHARGSTOP;
        //         gt_evs_ctrl.evs_event.event_stop_reason = STOP_CGARGE_AS_TIME;
        //         return;
        //     }
        // }
        // 断连停充超时
        if (charge_data_info.stop_on_disconnect == 1 && charge_data_info.connect_flag != 1)
        {
            uint32_t timeout_ts = gt_sys_rtc_time.rtc_s;
            timeout_ts += (charge_data_info.network_loss_timeout * 60);
            uint32_t current_ts = gt_sys_rtc_time.rtc_s;

            if (current_ts >= timeout_ts)
            {
                step_sta = EVS_STEP_CHARGSTOP;
                gt_evs_ctrl.evs_event.event_stop_reason = STOP_CGARGE_AS_TIME;
                return;
            }
        }

        //        //车辆主动停止 9V持续5分钟
        //        if (get_cp_state() == 1)
        //        {
        //            car_stop_timeout++;

        //            if (car_stop_timeout >= 43000) //8451 一分钟
        //            {
        //                car_stop_timeout = 0;
        //                gt_evs_ctrl.evs_event.event_stop_reason = STOP_CGARGE_AS_SOC;
        //                step_sta = EVS_STEP_CHARGSTOP;
        //                return;
        //            }
        //        }
        //        else
        //        {
        //            car_stop_timeout = 0;
        //        }

        //电流小于1A持续10分钟
        if (gt_meter_data.ecc_i < 1000)
        {
            car_stop_timeout2++;

            if (car_stop_timeout2 > 86000)
            {
                car_stop_timeout2 = 0;
                gt_evs_ctrl.evs_event.event_stop_reason = STOP_CGARGE_AS_SOC;
                step_sta = EVS_STEP_CHARGSTOP;
                return;
            }
        }
        else
        {
            car_stop_timeout2 = 0;
        }

        //故障暂停超过2小时
        if (charge_data_info.dev_port_status == DEV_PAUSE)
        {
            pause_stop_timeout++;

            if (pause_stop_timeout >= 1026000)// 两个小时
            {
                pause_stop_timeout = 0;
                gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_OUTPUT_FAULT;
                step_sta = EVS_STEP_CHARGSTOP;
                return;
            }
        }
        else
        {
            pause_stop_timeout = 0;
        }

        //桩状态
        if ((gt_err_code_data.err_code_byte & ~EXCLUDED_FAULTS_MASK) != 0)
        {
            driver_pwm_value(get_pwm_value(100));	//停止发送pwm
            step_sta = EVS_STEP_CHARGSTOP;
            gt_charge_manger.crtl = 0;
            charge_data_info.dev_port_status = DEV_PAUSE; //故障
        }
        else if (charge_sta->out_current_reason == 1 || charge_sta->low_voltage_reason == 1
                 || charge_sta->over_voltage_reason == 1)
        {
            driver_pwm_value(get_pwm_value(100));	//停止发送pwm
            gt_charge_manger.crtl = 0;
            charge_data_info.dev_port_status = DEV_PAUSE; //故障
            step_sta = EVS_STEP_CHARGSTOP;
        }
        else if (gt_err_code_data.err_code_bit.vol_out_err == 1 || gt_err_code_data.err_code_bit.vol_low_err == 1
                 || gt_err_code_data.err_code_bit.cur_out_err == 1)
        {
            gt_charge_manger.crtl = 0;
            charge_data_info.dev_port_status = DEV_PAUSE; //故障
        }
        else //if ((get_cp_state() == 2) || (get_cp_state() == 1))
        {
//            driver_pwm_value(get_pwm_value(charge_data_info.demand_cur));	//发送pwm

//            if (get_cp_state() == 2)
//            {
//                gt_charge_manger.crtl = 1;
//            }
//            else
//            {
//                gt_charge_manger.crtl = 0;
//            }
						gt_charge_manger.crtl = 1;
            charge_data_info.dev_port_status = DEV_CHARGE; //充电中
        }
//        else
//        {
//            driver_pwm_value(get_pwm_value(100));	//停止发送pwm
//            gt_charge_manger.crtl = 0;
//            gt_evs_ctrl.evs_event.event_stop_reason = CHG_ABORT_PILOT_OFF;
//            step_sta = EVS_STEP_CHARGSTOP;
//        }

        charge_event_current_data();
        break;
    }

    // 充电完成 上报订单
    case EVS_STEP_CHARGSTOP:
    {
        car_stop_timeout = 0;
        car_stop_timeout2 = 0;
        pause_stop_timeout = 0;
        driver_pwm_value(get_pwm_value(100));			//停止PWM输出
        //主动停止时，需要延时关闭K1K2  刷卡-4G-预约时间到停止
        int8_t ret = processChargeStopCheck();

        if (ret == 1 || ret == -1)
        {
            gt_charge_manger.crtl = 0;                     //关闭继电器输出
            charge_data_info.dev_port_status = DEV_STOP;	//设备状态为停止
            stop_event_init_data(); //更新数据  --add tzw
            charge_data_info.curr_set_flag = 0;    //涓流充电标志位停止充电后消除
            charge_data_info.right_now_start = 0;  //立即启动标志位停止充电后消除
            charge_data_info.result_flag = 0;      //鉴权标志位停止充电后消除
            charge_data_info.mastercard_flag = 0;  //万能卡标志位停止充电后消除

            if (charge_data_info.offline_start_flag != 1) // 如果是离线启动则不上报订单
            {
                yun_cmd_ctrl.order_record_send_flag = 1;  	//发送订单记录报文
            }

            // 只有当没有发生不可恢复的故障时，才清空结构体
            if (!(charge_sta->out_current_reason == 1 || charge_sta->low_voltage_reason == 1
                    || charge_sta->over_voltage_reason == 1))
            {
                memset(charge_sta, 0, sizeof(charge_stat_t));
            }

            charge_data_info.offline_start_flag = 0; //只在充电流程中做一次判断，每次充电完成恢复
            step_sta = EVS_STEP_TAKEGUN;

            if (get_cp_state() == 1 || get_cp_state() == 2)//当结束时还插着枪
            {
                recovery_flag = 1;
            }
        }

        break;
    }

    // 等待拔枪
    case EVS_STEP_TAKEGUN:
    {
        // if(charge_data_info.is_insert == 0)
        // {
        step_sta = EVS_STEP_DVICEIDLE;
        // }
        break;
    }

    default:
        break;
    }
}


