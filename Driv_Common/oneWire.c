#include <stdint.h>
#include "stm32f1xx_hal.h" 
#include "onewire.h"
#include "delay.h"

/**
***********************************************************
* @brief OneWire的DATA引脚配置为上拉输入模式
* @param
* @return 
***********************************************************
*/
static void OneWireModeIPU(OneWireGpio_t *gpioHwInfo)
{
	GPIO_InitTypeDef gpioInitStruct = {0};
	
	gpioInitStruct.Mode = GPIO_MODE_INPUT;
	gpioInitStruct.Pull = GPIO_PULLUP;
	gpioInitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	gpioInitStruct.Pin = gpioHwInfo->pin;
	HAL_GPIO_Init(gpioHwInfo->gpio, &gpioInitStruct);				
}

/**
***********************************************************
* @brief OneWire的DATA引脚配置为推挽输出模式
* @param
* @return 
***********************************************************
*/
static void OneWireModeOutPP(OneWireGpio_t *gpioHwInfo)
{
	GPIO_InitTypeDef gpioInitStruct = {0};
	
	gpioInitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	gpioInitStruct.Pull = GPIO_PULLUP;
	gpioInitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	gpioInitStruct.Pin = gpioHwInfo->pin;
	HAL_GPIO_Init(gpioHwInfo->gpio, &gpioInitStruct);		
}

/**
***********************************************************
* @brief 写OneWire高低电平
* @param gpioHwInfo,传入结构体变量
* @param PinState，要写入电平值，范围：GPIO_PIN_RESET/GPIO_PIN_SET
* @return 
***********************************************************
*/
static void WriteOneWireData(OneWireGpio_t *gpioHwInfo, GPIO_PinState PinState)
{
	HAL_GPIO_WritePin(gpioHwInfo->gpio, gpioHwInfo->pin, PinState);
}

/**
***********************************************************
* @brief 读OneWire高低电平
* @param gpioHwInfo,传入结构体变量
* @return 返回当前电平状态
***********************************************************
*/
static uint8_t ReadOneWireData(OneWireGpio_t *gpioHwInfo)
{
	return HAL_GPIO_ReadPin(gpioHwInfo->gpio, gpioHwInfo->pin);	
}

/**
***********************************************************
* @brief 单总线复位
* @param gpioHwInfo,传入结构体变量
* @param pFunc,传入函数指针
* @param pFuncS,传入函数指针
* @return 从机响应位，0为响应，1为未响应
***********************************************************
*/
uint8_t OneWireReset(OneWireGpio_t *gpioHwInfo)
{
	uint8_t ackBit;
	OneWireModeOutPP(gpioHwInfo);
	WriteOneWireData(gpioHwInfo, GPIO_PIN_SET);
	WriteOneWireData(gpioHwInfo, GPIO_PIN_RESET);
	DelayNus(500);				//Delay 500us
	WriteOneWireData(gpioHwInfo, GPIO_PIN_SET);
	DelayNus(70);				//Delay 70us
	OneWireModeIPU(gpioHwInfo);
	ackBit = ReadOneWireData(gpioHwInfo);
	DelayNus(500);				//Delay 500us
	return ackBit;
}

/**
***********************************************************
* @brief 单总线发送一位
* @param gpioHwInfo,传入结构体变量
* @param PinState，要写入电平值，范围：GPIO_PIN_RESET/GPIO_PIN_SET
* @return 
***********************************************************
*/
static void OneWireSendBit(OneWireGpio_t *oneWireGpio, GPIO_PinState PinState)
{
	OneWireModeOutPP(oneWireGpio);
	WriteOneWireData(oneWireGpio, GPIO_PIN_RESET);
	DelayNus(10);				//Delay 10us
	WriteOneWireData(oneWireGpio, PinState);
	DelayNus(50);				//Delay 50us
	WriteOneWireData(oneWireGpio, GPIO_PIN_SET);
}

/**
***********************************************************
* @brief 单总线接收一位
* @param gpioHwInfo,传入结构体变量
* @return 读取的位
***********************************************************
*/
static uint8_t OneWireReadBit(OneWireGpio_t *gpioHwInfo)
{
	uint8_t bit;
	
	OneWireModeOutPP(gpioHwInfo);
	WriteOneWireData(gpioHwInfo, GPIO_PIN_RESET);
	DelayNus(5);				//Delay 5us
	WriteOneWireData(gpioHwInfo, GPIO_PIN_SET);
	DelayNus(5);				//Delay 5us
	OneWireModeIPU(gpioHwInfo);
	bit = ReadOneWireData(gpioHwInfo);
	DelayNus(50);				//Delay 50us
	return bit;
}

/**
***********************************************************
* @brief 单总线发送一个字节
* @param gpioHwInfo,传入结构体变量
* @param Byte 要发送的字节
* @param pFunc,传入函数指针
* @return 
***********************************************************
*/
void OneWireSendByte(OneWireGpio_t *oneWireGpio, uint8_t byte)
{
	for (uint8_t i = 0; i < 8; i++)
	{
		OneWireSendBit(oneWireGpio, (GPIO_PinState)(byte & (0x01 << i)));
	}
}

/**
***********************************************************
* @brief 单总线接收一个字节
* @param gpioHwInfo,传入结构体变量
* @param pFunc,传入函数指针
* @return 接收的一个字节
***********************************************************
*/
uint8_t OneWireReadByte(OneWireGpio_t *oneWireGpio)
{
	uint8_t byte=0x00;
	
	for (uint8_t i = 0; i < 8; i++)
	{
		if(OneWireReadBit(oneWireGpio))
			byte |= (0x01 << i);
	}
	return byte;
}
