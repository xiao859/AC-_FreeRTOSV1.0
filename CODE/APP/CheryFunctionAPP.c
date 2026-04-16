#include "CheryFunctionAPP.h"
#include "GlobalDataStruct.h"
#include "EVSFunctionAPP.h"
#include "NetFunctionAPP.h"

#include "MeterFunctionAPP.h"
#include "driver_uart2.h"
#include "md5_crc.h"
#include "driver_intflash.h"
#include "driver_extflash.h"

ts_chery_para_cfg chery_para_cfg; //参数配置
ts_chery_data_info chery_data_info;
ts_chery_cmd_ctrl chery_cmd_ctrl;
CHERY_STAGE_TYPE_STEP chery_stage_type_step;

BydNet4gUpdataInfo Net4gUpdataInfo;

unsigned char hex_to_bcd(unsigned char hex)
{
    return ((hex / 10) << 4) | (hex % 10);
}

unsigned char bcd_to_hex(unsigned char bcd)
{
    return (bcd >> 4) * 10 + (bcd & 0x0F);
}

void chery_public_data_init(void)
{
//	char *pile_num = "157026070DS221003001";
//	memcpy(charge_data_info.pile_num, pile_num, 20);
	
	charge_data_info.pnp_mode_flag = 0;
	
//#ifdef	POWER35KW	
//	charge_data_info.demand_cur = 16;
//#else
//	charge_data_info.demand_cur = 32;
//#endif
}


/* 数据转换 */
static uint16_t endianSwap16(uint16_t data) 
{
	Integer16 raw, next;
	uint8_t i = 0;
	raw.value = data;
	next.value = 0;
	for(i = 0; i< 2;i++)
	{
		next.bytes[i]= raw.bytes[1-i];
	}
	return next.value;
}

static uint32_t endianSwap32(uint32_t data) 
{
	Integer32 raw, next;
	uint8_t i = 0;
	raw.value = data;
	next.value = 0;
	for(i = 0; i< 4;i++)
	{
		next.bytes[i]= raw.bytes[3-i];
	}
	return next.value;
}
/**********************************************/


ts_chery_pack_data chery_pack_data;
uint8_t pack_data[1400];
uint8_t tea_key[16] = {0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,0x10};

uint8_t check_sum(uint8_t *buf, uint16_t len) //buf为数组，len为数组长度
{ 
    uint16_t i= 0;
	uint8_t  ret = 0;
    for(i=0; i<len; i++)
    {
        ret += *(buf++);
    }
    ret = ret;
    return ret;
}

//获取设备型号
void get_dev_model(uint8_t *buff) //获取桩型号
{
#ifdef SHANGHAI_DB
#ifdef POWER35KW
	memcpy(buff,"KDNT/CD-DA73.5",sizeof("KDNT/CD-DA73.5"));
#else
	memcpy(buff,"KDNT/CD-DA7",sizeof("KDNT/CD-DA7"));
#endif	
	
	
#else	
#ifdef POWER35KW
	memcpy(buff,"KDNT/BYD-TS-3.5",sizeof("KDNT/BYD-TS-3.5"));
#else
	memcpy(buff,"KDNT/BYD-TS-7",sizeof("KDNT/BYD-TS-7"));
#endif
#endif	
	
}

////得到设备状态
//uint8_t get_dev_status(void)
//{
//	if(chery_sta_data.dev_status)
//		return chery_sta_data.dev_status;
//	else
//		return 6;
////6：待机 插枪未连接,充电桩空闲
////1：启动 枪已经连接，等待授权启动或已经授权成功，等待车辆启动
////2：充电运行 正在充电
////3：停止 刷卡停止/远程停止/取消预约/
////4：故障 不可恢复故障
////5：暂停 故障恢复中......
////7：预约中 预约成功，等待充
//}


void uart2_send_data(uint8_t *data, uint16_t length)
{
    if (xSemaphoreTake(xMutex, portMAX_DELAY) == pdTRUE) {
        // 在获得信号量后，进行串口发送操作
        driver_uart2_write(data, length);
        xSemaphoreGive(xMutex);  // 发送完成后释放信号量
    }	
}

void chery_pack_data_send(uint16_t function_cmd, uint16_t encry_len, uint16_t len, uint8_t *data)
{
	/* 数据拷贝 */

	chery_pack_data.start_field1 = 0x23; 					//起始域1
	chery_pack_data.start_field2 = 0x23; 					//起始域2
	chery_pack_data.protocol_ver = CHERY_PROTOCOL_VER; 		//协议版本
	chery_pack_data.function_cmd = endianSwap16(function_cmd); 			//功能码
	memcpy(chery_pack_data.pile_num, charge_data_info.pile_num, 20); 				//充电桩编号
	chery_pack_data.Port = 1;          						//枪号
	
	chery_pack_data.fill_len = encry_len - len;       		//补位长度
	chery_pack_data.encry_len = endianSwap16(encry_len);	//数据域加密后的长度
	chery_pack_data.encry_type = 0x01;   					//加密类型
	chery_pack_data.pack_type = 0x01;    					//包类型
	chery_pack_data.pack_num = 0x01;      					//包编码
	chery_pack_data.pack_total = 0x01;   					//包总数
	memcpy(chery_pack_data.pack_data, data, encry_len);  	//数据域	
	chery_pack_data.sum_crc  = check_sum(chery_pack_data.pack_data, encry_len);  //校验码
	chery_pack_data.pack_data[ encry_len] = 0x0d;
	chery_pack_data.pack_data[ encry_len +1] = 0x0a;

    uart2_send_data((uint8_t*)&chery_pack_data, (&chery_pack_data.pack_data[encry_len+2] - (uint8_t*)&chery_pack_data));
}

