#ifndef _WIFI_APP_H_
#define _WIFI_APP_H_

#include <stdint.h>
#include "wifi_at.h"

typedef enum
{
	WIFI_CONNECT_NWK_ING,		// 检查连接状态
	WIFI_CONNECT_MQTT_FAIL,		// MQTT连接失败
	WIFI_CONNECT_MQTT_SUCESS,	// MQTT连接成功
	WIFI_SMART_CONFIGING		// WIFI配网
} WifiConnectState;

// 获取当前WiFi连接状态的函数
WifiConnectState GetWifiConnectState(void);

/**
***********************************************************
* @brief WiFi网络任务函数，用于管理WiFi连接和MQTT通信的状态机
* @param
* @return 
***********************************************************
*/
void WifiNetworkTask(void);

#endif
