#include "MeterFunctionAPP.h"
#include "driver_uart4.h"
#include "GlobalDataStruct.h"
#include "EVSFunctionAPP.h"
#include "charger_data_struct.h"
#include "charger_to_server.h"
#include "driver_intflash.h"
#include "sys_config.h"
#include "Log.h"

TaskHandle_t MeterTask_handler;

meter_info gt_meter_info;
meter_data gt_meter_data;

//校准
/*计量芯片处理函数，电流电压度数*/

uint32_t HLW_8032_1000wh = 0;
uint32_t Cal_HLW_8032_1000wh = 0;
static uint16_t currentpower = 0;
static uint16_t lastpower = 0;
double data;
uint32_t cal_para_buf[5];
uint32_t kmeter_sum = 0;
uint32_t vmeter_sum = 0;
uint32_t imeter_sum = 0;
uint32_t pmeter_sum = 0;
static uint32_t vcal_k1 = 0;
static uint32_t ical_k2 = 0;
static uint32_t pcal_k3 = 0;
static uint8_t cal_flag = 0;
static uint8_t meter_cnt = 0;      // 校准计时变量
static uint8_t cal_times = 0;      // 有效校准数据次数

static void EleProcess(void);

/*****************************************************************************/
/* 定义任务功能体函数 */
static void MeterFunctionAppTask(void * pvParameters);
static void MeterFunctionAppFunction(void);
static void Cal_Process(void);

/* 初始化任务 */
static void MeterFunctionAppTaskInit(void)
{
	xTaskCreate(MeterFunctionAppTask, "MeterFunctionAppTask", 384, NULL, 7, &MeterTask_handler);
}

void MeterFunctionAppInit(void)
{
	MeterFunctionAppTaskInit();
}

static void MeterFunctionAppTask(void * pvParameters)
{
    // ------------------------ 初始化阶段 ------------------------
    // 从内部Flash读取校准参数（校准系数和标志位）
    internal_flash_read(DEVICE_CAL_ADR, (uint32_t *)cal_para_buf, sizeof(cal_para_buf));
    vTaskDelay(50); // 等待读取完成

    // 解析校准参数到全局变量
    vcal_k1 = cal_para_buf[0];         // 电压校准系数
    ical_k2 = cal_para_buf[1];         // 电流校准系数
    pcal_k3 = cal_para_buf[2];         // 功率校准系数
		// 桩计量比测量仪计量偏多，+10补偿一下
		// HLW_8032_1000wh = cal_para_buf[3] + 10;
		// 暂定不补偿	
    HLW_8032_1000wh = cal_para_buf[3]; // 电能脉冲常数
    cal_flag = cal_para_buf[4];        // 校准启用标志（1：已校准，0：未校准）	
	
	while(1)
	{
		MeterFunctionAppFunction();
		vTaskDelay(100);
	}
}


static void push_periodprocess(void);
	
static void MeterFunctionAppFunction(void)
{
	//收到订单回复报文时 请电量等数据
	if((clean_meter_info_flag == 1))
	{
		clean_meter_info_flag = 0;
		clean_metedata();
		vTaskDelay(10);
		clean_metedata();
	}
		
	EleProcess();	//获取电量信息

#if (PROJECT_TYPE == 1)
	push_periodprocess();// 时段插入函数
#endif
	
	// 再次执行校准处理（确保校准流程及时响应）
	Cal_Process();
    
    if (gt_meter_info.cal_start_flag == 1)
        meter_cnt++;
}


//static uint32_t HLW_8032_1000wh = 0;
//static uint16_t currentpower = 0;
//static uint16_t lastpower = 0;

//static void EleProcess(void)
//{

//	uint32_t data = 0;
//	uint16_t temp = 0;

//	uint32_t vp_reg = ecc_data[0] << 16 | ecc_data[1] << 8 | ecc_data[2];
//	uint32_t v_reg = ecc_data[3] << 16 | ecc_data[4] << 8 | ecc_data[5];
//	gt_meter_data.ecc_v = (((vp_reg *100 ) / v_reg) *100 ) * 1063 * 0.0001;
//	gt_meter_data.ecc_v = gt_meter_data.ecc_v + 1500;	//修正1.5V
//		
//	uint32_t ip_reg = ecc_data[6] << 16 | ecc_data[7] << 8 | ecc_data[8];
//	uint32_t i_reg = ecc_data[9] << 16 | ecc_data[10] << 8 | ecc_data[11];
//	gt_meter_data.ecc_i = (((ip_reg *100 ) / i_reg) *100 ) * 0.91 * 0.1;
//	
//	uint32_t pp_reg = ecc_data[12] << 16 | ecc_data[13] << 8 | ecc_data[14];
//	uint32_t p_reg = ecc_data[15] << 16 | ecc_data[16] << 8 | ecc_data[17];

