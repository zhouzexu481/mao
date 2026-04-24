#ifndef HMI_SENSOR_DISPLAY_H
#define HMI_SENSOR_DISPLAY_H

#include <stdint.h>

/**
*******************************************************************
* @function 处理传感器页面的按键事件
* @param	key, 按键值
* @return   
*******************************************************************
*/
void HmiSensorDisplayHandleKey(uint8_t key);

/**
*******************************************************************
* @function 更新传感器页面
* @param 
* @return   
*******************************************************************
*/
void HmiSensorDisplayUpdate(void);

#endif
