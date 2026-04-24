#ifndef HMI_SETTINGS_ALARM_H
#define HMI_SETTINGS_ALARM_H

#include <stdint.h>

/**
*******************************************************************
* @function 处理报警提醒页面的按键事件
* @param	key, 按键值
* @return   
*******************************************************************
*/
void HmiSettingsAlarmHandleKey(uint8_t key);
	
/**
*******************************************************************
* @function 更新报警提醒页面
* @param 
* @return   
*******************************************************************
*/
void HmiSettingsAlarmUpdate(void);


#endif