//	gt_meter_data.ecc_p = ((pp_reg / p_reg ) * 96733 *0.00001);

//	
//	data = (1000000000 )/ pp_reg;
//	data = data * 1000/1063;
//	data = data * 100/91;
//	data = data * 36;		
//	
//	HLW_8032_1000wh = data /10;
//	
//	currentpower = ((ecc_data[19]<<8) |	ecc_data[20]);
//	if(lastpower != currentpower)
//	{
//		 temp = currentpower - lastpower;
//		
//		if( temp >= HLW_8032_1000wh )
//		{
//			temp = (temp / HLW_8032_1000wh);
//			gt_meter_data.ecc_e  += temp;

//			lastpower = (HLW_8032_1000wh *(temp) ) + lastpower;
//		}
//	}					
//}


/*将hex转为BCD码*/
static unsigned char hex_to_bcd(unsigned char hex)
{
    return ((hex / 10) << 4) | (hex % 10);
}

//获取当前时段
int8_t get_current_period(uint16_t current_time)
{
	if(current_time > 0x2359)
		return -1;
	
	for(int i = 0; i < NUM_PERIODS; i++)
	{
		if((current_time >= gt_meter_info.period_info[i].begin) && (current_time < gt_meter_info.period_info[i].end))
		{
			return i;
		}
	}
	
	return -1;
}

static uint32_t tempor_ele = 0;;        //上个时段电量临时变量
static int tempor_t = -1;               //时段号临时变量
static int tempor_num = -1;

/*处理时段，保证每个时段数据独立*/
int8_t get_ele_info(uint16_t current_time, uint32_t current_ele)
{
	//未充电，不处理
	if(charge_data_info.dev_port_status != 2)
	{
		return 1;
	}
	
	//时段变化时，记录电量
	tempor_num = get_current_period(current_time);
	if(tempor_t != tempor_num)
	{
        if(gt_meter_info.period_info[tempor_num].g_flag == 1)
        {
            tempor_ele = current_ele - gt_meter_info.period_info[tempor_num].ele;
        }
        else
        {
            tempor_ele = current_ele;
        }
		tempor_t = tempor_num; 
	}
	
	if(current_ele < tempor_ele)
	{
		return 1;
	}
	
	//向时段插入电量
	if(tempor_num < NUM_PERIODS)
	{
		gt_meter_info.period_info[tempor_num].ele = current_ele - tempor_ele;
		gt_meter_info.period_info[tempor_num].g_flag = 1;
	}
	
	return 0;
}

/*获取开始时间段*/
int8_t get_start_time(void)
{
	for(int i = 0; i < NUM_PERIODS; i++)
	{
		if(gt_meter_info.period_info[i].g_flag == 1)
		{
			// return gt_meter_info.period_info[i].sn;
            return i;
		}
	}
	
	return -1;
}

/*获取已存电量的时段总数*/
uint8_t get_acc_time(void)
{
	uint8_t cnt = 0;
	for(int i = 0; i < NUM_PERIODS; i++)
	{
		if(gt_meter_info.period_info[i].g_flag == 1)
		{
			cnt++;
		}
	}
	
	return cnt;
}

