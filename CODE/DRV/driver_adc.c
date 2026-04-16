#include "driver_adc.h"
#include "driver_extflash.h"
#include "FreeRTOS.h"
#include "task.h"

uint8_t cperr_relay_flag = 0;
cp_fix_save_t cp_fix_save;

#define ADC_BUFFER_SIZE    200
#define ADC_DMA_BUFFER_SIZE 100

uint16_t g_adcVal[ADC_DMA_BUFFER_SIZE];
uint16_t g_adcVal1[ADC_BUFFER_SIZE];
uint16_t adc_value[ADC_BUFFER_SIZE];

static void adc1_init(void);
static void adc2_init(void);

void driver_adc_init(void)
{
	adc1_init();
	adc2_init();
}

static void adc1_init(void)
{
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);
	
	GPIO_InitType GPIO_InitStructure;

	//ADC1_IN4  CP
	GPIO_InitStructure.Pin       = GPIO_PIN_3;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
	GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
	
    RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_ADC1, ENABLE);
	RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_DMA1, ENABLE);
	
	ADC_ConfigClk(ADC_CTRL3_CKMOD_AHB,RCC_ADCHCLK_DIV16);
	//	RCC_ConfigAdc1mClk(RCC_ADC1MCLK_SRC_HSE, RCC_ADC1MCLK_DIV8);
	
	
	DMA_InitType DMA_InitStructure;
	
    /* DMA1 channel1 configuration ----------------------------------------------*/
    DMA_DeInit(DMA1_CH1);
    DMA_InitStructure.PeriphAddr     = (uint32_t)&ADC1->DAT;
    DMA_InitStructure.MemAddr        = (uint32_t)&g_adcVal1;
    DMA_InitStructure.Direction      = DMA_DIR_PERIPH_SRC;
    DMA_InitStructure.BufSize        = ADC_BUFFER_SIZE;
    DMA_InitStructure.PeriphInc      = DMA_PERIPH_INC_DISABLE;
    DMA_InitStructure.DMA_MemoryInc  = DMA_MEM_INC_ENABLE;
    DMA_InitStructure.PeriphDataSize = DMA_PERIPH_DATA_SIZE_HALFWORD;
    DMA_InitStructure.MemDataSize    = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.CircularMode   = DMA_MODE_CIRCULAR;
    DMA_InitStructure.Priority       = DMA_PRIORITY_HIGH;
    DMA_InitStructure.Mem2Mem        = DMA_M2M_DISABLE;
    DMA_Init(DMA1_CH1, &DMA_InitStructure);

	DMA_RequestRemap(DMA1_REMAP_ADC1, DMA1, DMA1_CH1, ENABLE);
	
	DMA_EnableChannel(DMA1_CH1, ENABLE);
	
	ADC_InitType ADC_InitStructure;
	
    /* ADC1 configuration ------------------------------------------------------*/
    ADC_InitStructure.WorkMode       = ADC_WORKMODE_INDEPENDENT;
    ADC_InitStructure.MultiChEn      = ENABLE;
    ADC_InitStructure.ContinueConvEn = ENABLE;
    ADC_InitStructure.ExtTrigSelect  = ADC_EXT_TRIGCONV_NONE;
    ADC_InitStructure.DatAlign       = ADC_DAT_ALIGN_R;
    ADC_InitStructure.ChsNumber      = 1;
    ADC_Init(ADC1, &ADC_InitStructure);
    /* ADC1 regular channel14 configuration */
    ADC_ConfigRegularChannel(ADC1, ADC1_Channel_04_PA3, 1, ADC_SAMP_TIME_239CYCLES5);
	
    /* Enable ADC1 DMA */
    ADC_EnableDMA(ADC1, ENABLE);

    /* Enable ADC1 */
    ADC_Enable(ADC1, ENABLE);
    /*Check ADC Ready*/
    while(ADC_GetFlagStatusNew(ADC1,ADC_FLAG_RDY) == RESET);
    /* Start ADC1 calibration */
    ADC_StartCalibration(ADC1);
    /* Check the end of ADC1 calibration */
    while (ADC_GetCalibrationStatus(ADC1));

    /* Start ADC1 Software Conversion */
    ADC_EnableSoftwareStartConv(ADC1, ENABLE);	
}


