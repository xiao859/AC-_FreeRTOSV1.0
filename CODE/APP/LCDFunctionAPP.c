#include "LCDFunctionAPP.h"
#include "EVSFunctionAPP.h"
#include "GlobalDataStruct.h"
#include "TimerFunctionAPP.h"
#include "MeterFunctionAPP.h"
#include "TimerFunctionAPP.h"
#include "driver_uart5.h"
#include "driver_extflash.h"
#include "driver_intflash.h"
#include "Log.h"
#include "charger_to_server.h"

#include <stdlib.h>

TaskHandle_t LCDTask_handler;

static uint8_t step_sta = 0;

int8_t norfalsh_flag = 1;
page_step gt_page_step; //页面出发标志

void qrcode_flush_data(void);
void para_flush_data(void);
void page_flush(void);
void page_receive(void);
void XRD_Write_Data(void);

static int8_t norfalsh_para_init(void);
static void norflash_savepara_process(void);



/*****************************************************************************/
/* 定义任务功能体函数 */
static void LCDFunctionAppTask(void * pvParameters);
static void LCDFunctionAppFunction(void);

/* 初始化任务 */
static void LCDFunctionAppTaskInit(void)
{
	xTaskCreate(LCDFunctionAppTask, "LCDFunctionAppTask", 256, NULL, 1, &LCDTask_handler);
}

void LCDFunctionAppInit(void)
{
	LCDFunctionAppTaskInit();
}

uint8_t flush_time;
uint8_t screen_cnt = 10; //屏幕是否存在
uint8_t screen_flag; //屏幕是否存在
static void LCDFunctionAppTask(void * pvParameters)
{
	norfalsh_flag = norfalsh_para_init();
	
	exitflash_para.cnt_reset ++;	//累计复位次数
	
	//norflash初始化完成标志
	norflash_init_flag = 1;

	flush_time = 0;	
	while(1)
	{
		LCDFunctionAppFunction();
		vTaskDelay(10);
	}
}


// void save_order_message_data(void)
// {
// 	static uint32_t cnt = 60000;
	
// 	cnt++;
// 	if(charge_data_info.dev_port_status == DEV_CHARGE && charge_data_info.offline_start_flag != 1)
// 	{
// 		if(cnt >= 60000) //20分钟存储一次
// 		{
// 			cnt = 0;
			
// 			PACK_DATA_0X3D *porder = get_add_order_data();
			
// 			//更新订单数据
// 			add_updata_order_data();
			
// 			//保存数据
// 			spi_flash_sector_erase(8192);
// 			vTaskDelay(100);
// 			porder->write_flag = 0x5a5a;
// 			spi_flash_buffer_write((uint8_t *)porder, 8192, sizeof(PACK_DATA_0X3D));
// 		}
// 	}
//     else
//     {
//         cnt = 60000;
//     }
// }

void save_order_message_data(void)
{
    static uint32_t cnt = 0;
    static uint32_t last_save_cnt = 0;
    static uint8_t phase_idx = 0;  // 当前阶段索引
    
    // 存储间隔配置（单位：10ms）
    static const uint32_t intervals[] = {
        3000,   // 30秒
        6000,   // 1分钟
        30000,  // 5分钟
        60000,  // 10分钟
        90000,  // 15分钟
        120000  // 30分钟
    };
    
    cnt++;
    
    if(charge_data_info.dev_port_status == DEV_CHARGE && charge_data_info.offline_start_flag != 1)
    {
        if(phase_idx < sizeof(intervals)/sizeof(intervals[0]))
        {
            // 检查是否达到当前阶段的存储时间
            if(cnt - last_save_cnt >= intervals[phase_idx])
            {
                last_save_cnt = cnt;
                phase_idx++;  // 进入下一阶段
                LOG_PRINT(1, "INFO", "+++++++++ NOW TIME: %u +++++++++\r\n", cnt);
                
                // 执行存储操作
                PACK_DATA_0X3D *porder = get_add_order_data();
                
                // 更新订单数据
                add_updata_order_data();
                
                // 保存数据
                spi_flash_sector_erase(8192);
                vTaskDelay(100);
                porder->write_flag = 0x5a5a;
                spi_flash_buffer_write((uint8_t *)porder, 8192, sizeof(PACK_DATA_0X3D));
            }
        }
        else
        {
            // 达到最后阶段后，使用最后一个间隔（20分钟）循环
            if(cnt - last_save_cnt >= intervals[5])
            {
                last_save_cnt = cnt;
                
                // 执行存储操作
                PACK_DATA_0X3D *porder = get_add_order_data();
                
                // 更新订单数据
                add_updata_order_data();
                
                // 保存数据
                spi_flash_sector_erase(8192);
                vTaskDelay(100);
                porder->write_flag = 0x5a5a;
                spi_flash_buffer_write((uint8_t *)porder, 8192, sizeof(PACK_DATA_0X3D));
            }
        }
    }
    else
    {
        // 不在充电状态，重置
        cnt = 0;
        last_save_cnt = 0;
        phase_idx = 0;
    }
}



