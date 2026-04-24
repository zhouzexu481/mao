#include <stdint.h>
#include <stdio.h>
#include "sensor_drv.h"
#include "vres_drv.h"
#include "dht11_drv.h"
#include "ds18b20_drv.h"
#include "yl69_drv.h"
#include "ldr_drv.h"
#include "co2_drv.h"

static void (*pCo2SensorProcFunc)(void) = NULL;		// 函数指针变量，保存应用层回调函数地址
static uint16_t (*pGetCo2DataFunc)(void) = NULL;	// 函数指针变量，保存应用层回调函数地址
static uint16_t g_co2Data;							// 存放C02数据

/**
***********************************************************
* @brief 注册CO2传感器触发驱动转换回调函数
* @param pFunc，函数指针变量，接收传入的回调函数地址
* @return
* @brief 此函数用于注册一个回调函数，该回调函数将触发驱动转换CO2数据。 
***********************************************************
*/
void regCo2SensorProcCb(void (*pFunc)(void))
{
	pCo2SensorProcFunc = pFunc;
}
	
/**
***********************************************************
* @brief 注册CO2传感器获取CO2数据回调函数
* @param pFunc，函数指针变量，接收传入的回调函数地址
* @return
* @brief 此函数用于注册一个回调函数，该回调函数将获取CO2数据。
***********************************************************
*/
void regGetCo2DataCb(uint16_t (*pFunc)(void))
{
	pGetCo2DataFunc = pFunc;
}

/**
***********************************************************
* @brief 传感器驱动初始化
* @param
* @return 
***********************************************************
*/
void SensorDrvInit(void)
{
	VresDrvInit();
	Ds18b20DrvInit();
	Co2DrvInit();
	
}

/**
***********************************************************
* @brief 触发驱动转换传感器数据
* @param
* @return 
***********************************************************
*/
void SensorDrvProc(void)
{
	Dht11SensorProc();
	Ds18b20SensorProc();
	Yl69SensorProc();
	LdrSensorProc();
	
	if (pCo2SensorProcFunc != NULL) 
	{
		pCo2SensorProcFunc();
	}

	if (pGetCo2DataFunc != NULL) 
	{
		g_co2Data = pGetCo2DataFunc();
	}
}

/**
***********************************************************
* @brief 获取传感器数据
* @param sensorData,输出，传感器数据回写地址
* @return 
***********************************************************
*/
void GetSensorData(SensorData_t *sensorData)
{
	sensorData->temp = GetTempData();
	sensorData->humi = GetHumiData();
	sensorData->soilTemp = GetSoilTempData();
	sensorData->soilHumi = GetSoilHumiData();
	sensorData->light = GetLuxData();
	sensorData->co2 = g_co2Data;
}