static void adc2_init(void)
{
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE);
	RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOB, ENABLE);
	
    GPIO_InitType GPIO_InitStructure;

	//ADC12_IN11  枪温
    GPIO_InitStructure.Pin       = GPIO_PIN_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_InitPeripheral(GPIOA, &GPIO_InitStructure);
	
	// //ADC2_IN3  漏电
    // GPIO_InitStructure.Pin       = GPIO_PIN_1;
    // GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    // GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
	
	//ADC2_IN13 温度
    GPIO_InitStructure.Pin       = GPIO_PIN_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_InitPeripheral(GPIOB, &GPIO_InitStructure);
	
    RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_ADC2, ENABLE);
	RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_DMA1, ENABLE);
	
	ADC_ConfigClk(ADC_CTRL3_CKMOD_AHB,RCC_ADCHCLK_DIV16);
//	RCC_ConfigAdc1mClk(RCC_ADC1MCLK_SRC_HSE, RCC_ADC1MCLK_DIV8);
	
	
	DMA_InitType DMA_InitStructure;
	
    /* DMA1 channel1 configuration ----------------------------------------------*/
    DMA_DeInit(DMA1_CH8);
    DMA_InitStructure.PeriphAddr     = (uint32_t)&ADC2->DAT;
    DMA_InitStructure.MemAddr        = (uint32_t)&g_adcVal;
    DMA_InitStructure.Direction      = DMA_DIR_PERIPH_SRC;
    DMA_InitStructure.BufSize        = ADC_DMA_BUFFER_SIZE;
    DMA_InitStructure.PeriphInc      = DMA_PERIPH_INC_DISABLE;
    DMA_InitStructure.DMA_MemoryInc  = DMA_MEM_INC_ENABLE;
    DMA_InitStructure.PeriphDataSize = DMA_PERIPH_DATA_SIZE_HALFWORD;
    DMA_InitStructure.MemDataSize    = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.CircularMode   = DMA_MODE_CIRCULAR;
    DMA_InitStructure.Priority       = DMA_PRIORITY_HIGH;
    DMA_InitStructure.Mem2Mem        = DMA_M2M_DISABLE;
    DMA_Init(DMA1_CH8, &DMA_InitStructure);

	DMA_RequestRemap(DMA1_REMAP_ADC2, DMA1, DMA1_CH8, ENABLE);
	
	DMA_EnableChannel(DMA1_CH8, ENABLE);
	
	ADC_InitType ADC_InitStructure;
	
    /* ADC1 configuration ------------------------------------------------------*/
    ADC_InitStructure.WorkMode       = ADC_WORKMODE_INDEPENDENT;
    ADC_InitStructure.MultiChEn      = ENABLE;
    ADC_InitStructure.ContinueConvEn = ENABLE;
    ADC_InitStructure.ExtTrigSelect  = ADC_EXT_TRIGCONV_NONE;
    ADC_InitStructure.DatAlign       = ADC_DAT_ALIGN_R;
    ADC_InitStructure.ChsNumber      = 2;
    ADC_Init(ADC2, &ADC_InitStructure);
    /* ADC1 regular channel14 configuration */
    ADC_ConfigRegularChannel(ADC2, ADC2_Channel_13_PB2, 1, ADC_SAMP_TIME_239CYCLES5);
    ADC_ConfigRegularChannel(ADC2, ADC1_Channel_11_PA2, 2, ADC_SAMP_TIME_239CYCLES5);
    // ADC_ConfigRegularChannel(ADC2, ADC2_Channel_03_PB1, 3, ADC_SAMP_TIME_239CYCLES5);
	
    /* Enable ADC1 DMA */
    ADC_EnableDMA(ADC2, ENABLE);

    /* Enable ADC1 */
    ADC_Enable(ADC2, ENABLE);
    /*Check ADC Ready*/
    while(ADC_GetFlagStatusNew(ADC2,ADC_FLAG_RDY) == RESET);
    /* Start ADC1 calibration */
    ADC_StartCalibration(ADC2);
    /* Check the end of ADC1 calibration */
    while (ADC_GetCalibrationStatus(ADC2));

    /* Start ADC1 Software Conversion */
    ADC_EnableSoftwareStartConv(ADC2, ENABLE);
}

