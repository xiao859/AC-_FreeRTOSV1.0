/*******************************************************************************
  * @file  HDL_WS2812B.c
  * @author  huiyang
  * @version  V1.0
  * @date  01/21/2022
  ******************************************************************************/ 
#include "HDL_WS2812B.h"
#include "delay.h"
#include "FreeRTOS.h"
#include "task.h"
#include <math.h>

#define M_PI 3.14159265358979323846
#define MIN(x, y) ((x) < (y) ? (x) : (y))

// 全局状态变量（也可作为参数传递）

/* 单个灯珠的编码对应的比较值数组 */
uint16_t Single_LED_Buffer[DATA_SIZE * LED_NUM];
// 全局缓冲区包含所有LED状态
/*
*作用：通用定时器2 TIM5_CH2 PWM输出+DMA初始化 
*参数：arr：自动重装值
*说明：定时器溢出时间计算方法:Tout=((arr+1)*(psc+1))/Ft us.
*      Ft=定时器工作频率,单位:Mhz
*/
void PWM_WS2812B_Init(uint16_t arr)
{
    // 结构体变量
    GPIO_InitType GPIO_InitStructure;
    TIM_TimeBaseInitType TIM_TimeBaseStructure;
    OCInitType TIM_OCInitStructure;
    DMA_InitType DMA_InitStructure;

    // 使能RCC时钟
    RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_GPIOA, ENABLE); // 使能PORTA时钟
    RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_TIM5, ENABLE);  // 使能TIM5时钟
    RCC_EnableAHBPeriphClk(RCC_AHB_PERIPH_DMA2, ENABLE);    // 使能DMA2时钟

    // 初始化GPIO口
    GPIO_InitStructure.Pin = WS2812B_PIN;                   // GPIO口
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;        // 速度50MHz
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;         // 复用推挽输出
    GPIO_InitPeripheral(WS2812B_PORT, &GPIO_InitStructure); // 根据指定的参数初始化GPIO口

    // 初始化TIM5
    TIM_TimeBaseStructure.Prescaler = 0;             // 定时器分频：(0+1)=1,不分频
    TIM_TimeBaseStructure.CntMode = TIM_CNT_MODE_UP; // 向上计数模式
    TIM_TimeBaseStructure.Period = arr;              // 自动重装载值
    TIM_TimeBaseStructure.ClkDiv = TIM_CLK_DIV1;     // 时钟分割
    TIM_InitTimeBase(TIM5, &TIM_TimeBaseStructure);  // 根据指定的参数初始化TIM5

    // 初始化TIM5 Channel2 PWM模式
    TIM_OCInitStructure.OcMode = TIM_OCMODE_PWM1;              // 选择定时器模式:TIM脉冲宽度调制模式1
    TIM_OCInitStructure.OutputState = TIM_OUTPUT_STATE_ENABLE; // 比较输出使能
    TIM_OCInitStructure.Pulse = 0;                             // 待装入捕获比较寄存器的脉冲值(此程序不用加初值)
    TIM_OCInitStructure.OcPolarity = TIM_OC_POLARITY_HIGH;     // 输出极性:TIM输出比较极性高
    TIM_InitOc2(TIM5, &TIM_OCInitStructure);                   // 根据指定的参数初始化外设TIM5 Channel2
    /* 此处为知识点所描述处的对应代码，一定要有。移植时注意0C2代表定时器通道2*/
    TIM_ConfigOc2Preload(TIM5, TIM_OC_PRE_LOAD_ENABLE); // 使能TIM5在CCR2上的预装载寄存器

    TIM_Enable(TIM5, DISABLE); // 失能TIM5，防止第一个脉冲异常

    DMA_InitStructure.PeriphAddr = (uint32_t)&(TIM5->CCDAT2);         // 设置DMA目的地址
    DMA_InitStructure.MemAddr = (uint32_t)Single_LED_Buffer;          // 设置DMA源地址
    DMA_InitStructure.Direction = DMA_DIR_PERIPH_DST;                 // 方向：从内存SendBuff到内存ReceiveBuff
    DMA_InitStructure.BufSize = DATA_SIZE * LED_NUM;              // 支持全部LED; 															//一次传输大小DMA_BufferSize=SendBuffSize
    DMA_InitStructure.PeriphInc = DMA_PERIPH_INC_DISABLE;             // ReceiveBuff地址不增
    DMA_InitStructure.DMA_MemoryInc = DMA_MEM_INC_ENABLE;             // SendBuff地址自增
    DMA_InitStructure.PeriphDataSize = DMA_PERIPH_DATA_SIZE_HALFWORD; // ReceiveBuff数据单位,16bit
    DMA_InitStructure.MemDataSize = DMA_MemoryDataSize_HalfWord;      // SENDBUFF_SIZE数据单位,16bit
    DMA_InitStructure.CircularMode = DMA_MODE_NORMAL;                 // DMA模式：正常模式(传输一次)
    DMA_InitStructure.Priority = DMA_PRIORITY_MEDIUM;                 // 优先级：中
    DMA_InitStructure.Mem2Mem = DMA_M2M_DISABLE;                      // 内存到内存的传输
    DMA_Init(DMA2_CH4, &DMA_InitStructure);                           // 配置DMA2的4通道(不同定时器的通道不一样)

    TIM_EnableDma(TIM5, TIM_DMA_CC2, ENABLE); // 使能TIM5_CH2的DMA功能(CC2对应通道2)
    DMA_EnableChannel(DMA2_CH4, DISABLE);     // 失能DMA2的7通道，因为一旦使能就开始传输
    // DMA_EnableChannel(DMA2_CH4, ENABLE);					//失能DMA2的7通道，因为一旦使能就开始传输

    // GPIO_SetBits(GPIOA, GPIO_PIN_0);
}
// 复位灯带
void WS2812B_Reset(void)
{
    // TIM_SetCmp2(TIM5, 0);
    TIM5->CCDAT2 = 0;
    // delay_ms(1);
    delay_us(282);
    TIM_Enable(TIM5, DISABLE);
 	DMA_EnableChannel(DMA2_CH4, DISABLE);
   
    // GPIO_ResetBits(WS2812B_PORT,WS2812B_PIN);
    // WS2812B_HIGH;
    //此处延时时间最小值大于50us即可
    // reset_leds();

}