static void LCDFunctionAppFunction(void)
{
	static uint8_t screen_flag_send = 0;
	flush_time++;
	screen_flag_send++;
	if(flush_time >= 50 )
	{	
		flush_time = 0;
		
		if(screen_flag)
		{
			//如果有屏幕页面刷新
			page_flush();
			qrcode_flush_data();
			para_flush_data();		
		}
	}
	
	if(screen_flag_send >= 100)
	{
		screen_flag_send= 0;
		XRD_Write_Data();
	}
		
	page_receive();	
	
	//保存桩参数
	norflash_savepara_process();	
	
	//保存订单
	save_order_message_data();
}

bool isAllElementsZero(char *arr, int size) {
    for (int i = 0; i < size; i++) {
        if (arr[i] != 0) {
            return false; 	// 只要有一个元素不为0，就返回false
        }
    }
    return true; 			// 所有元素都为0，返回true
}

static int8_t norfalsh_para_init(void)
{
	uint32_t id = spi_flash_read_id();
    ts_exitflash_para para;
    spi_flash_buffer_read((uint8_t*)&para, 0, sizeof(ts_exitflash_para));
    if(para.flash_flag == 0x5a5a)
    {
        memcpy(&exitflash_para, &para, sizeof(ts_exitflash_para));
        set_toltalele(exitflash_para.cnt_energy);
    }	

	return 0;
}

static void norflash_savepara_process(void)
{
	static uint16_t cnt = 0;
	
	cnt++;
	if(cnt >= 90000) //30分钟存储一次 修改：充电结束存一次
	{
		cnt = 0;
		if(norfalsh_flag == 0)
		{
			spi_flash_sector_erase(0);
			exitflash_para.flash_flag = 0x5a5a;
			spi_flash_buffer_write((uint8_t *)&exitflash_para, 0, sizeof(ts_exitflash_para));
		}
	}	
}




//static const char *DevStatus[] = {
//	"运行又不运行",
//	"启动",
//	"充电运行", // 2
//	"停止",
//	"故障",
//	"暂停",
//	"待机",
//	"预约中",
//	"  "
//};
static const char *DevStatus[] = {
	"未知态",
	"已插枪",
	"充电中",
	"充电完成", 
	"故障中",
	"暂停中",
	"空闲中",
	"预约中",
};

static const char *NetStatus[] = {
	"未连接",
	"已连接",//1
	"已掉线",
	"连接服务器",
	"注册桩编码",
	"请求登陆",
	"登陆", // 5
	"心跳",
	"订单上报",  //7
	"版本上报",  //8
};

//static const char *PwmStatus[] = {
//	"  ",
//	"启动",
//	"充电运行", // 2
//	"停止",
//	"故障",
//	"暂停",
//	"待机",
//	"预约中",
//	"  "
//};

static const char *LcdErrorStatus[] = {
	"无故障",
	"过压",
	"欠压", // 2
	"粘连",
	"过流",
	"地线",
	"急停",
	"过温",
	"CP异常",
	"漏电",
};