MD5_CTX Md5Ctrl;

//注册桩编码
void chery_send_register(void)
{
	uint16_t temp16;
	uint32_t temp32;
	
	uint8_t FirstKey[16] = {0};

	//首次注册时，秘钥采用MD5加密，加密采用桩编号
	hmac_md5(FirstKey, charge_data_info.pile_num, 20, charge_data_info.pile_num, 20);	
	
	memset(pack_data, 0, sizeof(pack_data));
	uint8_t *pdatabuf = &pack_data[0];
	*pdatabuf++ = 0xAA;	 //标识
	
	pdatabuf+=6;  //时间
	
	MD5Init(&Md5Ctrl);
	MD5Update(&Md5Ctrl, charge_data_info.pile_num,20);
	MD5Final(&Md5Ctrl, pdatabuf);
	pdatabuf += 16;
	
	temp16 = pdatabuf- &pack_data[0]; //原始数据长度
	
	if( (temp16%4) == 0 )
		temp32 = temp16;
	else
		temp32 = ((temp16 /4) +1) * 4;
	temp32 = btea_encrypt(pack_data, FirstKey, temp32);
	
	chery_pack_data_send(0x10d, temp32, temp16, pack_data);
}


//请求登录
void chery_send_query_logic(void)
{
	uint16_t encry_data_len;
	
	memset(pack_data, 0, sizeof(pack_data));
	pack_data[0] = 0xAA;
	
	encry_data_len = btea_encrypt(pack_data, chery_data_info.last_key, 8);
	chery_pack_data_send(0x1312, encry_data_len, 1, pack_data);
}

//登录
void chery_send_logic(void)
{
	uint16_t temp16;
	uint32_t temp32;
	uint64_t temp64;
	
	memset(pack_data, 0, sizeof(pack_data));
	
	uint8_t *pdatabuf = &pack_data[0];
	
	//APP登录信息, 需要MD5加密 16byte
	pdatabuf += 16;
	
	//桩编号数据，需要MD5加密 16byte
	pdatabuf += 16;
	
	*pdatabuf++ = 0x02; //设备类型：单相交流设备
	*pdatabuf++ = 0x01; //枪个数：单枪
	   
#ifdef	POWER35KW
	 power16 = endianSwap16(350);
#else
	 temp16 = endianSwap16(700);  
#endif	
	memcpy(pdatabuf, &temp16, 2 );			//额定功率
	pdatabuf += 2;	
	
	temp32 = endianSwap32(HARDWAREVERSION);	//硬件版本
	memcpy(pdatabuf, &temp32, 4 );
	pdatabuf += 4;

	temp32 = endianSwap32(SOLFWAREVERSION);	//软件版本
	memcpy(pdatabuf, &temp32, 4 );
	pdatabuf += 4;
	
	*pdatabuf++ = 0x03;						//充电设备接口类型：模式3 连接方式C	
	
	*pdatabuf++ = chery_para_cfg.authentication_permission;		//鉴权权限
	*pdatabuf++ = chery_para_cfg.bluetooth_key;                 //蓝牙钥匙
	*pdatabuf++ = chery_para_cfg.auto_chg;                      //即插即用
	
#ifdef	POWER35KW
	temp16 = endianSwap16(16);
#else
	temp16 = endianSwap16(32);
#endif	
	memcpy(pdatabuf, &temp16, 2 );	//额定电流
	pdatabuf += 2;
	
	temp16 = endianSwap16(220);
	memcpy(pdatabuf, &temp16, 2 );  //额定电压
	pdatabuf += 2;		
	
	temp32 = endianSwap32(charge_data_info.fault_code);  //故障码1
	pdatabuf+=4;//故障码1
	pdatabuf+=4;//故障码2
	pdatabuf+=4;//故障码3
	pdatabuf+=4;//故障码4
	
	double Longitude = 0;
	memcpy(&temp64, &Longitude, 8  );
	temp64 = sw64(temp64);
	memcpy(pdatabuf, &temp64, 8 ); 		//经度
	pdatabuf += 8;	
	
	double Latitude = 0;
	memcpy(&temp64, &Latitude, 8  );
	temp64 = sw64(temp64);
	memcpy(pdatabuf, &temp64, 8 ); 		//纬度
	pdatabuf+=8;

	memcpy(pdatabuf, charge_data_info.ccid, 20);  	//ccid
	pdatabuf +=20;
	
	memcpy(pdatabuf, charge_data_info.imsi, 15);     //imsi
	pdatabuf +=15;	
	
	temp32 = HARDWARE4G_VERSION;
	temp32 = endianSwap32(temp32);
	memcpy(pdatabuf, &temp32, 4 );
	pdatabuf += 4;

	temp32 = SOLFWARE4G_VERSION;
	temp32 = endianSwap32(temp32);
	memcpy(pdatabuf, &temp32, 4 );
	pdatabuf += 4;	
	
	*pdatabuf++ =1;//国标
	
	get_dev_model(pdatabuf); //设备型号
	pdatabuf += 20;
	
	temp16 = pdatabuf- &pack_data[0]; //原始数据长度
	
	if( (temp16%4) == 0 )
		temp32 = temp16;
	else
		temp32 = ((temp16 /4) +1) * 4;
	temp32 = btea_encrypt(pack_data, chery_data_info.last_key, temp32);
	
	chery_pack_data_send(0x1323, temp32, temp16,pack_data);	
}