// 编码一个字节的数据
void encode_byte(uint8_t byte, uint16_t *data) 
{
    for (int i = 7; i >= 0; i--) 
    {
        if ((byte >> i) & 0x01) 
        {
            *data++ = T1H;
        } 
        else 
        {
            *data++ = T0H;
        }
    }
}

// 编码一个灯珠的RGB数据
void encode_led(uint8_t r, uint8_t g, uint8_t b, uint16_t *data) 
{
    encode_byte(g, data);
    data += 8;
    encode_byte(r, data);
    data += 8;
    encode_byte(b, data);
}

/* 按数量设置 */
void set_led(uint8_t i, uint8_t r, uint8_t g, uint8_t b)
{
    for (int j = 0; j < i; j++) 
    {
        encode_led(r, g, b, &Single_LED_Buffer[j * 24]);
    }
    PWM_WS2812B_Show(LED_NUM);

}


/* 按位置设置单个灯珠颜色 */
void set_loc_led(uint8_t i, uint8_t r, uint8_t g, uint8_t b)
{
    // 检查索引是否有效
    if(i > LED_NUM || i == 0) return;
    
    // 计算在缓冲区中的起始位置 (每个灯珠占24个数据)
    uint16_t *p = &Single_LED_Buffer[(i - 1) * 24];
    
    // 编码RGB值到缓冲区
    encode_led(r, g, b, p);
    
    // 刷新整个灯带显示
    // PWM_WS2812B_Show(LED_NUM);
}

