#ifndef _SENSOR_DRV_H_
#define _SENSOR_DRV_H_

#include <stdint.h>
#include <stdbool.h>

typedef struct
{
	uint8_t temp;			// 环境温度
	uint8_t humi;			// 环境湿度
	uint8_t soilTemp;		// 土壤温度
	uint8_t soilHumi;		// 土壤湿度
	uint16_t light;			// 光照强度
	uint16_t co2;			// 二氧化碳
} SensorData_t;

/**
***********************************************************
* @brief 传感器驱动初始化
* @param
* @return 
***********************************************************
*/
void SensorDrvInit(void);

/**
***********************************************************
* @brief 触发驱动转换传感器数据
* @param
* @return 
***********************************************************
*/
void SensorDrvProc(void);

/**
***********************************************************
* @brief 获取传感器数据
* @param sensorData,输出，传感器数据回写地址
* @return 
***********************************************************
*/
void GetSensorData(SensorData_t *sensorData);

/**
***********************************************************
* @brief 注册CO2传感器触发驱动转换回调函数
* @param pFunc，函数指针变量，接收传入的回调函数地址
* @return
* @brief 此函数用于注册一个回调函数，该回调函数将触发驱动转换CO2数据。 
***********************************************************
*/
void regCo2SensorProcCb(void (*pFunc)(void));

/**
***********************************************************
* @brief 注册CO2传感器获取CO2数据回调函数
* @param pFunc，函数指针变量，接收传入的回调函数地址
* @return
* @brief 此函数用于注册一个回调函数，该回调函数将获取CO2数据。
***********************************************************
*/
void regGetCo2DataCb(uint16_t (*pFunc)(void));
#endif