/*时间段处理，计算电费服务费等信息*/
static void get_meter_info(uint16_t current_time, uint32_t current_ele) //获取启动充电后的RTC时间给到currenttime
{
	int8_t eret = get_ele_info(current_time, current_ele); 							//对时段进行处理
	if(eret == 1)
		return;

	//获取起始时段数
	int8_t ret = get_start_time(); 
	if(ret == -1)
		return;
	
	gt_meter_info.pq = 0.0f;
	gt_meter_info.elec_amt = 0.0f;
	gt_meter_info.ser_amt = 0.0f;
	gt_meter_info.amt = 0.0f;

	//获取已存电量的时段总数
	uint8_t num =  get_acc_time();
	if(num > NUM_PERIODS)
		return;

	//计算时段费用等信息
	for(uint8_t i = 0; i < 48; i++)
	{
		gt_meter_info.pq += gt_meter_info.period_info[i].ele * 0.001; //总电量

		gt_meter_info.period_info[i].ele_price = (gt_meter_info.period_info[i].ele * 0.001) * gt_meter_info.period_info[i].cell_price; //时段电费
        
		gt_meter_info.elec_amt += gt_meter_info.period_info[i].ele_price; //累计电费

		gt_meter_info.period_info[i].serer_price = (gt_meter_info.period_info[i].ele * 0.001) * gt_meter_info.period_info[i].ser_price; //时段服务费

		gt_meter_info.ser_amt += gt_meter_info.period_info[i].serer_price;  //累计服务费
			
		// gt_meter_info.amt = gt_meter_info.elec_amt + gt_meter_info.ser_amt;	 
	}
	gt_meter_info.amt = gt_meter_info.elec_amt + gt_meter_info.ser_amt;	//总金额
}

/*清除计量数据*/
void clean_metedata(void)
{     
	tempor_t = -1;                  
	tempor_num = -1; 
	tempor_ele = 0;
    	
	currentpower = 0;
	lastpower = 0;

	for(uint8_t i = 0; i < 48; i++)
	{	
		memset(&gt_meter_info.period_info[i].ele, 0, sizeof(gt_meter_info.period_info[i].ele));
		memset(&gt_meter_info.period_info[i].serer_price, 0, sizeof(gt_meter_info.period_info[i].serer_price));
		memset(&gt_meter_info.period_info[i].ele_price, 0, sizeof(gt_meter_info.period_info[i].ele_price));
		memset(&gt_meter_info.period_info[i].g_flag, 0, sizeof(gt_meter_info.period_info[i].g_flag));		
	}
		memset(&gt_meter_info.pq, 0, sizeof(gt_meter_info.pq));
		memset(&gt_meter_info.elec_amt, 0, sizeof(gt_meter_info.elec_amt));
		memset(&gt_meter_info.ser_amt, 0, sizeof(gt_meter_info.ser_amt));
		memset(&gt_meter_info.amt, 0, sizeof(gt_meter_info.amt));
		memset(&gt_meter_info.g_period_info.ele, 0, sizeof(gt_meter_info.g_period_info.ele));
		gt_meter_info.c_time = 0;
}

//时段插入函数
static void push_periodprocess(void) 
{
	uint16_t currtime;
	ts_rtc_time rtcTime;
	get_rtc_time(&rtcTime);
	
	//获取当前的时段 时分
	currtime = hex_to_bcd(gt_sys_rtc_time.rtc_time.hour) << 8;
	currtime |= hex_to_bcd(gt_sys_rtc_time.rtc_time.min);
	
	get_meter_info(currtime, gt_meter_data.ecc_e); // 处理时段
}


/**
 * @brief 电表校准处理函数 - 控制电表校准流程，采集数据并校验保存校准参数
 * 校准流程：
 * 1. 启动校准后打开继电器，开始采集数据
 * 2. 采集多组数据并计算平均值
 * 3. 校验数据有效性，满足条件则保存校准参数
 * 4. 超时未完成则终止校准
 */