//发送心跳
void chery_send_heart(void)
{
	memset(pack_data, 0, sizeof(pack_data));
	chery_pack_data_send(0x101,0, 0, pack_data);
}

//发送状态信息
void chery_send_status(void)
{
	uint16_t data16temp;
	uint32_t data32temp;
	
	uint8_t *pdatabuf = &pack_data[0];
	memset(pack_data, 0, sizeof(pack_data));
	
	*pdatabuf++ = charge_data_info.dev_port_status;		//设备状态
	
//	get_data_time(pdatabuf);
	pdatabuf += 6;
	
	charge_data_info.fault_code = gt_err_code_data.err_code_byte;
	data32temp = endianSwap32(charge_data_info.fault_code);  //故障码1
	memcpy(pdatabuf, &data32temp, 4 );
	pdatabuf+=4;//故障码1
	pdatabuf+=4;//故障码2
	pdatabuf+=4;//故障码3
	pdatabuf+=4;//故障码4
	
	data32temp = endianSwap32(charge_data_info.port_num);
	memcpy(pdatabuf, &data32temp, 4 );  //插枪次数
	pdatabuf+=4;
	
	data16temp = pdatabuf- &pack_data[0]; //原始数据长度
	
	if( (data16temp%4) == 0 )
		data32temp = data16temp;
	else
		data32temp = ((data16temp /4) +1) * 4;
	data32temp = btea_encrypt(pack_data, chery_data_info.last_key, data32temp);
	
	chery_pack_data_send(0x102, data32temp, data16temp, pack_data);	
}

//交易过程数据
void chery_send_bill(uint8_t status)
{
	uint16_t data16temp;
	uint32_t data32temp;
	uint64_t data64temp;
	
	uint8_t *pdatabuf = &pack_data[0];
	memset(pack_data, 0, sizeof(pack_data));
	
	memcpy(pdatabuf, charge_data_info.order_num, 10); //充电订单号
	pdatabuf +=10;
	
	memcpy(pdatabuf, charge_data_info.server_uuid, 6);       //服务器UUID
	pdatabuf +=6;
	
	*pdatabuf++ = status;             //交易状态
	
	memcpy(pdatabuf, charge_data_info.card_num, 4);          //卡号
	pdatabuf +=16;
	
	*pdatabuf++ = 0xff;                 //SOC
	*pdatabuf++ = 0xff;	
	
	data16temp = endianSwap16(charge_data_info.demand_cur);
	memcpy(pdatabuf, &data16temp, 2);                       //平台需求电流
	pdatabuf += 2;
	
	data32temp = endianSwap32(charge_data_info.demand_pow);
	memcpy(pdatabuf, &data32temp, 4);                       //平台需求功率
	pdatabuf += 4;	
	
	data16temp = endianSwap16(charge_data_info.output_vol);  //输出电压
	memcpy(pdatabuf, &data16temp, 2);
	pdatabuf += 2;
	
	data16temp = endianSwap16(charge_data_info.output_cur);  //输出电流
	memcpy(pdatabuf, &data16temp, 2);
	pdatabuf+=2;
	
	pdatabuf+=12;
	
	//启动
	if(status == 1)
	{
		memcpy(pdatabuf, charge_data_info.start_time, 6);    //时间
		pdatabuf+=6;	
		
		*pdatabuf++ = charge_data_info.start_type;           //启动方式
		
		data64temp = sw64(charge_data_info.start_power);     //电表读数
		memcpy(pdatabuf, &data64temp, 8 );
		pdatabuf+=8;
	}
	//数据更新
	else if(status == 2)
	{
		memcpy(pdatabuf, charge_data_info.current_time, 6);  //当前时间
		pdatabuf+=6;	
		
		*pdatabuf++ = charge_data_info.start_type;           //启动方式
		
		data64temp = sw64(charge_data_info.current_power);   //当前电表读数
		memcpy(pdatabuf, &data64temp, 8 );
		pdatabuf+=8;
	}
	//停止
	else if(status == 3)
	{
		memcpy(pdatabuf, charge_data_info.end_time, 6);      //当前时间
		pdatabuf+=6;	
		
		*pdatabuf++ = charge_data_info.start_type;           //启动方式
		
		data64temp = sw64(charge_data_info.end_power);       //结束电表读数
		memcpy(pdatabuf, &data64temp, 8 );
		pdatabuf+=8;
	}
	else
	{
		pdatabuf+=6;
		*pdatabuf++ = charge_data_info.start_type; 
		pdatabuf+=8;
	}
	
	data32temp = endianSwap32(charge_data_info.fault_code); //故障码
	memcpy(pdatabuf, &data32temp, 4 );
	pdatabuf += 4;//故障码1
	pdatabuf += 4;//故障码2
	pdatabuf += 4;//故障码3
	pdatabuf += 4;//故障码4
	
	*pdatabuf++ = charge_data_info.temp;                    //温度
	*pdatabuf++ = charge_data_info.temp;                    //温度
	*pdatabuf++ = charge_data_info.temp;                    //温度
	
	data16temp = endianSwap16(charge_data_info.power);       //功率
	memcpy(pdatabuf, &data16temp, 2);
	pdatabuf+=2;	
	
	pdatabuf+= 17;                                          //车辆VIN码
	
	*pdatabuf++ = charge_data_info.stop_reason;              //停止原因
	
	pdatabuf += 4; 		//消费金额
	*pdatabuf ++= 0;    //时段
	
	data16temp = pdatabuf- &pack_data[0]; //原始数据长度
	if( (data16temp%4) == 0 )
		data32temp = data16temp;
	else
		data32temp = ((data16temp /4) +1) * 4;
	data32temp = btea_encrypt(pack_data, chery_data_info.last_key, data32temp);
	
	chery_pack_data_send(0x103, data32temp, data16temp, pack_data);	
}

