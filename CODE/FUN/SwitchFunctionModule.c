#include "SwitchFunctionModule.h"
#include "bsp_gpio.h"

SwitchOutputData gtSwitchOutputData;
SwitchInputData  gtSwitchInputData;

/* 初始化底层驱动 */
void InitDriverModule(void)
{
	bsp_gpio_init();	
}

/* 更新写入底层驱动数据 */
void UpdataWriteDriverData(void)
{
	bsp_gpio_write(&gtSwitchOutputData.ByteSwitchSetData);
}

/* 更新读取底层驱动数据 */
void UpdataReadDriverData(void)
{
	bsp_gpio_read(&gtSwitchInputData.ByteSwitchStaData);
}

/* 设置所有设置数据打开 */
void SetAllSetDataOn(void)
{
	gtSwitchOutputData.ByteSwitchSetData = 0xff;
}

/* 设置所有设置数据关闭 */
void SetAllSetDataOff(void)
{
	gtSwitchOutputData.ByteSwitchSetData = 0x00;
}

/* 对驱动位进行控制 */
void RunLEDControlOn(void)
{
	gtSwitchOutputData.BitSwitchSetData.RunLED_Set = true;
}
		
void RunLEDControlOff(void)
{
	gtSwitchOutputData.BitSwitchSetData.RunLED_Set = false;
}

void StandbyLEDControlOn(void)
{
	gtSwitchOutputData.BitSwitchSetData.StandbyLED_Set = true;
}
		
void StandbyLEDControlOff(void)
{
	gtSwitchOutputData.BitSwitchSetData.StandbyLED_Set = false;
}

void ErrLedControlOn(void)
{
	gtSwitchOutputData.BitSwitchSetData.ErrLED_Set = true;
}
		
void ErrLedControlOff(void)
{
	gtSwitchOutputData.BitSwitchSetData.ErrLED_Set = false;
}

SwitchOutputData *GetSwitchOutputData(void)
{
	return &gtSwitchOutputData;
}