static void Cal_Process(void)
{
    static uint8_t cal_check_flag = 0; // 校准数据校验标志

    // 获取GPIO输出数据结构指针，用于控制外部设备
    ptsGPIOOutputData p_gpio_out;
    p_gpio_out = GetGPIOOutputData();

    // 当接收到校准启动命令时执行校准流程
    if (gt_meter_info.cal_start_flag == 1)
    {
        // 重置校准成功标志
        gt_meter_info.cal_success_flag = 0;

        // 从ecc_data数组中提取电压、电流、功率相关寄存器原始值
        // 每个物理量包含参数值(vp_reg/ip_reg/pp_reg)和测量值(v_reg/i_reg/p_reg)
        uint32_t vp_reg = ecc_data[0] << 16 | ecc_data[1] << 8 | ecc_data[2];
        uint32_t v_reg = ecc_data[3] << 16 | ecc_data[4] << 8 | ecc_data[5];

        uint32_t ip_reg = ecc_data[6] << 16 | ecc_data[7] << 8 | ecc_data[8];
        uint32_t i_reg = ecc_data[9] << 16 | ecc_data[10] << 8 | ecc_data[11];

        uint32_t pp_reg = ecc_data[12] << 16 | ecc_data[13] << 8 | ecc_data[14];
        uint32_t p_reg = ecc_data[15] << 16 | ecc_data[16] << 8 | ecc_data[17];

				uint32_t timeaaa = xTaskGetTickCount();
        SEGGER_RTT_printf(0, "TIME: %d|Error: KA_L and KA_N is pull-in in Cal_Process\r\n", timeaaa);
        p_gpio_out->GPIOOutDataBit.KA_L = p_gpio_out->GPIOOutDataBit.KA_N = 1;


        // 等5s电路稳定
        if (meter_cnt > 80)
        {
            // 计算电压、电流、功率校准系数
             cal_para_buf[0] = (DEVICE_CAL_VOL * v_reg * 10000 / vp_reg); // 电压校准系数 8851  10733
             cal_para_buf[1] = (DEVICE_CAL_CUR * i_reg * 10000 / ip_reg); // 电流校准系数 9306   9200
             cal_para_buf[2] = (DEVICE_CAL_POW * p_reg * 100 / pp_reg);   // 功率校准系数 8202   98

            // 计算电能校准参数（每千瓦时脉冲数）
            // 计算过程经过多次比例缩放和单位转换
            data = (1000000000 / pp_reg);           // 基础比例计算 19250
            data = data * 100000 / cal_para_buf[0]; // 电压比例修正 2175
            data = data * 10000 / cal_para_buf[1];  // 电流比例修正 2651
            data = data * 36;                       // 能量单位转换 95436

            cal_para_buf[3] = (data / 100) + 18; // 最终电能校准系数  954  663 //数据补偿28

            // 数据有效性检查：检查校准参数是否在合理范围内
            // 同时满足电压、电流、功率和电能校准系数都在合理范围
            // 并且计数器为偶数时（减少采样频率，避免波动影响）
            if (((meter_cnt % 2) == 0) &&
                ((cal_para_buf[0] > 10500) && (cal_para_buf[0] < 11000)) &&
                ((cal_para_buf[1] > 8500) && (cal_para_buf[1] < 9500)) &&
                ((cal_para_buf[2] > 95) && (cal_para_buf[2] < 100)) &&
                ((cal_para_buf[3] > 600) && cal_para_buf[3] < 850))
            {
                // 有效数据计数
                cal_times++;

                // 累加多次有效数据，用于后续计算平均值
                vmeter_sum += cal_para_buf[0];
                imeter_sum += cal_para_buf[1];
                pmeter_sum += cal_para_buf[2];
                kmeter_sum += cal_para_buf[3];

                // 采样计算平均值
                if (meter_cnt >= 110)
                {
                    // 计算多次采样的平均值作为最终校准参数
                    cal_para_buf[0] = vmeter_sum / cal_times;
                    cal_para_buf[1] = imeter_sum / cal_times;
                    cal_para_buf[2] = pmeter_sum / cal_times;
                    Cal_HLW_8032_1000wh = kmeter_sum / cal_times; // 电能脉冲常数
                    cal_para_buf[3] = Cal_HLW_8032_1000wh;        // 保存电能校准值

                    // 标记校准数据已准备好校验
                    cal_check_flag = 1;
                }
            }
        }

        // 当校准数据准备好后进行最终校验和保存
        if (cal_check_flag == 1)
        {
            // 重新读取寄存器值，用于计算实际测量值
            uint32_t vp_reg = ecc_data[0] << 16 | ecc_data[1] << 8 | ecc_data[2];
            uint32_t v_reg = ecc_data[3] << 16 | ecc_data[4] << 8 | ecc_data[5];
            // 计算校准后的实际电压值（单位：0.001V）
            gt_meter_data.ecc_v = (vp_reg * 1000 / v_reg) * cal_para_buf[0] * 0.0001;

            uint32_t ip_reg = ecc_data[6] << 16 | ecc_data[7] << 8 | ecc_data[8];
            uint32_t i_reg = ecc_data[9] << 16 | ecc_data[10] << 8 | ecc_data[11];
            // 计算校准后的实际电流值（单位：0.001A）
            gt_meter_data.ecc_i = (ip_reg * 1000 / i_reg) * cal_para_buf[1] * 0.0001;

            uint32_t pp_reg = ecc_data[12] << 16 | ecc_data[13] << 8 | ecc_data[14];
            uint32_t p_reg = ecc_data[15] << 16 | ecc_data[16] << 8 | ecc_data[17];
            // 计算校准后的实际功率值（单位：0.1W）
            gt_meter_data.ecc_p = (pp_reg / p_reg) * cal_para_buf[2] * 0.01;

            // 最终校验：检查校准后的测量值是否在合理范围内
            // 包括电压(218V-222V)、电流(4.9A-5.1A)、功率(100W-120W)和电能系数
            if (
				((gt_meter_data.ecc_v >= 218000) && (gt_meter_data.ecc_v <= 222000)) &&
                ((gt_meter_data.ecc_i >= 9800) && (gt_meter_data.ecc_i <= 10200)) &&
                ((gt_meter_data.ecc_p >= 2100) && (gt_meter_data.ecc_p <= 2300)) &&
                ((cal_para_buf[3] >= 600) && (cal_para_buf[3] <= 850)))
            {
                // 校准成功，重置计数器和标志
                meter_cnt = 0;
                cal_check_flag = 0;
                cal_para_buf[4] = 1; // 标记校准参数有效
                kmeter_sum = 0;
                cal_times = 0;

                // 更新校准状态标志
                gt_meter_info.cal_start_flag = 0;   // 停止校准过程
                gt_meter_info.cal_finish_flag = 1;  // 校准结束标志 屏幕的
                gt_meter_info.cal_success_flag = 1; // 校准成功标志

                // 将校准参数写入内部Flash存储
                internal_flash_erase_page(DEVICE_CAL_ADR);                                            // 擦除目标页
                vTaskDelay(50);                                                                       // 等待擦除完成
                internal_flash_write(DEVICE_CAL_ADR, (uint32_t *)cal_para_buf, sizeof(cal_para_buf)); // 写入数据
                vTaskDelay(50);                                                                       // 等待写入完成

                // 将校准参数应用到运行时变量
                vcal_k1 = cal_para_buf[0];         // 电压校准系数
                ical_k2 = cal_para_buf[1];         // 电流校准系数
                pcal_k3 = cal_para_buf[2];         // 功率校准系数
                HLW_8032_1000wh = cal_para_buf[3]; // 电能校准系数
                cal_flag = cal_para_buf[4];

                // 校准完成，关闭继电器
                // p_gpio_out->GPIOOutDataBit.KA_L = p_gpio_out->GPIOOutDataBit.KA_N = 0;
            }
        }

        // 超时处理：如果校准过程超过100次调用仍未完成，则终止校准
        if (meter_cnt >= 150)
        {
            // 重置状态和计数器
            cal_check_flag = 0;
            meter_cnt = 0;
            kmeter_sum = 0;
            cal_times = 0;

            // 更新校准状态标志（失败）
            gt_meter_info.cal_start_flag = 0;   // 停止校准过程
            gt_meter_info.cal_finish_flag = 1;  // 校准结束标志
            gt_meter_info.cal_success_flag = 0; // 校准失败标志

            // 成功失败都不关继电器，为了适应三相标准源源设备
            // 关闭继电器
            // p_gpio_out->GPIOOutDataBit.KA_L = p_gpio_out->GPIOOutDataBit.KA_N = 0;
        }
    }
}