/* 按位置设置多个灯珠（高效批量操作） */
void set_multi_leds(uint8_t *indices, uint8_t num, uint8_t r, uint8_t g, uint8_t b)
{
    for (uint8_t i = 0; i < num; i++) 
    {
        uint8_t idx = indices[i];
        if (idx < LED_NUM) 
        {
            uint16_t *p = &Single_LED_Buffer[idx * 24];
            encode_led(r, g, b, p);
        }
    }
    PWM_WS2812B_Show(LED_NUM);
}

/* 设置所有灯珠的颜色 */
void set_all_leds(uint8_t r, uint8_t g, uint8_t b) 
{
    for (int i = 0; i < LED_NUM; i++) 
    {
        encode_led(r, g, b, &Single_LED_Buffer[i * 24]);
    }
    PWM_WS2812B_Show(LED_NUM);
}

/* 设置一半灯珠的颜色 */
void set_half_leds(uint8_t r1, uint8_t g1, uint8_t b1, uint8_t r2, uint8_t g2, uint8_t b2) 
{

    for (uint8_t iLED = 0; iLED < LED_NUM; iLED++)
    {
        if (iLED < LED_NUM / 2)
        {
            encode_led(r1, g1, b1, &Single_LED_Buffer[iLED * 24]);
        }
        else
        {
            encode_led(r2, g2, b2, &Single_LED_Buffer[iLED * 24]);
        }
    }
    PWM_WS2812B_Show(LED_NUM);
}

// /* 设置呼吸灯 */
// void breathing_effect_fixed(uint8_t r, uint8_t g, uint8_t b) 
// {
//     const uint16_t period = 2000;       // 周期(ms)
//     const uint16_t steps = 255;         // 亮度阶梯数
//     uint16_t counter = 0;
    
//     while (1) 
//     {
//         // 计算当前亮度（三角波：0->255->0）
//         uint8_t brightness;
//         if (counter < steps) 
//         {
//             brightness = counter;       // 上升阶段
//         } 
//         else 
//         {
//             brightness = 2 * steps - counter; // 下降阶段
//         }
        
//         // 应用亮度（定点数乘法避免浮点）
//         uint8_t cr = (r * brightness) >> 8;
//         uint8_t cg = (g * brightness) >> 8;
//         uint8_t cb = (b * brightness) >> 8;
        
//         set_all_leds(cr, cg, cb);
        
//         // 更新计数器并延时
//         counter = (counter + 1) % (2 * steps);
//         vTaskDelay(period / (2 * steps));
//     }
// }

void reset_leds(void)
{
    for (int i = 0; i < LED_NUM; i++) 
    {
        encode_led(0, 0, 0, &Single_LED_Buffer[i * 24]);
    }
    PWM_WS2812B_Show(LED_NUM);

}

// HSV转RGB函数
void hsv2rgb(uint16_t h, uint8_t s, uint8_t v, uint8_t *r, uint8_t *g, uint8_t *b) 
{
    h %= 360;  // 确保色相在0-359范围内
    float hh = h / 60.0;
    float ff = hh - (int)hh;
    uint8_t p = (v * (255 - s)) / 255;
    uint8_t q = (v * (255 - (s * ff))) / 255;
    uint8_t t = (v * (255 - (s * (1 - ff)))) / 255;

    switch((int)hh) {
        case 0: *r = v; *g = t; *b = p; break;
        case 1: *r = q; *g = v; *b = p; break;
        case 2: *r = p; *g = v; *b = t; break;
        case 3: *r = p; *g = q; *b = v; break;
        case 4: *r = t; *g = p; *b = v; break;
        case 5: 
        default: *r = v; *g = p; *b = q; break;
    }
}

