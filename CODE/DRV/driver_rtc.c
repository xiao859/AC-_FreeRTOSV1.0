#include "driver_rtc.h"

#define    USER_WRITE_BKP_DAT1_DATA   0xA5A5



static void rtc_SetDate(ts_rtc_time *RTC_Time)
{
  RTC->WRP = 0xCA;
  RTC->WRP = 0x53;
  RTC->INITSTS|=1<<7;//进入初始化模式
  while(!(RTC->INITSTS&1<<6)){}//等待初始化标志置1 
   //设置日期
   RTC->DATE=0;
  //年
  RTC->DATE=0;
  RTC->DATE|=(RTC_Time->year / 10)<<20;
  RTC->DATE|=(RTC_Time->year % 10)<<16;
  //星期1
  RTC->DATE|=(RTC_Time->week % 8)<<13;
  //月
  RTC->DATE|=(RTC_Time->mon / 10)<<12;
  RTC->DATE|=(RTC_Time->mon % 10)<<8;
  //日
  RTC->DATE|=(RTC_Time->day / 10)<<4;
  RTC->DATE|=(RTC_Time->day % 10)<<0;  
    
  /*设置时间*/
  RTC->TSH=0;
  RTC->TSH&=~(1<<22);//24小时制
  //时
  RTC->TSH|=(RTC_Time->hour / 10)<<20;
  RTC->TSH|=(RTC_Time->hour % 10)<<16; 
  //分
  RTC->TSH|=(RTC_Time->min /10)<<12; 
  RTC->TSH|=(RTC_Time->min %10)<<8;  
  //秒
  RTC->TSH|=(RTC_Time->sec /10)<<4; 
  RTC->TSH|=(RTC_Time->sec %10)<<0;
  RTC->INITSTS&=~(1<<7);//退出初始化模式
  RTC->WRP=0xff;
}

// static void rtc_GetDate(ts_rtc_time *RTC_Time)
// {
//   u32 date=RTC->DATE;
//   u32 tsh=RTC->TSH;
//   RTC_Time->year=((date>>20)&0xf)*10+ ((date>>16)&0xf);
//   RTC_Time->mon=((date>>12)&0x1)*10+ ((date>>8)&0xf);
//   RTC_Time->day=((date>>4)&0x3)*10+(date&0xf);
//   RTC_Time->week=((date>>13)&0x7);
//   //时间,注意，+-优先级 高于 &的优先级
//   RTC_Time->hour=((tsh>>20)&0x3)*10+((tsh>>16)&0xf);
//   RTC_Time->min=((tsh>>12)&0x7)*10+((tsh>>8)&0xf);
//   RTC_Time->sec=((tsh>>4)&0x7)*10+(tsh&0xf);
// }

// 修改读取函数，直接计算毫秒
static void rtc_GetDate(ts_rtc_time *RTC_Time)
{
    u32 date = RTC->DATE;
    u32 tsh = RTC->TSH;
    u32 subs = RTC->SUBS;  // 读取亚秒寄存器
    
    // 解析日期
    RTC_Time->year = ((date >> 20) & 0xf) * 10 + ((date >> 16) & 0xf);
    RTC_Time->mon = ((date >> 12) & 0x1) * 10 + ((date >> 8) & 0xf);
    RTC_Time->day = ((date >> 4) & 0x3) * 10 + (date & 0xf);
    RTC_Time->week = ((date >> 13) & 0x7);
    
    // 解析时间
    RTC_Time->hour = ((tsh >> 20) & 0x3) * 10 + ((tsh >> 16) & 0xf);
    RTC_Time->min = ((tsh >> 12) & 0x7) * 10 + ((tsh >> 8) & 0xf);
    RTC_Time->sec = ((tsh >> 4) & 0x7) * 10 + (tsh & 0xf);
    
    // 计算毫秒
    // 亚秒寄存器是递减计数器，从255递减到0
    // 毫秒 = (255 - 当前亚秒值) * 1000 / 256
    uint32_t subs_value = subs & 0xFF;  // 取低8位（0-255）
    uint32_t subs_passed = 255 - subs_value;  // 已过去的亚秒数
    RTC_Time->ms = (subs_passed * 1000) / 256;  // 计算毫秒
}

