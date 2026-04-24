#include <stdint.h>
#include <math.h>
#include "stm32f1xx_hal.h" 
#include "vres_drv.h" 
#include "filter.h" 

#define MAX_BUF_SIZE         10					// BUF最大值
static uint16_t g_luxData;						// Lux数据变量
static uint16_t luxDataBuf[MAX_BUF_SIZE];			// Lux数据数组

/**
***********************************************************
* @brief 获取光敏电阻ADC转换数据
* @param
* @return 
***********************************************************
*/
static uint16_t GetAdcVal(void)
{
	return GetVresDrv(ADC_LDR);
}

/**
***********************************************************
* @brief 将ADC数据转换为电压
* @param adcVal，ADC数据
* @return 电压数据
***********************************************************
*/
static float AdcToVoltage(const uint16_t adcVal)
{
	float voltage = 0;
	voltage  = adcVal / 4096.f * 3.3f;
	
	return voltage;
}

/**
***********************************************************
* @brief 将ADC数据转换为Lux
* @param adcVal，电压数据
* @return Lux数据
***********************************************************
*/
static uint16_t AdcToLux(const float voltage)
{
	uint16_t lux = 0;
	float temp;
	
	temp = voltage / (3.3f - voltage) * 10000.f;
	lux = 40000 * pow(temp, -0.6021);
	
	if (lux > 9999)
	{
		return lux = 9999;
	}
	
	return lux;
}

/**
***********************************************************
* @brief 将Lux数据装填进数组
* @param Lux，勒克斯数据
* @return
***********************************************************
*/
static void PushDataToBuf(uint16_t lux)
{
	static uint16_t s_index = 0;
	luxDataBuf[s_index] = lux; 
	s_index++;
	s_index %= MAX_BUF_SIZE;
}

/**
***********************************************************
* @brief 触发驱动转换Lux数据
* @param
* @return 
***********************************************************
*/
void LdrSensorProc(void)
{
	static uint16_t convertNum = 0;
	float voltage = AdcToVoltage(GetAdcVal());
	uint16_t lux = AdcToLux(voltage);

	PushDataToBuf(lux);
	convertNum++;
	if (convertNum < 3)
	{
		g_luxData = luxDataBuf[0];
		return;
	}
	
	if (convertNum > MAX_BUF_SIZE)
	{
		convertNum = MAX_BUF_SIZE;
	}
	
	g_luxData = MedianAvgFltr(luxDataBuf, convertNum);
}

/**
***********************************************************
* @brief 获取Lux数据
* @param
* @return 光强数据，勒克斯
***********************************************************
*/
uint16_t GetLuxData(void)
{
	return g_luxData;
}