static const char *ScrStatType[] = {
	"未知方式",
	"刷卡启动",
	"蓝牙启动",
	"平台启动", // 2
	"即插即充",
};

//检测屏幕是否存在
void XRD_Write_Data(void)
{
	static uint8_t cnt = 0;
	cnt++;
	if(cnt >= 2)
	{
		cnt = 0;
		screen_cnt--;
	}
	if(screen_cnt >  5)
	{
		if(screen_cnt >= 10)
			screen_cnt = 10;
		screen_flag = 1;//有屏幕
	}
	if(screen_cnt <= 5)
	{
		screen_cnt = 5;
		screen_flag = 0; //无屏幕
	}
	uint8_t Packbuf[7] = {0x5A,0xA5,0x04,0x83,0x00,0x0F,0x01}; //屏幕存在性检测

	driver_uart5_write(Packbuf, 7);		//往串口3写数据
}

void XRD_Write_Addr(uint16_t addr, char* str, uint8_t strl)
{
	uint8_t len,i;
	uint8_t lenstr;
	uint8_t Packbuf[256 + 6] = {0};
	lenstr = strlen(str);

	Packbuf[0] = PACKHEAD1;
	Packbuf[1] = PACKHEAD2;
	len = 3 + strl;
	Packbuf[2] = len;
	Packbuf[3] = WRITE_VAR_CMD;
	Packbuf[4] = addr >> 8;
	Packbuf[5] = (uint8_t)addr;
	for(i=0; i <= strl; i++)
	{
		if( i >= lenstr)
			Packbuf[6+i] = 0;
		else
			Packbuf[6+i] = *(str+i);
	}

	driver_uart5_write(Packbuf, Packbuf[2] + 3);		//往串口3写数据
}

static void XRD_Write_Addr32(uint16_t addr, uint8_t *buff, uint8_t len)
{
	uint8_t i;
	uint8_t Packbuf[256 + 6] = {0};

	Packbuf[0] = PACKHEAD1;
	Packbuf[1] = PACKHEAD2;
	Packbuf[2] = 3 + (len *4);
	Packbuf[3] = WRITE_VAR_CMD;
	Packbuf[4] = addr >> 8;
	Packbuf[5] = (uint8_t)addr;
	for(i=0; i < len; )
	{
		Packbuf[6+i] = *(buff+3);
		Packbuf[7+i] = *(buff+2);
		Packbuf[8+i] = *(buff+1);
		Packbuf[9+i] = *(buff);
		i++;
		buff +=4;
	}
	driver_uart5_write(Packbuf, Packbuf[2] + 3);

}

static void XRD_Write_Addr16(uint16_t addr, uint8_t *buff, uint8_t len)
{
	uint8_t i;
	uint8_t Packbuf[256 + 6] = {0};

	Packbuf[0] = PACKHEAD1;
	Packbuf[1] = PACKHEAD2;
	Packbuf[2] = 3 + (len *2);
	Packbuf[3] = WRITE_VAR_CMD;
	Packbuf[4] = addr >> 8;
	Packbuf[5] = (uint8_t)addr;
	for(i=0; i < len; )
	{
		Packbuf[6+i] = *(buff+1);
		Packbuf[7+i] = *(buff);
		i++;
		buff +=2;
	}
	driver_uart5_write(Packbuf, Packbuf[2] + 3);
}

// 将16进制数转换为字符串
static void convertHexToString(const unsigned char *hex_data, int hex_len, char *output)
{
    const char *hex_chars = "0123456789ABCDEF";
    
    for (int i = 0; i < hex_len; i++) 
    {
        output[i * 2] = hex_chars[(hex_data[i] >> 4) & 0x0F];
        output[i * 2 + 1] = hex_chars[hex_data[i] & 0x0F];
    }
    output[hex_len * 2] = '\0';
}



