#include <stdio.h>
#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "MainApp.h"
#include "systick.h"
#include "SEGGER_RTT.h"

/**
 * @brief  Main program.
 */
int main(int argc, char **argv)
{ 
 //	SCB->VTOR = FLASH_BASE | 0x4000; 
 	__enable_irq();
		
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
	
	systick_config();  
		
	MainAppInit();
	
    while (1)
    {
        SegPrintf("while(1)\r\n");
    }
}



