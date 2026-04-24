#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "oled_drv.h"
#include "key_drv.h"
#include "system_time.h"
#include "hmi_app.h"
#include "hmi_sensor_display.h"
#include "hmi_settings.h"
#include "hmi_wifi_setup.h"
#include "hmi_wifi_setup.h"
#include "automatic_app.h"

static HmiState g_currentHmiState  = HMI_STATE_SENSOR_DISPLAY;

/**
***********************************************************
* @brief 设置系统显示的页面
* @param page, 传入界面
* @return 
***********************************************************
*/
void SetHmiStatePage(HmiState page)
{
	g_currentHmiState = page;
	OledClear();
}

/**
*******************************************************************
* @function 获取系统当前界面
* @param	
* @return   
*******************************************************************
*/
HmiState GetHmiStatePage(void)
{
	return g_currentHmiState;
}

/**
***********************************************************
* @brief 人机交互任务处理函数
* @param 
* @return 
***********************************************************
*/
void HmiTask(void)
{
    uint8_t key = GetKeyVal();
	static SettingsState_t hmicurrentSettingsDisplay;
	
	if (key)
	{
		printf("按键键值:%x", key);
	}
    switch (g_currentHmiState) 
	{
        case HMI_STATE_SENSOR_DISPLAY:
			HmiSensorDisplayUpdate();
			HmiSensorDisplayHandleKey(key);
		
            if (key == KEY1_LONG_PRESS) 
			{
                g_currentHmiState  = HMI_STATE_SETTINGS;
				OledClear();
            }
            break;

        case HMI_STATE_SETTINGS:
			HmiSettingsDisplayUpdate();
			HmiSettingsDisplayHandleKey(key);
		
	        if (key == KEY2_SHORT_PRESS && hmicurrentSettingsDisplay == SETTINGS_STATE_DISPLAY) 
            {
				g_currentHmiState = HMI_STATE_SENSOR_DISPLAY;
				OledClear();
				if (GetAlarmPageJumpState())
				{
					SetAlarmPageJumpEnabled(false);
				}
            }			
			hmicurrentSettingsDisplay = GetHmiSettingsDisplayPage();	// 获取系统设置页面的当前页面

            break;
		case HMI_STATE_WIFI_SETUP:
			HmiWifiSettingsDisplayUpdate();
			break;
		default:
			break;
    }

    OledUpdate();
}
