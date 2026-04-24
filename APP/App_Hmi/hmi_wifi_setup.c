#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "oled_drv.h"
#include "system_time.h"
#include "actuator_drv.h"
#include "hmi_app.h"
#include "hmi_wifi_setup.h"
#include "wifi_at.h"

static WifiSetupState g_wifiSettingsState;
static bool g_wifiSettingsPageInitialized = false;

/**
*******************************************************************
* @function 设置WIFI配网模式
* @param
* @return   
*******************************************************************
*/
void SetWifiSetupMode(WifiSetupState wifiSettingsState)
{
	g_wifiSettingsState = wifiSettingsState;
}

/**
*******************************************************************
* @function 显示WIFI设置页面
* @param
* @return   
*******************************************************************
*/
static void ShowWifiSettingsPage(void)
{
	static uint64_t EnterTick = 0;
	if (!g_wifiSettingsPageInitialized)
	{
		EnterTick = GetSysRunTime();  // 获取当前时间
		g_wifiSettingsPageInitialized = true;     // 设置已初始化标志
		switch (g_wifiSettingsState)
		{
			case WIFI_FIXED_HOTSPOT:
				OledShowChinese(33, 24, "热点配网");
				SetActuatorState(ACTUATOR_BUZZER, ACTUATOR_ON);
				StartFixedHotspot();
				break;
			
			case WIFI_SMART_CONFIG:
				OledShowChinese(33, 24, "智能配网");
				SetActuatorState(ACTUATOR_BUZZER, ACTUATOR_ON);
				StartSmartConfig();
				break;
			default:
				break;
		}
	}
	else if (GetSysRunTime() - EnterTick >= 1000)
	{
		SetActuatorState(ACTUATOR_BUZZER, ACTUATOR_OFF);

	}
	
	if (GetSysRunTime() - EnterTick >= 3000)
	{
		g_wifiSettingsPageInitialized = false;  // 重置标志位
		SetHmiStatePage(HMI_STATE_SENSOR_DISPLAY); // 跳转页面
	}
}

/**
*******************************************************************
* @function 更新WIFI设置页面
* @param 
* @return   
*******************************************************************
*/
void HmiWifiSettingsDisplayUpdate(void)
{
	ShowWifiSettingsPage();
	
}
