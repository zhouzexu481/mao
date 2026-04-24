#include <stdint.h>
#include <stdbool.h>
#include "hmi_mode.h"

/* 保存当前系统模式 */
static SystemMode_t g_systemMode = SETTINGS_MODE_MANUAL;

/**
*******************************************************************
* @function 切换当前系统模式
* @param 
* @return   
*******************************************************************
*/
void NextSystemMode(void) 
{
	g_systemMode = (SystemMode_t)((g_systemMode + 1) % SETTINGS_MODE_COUNT);
}

/**
*******************************************************************
* @function 获取当前的系统模式
* @param 
* @return   
*******************************************************************
*/
SystemMode_t GetSystemMode(void)
{
	return g_systemMode;
}

/**
*******************************************************************
* @function 设置当前的系统模式
* @param 
* @return   
*******************************************************************
*/
void SetSystemMode(SystemMode_t systemMode)
{
	g_systemMode = systemMode;
}


