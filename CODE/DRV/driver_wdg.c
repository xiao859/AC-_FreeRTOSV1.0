#include "driver_wdg.h"

void driver_wdg_init(void)
{
	IWDG_WriteConfig(IWDG_WRITE_ENABLE);
	IWDG_SetPrescalerDiv(IWDG_PRESCALER_DIV32);
	IWDG_CntReload(40000 / 16);	//1S
	IWDG_ReloadKey();
	DBG_ConfigPeriph(DBG_IWDG_STOP,ENABLE);
	IWDG_Enable();
}

void driver_wdg_feed(void)
{
    IWDG_ReloadKey();
}
