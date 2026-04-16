#include "LeakFunctionAPP.h"
#include "driver_uart3.h"
#include "GlobalDataStruct.h"

TaskHandle_t LeakTask_handler;

uint8_t calibration_cmd[] = {0x01, 0x10, 0x00, 0x06, 0x00, 0x01, 0x02, 0x00, 0x00, 0xa6, 0x36};
uint8_t self_check_cmd[] = {0x01, 0x10, 0x00, 0x06, 0x00, 0x01, 0x02, 0x00, 0x01, 0x67, 0xf6};



/*****************************************************************************/
/* 定义任务功能体函数 */
static void LeakFunctionAppTask(void * pvParameters);

/* 初始化任务 */
static void LeakFunctionAppTaskInit(void)
{
	xTaskCreate(LeakFunctionAppTask, "LeakFunctionAppTask", 128, NULL, 2, &LeakTask_handler);
}

void LeakFunctionAppInit(void)
{
	LeakFunctionAppTaskInit();
}

static void LeakFunctionAppTask(void * pvParameters)
{
	while(1)
	{
	
		driver_uart3_write(calibration_cmd, sizeof(calibration_cmd));
		vTaskDelay(400);
		if(gt_uart3_rcv_data.flag == 1) //01 10 00 06 00 02 CL CH
		{
			gt_uart3_rcv_data.flag = 0;
			if(gt_uart3_rcv_data.data[3] == 0x06)
				break;
		}
		vTaskDelay(1000);
	}
	
	while(1)
	{
		driver_uart3_write(self_check_cmd, sizeof(self_check_cmd));
		if(gt_uart3_rcv_data.flag == 1) //01 10 00 06 00 02 CL CH
		{
			gt_uart3_rcv_data.flag = 0;
			if(gt_uart3_rcv_data.data[3] == 0x06)
				break;
		}
		vTaskDelay(1000);		
	}
	while(1)
	{
		vTaskDelay(10000);
		leak_init_flag = 1;
		pe_init_flag = 1;
	}
}



