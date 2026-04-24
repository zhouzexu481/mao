#include <stdint.h>
#include "stm32f1xx_hal.h" 
#include "main.h"
#include "oneWire.h"
#include "delay.h"

/* DS18B20指令 */
#define DS18B20_SKIP_ROM			0xCC
#define DS18B20_CONVERT_T			0x44
#define DS18B20_READ_SCRATCHPAD 	0xBE

static float g_tempData;		// 存储温度数据
static OneWireGpio_t g_ds18b20Gpio = {DS18B20_IO_GPIO_Port, DS18B20_IO_Pin};

/**
***********************************************************
* @brief DS18B20开始温度变换
* @param
* @return 
***********************************************************
*/
void Ds18b20ConvertTemp(void)
{
	OneWireReset(&g_ds18b20Gpio);
	OneWireSendByte(&g_ds18b20Gpio, DS18B20_SKIP_ROM);
	OneWireSendByte(&g_ds18b20Gpio, DS18B20_CONVERT_T);
}

/**
***********************************************************
* @brief DS18B20硬件初始化
* @param
* @return 
***********************************************************
*/
void Ds18b20DrvInit(void)
{
	Ds18b20ConvertTemp();
}

/**
***********************************************************
* @brief DS18B20读取温度
* @param
* @return 温度数值
***********************************************************
*/
static void Ds18b20ReadTemp(void)
{
	uint8_t TLSB,TMSB;
	int data;
	
	OneWireReset(&g_ds18b20Gpio);
	OneWireSendByte(&g_ds18b20Gpio, DS18B20_SKIP_ROM);
	OneWireSendByte(&g_ds18b20Gpio, DS18B20_READ_SCRATCHPAD);
	TLSB=OneWireReadByte(&g_ds18b20Gpio);
	TMSB=OneWireReadByte(&g_ds18b20Gpio);
	data = (TMSB << 8) | TLSB;
	g_tempData = data / 16.0;
}

/**
***********************************************************
* @brief 触发驱动DS18B20转换温度数据
* @param
* @return 
***********************************************************
*/
void Ds18b20SensorProc(void)
{
	Ds18b20ConvertTemp();
	Ds18b20ReadTemp();
}

/**
***********************************************************
* @brief 获取土壤温度传感器数据
* @param
* @return 土壤温度数据，整数
***********************************************************
*/
float GetSoilTempData(void)
{
	return g_tempData;
}
