#ifndef HMI_SETTINGS_MANUAL_CONTROL_H
#define HMI_SETTINGS_MANUAL_CONTROL_H

#include <stdint.h>


void HmiSettingsManualControlHandleKey(uint8_t key);
	
/**
*******************************************************************
* @function 更新系统设置页面
* @param 
* @return   
*******************************************************************
*/
void HmiSettingsManualControlUpdate(void);

#endif