//二维码刷新
void qrcode_flush_data(void)
{
    uint8_t charger_serial[6]; 
    load_charger_serial(charger_serial); // 传入地址获取序列号
    char temp[20];
    
    convertHexToString(charger_serial, 7, temp);

    // 基础URL部分
    const char *prefix = "https://evc.stratosiot.com/retail?g=";
    const char *suffix = "1"; // 原代码中的"1"后缀
    
    // 计算各部分长度
    size_t prefix_len = strlen(prefix);
    size_t suffix_len = strlen(suffix);
    size_t serial_len = strlen(temp); // 7字节序列号
    
    // 计算总长度并创建缓冲区
    size_t total_len = prefix_len + serial_len + suffix_len + 1; // +1 for null terminator
    char QRCode[total_len];
     
    // 组合字符串
    memcpy(QRCode, prefix, prefix_len);                      // 复制前缀
    memcpy(QRCode + prefix_len, temp, serial_len); // 插入序列号
    memcpy(QRCode + prefix_len + serial_len, suffix, suffix_len + 1); // 复制后缀+终止符

    // 显示二维码
    XRD_Write_Addr(0x3000, QRCode, total_len);
}

static unsigned char hex_to_bcd(unsigned char hex)
{
    return ((hex / 10) << 4) | (hex % 10);
}

