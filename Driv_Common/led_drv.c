#include <stdint.h>
#include "stm32f1xx_hal.h" 
#include "main.h"

typedef struct
{
	GPIO_TypeDef *gpio;
	uint32_t pin;
} LedGPIO_t;


static LedGPIO_t g_ledGpioList[] = 
{
	{LED_GPIO_Port, LED_Pin},
};

#define LED_NUM_MAX (sizeof(g_ledGpioList) / sizeof(g_ledGpioList[0]))


/**
***********************************************************
* @brief 点亮LED
* @param ledNo，LED标号，0
* @return 
***********************************************************
*/
void TurnOnLed(uint8_t ledNo)
{
	if (ledNo >= LED_NUM_MAX)
	{
		return;
	}
	HAL_GPIO_WritePin(g_ledGpioList[ledNo].gpio, g_ledGpioList[ledNo].pin, GPIO_PIN_SET);
}

/**
***********************************************************
* @brief 熄灭LED
* @param ledNo，LED标号，0
* @return 
***********************************************************
*/
void TurnOffLed(uint8_t ledNo)
{
	if (ledNo >= LED_NUM_MAX)
	{
		return;
	}
	HAL_GPIO_WritePin(g_ledGpioList[ledNo].gpio, g_ledGpioList[ledNo].pin, GPIO_PIN_RESET);	
}  

/**
***********************************************************
* @brief LED状态取反
* @param ledNo，LED标号，0
* @return 
***********************************************************
*/
void ToggleLed(uint8_t ledNo)
{
	if (ledNo >= LED_NUM_MAX)
	{
		return;
	}
	HAL_GPIO_TogglePin(g_ledGpioList[ledNo].gpio, g_ledGpioList[ledNo].pin);
}
