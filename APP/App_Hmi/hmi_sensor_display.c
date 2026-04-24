#include <stdint.h>
#include <stdio.h>
#include "oled_drv.h"
#include "oled_font_drv.h"
#include "key_drv.h"
#include "sensor_drv.h"
#include "actuator_drv.h"
#include "hmi_mode.h"
#include "alarm_app.h"
#include "wifi_mqtt.h"
#include "wifi_app.h"
#include "automatic_app.h"
#include "wifi_app.h"
#include "wifi_mqtt_parser.h"

/* 传感器页面总数 */
#define SENSOR_PAGE_COUNT 		2

/* 用于存储传感器数据 */
static SensorData_t g_sensorData;
/* 用于存储系统模式 */
static SystemMode_t g_systemMode;

/* 当前传感器页面索引 */
static uint8_t g_currentPage = 0;


/**
*******************************************************************
* @function 显示传感器页面
* @param pageIndex, 当前页面索引
* @return   
*******************************************************************
*/
static void ShowSensorPage(uint8_t pageIndex) 
{
	char buffer[32];
	
	GetSensorData(&g_sensorData);		// 获取传感器数据
	g_systemMode = GetSystemMode();		// 获取系统当前模式 

    switch (pageIndex) 
	{
        case 0:
			OledShowChinese(0, 0, "温度");								
			sprintf(buffer, ":%dC ", g_sensorData.temp);   		
			OledShowString(32, 0, buffer);								// 显示温度数据
			
			OledShowChinese(64, 0, "湿度");								
			sprintf(buffer, ":%d%% ", g_sensorData.humi); 			
			OledShowString(96, 0, buffer);								// 显示湿度数据

			OledShowChinese(0, 16, "土壤温度");							
			sprintf(buffer, ":%dC ", g_sensorData.soilTemp); 			
			OledShowString(64, 16, buffer);								// 显示土壤温度数据
		
			OledShowChinese(0, 32, "土壤湿度");							
			sprintf(buffer, ":%d%% ", g_sensorData.soilHumi); 			
			OledShowString(64, 32, buffer);								// 显示土壤湿度数据
		
			OledShowChinese(0, 48, "系统模式");								// 显示系统模式
			OledShowString(64, 48, ":");

			switch (g_systemMode)
			{
				case SETTINGS_MODE_MANUAL:
					OledShowChinese(75, 48, "手动");
					break;
				
				case SETTINGS_MODE_AUTO:
					OledShowChinese(75, 48, "自动");
					break;
				
				default:
					break;
			}
			
			if (GetWifiConnectState() == WIFI_CONNECT_MQTT_SUCESS)
			{
				OledShowImage(112, 48, 16, 16, wifiMap);	
			}
			else
			{
				OledClearArea(112, 48, 16, 16);
			}
            break;

		case 1:
			
			OledShowChinese(0, 0, "光照强度");								
			sprintf(buffer, ":%dLux    ", g_sensorData.light);   		
			OledShowString(64, 0, buffer);								// 显示温度数据
			

			OledShowChinese(0, 16, "二氧化碳");							
			sprintf(buffer, ":%dppm    ", g_sensorData.co2); 			
			OledShowString(64, 16, buffer);								// 显示土壤温度数据
			
				
        default:
            break;
    }
}

/**
*******************************************************************
* @function 切换传感器数据页面
* @param
* @return   
*******************************************************************
*/
static void NextSensorPage(void) 
{
    g_currentPage = (g_currentPage + 1) % SENSOR_PAGE_COUNT;
    OledClear();
    ShowSensorPage(g_currentPage);
}

/**
*******************************************************************
* @function 处理传感器页面的按键事件
* @param	key, 按键值
* @return   
*******************************************************************
*/
void HmiSensorDisplayHandleKey(uint8_t key) 
{
	switch(key)
	{
		case KEY1_SHORT_PRESS:
			NextSystemMode();	// 切换系统模式
				
			/* 系统切换至手动模式时, 全部执行器关闭 */
			if (GetSystemMode() == SETTINGS_MODE_MANUAL)
			{
				ClearAllActuatorState();	// 关闭全部执行器
				ClearAllAlarmStates();		// 清除全部报警状态
				SetAlarmPageJumpEnabled(true);	// 使能报警跳转
			}

			StartActuatorStatusReport();	// 上报云平台
			break;
		
		case KEY2_SHORT_PRESS:
			NextSensorPage();	// 切换传感器显示页面
			break;
	
		default:
			break;	
	}
}

/**
*******************************************************************
* @function 更新传感器页面
* @param 
* @return   
*******************************************************************
*/
void HmiSensorDisplayUpdate(void) 
{
    /* 更新当前页面内容 */
    ShowSensorPage(g_currentPage);
}