void average_value_cp(void)
{
	for(int i = 0; i < ADC_BUFFER_SIZE; i++)
	{
		adc_value[i] = g_adcVal1[i];
	}
}


uint16_t average_value_temp(void)
{
	uint32_t temp = 0;
	uint16_t temp1 = 0;
    uint8_t sum = 0;
	for(uint8_t i = 1; i < 50; i++)
	{
        temp += g_adcVal[i * 2];
        sum++;
	}	
	
	temp1 = temp / sum;
	
	return temp1;
}

//获取枪头温度
uint16_t average_value_guntemp(void)
{
	uint32_t temp = 0;
	uint16_t temp1 = 0;
    uint8_t sum = 0;
	for(uint8_t i = 1; i < 50; i++)
	{
        // 跳过明显异常值
        // if(g_adcVal[1 + (i - 1) * 2] < 100)
        // {
        //     sum--;
        //     continue; // 假设最小值100
        // } 

        temp += g_adcVal[(i * 2) - 1];
        sum++;
	}	
	
	temp1 = temp / sum;
	
	return temp1;
}


// uint16_t average_value_pe(void)
// {
// 	uint32_t temp = 0;
// 	uint16_t temp1 = 0;
//     uint8_t sum = 0;
// 	for(uint8_t i = 1; i < 50; i++)
// 	{
// 		// temp += adc_filter_pipeline(g_adcVal[i+3]);
//         // 跳过明显异常值
//         if(g_adcVal[1 + (i - 1) * 3] < 100)
//         {
//             sum--;
//             continue; // 假设最小值100
//         } 

//         temp += g_adcVal[1 + (i - 1) * 3];
//         sum++;
// 	}	
	
// 	temp1 = temp / sum;
	
// 	return temp1;
// }

static void Swap(uint16_t*xp, uint16_t*yp)
{
	uint16_t temp = *xp;
	*xp = *yp;
	*yp = temp;
}


static int bubbleSort1(uint16_t arr[], uint16_t num)
{	
	uint16_t left = 0;
	uint16_t right = num - 1;
	uint16_t lastSwapIndex = 0;
	uint16_t flag = 1;
	uint16_t i = 0;
	int len =0;

	while (left < right){
		//奇数轮，从左向右比较交换
		flag = 1;
		for (i = left; i < right; i++){
			if (arr[i] > arr[i + 1]){
				Swap(&arr[i], &arr[i + 1]);
				lastSwapIndex = i;
				flag = 0;
			}
		}
		right = lastSwapIndex;//将最后一次交换的位置作为右边界
		if (flag){
			break;
		}
		//偶数轮，从右向左比较交换
		for (i = right; i > left; i--){
			if (arr[i] < arr[i - 1]){
				Swap(&arr[i], &arr[i - 1]);
				lastSwapIndex = i;
				flag = 0;
			}
		}
		
		left = lastSwapIndex;//将最后一次交换的位置作为左边界
		if (flag){
			break;
		}
	}
	for(int i =0;i<num;i++)
	{
		if(arr[i] > (3228u/4)*4096/3300)   //450=>0.35V  450是补偿D8二极管的值
		{
			len++;
		}
	}
	return len;
}


