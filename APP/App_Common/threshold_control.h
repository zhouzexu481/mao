#ifndef _THRESHOLD_CONTROL_H_
#define _THRESHOLD_CONTROL_H_

#include <stdint.h>
#include <stdbool.h>

/* 计算阈值成员数量 */
#define THRESHOLD_NUM_MAX 		THRESHOLD_TYPE_COUNT

/* 定义阈值结构体 */
typedef struct 
{
	uint16_t tempUpThreshold;			// 温度阈值上限数据
	uint16_t tempDownThreshold;			// 温度阈值下限数据
	uint16_t humiUpThreshold;			// 湿度阈值上限数据
	uint16_t soilHumiDownThreshold;		// 土壤湿度阈值下限数据
	uint16_t lightUpThreshold;			// 光照阈值上限数据	
	uint16_t lightDownThreshold;		// 光照阈值下限数据	
	uint16_t co2UpThreshold;			// 二氧化碳阈值上限数据
} ThresholdData_t;

/* 阈值类型枚举，用于标识阈值类型 */
typedef enum 
{
    TEMP_UP_THRESHOLD,
	TEMP_DOWN_THRESHOLD,
	HUMI_UP_THRESHOLD,
	SOIL_HUMI_DOWN_THRESHOLD,
	LIGHT_UP_THRESHOLD,
	LIGHT_DOWN_THRESHOLD,
	CO2_UP_THRESHOLD,
    THRESHOLD_TYPE_COUNT 		// 阈值类型计数
} Threshold;

/**
***********************************************************
* @brief 获取当前阈值
* @param threshold，输出，传感器阈值数据回写地址
* @return 
***********************************************************
*/
bool GetThreshold(ThresholdData_t *thresholdData);

/**
***********************************************************
* @brief 设置阈值
* @param threshold,传入阈值变量指针
* @return 
***********************************************************
*/
bool SetThreshold(const ThresholdData_t *thresholdData);

/**
***********************************************************
* @brief 初始化阈值（从Flash中读取保存的阈值）
* @param 
* @return 
***********************************************************
*/
bool ThresholdInit(void) ; 

/**
***********************************************************
* @brief 保存阈值到Flash
* @param 
* @return 
***********************************************************
*/
bool WriteThresholdToFlash(void);

void WriteThresholdTest(void);
#endif
