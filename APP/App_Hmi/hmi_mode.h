#ifndef HMI_MODE_H
#define HMI_MODE_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
	SETTINGS_MODE_MANUAL,	// 手动模式
	SETTINGS_MODE_AUTO,		// 自动模式
	SETTINGS_MODE_COUNT
} SystemMode_t;

/**
*******************************************************************
* @function 切换当前系统模式
* @param 
* @return   
*******************************************************************
*/
void NextSystemMode(void); 

/**
*******************************************************************
* @function 获取当前的系统模式
* @param 
* @return   
*******************************************************************
*/
SystemMode_t GetSystemMode(void);
	
/**
*******************************************************************
* @function 设置当前的系统模式
* @param 
* @return   
*******************************************************************
*/
void SetSystemMode(SystemMode_t systemMode);


#endif