#if 0
uint32_t get_cp_value(uint16_t set_pwm)
{
	static uint32_t cpvalue = 0;
	static uint8_t cperr_cnt = 0;
	uint16_t i;
	uint8_t len =0;
	
	int arr_len;
	uint32_t Sum = 0;
	uint32_t kvalue = 0;
	
	average_value_cp();
	arr_len = bubbleSort1( adc_value, ADC_BUFFER_SIZE-1 );  //冒泡排序，电压上升干扰偏小 去40个最小值， 
	//电压补偿

// if( set_pwm <= 100)
//	{
//		Sum = 2250; //adc_value[195];
////		if(Sum )
////			Sum = 2250;
//		len = 1;
//	}	
// else if( set_pwm <= 300)
//	{
//		for(i=180; i < 183; i++)  // 180  183 大概6.1左右
//		{
//				Sum +=adc_value[i];
//				len++;
//		}
//	}
//	else if(set_pwm <= 400) 
//	{
//		for(i=170; i <174; i++)  //178  182  大概6.3   // 
//		{
//				Sum +=adc_value[i];
//				len++;
//		}
//	}
//	else 
//	{
//		for(i=140; i <144; i++)   // 160  164   大概6.2-6.3 // 120   124  大概5.9 - 6.0
//		{
//				Sum +=adc_value[i];
//				len++;
//		}
//	}
	
	if(arr_len >20)
	{
		
		for(i= (ADC_BUFFER_SIZE -1 -(arr_len/4) -5);i<(ADC_BUFFER_SIZE -1 -(arr_len/4)+ 5);i++)
		{
			if(adc_value[i] <= ((5000/4)-450)*4096/3300)
			{
				arr_len++;
				continue;
			}
			Sum += adc_value[i];
			len++;
		}
	}
	else if(arr_len > 0 )
	{
		for(i= (ADC_BUFFER_SIZE - 1);i >(ADC_BUFFER_SIZE - arr_len/2-1);i--)
		{
			if(adc_value[i] <= ((5000/4)-450)*4096/3300)
			{
				arr_len++;
				continue;
			}
			Sum +=adc_value[i];
			len++;
		}
	}
	else // cp zero
	{
		//cperr_cnt= 5;
		Sum = 0;
		len = 1;
	}
	Sum = Sum / len;	
	uint32_t CpuValue =  Sum *3300 /4096;

	kvalue = (CpuValue + 450 ) * 4; 
	
	if((kvalue < 5000) || (kvalue > 12900) || ((kvalue > 6800) && (kvalue < 8200)) || ((kvalue > 9800) && (kvalue < 11000)))
	{
		cperr_cnt++;
		if(cperr_cnt >= 5)    //从7改为5  	互操不过
		{
			cperr_cnt =5;
			cpvalue = kvalue;
			// charge_data_info.cperr_relay_flag = 1;
		}
		
	}
	else
	{
		cperr_cnt = 0;
		cpvalue = kvalue;
	}

	//当6V时，电路CP回采偏移1.3V   5~7V
	// if((kvalue > 6300) && (kvalue < 8300)){   
	// 	uint32_t tmp = kvalue - 1300;
	// 	if(tmp > 0) {
	// 		cpvalue = tmp;
	// 	}
	// }
	// //当9V时，电路CP回采偏移0.5V  8~10V 
	// else if((kvalue > 8500) && (kvalue < 10500)){  
	// 	uint32_t tmp = kvalue - 500;
	// 	if(tmp > 0) {
	// 		cpvalue = tmp;
	// 	}
	// }
	// else {
	// 	cpvalue = kvalue;
	// }
		
	return cpvalue;	 
}
#endif



//电路串220欧电阻计算方式
#if 1

