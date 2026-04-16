#include "driver_intflash.h"


#define FLASH_PAGE_SIZE    2048

void internal_flash_erase_page(uint32_t addr)
{
    FLASH_Unlock();  
    FLASH_EraseOnePage(addr);
    FLASH_Lock();
}

void internal_flash_read(uint32_t addr, uint32_t *data, uint32_t length)
{
    for(uint32_t i = 0; i < (length / 4); i++)
    {
        data[i] = *(uint32_t*)(addr + (i << 2));
    }
}

void internal_flash_write(uint32_t addr, uint32_t *data, uint32_t length)
{
	FLASH_Unlock();
	
    for(uint32_t i = 0; i < (length / 4); i++)
    {
		FLASH_ProgramWord(addr + (i << 2), data[i]);
    }
	
	FLASH_Lock();
}

#if 0
void flash_save_data(uint32_t addr, uint32_t *data, uint16_t length)
{
	uint8_t srcData[2048] = {0}; //存储的数据来源
	
	//检查写入长度为2K
	if(length != 2048)
		return;
	
	//拷贝数据
	my_memcpy(srcData, (uint8_t*)data, length);
	
	//判断是否需要擦除 擦除单位为一页 2K
	if((addr % FLASH_PAGE_SIZE) == 0)
	{
		//擦除flash
		internal_flash_erase_page(addr);
	}
	
	delay_ms(200);

	//写数据到flash
	internal_flash_write(addr, (uint32_t*)srcData, sizeof(srcData));
	
	delay_ms(200);
}
#endif