//充电记录报文
void chery_send_record(void)
{
	uint16_t data16temp;
	uint32_t data32temp;
	uint64_t data64temp;
	
	uint8_t *pdatabuf = &pack_data[0];
	memset(pack_data, 0, sizeof(pack_data));
	
	memcpy(pdatabuf, charge_data_info.order_num, 10); 	//充电订单号
	pdatabuf +=10;
	
	memcpy(pdatabuf, charge_data_info.server_uuid, 6);  //服务器UUID
	pdatabuf +=6;
	
	memcpy(pdatabuf, charge_data_info.card_num, 4);     //卡号
	pdatabuf +=16;
	
	*pdatabuf++ = 0xff;                                 //起始SOC
	*pdatabuf++ = 0xff;	
	*pdatabuf++ = 0xff;                                 //结束SOC
	*pdatabuf++ = 0xff;	
	
	*pdatabuf++ = charge_data_info.start_type;          //启动方式
	pdatabuf+= 17;                                      //车辆VIN码	
	
	memcpy(pdatabuf, charge_data_info.start_time, 6);   //起始时间
	pdatabuf += 6;
	memcpy(pdatabuf, charge_data_info.end_time, 6);     //结束时间
	pdatabuf += 6;
	
	data32temp = endianSwap32(charge_data_info.duration);
	memcpy(pdatabuf, &data32temp, 4);                   //充电时长
	pdatabuf += 4;	
	
	data64temp = sw64(charge_data_info.start_power);    //开始电表读数
	memcpy(pdatabuf, &data64temp, 8 );
	pdatabuf+=8;
	
	data64temp = sw64(charge_data_info.end_power);      //结束电表读数
	memcpy(pdatabuf, &data64temp, 8 );
	pdatabuf+=8;
	
	data32temp = endianSwap32(charge_data_info.fault_code); //故障码
	memcpy(pdatabuf, &data32temp, 4 );
	pdatabuf += 4;//故障码1
	pdatabuf += 4;//故障码2
	pdatabuf += 4;//故障码3
	pdatabuf += 4;//故障码4
	
	*pdatabuf++ = charge_data_info.temp;                    //温度
	*pdatabuf++ = charge_data_info.temp;                    //温度
	*pdatabuf++ = charge_data_info.temp;                    //温度
	
	*pdatabuf++ = charge_data_info.stop_reason;             //停止原因
	
	pdatabuf += 4; 		//消费金额
	*pdatabuf ++= 0;    //时段
	
	data16temp = pdatabuf- &pack_data[0]; //原始数据长度
	if( (data16temp%4) == 0 )
		data32temp = data16temp;
	else
		data32temp = ((data16temp /4) +1) * 4;
	data32temp = btea_encrypt(pack_data, chery_data_info.last_key, data32temp);
	
	chery_pack_data_send(0x109, data32temp, data16temp, pack_data);		
}