// 平滑流动彩虹效果
void smooth_flowing_rainbow(uint16_t duration_ms, uint16_t speed) 
{
// 替代方案：使用预计算的渐变表（避免实时计算）
    const uint8_t GRADIENT_STEPS = 36;  // 每10°一个步进
    static uint8_t gradient[GRADIENT_STEPS][3];
    
    // 预计算渐变表（只计算一次）
    static bool initialized = false;
    if(!initialized) 
    {
        for(int i = 0; i < GRADIENT_STEPS; i++) 
        {
            uint16_t hue = i * 10;
            hsv2rgb(hue, 255, 255, &gradient[i][0], &gradient[i][1], &gradient[i][2]);
        }
        initialized = true;
    }
    
    const uint16_t frame_delay = 30;
    const uint16_t iterations = duration_ms / frame_delay;
    uint16_t offset = 0;
    
    for (uint16_t iter = 0; iter < iterations; iter++) 
    {
        for (uint8_t i = 0; i < LED_NUM; i++) 
        {
            uint8_t color_idx = (i + offset) % GRADIENT_STEPS;
            set_loc_led(i + 1, 
                       gradient[color_idx][0],
                       gradient[color_idx][1],
                       gradient[color_idx][2]);
        }

        PWM_WS2812B_Show(LED_NUM);
        
        // 更新偏移量
        offset = (offset + 1) % GRADIENT_STEPS;
        
        delay_ms(frame_delay);
    }
}


/* 充电中有电流两边向中间叠加 */
void set_middle_leds_charging_yes(void)
{
    const uint8_t steps = 5;
    const uint16_t frame_delay = 15;
    const uint16_t total_frames = steps * 20; // 增加总帧数使动画更平滑
    
    for (uint16_t frame = 0; frame < total_frames; frame++) 
    {
        set_loc_led(1, 255, 127, 0);
        set_loc_led(10, 255, 127, 0);
        
        // 只循环前半部分，同时设置对称位置
        for (uint8_t i = 2; i <= 5; i++) 
        {
            uint8_t sym = 11 - i;
            
            // 更平滑的进度计算
            uint8_t progress = 0;
            int16_t start_frame = (i - 2) * 20;
            
            if (frame > start_frame) 
            {
                progress = MIN(255, (frame - start_frame) * 12); // 更平缓的变化
            }
            
            // 直接使用绿色渐变
            set_loc_led(i, 0, progress, 0);
            set_loc_led(sym, 0, progress, 0);
        }
        
        PWM_WS2812B_Show(LED_NUM);
        delay_ms(frame_delay);
    }
    
    // 可选：添加复位或保持最终状态的逻辑
    // reset_leds();
}

/* 充电中无电流两边向中间叠加 */
void set_middle_leds_charging_no(void)
{
    const uint8_t steps = 5;
    const uint16_t frame_delay = 15;
    const uint16_t total_frames = steps * 20; // 增加总帧数使动画更平滑
    
    for (uint16_t frame = 0; frame < total_frames; frame++) 
    {
        set_loc_led(1, 0, 255, 0);
        set_loc_led(10, 0, 255, 0);
        
        // 只循环前半部分，同时设置对称位置
        for (uint8_t i = 2; i <= 5; i++) 
        {
            uint8_t sym = 11 - i;
            
            // 更平滑的进度计算
            uint8_t progress = 0;
            int16_t start_frame = (i - 2) * 20;
            
            if (frame > start_frame) 
            {
                progress = MIN(255, (frame - start_frame) * 12); // 更平缓的变化
            }
            
            // 直接使用绿色渐变
            set_loc_led(i, 0, progress, 0);
            set_loc_led(sym, 0, progress, 0);
        }
        
        PWM_WS2812B_Show(LED_NUM);
        delay_ms(frame_delay);
    }
    
    // 可选：添加复位或保持最终状态的逻辑
    // reset_leds();
}

