#include <stdint.h>
#include "stm32f1xx_hal.h" 
#include "relay_drv.h" 
#include "main.h" 

typedef struct
{
	GPIO_TypeDef *gpio;
	uint32_t pin;
} RelayGpio_t;

static RelayGpio_t g_relayGpioList[] =
{
	{RLY1_GPIO_Port, RLY1_Pin},		// 风扇
	{RLY2_GPIO_Port, RLY2_Pin},		// 水泵
	{RLY3_GPIO_Port, RLY3_Pin},		// 加热片	
};

#define RELAY_NUM_MAX (sizeof(g_relayGpioList) / sizeof(g_relayGpioList[0]))

/**
***********************************************************
* @brief 开启继电器
* @param relayNo，继电器标号
* @return 
***********************************************************
*/
void TurnOnRelay(RelayType relayNo)
{
	if (relayNo >= RELAY_NUM_MAX)
	{
		return;
	}
	HAL_GPIO_WritePin(g_relayGpioList[relayNo].gpio, g_relayGpioList[relayNo].pin, GPIO_PIN_SET);
}

/**
***********************************************************
* @brief 关闭继电器
* @param relayNo，继电器标号，
* @return 
***********************************************************
*/
void TurnOffRelay(RelayType relayNo)
{
	if (relayNo >= RELAY_NUM_MAX)
	{
		return;
	}
	HAL_GPIO_WritePin(g_relayGpioList[relayNo].gpio, g_relayGpioList[relayNo].pin, GPIO_PIN_RESET);
}  

/**
***********************************************************
* @brief 继电器状态取反
* @param relayNo，继电器标号
* @return 
***********************************************************
*/
void ToggleRelay(RelayType relayNo)
{
	if (relayNo >= RELAY_NUM_MAX)
	{
		return;
	}
	HAL_GPIO_TogglePin(g_relayGpioList[relayNo].gpio, g_relayGpioList[relayNo].pin);
}
