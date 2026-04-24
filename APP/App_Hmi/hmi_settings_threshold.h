#ifndef HMI_SETTINGS_THRESHOLD_H
#define HMI_SETTINGS_THRESHOLD_H

#include <stdint.h>

/**
*******************************************************************
* @function 阈值界面初始化
* @param
* @return   
*******************************************************************
*/
void HmiSettingsThresholdInit(void);
	


void HmiSettingsThresholdHandleKey(uint8_t key);
	
/**
*******************************************************************
* @function 更新系统设置页面
* @param 
* @return   
*******************************************************************
*/
void HmiSettingsThresholdUpdate(void);

#endif