/**
 * 分段拟合,以当前桩的拟合曲线为基准，针对12V的差异进行补偿
 * 2692 -> 0.00
 * 4128 -> 2000.00
 * 4872 -> 3000.00
 * 5620 -> 4000.00
 * 6368 -> 5000.00
 * 7180 -> 6000.00
 * 7868 -> 7000.00
 * 8240 -> 7500.00
 * 8624 -> 8000.00
 * 9372 -> 9000.00
 * 10124 -> 10000.00
 * 10868 -> 11000.00
 */

uint16_t get_fit_cp_value(uint16_t x) {

    if (x <= 2692) {
        return 0;
    }
    else if (x <= 4128) {
        // 3076-4428 段: 0-2000
        return ((x - 2692) * 2000 / (4128 - 2692)) + (cp_fix_save.cp_fix / 3);
    }
    else if (x <= 4872) {
        // 4428-5180 段: 2000-3000
        return ((x - 4128) * 1000 / (4872 - 4128) + 2000) + (cp_fix_save.cp_fix / 3.5);
    }
    else if (x <= 5620) {
        // 5180-5772 段: 3000-4000
        return ((x - 4872) * 1000 / (5620 - 4872) + 3000) + (cp_fix_save.cp_fix / 2.5);
    }
    else if (x <= 6368) {
        // 5772-6220 段: 4000-5000
        return ((x - 5620) * 1000 / (6368 - 5620) + 4000) + (cp_fix_save.cp_fix / 2.2);
    }
    else if (x <= 7180) {
        // 6220-6876 段: 5000-6000
        return ((x - 6368) * 1000 / (7180 - 6368) + 5000) + (cp_fix_save.cp_fix / 1.8);
    }
    else if (x <= 7868) {
        // 6876-7556 段: 6000-7000
        return ((x - 7180) * 1000 / (7868 - 7180) + 6000) + (cp_fix_save.cp_fix / 1.5);
    }
    else if (x <= 8624) {
        // 7556-8232 段: 7000-8000
        return ((x - 7868) * 1000 / (8624 - 7868) + 7000) + (cp_fix_save.cp_fix / 1.35);
    }
    else if (x <= 9372) {
        // 8232-8944 段: 8000-9000
        return ((x - 8624) * 1000 / (9372 - 8624) + 8000) + (cp_fix_save.cp_fix / 1.5);
    }
    else if (x <= 10124) {
        // 8944-9636 段: 9000-10000
        return ((x - 9372) * 1000 / (10124 - 9372) + 9000) + (cp_fix_save.cp_fix / 1.3);
    }
    else if (x <= 10868) {
        // 9636-10272 段: 10000-11000
        return ((x - 10124) * 1000 / (10868 - 10124) + 10000) + (cp_fix_save.cp_fix / 1.1);
    }
    else if (x <= 11576) {
        // 10272-10868 段: 11000-11870
        return ((x - 10868) * 870 / (11576 - 10868) + 11000) + cp_fix_save.cp_fix;
    }
    else {
        // 大于10868的外推
        // 使用最后一段的斜率进行外推
        return (x - 11576) * 870 / (11576 - 10868) + 11870;
    }
}