void driver_rtc_init(void)
{
	RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_PWR | RCC_APB1_PERIPH_BKP, ENABLE);
	
	PWR_BackupAccessEnable(ENABLE);
	
	if (USER_WRITE_BKP_DAT1_DATA != BKP_ReadBkpData(BKP_DAT1) )
	{
		RCC_EnableAPB1PeriphClk(RCC_APB1_PERIPH_PWR | RCC_APB1_PERIPH_BKP, ENABLE);
		RCC_EnableAPB2PeriphClk(RCC_APB2_PERIPH_AFIO, ENABLE);
		PWR_BackupAccessEnable(ENABLE);
		
		RCC_EnableRtcClk(DISABLE);
		RCC_EnableLsi(DISABLE);
		
		RCC_ConfigLse(RCC_LSE_ENABLE);
		
		while(RCC_GetFlagStatus(RCC_FLAG_LSERD) == RESET)
		{
			vTaskDelay(100);
		}
		
		RCC_ConfigRtcClk(RCC_RTCCLK_SRC_LSE);
		
		RCC_EnableRtcClk(ENABLE);
		RTC_WaitForSynchro();
		
		RTC_InitType  RTC_InitStructure;
		
		RTC_InitStructure.RTC_AsynchPrediv = 0x7F;
		RTC_InitStructure.RTC_SynchPrediv  = 0xFF;
		RTC_InitStructure.RTC_HourFormat   = RTC_24HOUR_FORMAT;
		RTC_Init(&RTC_InitStructure);
		
	    ts_rtc_time setRTC_TIME = {25, 1, 1, 12, 30, 30, 3, 0};
			
		rtc_SetDate(&setRTC_TIME);
		
		BKP_WriteBkpData(BKP_DAT1, USER_WRITE_BKP_DAT1_DATA);
	}
}


RTC_DateType RTC_Date;
RTC_TimeType RTC_Time;
void get_time_data(void)
{
	RTC_GetDate(RTC_FORMAT_BIN, &RTC_Date);
	RTC_GetTime(RTC_FORMAT_BIN, &RTC_Time);
}

//设置底层时间的S数
void set_rtc_time(ts_rtc_time *time)
{
	rtc_SetDate(time);
}

//获取底层时间的时间格式
void get_rtc_time(ts_rtc_time *time)
{
	rtc_GetDate(time);
}

//获取底层时间的S数
uint32_t get_rtc_time_s(ts_rtc_time *time)
{
	struct tm time_info = {0};  // 初始化 tm 结构体
	uint32_t sss = 0;
	
	time_info.tm_year = time->year + 100;
	time_info.tm_mon = time->mon - 1;
	time_info.tm_mday = time->day;
	time_info.tm_hour = time->hour;
	time_info.tm_min = time->min;
	time_info.tm_sec = time->sec;
	
	time_t time_in_seconds = mktime(&time_info);
	sss = time_in_seconds - 28800;
	return sss;
}

//格式转换，将时间格式转换为S
uint32_t time_to_s(ts_rtc_time *time)
{

    // 首先检查输入时间是否有效
    if (time == NULL || 
        time->year == 0 || 
        time->mon == 0 || time->mon > 12 ||
        time->day == 0 || time->day > 31 ||
        time->hour > 23 ||
        time->min > 59 ||
        time->sec > 59)
    {
        return 0; // 返回0表示无效时间
    }
    
	struct tm time_info = {0};  // 初始化 tm 结构体
	uint32_t sss = 0;
	
	time_info.tm_year = time->year + 100;
	time_info.tm_mon = time->mon - 1;
	time_info.tm_mday = time->day;
	time_info.tm_hour = time->hour;
	time_info.tm_min = time->min;
	time_info.tm_sec = time->sec;
	
	time_t time_in_seconds = mktime(&time_info);
	if(time_in_seconds == (time_t)(-1))
		return 0;
	
	sss = time_in_seconds - 28800;
	return sss;
}

// 获取当前日期标识（年月日，用于判断是否是同一天）
uint32_t get_current_day_id(void)
{
    ts_rtc_time current;
    get_rtc_time(&current);
    return (current.year * 10000 + current.mon * 100 + current.day);
}

// 获取当天指定时间的秒数
uint32_t get_today_time_seconds(uint8_t hour, uint8_t min, uint8_t sec)
{
    ts_rtc_time today;
    get_rtc_time(&today);
    
    // 设置为当天指定时间
    today.hour = hour;
    today.min = min;
    today.sec = sec;
    
    return time_to_s(&today);
}

// 将秒数转换为日期时间格式
void s_to_time(uint32_t seconds, ts_rtc_time *time)
{
    struct tm *time_info;
    time_t time_in_seconds = (time_t)seconds + 28800; // 加上8小时时区偏移
    
    time_info = gmtime(&time_in_seconds); // 使用gmtime而不是localtime，避免时区问题
    
    if (time_info != NULL && time != NULL)
    {
        time->year = time_info->tm_year - 100; // tm_year是从1900开始的年份
        time->mon = time_info->tm_mon + 1;     // tm_mon范围是0-11
        time->day = time_info->tm_mday;
        time->hour = time_info->tm_hour;
        time->min = time_info->tm_min;
        time->sec = time_info->tm_sec;
    }
    else
    {
        // 如果转换失败，设置为默认值
        if (time != NULL)
        {
            time->year = 25;
            time->mon = 1;
            time->day = 1;
            time->hour = 0;
            time->min = 0;
            time->sec = 0;
        }
    }
}