void breathing_insert_gun(void) 
{
    const uint8_t steps = 5;          // 动画步骤数（对称位置数）
    const uint16_t frame_delay = 5;   // 每帧延时(ms)
    const uint16_t fade_frames = 15;   // 淡入淡出帧数
    const uint16_t total_frames = steps * fade_frames * 2; // 总帧数
    
    for (uint16_t frame = 0; frame < total_frames; frame++) 
    {
        // 计算当前进度 (0~255)
//        uint8_t global_progress = (frame * 256) / total_frames;
        
        // 处理所有LED
        for (uint8_t i = 1; i <= 10; i++) 
        {
            // 计算对称位置 (1-10, 2-9, 3-8, 4-7, 5-6)
            uint8_t sym = 11 - i;
            
            // 确定当前LED的对称位置索引 (0=最中间, 4=最两边)
            uint8_t pos_index = (i <= 5) ? (5 - i) : (i - 6);
            
            // 计算当前对称位置的进度偏移
            uint16_t position_offset = pos_index * fade_frames * 2;
            
            // 计算当前LED的状态
            uint8_t brightness = 0;
            
            if (frame >= position_offset) 
            {
                uint16_t rel_frame = frame - position_offset;
                
                // 淡入阶段
                if (rel_frame < fade_frames) {
                    brightness = (rel_frame * 256) / fade_frames;
                } 
                // 保持亮起阶段
                else if (rel_frame < fade_frames * 3) {
                    brightness = 255;
                } 
                // 淡出阶段
                else if (rel_frame < fade_frames * 4) {
                    brightness = 255 - ((rel_frame - fade_frames * 3) * 256) / fade_frames;
                }
                // 超出范围保持熄灭
            }
            
            // 使用HSV实现绿色渐变 (HSV: 120°,100%,brightness%)
            uint8_t r, g, b;
            hsv2rgb(120, 255, brightness, &r, &g, &b);
            set_loc_led(i, r, g, b);
        }
        
        PWM_WS2812B_Show(10); // 10个LED
        delay_ms(frame_delay);
    }
}

// 修改PWM_WS2812B_Show函数
void PWM_WS2812B_Show(uint16_t num)
{
    // // 在启动前禁用DMA和定时器，确保状态复位
    // DMA_EnableChannel(DMA2_CH4, DISABLE);
    // TIM_Enable(TIM5, DISABLE);
    // // 清除DMA传输完成标志
    // DMA_ClearFlag(DMA2_FLAG_TC4, DMA2);
    
    // 计算总数据量 = LED数据 + 复位信号
    uint16_t total_size = num * DATA_SIZE; // RESET_SIZE≥6250
    // uint16_t total_size = (num * DATA_SIZE); // RESET_SIZE≥6250

    // 设置DMA传输量
    DMA_SetCurrDataCounter(DMA2_CH4, total_size + 1);
    DMA_EnableChannel(DMA2_CH4, ENABLE);
    TIM_Enable(TIM5, ENABLE);
    
    // 异步等待（推荐使用中断，非阻塞）
    while(DMA_GetFlagStatus(DMA2_FLAG_TC4, DMA2) != SET); 
    DMA_ClearFlag(DMA2_FLAG_TC4, DMA2);
    
    WS2812B_Reset();
    
}

void breathing_effect_fixed(uint8_t r, uint8_t g, uint8_t b) 
{
    const uint16_t period = 2000;        // 呼吸周期（ms）
    const uint16_t frame_delay = 20;    // 每帧延时(ms)
    const uint16_t frames = period / frame_delay; // 总帧数
    const float pi = 3.14159265f;       // π值

        for (uint16_t frame = 0; frame < frames; frame++) 
        {
            // 计算当前亮度 (使用正弦波实现平滑过渡)
            float phase = (2 * pi * frame) / frames;
            uint8_t brightness = (uint8_t)((sinf(phase) + 1) * 127.5f); // 0-255范围
            
            // 应用亮度到所有LED
            uint8_t current_r = (r * brightness) / 255;
            uint8_t current_g = (g * brightness) / 255;
            uint8_t current_b = (b * brightness) / 255;
            
            // 设置所有LED
            for (uint8_t i = 1; i <= LED_NUM; i++) 
            {
                set_loc_led(i, current_r, current_g, current_b);
            }
            
            PWM_WS2812B_Show(LED_NUM); // 更新10个LED
            delay_ms(frame_delay);
        }
}