screeninfo s_screeninfo;
void para_flush_data(void)
{
	//时间数据
	ts_rtc_time rtc_time;
	get_rtc_time(&rtc_time);
	s_screeninfo.BcdDatatime[0] = hex_to_bcd(rtc_time.year);
	s_screeninfo.BcdDatatime[1] = hex_to_bcd(rtc_time.mon);
	s_screeninfo.BcdDatatime[2] = hex_to_bcd(rtc_time.day);
	s_screeninfo.BcdDatatime[3] = hex_to_bcd(rtc_time.hour);
	s_screeninfo.BcdDatatime[4] = hex_to_bcd(rtc_time.min);
	s_screeninfo.BcdDatatime[5] = hex_to_bcd(rtc_time.sec);
	
	s_screeninfo.DevStatus = charge_data_info.dev_port_status;		//桩状态
	s_screeninfo.NetStatus = charge_data_info.connect_flag;			//4G状态
	s_screeninfo.StartType = charge_data_info.start_type;			//启动方式
	
	if(gt_err_code_data.err_code_bit.vol_out_err)
		s_screeninfo.ErrorStatus = 1;
	else if(gt_err_code_data.err_code_bit.vol_low_err)
		s_screeninfo.ErrorStatus = 2;
	else if(gt_err_code_data.err_code_bit.ac_relay_err)
		s_screeninfo.ErrorStatus = 3;	
	else if(gt_err_code_data.err_code_bit.cur_out_err)
		s_screeninfo.ErrorStatus = 4;

	else if(gt_err_code_data.err_code_bit.pe_err)
		s_screeninfo.ErrorStatus = 5;
	else if(gt_err_code_data.err_code_bit.stop_err)
		s_screeninfo.ErrorStatus = 6;
	else if(gt_err_code_data.err_code_bit.temp_err)
		s_screeninfo.ErrorStatus = 7;
	else if(gt_err_code_data.err_code_bit.cp_err)
		s_screeninfo.ErrorStatus = 8;
	else if(gt_err_code_data.err_code_bit.ac_protec_err)
		s_screeninfo.ErrorStatus = 9;
	else 
		s_screeninfo.ErrorStatus = 0;

	s_screeninfo.ErrCode = gt_err_code_data.err_code_byte; 			//故障状态
	
	s_screeninfo.ToltalPower =  exitflash_para.cnt_energy * 10000;  //总电量
	s_screeninfo.ChgPower = charge_data_info.current_power -  charge_data_info.start_power; //充电电量
	s_screeninfo.ElmGetVolA = gt_meter_data.ecc_v *0.01;            //显示电压值
	s_screeninfo.ElmGetCurA = gt_meter_data.ecc_i *0.01;			//显示电流值
	
	uint32_t charge_time = 0;
	charge_time = charge_data_info.duration;
	s_screeninfo.ChgTimeH = charge_time / 3600;
	s_screeninfo.ChgTimeM = (charge_time % 3600) / 60; 
	s_screeninfo.ChgTimeS = charge_time % 60;
	s_screeninfo.ChgTimeSec = charge_time;			        //显示充电时长
	
	
	s_screeninfo.CurrentCash = gt_meter_info.amt * 10000;	    	//显示当前金额
	
	s_screeninfo.Temp1 = gt_collect_value.temp_value; 				//显示当前温度
	
	s_screeninfo.GetRowAdcValue = gt_collect_value.cp_value;		//显示当前CP值
	
	
	
	uint8_t buff[32] ={0};
	uint32_t data32;
	XRD_Write_Addr(0x1000, (char *)DevStatus[s_screeninfo.DevStatus],32 );

	XRD_Write_Addr(0x1010, (char *)NetStatus[s_screeninfo.NetStatus],32 );
	XRD_Write_Addr(0x1020, (char *)"无",32 );	

	XRD_Write_Addr(0x1030, (char *)"无",32 );	
	XRD_Write_Addr(0x1060, (char *)LcdErrorStatus[s_screeninfo.ErrorStatus],32 );	
	
	XRD_Write_Addr(0x1040, (char *)"已上传",32 );	
	XRD_Write_Addr(0x1050, (char *)ScrStatType[s_screeninfo.StartType],32 );	

	memcpy( buff, gt_firmware_pile_para.pile_num, 20); //桩编码
	XRD_Write_Addr(0x1300, (char *)buff,32 );	
	
	memset(buff, 0 , 32 );
	
	sprintf((char *) buff,"%02X.%02X.%02X %02X:%02X:%02X",s_screeninfo.BcdDatatime[0],s_screeninfo.BcdDatatime[1],s_screeninfo.BcdDatatime[2],s_screeninfo.BcdDatatime[3], s_screeninfo.BcdDatatime[4],s_screeninfo.BcdDatatime[5]);
	XRD_Write_Addr(0x1310, (char *)buff,32 );	
	memset(buff, 0 , 32 );

	/*屏幕显示实时电流电压等值*/
	XRD_Write_Addr32(0x1380, (uint8_t *)&s_screeninfo.ToltalPower,1 );    		//显示总电量
	
	XRD_Write_Addr32(0x1382, (uint8_t *)&s_screeninfo.ChgPower,1 );	 		 	//显示充电电量

	XRD_Write_Addr32(0x1384, (uint8_t *)&s_screeninfo.ElmGetVolA, 1 );	      	//显示电压

	XRD_Write_Addr32(0x1386, (uint8_t *)&s_screeninfo.ElmGetCurA, 1 );		  	//显示电流

	sprintf((char *) buff,"%02d:%02d:%02d",s_screeninfo.ChgTimeH,s_screeninfo.ChgTimeM, s_screeninfo.ChgTimeS);
	XRD_Write_Addr(0x1410, (char *)buff,32 );
	memset(buff, 0 , 32 );
//	XRD_Write_Addr32(0x1388, (uint8_t *)&s_screeninfo.ChgTimeSec, 1 );		  	//显示充电时长

	XRD_Write_Addr32(0x138A, (uint8_t *)&s_screeninfo.Temp1, 1 );			  	//显示当前温度
	
	XRD_Write_Addr32(0x138C, (uint8_t *)&s_screeninfo.GetRowAdcValue, 1 );	  	//显示当前CP值
	
	XRD_Write_Addr32(0x138E, (uint8_t *)&s_screeninfo.CurrentCash, 1 );		  	//显示当前金额值

	XRD_Write_Addr32(0x1400, (uint8_t *)&cal_para_buf[3], 1 );		  	//显示校准脉冲个数
	
	if(gt_meter_info.cal_success_flag == 1)
	{
		XRD_Write_Addr(0x1420, (char *)"",32 );
		XRD_Write_Addr(0x1430, (char *)"通过",32 );	
	}
	else
	{
		XRD_Write_Addr(0x1430, (char *)"",32 );	
		XRD_Write_Addr(0x1420, (char *)"失败",32 );	
	}
	
	/*屏幕显示故障码*/
	data32 = s_screeninfo.ErrCode;
	if(1)
	{
		data32  |= (1<<8 );
	}
	XRD_Write_Addr16(0x1090, (uint8_t *)&data32, 1 );
	
	uint8_t on_sta;
	on_sta = charge_data_info.connect_flag;
	
	if(gt_charge_manger.online == 1)
		XRD_Write_Addr16(0x2060, &on_sta, 1);
	else
		XRD_Write_Addr16(0x2060, &on_sta, 1);

	//显示版本号
	XRD_Write_Addr(0x1500, (char *)SW_VERSION,32);	
	
	if(step_sta != 2)
	{
		//显示设备号
		XRD_Write_Addr(0x1600, (char *)gt_firmware_pile_para.pile_num, 20);
		
		//显示IP
		XRD_Write_Addr(0x1640, (char *)gt_firmware_pile_para.ip_addr, 32);
		
		//显示PORT
		char port[] = "0000";
		snprintf(port, sizeof(port), "%d", gt_firmware_pile_para.port);
		XRD_Write_Addr(0x1670, (char *)port, 32);
	}
}