uint16_t get_fit_cp_value_minus(uint16_t x) {
    if (x <= 2692) {
        return 0;
    }
    else if (x <= 4128) {
        // 3076-4428 段: 0-2000
        return ((x - 2692) * 2000 / (4128 - 2692)) - (cp_fix_save.cp_fix / 3);
    }
    else if (x <= 4872) {
        // 4428-5180 段: 2000-3000
        return ((x - 4128) * 1000 / (4872 - 4128) + 2000) - (cp_fix_save.cp_fix / 3.5);
    }
    else if (x <= 5620) {
        // 5180-5772 段: 3000-4000
        return ((x - 4872) * 1000 / (5620 - 4872) + 3000) - (cp_fix_save.cp_fix / 2.5);
    }
    else if (x <= 6368) {
        // 5772-6220 段: 4000-5000
        return ((x - 5620) * 1000 / (6368 - 5620) + 4000) - (cp_fix_save.cp_fix / 2.2);
    }
    else if (x <= 7180) {
        // 6220-6876 段: 5000-6000
        return ((x - 6368) * 1000 / (7180 - 6368) + 5000) - (cp_fix_save.cp_fix / 1.8);
    }
    else if (x <= 7868) {
        // 6876-7556 段: 6000-7000
        return ((x - 7180) * 1000 / (7868 - 7180) + 6000) - (cp_fix_save.cp_fix / 1.5);
    }
    else if (x <= 8624) {
        // 7556-8232 段: 7000-8000
        return ((x - 7868) * 1000 / (8624 - 7868) + 7000) - (cp_fix_save.cp_fix / 1.35);
    }
    else if (x <= 9372) {
        // 8232-8944 段: 8000-9000
        return ((x - 8624) * 1000 / (9372 - 8624) + 8000) - (cp_fix_save.cp_fix / 1.5);
    }
    else if (x <= 10124) {
        // 8944-9636 段: 9000-10000
        return ((x - 9372) * 1000 / (10124 - 9372) + 9000) - (cp_fix_save.cp_fix / 1.3);
    }
    else if (x <= 10868) {
        // 9636-10272 段: 10000-11000
        return ((x - 10124) * 1000 / (10868 - 10124) + 10000) - (cp_fix_save.cp_fix / 1.1);
    }
    else if (x <= 11576) {
        // 10272-10868 段: 11000-11870
        return ((x - 10868) * 870 / (11576 - 10868) + 11000) - cp_fix_save.cp_fix;
    }
    else {
        // 大于10868的外推
        // 使用最后一段的斜率进行外推
        return (x - 11576) * 870 / (11576 - 10868) + 11870;
    }
}

/* 全局变量定义（静态，仅限于本文件） */
static TickType_t startTick = 0;

