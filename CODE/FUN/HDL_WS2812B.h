/*******************************************************************************
  * @file  HDL_WS2812B.h
  * @author  huiyang
  * @version  V1.0
  * @date  01/21/2022
  ******************************************************************************/ 
#ifndef _HDL_WS2812B_H
#define _HDL_WS2812B_H

#include "n32g45x.h" 
#include <stdlib.h>

#define WS2812B_PIN    GPIO_PIN_1
#define WS2812B_PORT   GPIOA
#define WS2812B_HIGH   GPIO_SetBits(WS2812B_PORT,WS2812B_PIN)
#define WS2812B_LOW	   GPIO_ResetBits(WS2812B_PORT,WS2812B_PIN)
/*	根据DataSheet定义0/1编码对应的高电平比较值，因为高电平在前，定义高电平的即可
**	高低电平的比例约为2:1
*/
// #define WS2812B_ARR 62		//TIM2的自动重装载值
// #define T0H 21						//0编码高电平时间占1/3
// #define T1H 41					//1编码高电平时间占2/3

#define WS2812B_ARR 77		//TIM2的自动重装载值
#define T0H 21						//0编码高电平时间占1/3
#define T1H 41					//1编码高电平时间占2/3


/* 灯珠亮的个数 */
#define LED_NUM  10		//底层驱动未用，为应用方便，先加上
#define DATA_SIZE  24 	    //WS2812B一个编码的bit数，3*8

#define TIM_CLK     125000000  // 125MHz
#define BIT_PERIOD  1.25e-6    // 1.25μs
#define ARR_VALUE   (uint32_t)(TIM_CLK * BIT_PERIOD - 1) // 155

void PWM_WS2812B_Init(uint16_t arr);
void WS2812B_Reset(void);
void set_led(uint8_t i, uint8_t r, uint8_t g, uint8_t b);
void set_all_leds(uint8_t r, uint8_t g, uint8_t b);
void set_half_leds(uint8_t r1, uint8_t g1, uint8_t b1, uint8_t r2, uint8_t g2, uint8_t b2); 
void set_loc_led(uint8_t i, uint8_t r, uint8_t g, uint8_t b);
void set_multi_leds(uint8_t *indices, uint8_t num, uint8_t r, uint8_t g, uint8_t b);
void encode_led(uint8_t r, uint8_t g, uint8_t b, uint16_t *data);
void encode_byte(uint8_t byte, uint16_t *data); 
void breathing_effect_fixed(uint8_t r, uint8_t g, uint8_t b); 
void breathing_insert_gun(void); 
void set_middle_leds_charging_yes(void);
void set_middle_leds_charging_no(void);
void smooth_flowing_rainbow(uint16_t duration_ms, uint16_t speed);
void PWM_WS2812B_Show(uint16_t num);
void reset_leds(void);














#endif
