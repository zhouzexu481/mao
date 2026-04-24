#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "alarm_app.h"

static AlarmThreshold_t  g_alarmThreshold[ALARM_THRESHOLD_COUNT] = {ALARM_TYPE_OFF};

/**
***********************************************************
* @brief 设置阈值报警状态函数
* @param thresholdId，传入阈值ID
* @param alarmState，传入警报状态
* @return 
***********************************************************
*/
void SetAlarmState(AlarmThresholdID alarmThresholdId, AlarmState alarmState)
{
	g_alarmThreshold[alarmThresholdId].alarmState = alarmState;
}

/**
***********************************************************
* @brief 清零所有阈值报警状态函数
* @param 无
* @return 无
***********************************************************
*/
void ClearAllAlarmStates(void)
{
    for (int i = 0; i < ALARM_THRESHOLD_COUNT; i++)
    {
        g_alarmThreshold[i].alarmState = ALARM_TYPE_OFF;
    }
}

/**
***********************************************************
* @brief 读取单个阈值报警状态函数
* @param thresholdId，传入阈值ID
* @return 
***********************************************************
*/
AlarmState GetAlarmState(const AlarmThresholdID alarmThresholdId)
{
	return g_alarmThreshold[alarmThresholdId].alarmState;
}

/**
***********************************************************
* @brief 读取全部阈值报警状态函数
* @param thresholdId，传入阈值ID
* @return 
***********************************************************
*/
void GetAllAlarmState(AlarmThreshold_t alarmThreshold[ALARM_THRESHOLD_COUNT])
{
    if (alarmThreshold == NULL) 
    {
        // 错误处理（如果需要）
        return;
    }
	
	// 使用 memcpy 将全局数据复制到传入的数组中
    memcpy(alarmThreshold, g_alarmThreshold, sizeof(g_alarmThreshold));
}
