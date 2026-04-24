#ifndef _HMI_APP_H_
#define _HMI_APP_H_

#include <stdint.h>
#include "wifi_at.h"

typedef enum 
{
    HMI_STATE_SENSOR_DISPLAY,  // 传感器显示页面
    HMI_STATE_SETTINGS,        // 设置界面
    HMI_STATE_WIFI_SETUP,      // 配网页面	
    HMI_STATE_COUNT            // 状态总数
} HmiState;


/**
***********************************************************
* @brief 设置系统显示的页面
* @param 
* @return 
***********************************************************
*/
void SetHmiStatePage(HmiState page);

/**
*******************************************************************
* @function 获取系统当前界面
* @param	
* @return   
*******************************************************************
*/
HmiState GetHmiStatePage(void);
	
/**
***********************************************************
* @brief 人机交互任务处理函数
* @param 
* @return 
***********************************************************
*/
void HmiTask(void);

#endif

