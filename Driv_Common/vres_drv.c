#include <stdint.h>
#include "stm32f1xx_hal.h"
#include "vres_drv.h"
#include "adc.h"

#define VRES_NUM_MAX		ADC_COUNT

static uint16_t g_adcVal[VRES_NUM_MAX];			// ADC转换数据数组

/**
***********************************************************
* @brief ADC硬件初始化
* @param
* @return 
***********************************************************
*/
void VresDrvInit(void)
{
	HAL_ADC_Start_DMA(&hadc1, (uint32_t *)g_adcVal, VRES_NUM_MAX);
}

uint32_t GetVresDrv(VresSensor vresSensor)
{
	return g_adcVal[vresSensor];
}