//参数设置应答
void chery_send_para_set(uint8_t res)
{
	uint16_t data16temp;
	uint32_t data32temp;
	
	uint8_t *pdatabuf = &pack_data[0];
	memset(pack_data, 0, sizeof(pack_data));
	
	*pdatabuf ++ = res;
	*pdatabuf ++ = 0x20;
	*pdatabuf ++ = 0x56;
	*pdatabuf ++ = 0x00;
	*pdatabuf ++ = 0x06;	

	data16temp = pdatabuf- &pack_data[0]; //原始数据长度
	if( (data16temp%4) == 0 )
		data32temp = data16temp;
	else
		data32temp = ((data16temp /4) +1) * 4;
	data32temp = btea_encrypt(pack_data, chery_data_info.last_key, data32temp);
	
	chery_pack_data_send((0x104|0x8000), data32temp, data16temp, pack_data);		
}

//升级通知
void chery_send_update_nofify(uint8_t updata_status, uint8_t progress)
{
	uint16_t data16temp;
	
	memset(pack_data, 0, sizeof(pack_data));

	pack_data[0] = updata_status;
	pack_data[1] = progress;
	
	data16temp = btea_encrypt(pack_data, chery_data_info.last_key, 8);
	
	chery_pack_data_send(0x105, data16temp, 2, pack_data);
}

//升级应答
void chery_send_update_ack(uint8_t res, uint8_t res_code, uint8_t *uuid)
{
	uint16_t data16temp;
	
	memset(pack_data, 0, sizeof(pack_data));

	pack_data[0] = res;
	pack_data[1] = res_code;
	memcpy(&pack_data[2], uuid, 6 );
	data16temp = btea_encrypt(pack_data, chery_data_info.last_key, 8);
	
	chery_pack_data_send(0x106 |0x8000, data16temp, 8, pack_data);	
}

//启动停止应答
void chery_send_startstop_ack(uint8_t res, uint8_t *uuid)
{
	uint16_t data16temp;
	
	memset(pack_data, 0, sizeof(pack_data));
	
	pack_data[0] = res;
	memcpy(&pack_data[1], uuid, 6 );
	
	data16temp = btea_encrypt(pack_data, chery_data_info.last_key, 8);
	
	chery_pack_data_send((0x10A |0x8000 ), data16temp, 7, pack_data);
}

//应用奇瑞功能发送报文处理
void app_chery_function_send_message(void)
{
	static uint16_t heart_timeout = 0;
	static uint16_t status_timeout = 0;
	static uint16_t charge_timeout = 0;
	static uint16_t record_timeout = 0;
	
	switch(chery_stage_type_step)
	{
		//初始化协议公共数据
		case CHERY_DATA_INIT:
		{
			//初始化协议公共参数
			chery_public_data_init();
            chery_stage_type_step++;
			break;
		}
		//注册桩编码
		case CHERY_REGPILE:
		{
			chery_send_register();
			vTaskDelay(2000);
			break;
		}
		
		//请求登录
		case CHERY_REQREG:
		{
			chery_send_query_logic();
			vTaskDelay(2000);	
			break;
		}
		
		//登录
		case CHERY_REG:
		{
			chery_send_logic();
			vTaskDelay(2000);	
			
			heart_timeout = 0;
			status_timeout = 0;
			break;
		}
		//发送心跳
		case CHERY_HEARTBEAT:
		{
			//发送心跳
			if((heart_timeout == 1500) || (heart_timeout == 0))
			{
				chery_send_heart();
				heart_timeout = 1;
			}
			
			//发送状态
			static uint8_t s_status = 0;
			if((status_timeout >= 900) || (s_status != charge_data_info.dev_port_status))
			{
				s_status = charge_data_info.dev_port_status;
				status_timeout = 0;
				chery_send_status();
			}

			//启动成功事件
			if(chery_cmd_ctrl.start_event_send_flag == 1)
			{
				charge_timeout = 1;
				chery_cmd_ctrl.start_event_send_flag = 0;
				chery_send_bill(1);
			}
			
			//充电成功事件
			if((chery_cmd_ctrl.charge_event_send_flag == 1) &&
			  (charge_timeout >= 800))
			{
				chery_cmd_ctrl.charge_event_send_flag = 0;
				charge_timeout = 0;
				chery_send_bill(2);
			}
			//停止成功事件
			if(chery_cmd_ctrl.stop_event_send_flag == 1)
			{
				chery_cmd_ctrl.stop_event_send_flag = 0;
				chery_send_bill(3);
			}
			
			//订单记录报文
			if(chery_cmd_ctrl.order_record_send_flag == 1)
			{
				if(record_timeout % 800 == 0)
				{
					chery_send_record();
					record_timeout = 0;
				}
				record_timeout++;
			}
			
			if(chery_cmd_ctrl.para_set_ack_flag == 1)
			{
				chery_cmd_ctrl.para_set_ack_flag = 0;
				chery_send_para_set(1);
			}
			
			//第一次上电
			if(gt_charge_manger.ele_first_flag == 1)
			{
				gt_charge_manger.ele_first_flag = 0;
				
				internal_flash_read(0x0803f800, (uint32_t*)&bootload_para, sizeof(ts_bootload_para));
				
				if(strstr(bootload_para.file_path, SOLFWAREVERSION_C) != NULL)
					chery_send_update_nofify(3, 100);			
			}

			heart_timeout++;
			status_timeout++;
			charge_timeout++;
			
			
			break;
		}
		
		default:
			break;
	}
}


