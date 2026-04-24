#ifndef HMI_SETTINGS_H
#define HMI_SETTINGS_H

#include <stdint.h>

typedef enum
{
	SETTINGS_STATE_DISPLAY = 0,			// 系统设置界面
	SETTINGS_STATE_MANUAL_CONTROL,		// 手动控制界面
	SETTINGS_STATE_THRESHOLD,			// 阈值调节界面
	SETTINGS_STATE_ALARM,				// 报警提醒界面
	SETTINGS_STATE_COUNT
}SettingsState_t;

/**
*******************************************************************
* @function 更新系统设置页面
* @param 
* @return   
*******************************************************************
*/
void HmiSettingsDisplayUpdate(void);

/**
*******************************************************************
* @function 处理系统设置页面的按键事件
* @param	key, 按键值
* @return   
*******************************************************************
*/
void HmiSettingsDisplayHandleKey(uint8_t key);
	
/**
*******************************************************************
* @function 获取系统设置页面的当前页面
* @param	
* @return   
*******************************************************************
*/
SettingsState_t GetHmiSettingsDisplayPage(void);

/**
*******************************************************************
* @function 设置设置界面页面
* @param	page, 传入页面
* @return   
*******************************************************************
*/
void SetHmiSettingsDisplayPage(SettingsState_t page);
	
#endif