static void page_cmd(uint8_t page_num)
{
	uint8_t buf[10];
	buf[0] = 0x5a;
	buf[1] = 0xa5;
	buf[2] = 0x07;
	buf[3] = 0x82;	
	buf[4] = 0x00;
	buf[5] = 0x84;
	buf[6] = 0x5a;
	buf[7] = 0x01;
	buf[8] = 0x00;
	buf[9] = page_num;
	
	driver_uart5_write(buf, sizeof(buf));
}

static uint8_t cal_again_flag = 0;
static uint8_t cal_first_flag = 0;
static uint8_t cal_again_start_flag = 0;
char *code_buf = "kdnt66";

//5A A5 0E 83 20 4F 05 5A 06 6B 64 6E 74 36 36 FF FF 
//char pile_num_code[20+1];
firmware_pile_para gfirmware_pile_para;
uint8_t pile_updata_flag;
uint8_t ip_updata_flag;
uint8_t port_updata_flag;
void page_receive(void)
{
		if(gt_uart5_rcv_data.flag == 1)
		{
			gt_uart5_rcv_data.flag = 0;
			
			//密码设置
			if(gt_uart5_rcv_data.length == 17)
			{
				if((gt_uart5_rcv_data.data[0] == 0x5a) && (gt_uart5_rcv_data.data[1] == 0xa5) &&
				   (gt_uart5_rcv_data.data[4] == 0x20) && (gt_uart5_rcv_data.data[5] == 0x4f))
				{
					if(!memcmp((uint8_t*)code_buf, gt_uart5_rcv_data.data + 9, 6))
						gt_page_step.key_code_flag = 1;
				}
			}	
			
			//返回主页
			if(gt_uart5_rcv_data.length == 9)
			{
				if((gt_uart5_rcv_data.data[0] == 0x5a) && (gt_uart5_rcv_data.data[1] == 0xa5) &&
				   (gt_uart5_rcv_data.data[4] == 0x18) && (gt_uart5_rcv_data.data[5] == 0x00))
				{
					gt_page_step.set_back_flag = 1;
					
					pile_updata_flag = 0;
					ip_updata_flag = 0;
					port_updata_flag = 0;
				}
			//屏幕是否存在2025年10月28日09:28:34			
			if((gt_uart5_rcv_data.data[0] == 0x5a) && (gt_uart5_rcv_data.data[1] == 0xa5) &&
				(gt_uart5_rcv_data.data[4] == 0x00) && (gt_uart5_rcv_data.data[5] == 0x0f))
			{
				screen_cnt++;
			}					
			}	
			
			//输入设备号
			if((gt_uart5_rcv_data.data[0] == 0x5a) && (gt_uart5_rcv_data.data[1] == 0xa5) &&
			   (gt_uart5_rcv_data.data[4] == 0x15) && (gt_uart5_rcv_data.data[5] == 0xff))	
			{
				if(gt_uart5_rcv_data.data[8] <= sizeof(gfirmware_pile_para.pile_num) - 1)
				{
					if(gt_uart5_rcv_data.data[8] == 0)
						return;
					
					pile_updata_flag = 1;
					memcpy(gfirmware_pile_para.pile_num, (char*)gt_uart5_rcv_data.data + 9, gt_uart5_rcv_data.data[8]);
				}
			}	
			
			//输入IP地址
			if((gt_uart5_rcv_data.data[0] == 0x5a) && (gt_uart5_rcv_data.data[1] == 0xa5) &&
			   (gt_uart5_rcv_data.data[4] == 0x16) && (gt_uart5_rcv_data.data[5] == 0x3f))	
			{
				if(gt_uart5_rcv_data.data[8] <= sizeof(gfirmware_pile_para.ip_addr) - 1)
				{
					if(gt_uart5_rcv_data.data[8] == 0)
						return;
					
					ip_updata_flag = 1;
					memcpy(gfirmware_pile_para.ip_addr, (char*)gt_uart5_rcv_data.data + 9, gt_uart5_rcv_data.data[8]);
				}
			}

			//输入IP端口号
			if((gt_uart5_rcv_data.data[0] == 0x5a) && (gt_uart5_rcv_data.data[1] == 0xa5) &&
			   (gt_uart5_rcv_data.data[4] == 0x16) && (gt_uart5_rcv_data.data[5] == 0x6f))	
			{
				if(gt_uart5_rcv_data.data[8] == 4)
				{
					char port[4] = {0};
					
					port_updata_flag = 1;
					memcpy(port, (char*)gt_uart5_rcv_data.data + 9, 4);
					gfirmware_pile_para.port = atoi(port);
				}
			}			
				
			//保存设备号
			if(gt_uart5_rcv_data.length == 9)
			{
				if((gt_uart5_rcv_data.data[0] == 0x5a) && (gt_uart5_rcv_data.data[1] == 0xa5) &&
				   (gt_uart5_rcv_data.data[4] == 0x18) && (gt_uart5_rcv_data.data[5] == 0x02))
				{
					if((pile_updata_flag == 1) || 
					   (ip_updata_flag == 1)   || 
					   (port_updata_flag == 1) )
					{
						internal_flash_read(0x0803F000, (uint32_t*)&gt_firmware_pile_para, sizeof(firmware_pile_para));
					}
					else
						return;
					
					 if(pile_updata_flag == 1)
					{
						memcpy(gt_firmware_pile_para.pile_num, gfirmware_pile_para.pile_num, 20);
						
					}
					
					if(ip_updata_flag == 1)
					{
						memcpy(gt_firmware_pile_para.ip_addr, gfirmware_pile_para.ip_addr, 32);
						gt_firmware_pile_para.ip_addr_flag = 0x5a;
					}
					
					if(port_updata_flag == 1)
					{
						gt_firmware_pile_para.port = gfirmware_pile_para.port;
						gt_firmware_pile_para.port_flag = 0x5a;
					}
					
					pile_updata_flag = 0;
					ip_updata_flag = 0;
					port_updata_flag = 0;
					
					//存储	
					internal_flash_erase_page(0x0803F000);
					vTaskDelay(50);
					internal_flash_write(0x0803F000, (uint32_t*)&gt_firmware_pile_para, sizeof(firmware_pile_para));
					vTaskDelay(50);
					internal_flash_read(0x0803F000, (uint32_t*)&gt_firmware_pile_para, sizeof(firmware_pile_para));
					memcpy(charge_data_info.pile_num, gt_firmware_pile_para.pile_num, 20);
				}
			}

		// 执行校准操作
		if (gt_uart5_rcv_data.length == 9)
		{
			if ((gt_uart5_rcv_data.data[0] == 0x5a) && (gt_uart5_rcv_data.data[1] == 0xa5) &&
				(gt_uart5_rcv_data.data[4] == 0x20) && (gt_uart5_rcv_data.data[5] == 0x60))
			{
				// 已经校准过的校准操作
				cal_again_start_flag = 1;
				gt_meter_info.cal_start_flag = 1;
				gt_meter_info.cal_realyopen_flag = 1;
			}

			if ((gt_uart5_rcv_data.data[0] == 0x5a) && (gt_uart5_rcv_data.data[1] == 0xa5) &&
				(gt_uart5_rcv_data.data[4] == 0x20) && (gt_uart5_rcv_data.data[5] == 0x70))
			{
				// 已经校准过的校准操作
				if (cal_para_buf[4] == 1)
				{
					cal_again_flag = 1;
				}
				// 第一次开始校准
				if ((cal_para_buf[4] == 0) || (cal_para_buf[4] == 0xFFFFFFFF))
				{
					cal_first_flag = 1;
					gt_meter_info.cal_start_flag = 1;
					gt_meter_info.cal_realyopen_flag = 1;
				}
			}
		}			
			
	}	
}

