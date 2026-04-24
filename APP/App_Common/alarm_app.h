#ifndef _ALARM_APP_H_
#define _ALARM_APP_H_

#include <stdint.h>
#include <stdbool.h>

typedef enum 
{
	ALARM_TYPE_OFF,
    ALARM_TYPE_ON
} AlarmState;

typedef enum 
{
	ALARM_TEMP_UP = 0,			// 温度阈值上限报警
	ALARM_TEMP_DOWN,			// 温度阈值下限报警
	ALARM_HUMI_UP,				// 湿度度阈值上限报警	
	ALARM_SOIL_HUMI_DOWN,		// 土壤湿度阈值下限报警
	ALARM_LIGHT_UP,				// 光强阈值上限报警
	ALARM_LIGHT_DOWN,			// 光强阈值上限报警
	ALARM_CO2_UP,				// 二氧化碳阈值上限报警	
	
	ALARM_THRESHOLD_COUNT                  	
} AlarmThresholdID;

/* 定义报警状态结构体 */
typedef struct 
{
	AlarmState alarmState;		// 警报状态
} AlarmThreshold_t;

/**
***********************************************************
* @brief 初始化阈值报警状态函数
* @param thresholdId，传入阈值ID
* @param alarmState，传入警报状态
* @return 
***********************************************************
*/
void AlarmStateInit(void);

/**
***********************************************************
* @brief 设置阈值报警状态函数
* @param thresholdId，传入阈值ID
* @param alarmState，传入警报状态
* @return 
***********************************************************
*/
void SetAlarmState(AlarmThresholdID thresholdId, AlarmState alarmState);

/**
***********************************************************
* @brief 清零所有阈值报警状态函数
* @param 无
* @return 无
***********************************************************
*/
void ClearAllAlarmStates(void);
	
/**
***********************************************************
* @brief 读取阈值报警状态函数
* @param thresholdId，传入阈值ID
* @return 
***********************************************************
*/
AlarmState GetAlarmState(const AlarmThresholdID thresholdId);

/**
***********************************************************
* @brief 读取全部阈值报警状态函数
* @param thresholdId，传入阈值ID
* @return 
***********************************************************
*/
void GetAllAlarmState(AlarmThreshold_t alarmThreshold[ALARM_THRESHOLD_COUNT]);

#endif
