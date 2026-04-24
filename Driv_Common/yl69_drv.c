#include <stdint.h>
#include "stm32f1xx_hal.h" 
#include "vres_drv.h" 
#include "filter.h" 

#define MAX_BUF_SIZE         10					// BUF最大值
static uint8_t g_soilHumiData;					// 土壤湿度数据变量			
static uint16_t soilHumiDataBuf[MAX_BUF_SIZE];	// 土壤湿度数据数组

/**
***********************************************************
* @brief 获取YL69土壤湿度传感器ADC转换数据
* @param
* @return 
***********************************************************
*/
static uint16_t GetAdcVal(void)
{
	return GetVresDrv(ADC_YL69);
}

/**
***********************************************************
* @brief 将ADC数据转换为土壤湿度百分比数据
* @param adcVal，转换后的ADC数据
* @return 百分比数据
***********************************************************
*/
static uint8_t AdcToSoilHumi(const uint16_t adcVal)
{
	uint8_t percentum = 0;
	percentum = (1.f - (adcVal / 4096.f)) * 100;
	return percentum;
}

/**
***********************************************************
* @brief 将土壤湿度数据装填进数组
* @param soilHumi，土壤湿度数据
* @return
***********************************************************
*/
static void PushDataToBuf(uint16_t soilHumi)
{
	static uint16_t s_index = 0;
	soilHumiDataBuf[s_index] = soilHumi; 
	s_index++;
	s_index %= MAX_BUF_SIZE;
}

/**
***********************************************************
* @brief 触发驱动转换湿度传感器数据
* @param
* @return 
***********************************************************
*/
void Yl69SensorProc(void)
{
	static uint16_t convertNum = 0;

	uint16_t adcVal = GetAdcVal();
	uint8_t soilHumi = AdcToSoilHumi(adcVal);
	
	PushDataToBuf(soilHumi);
	convertNum++;
	if (convertNum < 3)
	{
		g_soilHumiData = soilHumiDataBuf[0];
		return;
	}
	
	if (convertNum > MAX_BUF_SIZE)
	{
		convertNum = MAX_BUF_SIZE;
	}
	
	g_soilHumiData = MedianAvgFltr(soilHumiDataBuf, convertNum);
}

/**
***********************************************************
* @brief 获取土壤湿度传感器数据
* @param
* @return 土壤湿度数据，百分比
***********************************************************
*/
uint8_t GetSoilHumiData(void)
{
	return g_soilHumiData;
}
