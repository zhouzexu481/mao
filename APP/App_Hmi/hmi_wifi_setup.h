#ifndef HMI_WIFI_SETUP_H
#define HMI_WIFI_SETUP_H

#include <stdint.h>

typedef enum
{
	WIFI_FIXED_HOTSPOT = 0,		// 热点配网模式
	WIFI_SMART_CONFIG,			// 智能配网模式

} WifiSetupState;

/**
*******************************************************************
* @function 更新系统设置页面
* @param 
* @return   
*******************************************************************
*/
void HmiWifiSettingsDisplayUpdate(void);

/**
*******************************************************************
* @function 设置WIFI配网模式
* @param
* @return   
*******************************************************************
*/
void SetWifiSetupMode(WifiSetupState wifiSettingsState);


#endif