uint32_t get_cp_value(uint16_t set_pwm)
{
	static uint32_t cpvalue = 0;
	static uint8_t cperr_cnt = 0;
	static uint8_t cp_6v_sta_cnt = 0;
	static uint8_t cp_9v_sta_cnt = 0;
	static uint8_t cp_12v_sta_cnt = 0;


	uint16_t i;
	uint8_t len = 1;
	
	int arr_len = 0;
	uint32_t Sum = 0;
	uint32_t kvalue = 0;
	uint32_t kvalue_fit = 0;
	
	average_value_cp();
	arr_len = bubbleSort1( adc_value, ADC_BUFFER_SIZE-1 );  //冒泡排序

	if(arr_len > 20)
	{
		for(i= (ADC_BUFFER_SIZE -1 -(arr_len/4) -5);i<(ADC_BUFFER_SIZE -1 -(arr_len/4)+ 5);i++)
		{
            if(adc_value[i] <= (3228u/4)*4096/3300)
			{
				arr_len++;
				continue;
			}
			Sum += adc_value[i];
			len++;
		}
	}
	else if(arr_len > 0 )
	{
		for(i= (ADC_BUFFER_SIZE - 1);i >(ADC_BUFFER_SIZE - arr_len/2-1);i--)
		{
            if(adc_value[i] <= (3228u/4)*4096/3300)
			{
				arr_len++;
				continue;
			}
			Sum +=adc_value[i];
			len++;
		}
	}
	// else // 0~5V
	// {
	// 	for(i= 110;i < 150;i++)  //区间暂时定死，后期优化
	// 	{
    //         if(adc_value[i] >  (2000u/4)*4096/3300)  //过滤方波无效值,最低有效值为3000(CP接地）
	// 		{
	// 			Sum +=adc_value[i];
	// 			len++;
	// 		}
	// 	}
	// }
    else // cp zero
	{
		Sum = 0;
		len = 2;
	}


	Sum = Sum / (len - 1);	
    uint32_t CpuValue =  Sum *3300 /4096;  //计算电压

	// kvalue = (CpuValue + 450 ) * 4;  //450(0.35V)是补偿D10二极管的值
    kvalue = (CpuValue) * 4;  //将D10二极管去掉，不再需要补偿 

    /* 非阻塞函数：在任务中频繁调用 */
    if (cp_fix_save.recorded == 1)
    {

    }
    else 
    {
        if (startTick == 0)
        {
            startTick = xTaskGetTickCount();  // 第一次调用，记录起始时间
        }

        /* 检查是否已过1秒 */
        if ((xTaskGetTickCount() - startTick) >= pdMS_TO_TICKS(1000))
        {
            if (kvalue > 11000)
            {
                TickType_t timestamp = xTaskGetTickCount();

                cp_fix_save.cp_fix = kvalue - 11880;  

                if (cp_fix_save.cp_fix > 0)
                {
                    cp_fix_save.cp_control = 1;
                }
                else
                {
                    cp_fix_save.cp_fix = -cp_fix_save.cp_fix;
                    cp_fix_save.cp_control = 0;
                }
                cp_fix_save.recorded = 1;  // 标记已完成

                spi_flash_sector_erase(0x310000); 
                vTaskDelay(200);
                spi_flash_buffer_write((uint8_t *)&cp_fix_save, 0x310000, sizeof(cp_fix_save_t)); //保存设置到flash
                vTaskDelay(200);
            }
            else 
            {
                startTick = xTaskGetTickCount();
            }

        }
    }

    if (cp_fix_save.cp_control == 1)
    {
        kvalue_fit = get_fit_cp_value(kvalue);
    }
    else if (cp_fix_save.cp_control == 0)
    {
        //分段线性拟合值
        kvalue_fit = get_fit_cp_value_minus(kvalue);
    }

	//首次异常值多次判断
	if((kvalue_fit < 5000) || (kvalue_fit > 13000) || ((kvalue_fit > 7000) && (kvalue_fit < 8000)) || ((kvalue_fit > 1000) && (kvalue_fit < 11000)))
	{
		cperr_cnt++;
		if(cperr_cnt >= 8)    //从7改为5  	互操不过
		{
			cperr_cnt = 8;
			cpvalue = kvalue_fit;
			// charge_data_info.cperr_relay_flag = 1;
		}
	}
	else  //无异常值直接更新
	{
		cperr_cnt = 0;
		cpvalue = kvalue_fit;
	} 

	if((kvalue_fit > MIN12V) && (kvalue_fit < MAX12V))
	{
		cp_12v_sta_cnt++;
		if(cp_12v_sta_cnt >= 5)
		{
			cp_12v_sta_cnt = 5;
			cpvalue = kvalue_fit;
		}
	}
	else
		cp_12v_sta_cnt = 0;

	if((kvalue_fit > MIN9V) && (kvalue_fit < MAX9V))
	{
		cp_9v_sta_cnt++;
		if(cp_9v_sta_cnt >= 5)
		{
			cp_9v_sta_cnt = 5;
			cpvalue = kvalue_fit;
		}
	}
	else
		cp_9v_sta_cnt = 0;	
	
	
	if((kvalue_fit > MIN6V) && (kvalue_fit < MAX6V))
	{
		cp_6v_sta_cnt++;
		if(cp_6v_sta_cnt >= 5)
		{
			cp_6v_sta_cnt = 5;
			cpvalue = kvalue_fit;
		}
	}
	else
		cp_6v_sta_cnt = 0;	
	


	return cpvalue;	 
}
#endif


uint16_t get_adc_value_temp(void)
{
	return average_value_temp();
}

//枪头温度
uint16_t get_adc_value_guntemp(void)
{
	return average_value_guntemp();
}

// uint16_t get_adc_value_pe(void)
// {
// 	return average_value_pe();
// }


