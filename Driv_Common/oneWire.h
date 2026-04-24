#ifndef _ONEWIRE_H_
#define _ONEWIRE_H_

#include <stdint.h>
#include "stm32f1xx.h"

typedef struct
{
	GPIO_TypeDef *gpio;
	uint32_t pin;
} OneWireGpio_t;

/**
***********************************************************
* @brief 单总线复位
* @param g_gpioHwInfo,传入结构体变量
* @param pFunc,传入函数指针
* @param pFuncS,传入函数指针
* @return 从机响应位，0为响应，1为未响应
***********************************************************
*/
uint8_t OneWireReset(OneWireGpio_t *oneWireGpio);

/**
***********************************************************
* @brief 单总线发送一个字节
* @param g_gpioHwInfo,传入结构体变量
* @param Byte 要发送的字节
* @param pFunc,传入函数指针
* @return 
***********************************************************
*/
void OneWireSendByte(OneWireGpio_t *oneWireGpio, uint8_t byte);

/**
***********************************************************
* @brief 单总线接收一个字节
* @param g_gpioHwInfo,传入结构体变量
* @param pFunc,传入函数指针
* @return 接收的一个字节
***********************************************************
*/
uint8_t OneWireReadByte(OneWireGpio_t *oneWireGpio);

#endif