void page_flush(void)
{
	switch(step_sta)
	{
		//待机界面
		case 0:
		{
			//密码输入，进入配置页面
			if(gt_page_step.key_code_flag == 1)
			{
				gt_page_step.key_code_flag = 0;
				step_sta = 2;
				return;
			}
			
			//枪口充电跳转到充电页面
			if(charge_data_info.dev_port_status  == DEV_CHARGE)
			{
				step_sta = 1;
				return;
			}
			
			page_cmd(0);
			break;
		}
		//充电界面
		case 1:
		{
			//空闲回到待机页面
			if(charge_data_info.dev_port_status == DEV_IDLE)
			{
				step_sta = 0;
				return;
			}
			
//			//跳转到暂停页面
//			else if(charge_data_info.dev_port_status == DEV_PAUSE)
//			{
//				sta = 3;
//				return;				
//			}
			
			page_cmd(1);
			break;
		}

		//配置界面
		case 2:
		{
			//触发返回按钮 回到待机页面
			if(gt_page_step.set_back_flag == 1)
			{
				gt_page_step.set_back_flag = 0;
				step_sta = 0;
				return;
			}
			
			if (cal_first_flag == 1)
			{
				cal_first_flag = 0;
				step_sta = 4;
				return;
			}
		
			if (cal_again_flag == 1)
			{
				cal_again_flag = 0;
				step_sta = 3;
				return;
			}
			
			page_cmd(2);
			break;
		}
		//暂停界面
		case 3:
		{
//			//空闲回到待机页面
//			if(charge_data_info.dev_port_status == DEV_IDLE)
//			{
//				sta = 0;
//				return;
//			}
//			
//			//恢复充电  返回充电界面
//			else if(charge_data_info.dev_port_status == DEV_CHARGE)
//			{
//				sta = 1;
//				return;				
//			}
//			
//			else if(charge_data_info.dev_port_status == DEV_STOP)
//			{
//				sta = 1;
//				return;					
//			}

//			page_cmd(3);
//			break;	
			if (cal_again_start_flag == 0)
			{
				page_cmd(4);
				if (gt_page_step.set_back_flag == 1)
				{
					gt_page_step.set_back_flag = 0;
					step_sta = 2;
					return;
				}
			}

			if (cal_again_start_flag == 1)
			{

				if (gt_meter_info.cal_finish_flag == 1)
				{
					page_cmd(5);

					if (gt_page_step.set_back_flag == 1)
					{
						cal_again_start_flag = 0;
						gt_meter_info.cal_finish_flag = 0;
						gt_page_step.set_back_flag = 0;
						step_sta = 2;
						return;
					}
				}
			}
			break;
		}
		
		//校准页面
		case 4:
		{
			if (gt_meter_info.cal_start_flag == 0)
			{
				page_cmd(5);

				if (gt_page_step.set_back_flag == 1)
				{
					gt_page_step.set_back_flag = 0;
					step_sta = 2;
					return;
				}
			}
			
			break;
		}
	}
}