uint8_t test_data[30];
uint8_t cmd_test_cnt = 0;
void chery_rx_parse(uint16_t cmd, uint8_t *data, uint8_t length)
{
	 static uint8_t sync_time = 0;
	
	switch(cmd)
	{
		//注册ack
		case 0x810d:
		{
			if((*data ==1 ) &&( *(data +65) == 0 ))
			{
				hmac_md5(&chery_data_info.last_key[0], charge_data_info.pile_num, 20, data +1, 64);
				chery_stage_type_step = CHERY_REQREG;
			}
			break;
		}
		//请求登录ack
		case 0x9312:
		{
			//允许接入
			if(data[0] == 0x01)
			{
				memcpy(chery_data_info.ser_req_reg_info, data+1, 16);
				chery_stage_type_step = CHERY_REG;
			}
			//不允许接入
			else
			{
				memset(chery_data_info.last_key, 0, 16);
				chery_stage_type_step = CHERY_REGPILE;
			}
			break;
		}
		//登录ack
		case 0x9323:
		{
			memcpy(test_data, data, 9);
			
			data +=7;
			
			//登录成功
			if(*data == 1)
			{
				sync_time = 1; //对时
				chery_stage_type_step = CHERY_HEARTBEAT;
			}
			//登录失败
			else
			{
				;
			}
			break;
		}
		//心跳
		case 0x8101:
		{
			timer2_net_connect_start(40000);	//心跳超时处理
			
			static uint32_t rtc_time_sync = 0;
			
			rtc_time_sync++;
			
			if((sync_time == 1) || (rtc_time_sync >= 480)) 
			{
				sync_time = 0;
				rtc_time_sync = 0;
				
				ts_rtc_time rtc_time;
				
				rtc_time.year = bcd_to_hex(data[0]);
				rtc_time.mon  = bcd_to_hex(data[1]);
				rtc_time.day  = bcd_to_hex(data[2]);
				rtc_time.hour = bcd_to_hex(data[3]);
				rtc_time.min  = bcd_to_hex(data[4]);
				rtc_time.sec  = bcd_to_hex(data[5]);
				
				set_rtc_time(&rtc_time);
				
//				ts_rtc_time tm;
//				tm.year = 2000 + bcd_to_hex(data[0]);
//				tm.mon  = bcd_to_hex(data[1]);
//				tm.day  = bcd_to_hex(data[2]);
//				tm.hour = bcd_to_hex(data[3]);
//				tm.min  = bcd_to_hex(data[4]);
//				tm.sec  = bcd_to_hex(data[5]);
//				
//				if(time_to_s(&tm) != -1)
//				{
//					gt_sys_rtc_time.rtc_set_s = time_to_s(&tm);
//				}
			}
			
			break;
		}
		//状态
		case 0x8102:
		{
			break;
		}	
		//启动停止控制
		case 0x10a:
		{
			cmd_test_cnt ++;
			if(*(data +10) == 1 )	  //启动充电
			{
				if((charge_data_info.dev_port_status == DEV_START) || (charge_data_info.dev_port_status == DEV_BOOK) || 
				   (charge_data_info.dev_port_status == DEV_STOP))
				{
					memcpy(test_data, data, 29);
					
					gt_evs_ctrl.evs_event.event_ctrl_flag = 1; //启动事件
					gt_evs_ctrl.evs_event.event_start_type = 3; //启动方式为4G
					
					memcpy(charge_data_info.server_uuid, &data[23], 6);
					
					chery_cmd_ctrl.ctrl_cmd_ack_res = 1;	
				}
				else 
				{
					chery_cmd_ctrl.ctrl_cmd_ack_res = 2;
				}
				
				chery_send_startstop_ack(chery_cmd_ctrl.ctrl_cmd_ack_res, charge_data_info.server_uuid);
	
			}
		    
			else if(*(data +10) == 3) //结束充电
			{
				if(charge_data_info.dev_port_status == DEV_CHARGE)
				{
					gt_evs_ctrl.evs_event.event_ctrl_flag = 3; //停止事件	
					gt_evs_ctrl.evs_event.event_stop_reason	 = NET_REMOTE_STOP; //停止原因为4G平台
					chery_cmd_ctrl.ctrl_cmd_ack_res = 1;	
				}
				else
				{
					chery_cmd_ctrl.ctrl_cmd_ack_res = 2;
				}
				
				chery_send_startstop_ack(chery_cmd_ctrl.ctrl_cmd_ack_res, charge_data_info.server_uuid);
			}
			else if(*(data +10) == 4) //预约
			{
				if((charge_data_info.dev_port_status == DEV_START) || (charge_data_info.dev_port_status == DEV_BOOK) ||
					(charge_data_info.dev_port_status == DEV_CHARGE) || (charge_data_info.dev_port_status == DEV_STOP))
				{
					memcpy(test_data, data, 29);
					
					
					ts_rtc_time tm;
					tm.year = bcd_to_hex(data[11]);
					tm.mon  = bcd_to_hex(data[12]);
					tm.day  = bcd_to_hex(data[13]);
					tm.hour = bcd_to_hex(data[14]);
					tm.min  = bcd_to_hex(data[15]);
					tm.sec  = bcd_to_hex(data[16]);
					
					if(time_to_s(&tm) != 0)
					{
						charge_data_info.book_start_time = time_to_s(&tm);
					}
					
					tm.year = 2000 + bcd_to_hex(data[17]);
					tm.mon  = bcd_to_hex(data[18]);
					tm.day  = bcd_to_hex(data[19]);
					tm.hour = bcd_to_hex(data[20]);
					tm.min  = bcd_to_hex(data[21]);
					tm.sec  = bcd_to_hex(data[22]);
					if(time_to_s(&tm) != 0)
					{
						charge_data_info.book_end_time = time_to_s(&tm);
					}
					
					if(charge_data_info.dev_port_status == DEV_CHARGE)
					{
						memcpy(charge_data_info.server_uuid_book, &data[23], 6);
					}
					else
					{
						memcpy(charge_data_info.server_uuid, &data[23], 6);
					}
					
					gt_evs_ctrl.evs_event.event_ctrl_flag = 4; //启动事件
					gt_evs_ctrl.evs_event.event_start_type = 3; //启动方式为4G
					
					chery_cmd_ctrl.ctrl_cmd_ack_res = 1;
				}
				else
				{
					chery_cmd_ctrl.ctrl_cmd_ack_res = 2;
					
				}

				memcpy(chery_cmd_ctrl.ctrl_cmd_ack_uuid, &data[23], 6);		//应答UUID
				chery_send_startstop_ack(chery_cmd_ctrl.ctrl_cmd_ack_res, chery_cmd_ctrl.ctrl_cmd_ack_uuid);
				
				memset(test_data, 0, 29);
			}
			else if(*(data +10) == 5) //取消预约
			{
				if(charge_data_info.dev_port_status == DEV_BOOK)
				{
					gt_evs_ctrl.evs_event.event_ctrl_flag = 5; //启动事件
					gt_evs_ctrl.evs_event.event_start_type = 0; //启动方式为4G
					memcpy(test_data, data, 29);
					charge_data_info.book_flag = 0;
					charge_data_info.book_start_time = 0;
					charge_data_info.book_end_time = 0;
					
					chery_cmd_ctrl.ctrl_cmd_ack_res = 1;
				}
				else
				{
					chery_cmd_ctrl.ctrl_cmd_ack_res = 2;
				}
				memcpy(chery_cmd_ctrl.ctrl_cmd_ack_uuid, &data[23], 6);		//应答UUID
				
				chery_send_startstop_ack(chery_cmd_ctrl.ctrl_cmd_ack_res, chery_cmd_ctrl.ctrl_cmd_ack_uuid);
			}
			
			break;
		}
		case 0x8109:
		{
			memcpy(test_data, data, 1);
			if((*data == 1 ) || (*data == 0))
			{
				chery_cmd_ctrl.order_record_send_flag = 0;
			}
			break;
		}
		
		case 0x104:	//电流控制
		{
			memcpy(test_data, data, 16);
			if((data[0] == 0x20) && (data[1] == 0x56))
			{
				uint16_t addr = data[2] << 8 | data[3];
				
				if(addr == 6)
				{
					if(data[4] == 0x02) //需求电流
					{
						charge_data_info.demand_cur = data[7] << 8 | data[8];
						chery_cmd_ctrl.para_set_ack_flag = 1;
					}
				}
			}
			
			break;
		}
		
		case 0x106:
		{
			memset(&Net4gUpdataInfo, 0, sizeof( BydNet4gUpdataInfo));
			Net4gUpdataInfo.UpdataAgreement = *data;
			
			data++;
			memcpy(&Net4gUpdataInfo.FtpIp[0], data, 4 );	

			data += 4;
			Net4gUpdataInfo.FtpPort = (*data << 8)|( *(data +1));	

			data +=2;
			Net4gUpdataInfo.FileNameLen = *data;
			data++;
			memcpy(Net4gUpdataInfo.FileName, data, Net4gUpdataInfo.FileNameLen);	

			data += Net4gUpdataInfo.FileNameLen;
			Net4gUpdataInfo.UserLen =  *data;
			data++;
			memcpy(Net4gUpdataInfo.User , data ,Net4gUpdataInfo.UserLen );
			data += Net4gUpdataInfo.UserLen;

			Net4gUpdataInfo.PasswordLen = *data;
			data++;
			memcpy(Net4gUpdataInfo.Password , data ,Net4gUpdataInfo.PasswordLen );
			data += Net4gUpdataInfo.PasswordLen;
			
			Net4gUpdataInfo.SolfType = *data;
			data++;	

			memcpy( &Net4gUpdataInfo.McuSVer, data, 4);
			Net4gUpdataInfo.McuSVer = sw32( Net4gUpdataInfo.McuSVer);
			data +=4;
			memcpy( &Net4gUpdataInfo.McuHVer, data, 4);
			Net4gUpdataInfo.McuHVer = sw32( Net4gUpdataInfo.McuHVer);
			data +=4;
			
			memcpy( &Net4gUpdataInfo.Net4gSVer, data, 4);
			Net4gUpdataInfo.Net4gSVer = sw32( Net4gUpdataInfo.Net4gSVer);
			data +=4;
			memcpy( &Net4gUpdataInfo.Net4gHVer, data, 4);
			Net4gUpdataInfo.Net4gHVer = sw32( Net4gUpdataInfo.Net4gHVer);
			data +=4;
			
			Net4gUpdataInfo.SignType = *data;
			data +=1;
			
			uint16_t temp;
			memcpy(&temp , data, 2);
			temp = sw16(temp);
			Net4gUpdataInfo.SignLen = temp;
			data+=2;
			
			data+= temp;
			
			if(Net4gUpdataInfo.SolfType == 1)	//MCU
			{
//				//文件错误
//				if(strstr((char *)&Net4gUpdataInfo.FileName[0],"MCU")== NULL)
//				{
//					chery_send_update_ack(2, 3, data);
//				}
//				//硬件版本不匹配
//				else if( Net4gUpdataInfo.McuHVer != HARDWAREVERSION)
//				{
//					chery_send_update_ack(2, 1, data);
//				}
				if((charge_data_info.dev_port_status != DEV_IDLE) &&( charge_data_info.dev_port_status != DEV_FAULT))
				{
					chery_send_update_ack(2, 2, data);
				}
				else 
				{	
					chery_send_update_ack(1, 0, data);
					
					bootload_para.load_flag[0] = 0xaa;
					bootload_para.load_flag[1] = 0x55;
					bootload_para.load_flag[2] = 0xaa;
					bootload_para.load_flag[3] = 0x55;
					
					memcpy(bootload_para.user_name, Net4gUpdataInfo.User, Net4gUpdataInfo.UserLen); //用户名
					
					memcpy(bootload_para.passwd, Net4gUpdataInfo.Password, Net4gUpdataInfo.PasswordLen);

					
					char ip_str[16];
					snprintf(ip_str, sizeof(ip_str), "%d.%d.%d.%d", Net4gUpdataInfo.FtpIp[0], \
					Net4gUpdataInfo.FtpIp[1], Net4gUpdataInfo.FtpIp[2], Net4gUpdataInfo.FtpIp[3]);
					strcpy(bootload_para.ftp_ip, ip_str);

					uint32_t temp_port = sw32(Net4gUpdataInfo.FtpPort);
					memcpy(bootload_para.ftp_port, &temp_port, 4);
					
					memcpy(bootload_para.file_path, Net4gUpdataInfo.FileName, Net4gUpdataInfo.FileNameLen);
					
					//存储
					internal_flash_erase_page(0x0803f800);
					vTaskDelay(100);
					internal_flash_write(0x0803f800, (uint32_t*)&bootload_para, sizeof(ts_bootload_para));
					vTaskDelay(200);
					
					__disable_irq();
					vTaskDelay(500);
					NVIC_SystemReset();		
				}
			}
			else	//失败
			{
				chery_send_update_ack(2, 4, data);//
			}
			
			break;
		}
	}
}


//应用奇瑞功能接收报文处理
void app_chery_function_recv_message(uint8_t *data, uint16_t length)
{
	uint8_t FirstKey[16];
	
	//判断是否为自身桩编号
	if(memcmp(data+5, charge_data_info.pile_num, 20) == 0)
	{
		uint16_t cmd = data[3] << 8 | data[4];
		uint8_t fill_len = data[27];                    //补位长度
		uint16_t pack_len = data[28] << 8 | data[29];	//包长度
		uint8_t pack_type = data[30];
		
		if(pack_type == 0x01) //单包
		{
			if(cmd == 0x810d)
			{
				//取出key
				hmac_md5(FirstKey, charge_data_info.pile_num, 20, charge_data_info.pile_num, 20);	
				
				btea_decrpyt(data+34,FirstKey, pack_len);
			}
			else if(cmd == 0x8102)
			{
				return;
			}
			
			else
			{
				btea_decrpyt(data+34,chery_data_info.last_key, pack_len);
			}
			chery_rx_parse(cmd, data+34, pack_len - fill_len);
		}
	}
}