static void EleProcess(void)
{
    // 获取采集数据结构体（包含温度等实时数据）
    p_collect_value p = get_collect_value();
    // 获取GPIO输出数据指针（用于读取继电器状态）
    ptsGPIOOutputData p_gpio_out = GetGPIOOutputData();

    uint32_t data; // 临时计算变量
    uint16_t temp; // 临时差值变量

    // ------------------------ 校准模式处理 ------------------------
    if (cal_flag == 1)
    {
        // 从ecc_data读取电压基准值和测量值
        uint32_t vp_reg = ecc_data[0] << 16 | ecc_data[1] << 8 | ecc_data[2];
        uint32_t v_reg = ecc_data[3] << 16 | ecc_data[4] << 8 | ecc_data[5];
        // 计算校准后电压值（单位：0.001V）
        // 公式：(基准值/测量值) * 电压校准系数 * 比例因子
        gt_meter_data.ecc_v = (vp_reg * 1000.0 / v_reg) * vcal_k1 * 0.0001;

        // 电流校准计算（逻辑与电压类似，单位：0.001A）
        uint32_t ip_reg = ecc_data[6] << 16 | ecc_data[7] << 8 | ecc_data[8];
        uint32_t i_reg = ecc_data[9] << 16 | ecc_data[10] << 8 | ecc_data[11];
        gt_meter_data.ecc_i = (ip_reg * 1000.0 / i_reg) * ical_k2 * 0.0001;

        // 功率校准计算（单位：0.1W）
        uint32_t pp_reg = ecc_data[12] << 16 | ecc_data[13] << 8 | ecc_data[14];
        uint32_t p_reg = ecc_data[15] << 16 | ecc_data[16] << 8 | ecc_data[17];
        gt_meter_data.ecc_p = (pp_reg / p_reg) * pcal_k3 * 0.01;
		
		// 电能校准系数计算（固定参数模式）
        data = (1000000000UL / pp_reg) * 1000 / 1063 * 100 / 91 * 36;
        HLW_8032_1000wh = data / 10; // 每千瓦时脉冲数（单位：脉冲数/1000Wh）
    }
    // ------------------------ 非校准模式处理（默认参数模式）------------------------
    else
    {
        // 电压计算（使用固定参数，未校准）
        // 公式包含多级比例缩放和偏移补偿（可能为出厂默认值）
        uint32_t vp_reg = ecc_data[0] << 16 | ecc_data[1] << 8 | ecc_data[2];
        uint32_t v_reg = ecc_data[3] << 16 | ecc_data[4] << 8 | ecc_data[5];
        gt_meter_data.ecc_v = (((vp_reg * 100) / v_reg) * 100) * 1063 * 0.0001 + 1500; // 单位：0.001V

        // 电流计算（含温度补偿逻辑）
        uint32_t ip_reg = ecc_data[6] << 16 | ecc_data[7] << 8 | ecc_data[8];
        uint32_t i_reg = ecc_data[9] << 16 | ecc_data[10] << 8 | ecc_data[11];
        gt_meter_data.ecc_i = (((ip_reg * 100) / i_reg) * 100) * 0.91 * 0.1; // 单位：0.1A

        // 高温补偿：当温度≥80℃且电流>16A且继电器闭合时，减少电流值
        if ((p->temp_value >= 80) && (gt_meter_data.ecc_i > 16000) && (p_gpio_out->GPIOOutDataBit.KA_L == 1))
        {
            gt_meter_data.ecc_i -= 1200; // 补偿量：120A（单位：0.1A → 实际12A）
        }

        // 功率计算（使用固定系数96733）
        uint32_t pp_reg = ecc_data[12] << 16 | ecc_data[13] << 8 | ecc_data[14];
        uint32_t p_reg = ecc_data[15] << 16 | ecc_data[16] << 8 | ecc_data[17];
        gt_meter_data.ecc_p = (pp_reg / p_reg) * 96733 * 0.00001; // 单位：0.1W

        // 电能校准系数计算（固定参数模式）
        data = (1000000000UL / pp_reg) * 1000 / 1063 * 100 / 91 * 36;
        HLW_8032_1000wh = data / 10; // 每千瓦时脉冲数（单位：脉冲数/1000Wh）
    }

    // ------------------------ 电能累计计算 ------------------------
    // 读取当前功率脉冲值（2字节）
    currentpower = ((ecc_data[19] << 8) | ecc_data[20]);
    // 检测脉冲值变化
    if (lastpower != currentpower)
    {
        temp = currentpower - lastpower; // 计算脉冲差值

        // 当差值达到或超过校准系数时，累计电能
				//if (temp >= HLW_8032_1000wh -10/ + 20 ) 
        // if (temp < 0)
        // {
        //     while(1);
        // }
        if (temp >= HLW_8032_1000wh )
        {
            // 计算累计电能（单位：kWh）
            gt_meter_data.ecc_e += (temp / HLW_8032_1000wh);
            // 更新上次脉冲值，避免重复计算
            lastpower = lastpower + (HLW_8032_1000wh * (temp / HLW_8032_1000wh));
        }
    }
}
//校准结束




