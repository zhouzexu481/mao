#ifndef _VRES_DRV_H_
#define _VRES_DRV_H_

#include <stdint.h>

/* 定义ADC传感器类型 */
typedef enum
{
	ADC_YL69 = 0,		    // YL69	
	ADC_LDR,		    	// LDR	
	ADC_COUNT  
} VresSensor;

/**
***********************************************************
* @brief ADC硬件初始化
* @param
* @return 
***********************************************************
*/
void VresDrvInit(void);
	
/**
***********************************************************
* @brief 获取ADC转换后的数据
* @param vresSensor, 传入对应的传感器
* @return 返回对应的ADC数据
***********************************************************
*/
uint32_t GetVresDrv(VresSensor vresSensor);

#endif
