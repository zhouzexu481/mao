#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "threshold_control.h"
#include "inflash_drv.h"

#define FLASH_START_ADDR	0x0801f000	// 写入的起始地址

/* 定义阈值变量并初始化 */
static ThresholdData_t g_thresholdConfig = {0};

/**
***********************************************************
* @brief 获取当前阈值
* @param threshold，输出，传感器阈值数据回写地址
* @return 
***********************************************************
*/
bool GetThreshold(ThresholdData_t *thresholdData) 
{
    if (thresholdData == NULL) 
	{
        return 0; // 错误码，表示传入指针为空
    }
	*thresholdData = g_thresholdConfig;
	
	return 1; // 成功
}

/**
***********************************************************
* @brief 设置阈值
* @param threshold,传入阈值变量指针
* @return 
***********************************************************
*/
bool SetThreshold(const ThresholdData_t *thresholdData) 
{
	
    if (thresholdData == NULL) 
	{
        return 0; // 错误码，表示传入指针为空
    }
	g_thresholdConfig = *thresholdData;
	
	return 1; // 成功
}

/**
***********************************************************
* @brief 保存阈值到Flash
* @param 
* @return 
***********************************************************
*/
bool WriteThresholdToFlash(void) 
{
    uint16_t buffer[THRESHOLD_NUM_MAX]; 


	buffer[0] = g_thresholdConfig.tempUpThreshold;    		 	 		 	
    buffer[1] = g_thresholdConfig.tempDownThreshold;        		
	buffer[2] = g_thresholdConfig.humiUpThreshold;    		 	 		 	
    buffer[3] = g_thresholdConfig.soilHumiDownThreshold;   
	buffer[4] = g_thresholdConfig.lightUpThreshold;    		 	 		 	
    buffer[5] = g_thresholdConfig.lightDownThreshold;   
	buffer[6] = g_thresholdConfig.co2UpThreshold; 
	
    /* 调用 FlashErase 函数，将Flash擦除 */
	if (FlashErase(FLASH_START_ADDR, THRESHOLD_NUM_MAX) == false)		// 擦除flash
	{
		return false;
	}
	/* 调用 FlashWrite 函数，将处理好的数据写入到Flash 中 */
	return FlashWrite(FLASH_START_ADDR, buffer, THRESHOLD_NUM_MAX);	// 保存阈值数值至flash
}

/**
***********************************************************
* @brief 初始化阈值（从Flash中读取保存的阈值）
* @param 
* @return 
***********************************************************
*/
bool ThresholdInit(void) 
{
    uint16_t buffer[THRESHOLD_NUM_MAX]; 
	FlashModeSet(0x89A4E7AE);
	/* 调用 FlashRead 函数，读取Flash内部的数据  */
	if (FlashRead(FLASH_START_ADDR, buffer, THRESHOLD_NUM_MAX) != true)
	{
		return false;
	}

    // 将读取的 buffer 数据填回结构体中
	g_thresholdConfig.tempUpThreshold   	 	 = buffer[0];    		 	 		 	
    g_thresholdConfig.tempDownThreshold 	 	 = buffer[1];        		
	g_thresholdConfig.humiUpThreshold   	 	 = buffer[2];    		 	 		 	
    g_thresholdConfig.soilHumiDownThreshold 	 = buffer[3];   
	g_thresholdConfig.lightUpThreshold   	 	 = buffer[4];    		 	 		 	
    g_thresholdConfig.lightDownThreshold 	 	 = buffer[5];   
	g_thresholdConfig.co2UpThreshold   	 	 	 = buffer[6];    		 	 		 	 
    return true;  // 初始化成功
}

void WriteThresholdTest(void)
{
	WriteThresholdToFlash();
}
