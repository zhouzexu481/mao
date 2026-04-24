#include <stdint.h>
#include <hmi_settings.h>
#include "oled_drv.h"
#include "key_drv.h"
#include "threshold_control.h"
#include "hmi_settings_manual_control.h"
#include "hmi_settings_threshold.h"
#include "hmi_settings_alarm.h"
#include "wifi_mqtt.h"
#include "wifi_app.h"
#include "wifi_mqtt_parser.h"


/* 当前停留的页面 */
static SettingsState_t currentSettingsState = SETTINGS_STATE_DISPLAY;

/* 当前停留在设置界面的哪一行 */
static uint8_t g_currentRow = SETTINGS_STATE_MANUAL_CONTROL;

/**
*******************************************************************
* @function 给某一行显示的内容取反
* @param	num，传入需要取反的行
* @return   
*******************************************************************
*/
static void ReversalShowSettingsPageNRow(uint8_t num)
{
	OledReverseArea(32, 16 * num, 64, 16);	
}

/**
*******************************************************************
* @function 显示系统设置页面
* @param
* @return   
*******************************************************************
*/
static void ShowSettingsPage(uint8_t pageIndex)
{
	switch (currentSettingsState)
	{
		case SETTINGS_STATE_DISPLAY:
			/* 显示系统设置界面 */
			OledShowChinese(16, 0, "系统设置界面");								
			
			OledShowChinese(32, 16, "手动控制");							
			
			OledShowChinese(32, 32, "阈值调节");							
				
			OledShowChinese(32, 48, "报警提醒");
		
			ReversalShowSettingsPageNRow(g_currentRow);		// 给某一行显示的内容取反			
			break;
		
		case SETTINGS_STATE_MANUAL_CONTROL:
			HmiSettingsManualControlUpdate();
			break;
		
		case SETTINGS_STATE_THRESHOLD:
			HmiSettingsThresholdUpdate();
			break;
		
		case SETTINGS_STATE_ALARM:
			HmiSettingsAlarmUpdate();
			break;
		
		default:
			break;
	}
}

/**
*******************************************************************
* @function 处理系统设置页面的按键事件
* @param	key, 按键值
* @return   
*******************************************************************
*/
void HmiSettingsDisplayHandleKey(uint8_t key) 
{

	switch (currentSettingsState)
	{
		case SETTINGS_STATE_DISPLAY:
			
			/* 记录当前行数 */
			if (key == KEY1_SHORT_PRESS)
			{
				g_currentRow ++;
				
				/* 循环行号：范围为 [1, SETTINGS_STATE_COUNT] */
				if (g_currentRow >= SETTINGS_STATE_COUNT)
				{
					g_currentRow = SETTINGS_STATE_MANUAL_CONTROL;
				}
			}
				
			/* 判断进入指定界面 */	
			if (key == KEY3_SHORT_PRESS || key == KEY4_SHORT_PRESS) 
			{
				currentSettingsState = (SettingsState_t)g_currentRow;
				OledClear();
			}		
			break;

		case SETTINGS_STATE_MANUAL_CONTROL:
			HmiSettingsManualControlHandleKey(key);
			if (key == KEY2_SHORT_PRESS)
			{
				currentSettingsState = SETTINGS_STATE_DISPLAY;
				OledClear();
			}
			break;
		
		case SETTINGS_STATE_THRESHOLD:
			HmiSettingsThresholdHandleKey(key);
			if (key == KEY2_SHORT_PRESS)
			{
				currentSettingsState = SETTINGS_STATE_DISPLAY;
				/*上报服务器*/
				StartThresholdStatusReport();
				WriteThresholdToFlash();	//将阈值数据保存至Flash
				
				OledClear(); // 清屏
			}
			break;
		
		case SETTINGS_STATE_ALARM:
			HmiSettingsAlarmHandleKey(key);
			if (key == KEY2_SHORT_PRESS)
			{
				currentSettingsState = SETTINGS_STATE_DISPLAY;
				OledClear();
			}			
			break;
		
		default:
			break;
	}
}

/**
*******************************************************************
* @function 获取系统设置页面的当前页面
* @param	
* @return   
*******************************************************************
*/
SettingsState_t GetHmiSettingsDisplayPage(void)
{
	return (SettingsState_t)currentSettingsState;
}

/**
*******************************************************************
* @function 设置设置界面页面
* @param	page, 传入页面
* @return   
*******************************************************************
*/
void SetHmiSettingsDisplayPage(SettingsState_t page) 
{
    currentSettingsState = page;
    OledClear();
    ShowSettingsPage(g_currentRow);
}

/**
*******************************************************************
* @function 更新系统设置页面
* @param 
* @return   
*******************************************************************
*/
void HmiSettingsDisplayUpdate(void)
{
	ShowSettingsPage(g_currentRow);
}
