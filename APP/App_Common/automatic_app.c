#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "sensor_drv.h"
#include "actuator_drv.h"
#include "hmi_mode.h"
#include "threshold_control.h"
#include "automatic_app.h"
#include "alarm_app.h"
#include "hmi_app.h"
#include "hmi_settings.h"
#include "oled_drv.h"
#include "wifi_mqtt.h"
#include "wifi_at.h"
#include "wifi_app.h"
#include "system_time.h"

#define DEFAULT_HYSTERESIS_TEMP     1     // 温度死区
#define DEFAULT_HYSTERESIS_HUMI     1     // 湿度死区
#define DEFAULT_HYSTERESIS_LIGHT    10    // 光强死区
#define DEFAULT_HYSTERESIS_CO2     10     // 二氧化碳死区

static SensorData_t g_sensorData;
static ThresholdData_t g_thresholdData;
static SystemMode_t g_systemMode;

// 保存上一次的执行器状态，用于检测变化
static bool alarmPageState = false;		// 当前报警页面跳转状态
static bool alarmPageEnabled = true;	// 报警页面跳转使能

typedef enum 
{
    UP_THRESHOLD,    // 上限阈值判断
    DOWN_THRESHOLD   // 下限阈值判断
} ThresholdType;

/**
 * @brief 通用阈值检查函数（返回是否触发）
 * @return true = 触发，false = 未触发
 */
static bool CheckThreshold(ThresholdType thresholdType, float sensorData, float thresholdData, float hysteresis, AlarmThresholdID thresholdId)
{
    bool triggered = false;
	
	
    if (thresholdType == UP_THRESHOLD)
    {
        if (sensorData > thresholdData)
        {
            SetAlarmState(thresholdId, ALARM_TYPE_ON);
            triggered = true;
        }
        else if (sensorData <= thresholdData - hysteresis)
        {
            SetAlarmState(thresholdId, ALARM_TYPE_OFF);
        }
        else if (GetAlarmState(thresholdId) == ALARM_TYPE_ON)
        {
            // 在死区内且之前是触发状态，保持触发
            triggered = true;
        }
    }
    else if (thresholdType == DOWN_THRESHOLD)
    {
        if (sensorData < thresholdData)
        {
            SetAlarmState(thresholdId, ALARM_TYPE_ON);
            triggered = true;
        }
        else if (sensorData >= thresholdData + hysteresis)
        {
            SetAlarmState(thresholdId, ALARM_TYPE_OFF);
        }
        else if (GetAlarmState(thresholdId) == ALARM_TYPE_ON)
        {
            triggered = true;
        }
    }

    return triggered;
}

/**
 * @brief 报警页面跳转使能
 */
void SetAlarmPageJumpEnabled(bool state)
{
	alarmPageEnabled = state;
}

/**
 * @brief 报警页面跳转状态
 */
bool GetAlarmPageJumpState(void)
{
	return alarmPageState;
}


/**
 * @brief 自动控制任务
 */
void AutomaticTask(void)
{
    g_systemMode = GetSystemMode();	

    if (g_systemMode != SETTINGS_MODE_AUTO)
        return;

	bool alarmTriggered = false;
    bool actuatorRequests[ACTUATOR_COUNT] = {false};
	
	GetSensorData(&g_sensorData);
    GetThreshold(&g_thresholdData);

    // 二氧化碳 / 温度 / 湿度 / 控制风扇
	bool fanAlarm = false;

	if (CheckThreshold(UP_THRESHOLD, g_sensorData.co2, g_thresholdData.co2UpThreshold, DEFAULT_HYSTERESIS_CO2, ALARM_CO2_UP))
	{
		fanAlarm = true;
		alarmTriggered = true;
	}
    if (CheckThreshold(UP_THRESHOLD, g_sensorData.temp, g_thresholdData.tempUpThreshold, DEFAULT_HYSTERESIS_TEMP, ALARM_TEMP_UP))
    {
       fanAlarm = true;
        alarmTriggered = true;
    }
    if (CheckThreshold(UP_THRESHOLD, g_sensorData.humi, g_thresholdData.humiUpThreshold, DEFAULT_HYSTERESIS_HUMI, ALARM_HUMI_UP))
    {
       fanAlarm = true;
        alarmTriggered = true;
    }	
	
    if (fanAlarm)
    {
        actuatorRequests[ACTUATOR_FAN] = true;
    }	
	
	// 土壤湿度下限控制水泵
	if (CheckThreshold(DOWN_THRESHOLD, g_sensorData.soilHumi, g_thresholdData.soilHumiDownThreshold, DEFAULT_HYSTERESIS_HUMI, ALARM_SOIL_HUMI_DOWN))
	{
		actuatorRequests[ACTUATOR_WATER_PUMP] = true;
		alarmTriggered = true;
	}	
	
	// 环境温度下限控制加热片
    if (CheckThreshold(DOWN_THRESHOLD, g_sensorData.temp, g_thresholdData.tempDownThreshold, DEFAULT_HYSTERESIS_TEMP, ALARM_TEMP_DOWN))
    {
		actuatorRequests[ACTUATOR_HEATING_SHEET] = true;
		alarmTriggered = true;
    }	
	
	// 光照上下限控制补光灯和遮阳
    if (CheckThreshold(UP_THRESHOLD, g_sensorData.light, g_thresholdData.lightUpThreshold, DEFAULT_HYSTERESIS_LIGHT, ALARM_LIGHT_UP))
    {
		actuatorRequests[ACTUATOR_STEPMOTOR] = true;
		alarmTriggered = true;
    }
    if (CheckThreshold(DOWN_THRESHOLD, g_sensorData.light, g_thresholdData.lightDownThreshold, DEFAULT_HYSTERESIS_LIGHT, ALARM_LIGHT_DOWN))
    {
		actuatorRequests[ACTUATOR_LED] = true;
		alarmTriggered = true;
    }	
	
    // 有报警就开蜂鸣器
    if (alarmTriggered)
    {
        actuatorRequests[ACTUATOR_BUZZER] = true;
    }

    // 统一设置执行器状态
    for (int i = 0; i < ACTUATOR_COUNT; i++)
    {
        SetActuatorState((Actuator)i, actuatorRequests[i] ? ACTUATOR_ON : ACTUATOR_OFF);
    }

	
    // 报警时跳转界面
    if (alarmTriggered && alarmPageEnabled && GetHmiStatePage() == HMI_STATE_SENSOR_DISPLAY)
    {
		alarmPageState = true;
        SetHmiStatePage(HMI_STATE_SETTINGS);
        SetHmiSettingsDisplayPage(SETTINGS_STATE_ALARM);
    }
}
