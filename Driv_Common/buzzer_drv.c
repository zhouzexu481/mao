#include <stdint.h>
#include <stdbool.h>
#include "main.h"
#include "stm32f1xx_hal.h" 

typedef struct
{
	GPIO_TypeDef *gpio;
	uint32_t pin;
} BuzzerGPIO_t;

static BuzzerGPIO_t g_BuzzerGpio = {BUZZER_GPIO_Port, BUZZER_Pin};

/**
***********************************************************
* @brief ¿ªÆô·äÃùÆ÷
* @param
* @return 
***********************************************************
*/
void TurnOnBuzzer(void)
{
	HAL_GPIO_WritePin(g_BuzzerGpio.gpio, g_BuzzerGpio.pin, GPIO_PIN_SET);
}

/**
***********************************************************
* @brief ¹Ø±Õ·äÃùÆ÷
* @param
* @return 
***********************************************************
*/
void TurnOffBuzzer(void)
{
	HAL_GPIO_WritePin(g_BuzzerGpio.gpio, g_BuzzerGpio.pin, GPIO_PIN_RESET);		
}  

/**
***********************************************************
* @brief ·äÃùÆ÷×´Ì¬È¡·´
* @param
* @return 
***********************************************************
*/
void ToggleBuzzer(void)
{
	HAL_GPIO_TogglePin(g_BuzzerGpio.gpio, g_BuzzerGpio.pin);		

}

