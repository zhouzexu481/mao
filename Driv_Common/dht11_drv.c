#include <stdint.h>
#include "stm32f1xx_hal.h"
#include "main.h"
#include "delay.h"
			
static float g_tempData;		// 存储温度数据
static uint8_t g_humiData;		// 存储湿度数据
		
typedef struct
{
	GPIO_TypeDef *gpio;
	uint32_t pin;
} Dht11GPIO_t;

static Dht11GPIO_t g_dht11HwInfo = {DHT11_IO_GPIO_Port, DHT11_IO_Pin};

#define HIGH  	1
#define LOW     0

#define DHT11_DATA_OUT(a)		if (a)	\
									HAL_GPIO_WritePin(g_dht11HwInfo.gpio, g_dht11HwInfo.pin, GPIO_PIN_SET);\
								else	\
									HAL_GPIO_WritePin(g_dht11HwInfo.gpio, g_dht11HwInfo.pin, GPIO_PIN_RESET)
					
#define DHT11_DATA_IN()		HAL_GPIO_ReadPin(g_dht11HwInfo.gpio, g_dht11HwInfo.pin)

/**
***********************************************************
* @brief DHT11的DATA引脚配置为上拉输入模式
* @param
* @return 
***********************************************************
*/
static void Dht11ModeIPU(void)
{
	GPIO_InitTypeDef gpioInitStruct = {0};
	
	gpioInitStruct.Mode = GPIO_MODE_INPUT;
	gpioInitStruct.Pull = GPIO_PULLUP;
	gpioInitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	gpioInitStruct.Pin = g_dht11HwInfo.pin;
	HAL_GPIO_Init(g_dht11HwInfo.gpio, &gpioInitStruct);	
}

/**
***********************************************************
* @brief DHT11的DATA引脚配置为推挽输出模式
* @param
* @return 
***********************************************************
*/
static void Dht11ModeOutPP(void)
{
	GPIO_InitTypeDef gpioInitStruct = {0};
	
	gpioInitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	gpioInitStruct.Pull = GPIO_PULLUP;
	gpioInitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	gpioInitStruct.Pin = g_dht11HwInfo.pin;
	HAL_GPIO_Init(g_dht11HwInfo.gpio, &gpioInitStruct);		
}

static uint8_t ReadDht11Byte(void)
{
	uint8_t i, data = 0;

	for ( i = 0; i < 8; i++)    
	{	 
		while (DHT11_DATA_IN() == GPIO_PIN_RESET);

		DelayNus(40);    	  

		if (DHT11_DATA_IN() == GPIO_PIN_SET)
		{
			while(DHT11_DATA_IN() == GPIO_PIN_SET);

			data |= (uint8_t)(0x01 << (7 - i));
		}
		else
		{			   
			data &= (uint8_t) ~ (0x01 << (7 - i)); 
		}
	}
	return data;
}

/**
***********************************************************
* @brief 触发驱动DHT11转换温湿度数据
* @param
* @return 
***********************************************************
*/
void Dht11SensorProc(void)
{
	uint8_t data[5] = {0};
	Dht11ModeOutPP();
	DHT11_DATA_OUT(LOW);
	DelayNms(18);
	DHT11_DATA_OUT(HIGH); 
	DelayNus(30);  

	Dht11ModeIPU();
	DelayNs(1);
	if(DHT11_DATA_IN() == GPIO_PIN_RESET)     
	{
		uint16_t timeout = 0;
		
		// 等待低电平结束，带超时
		while(DHT11_DATA_IN() == GPIO_PIN_RESET)
		{
			if(timeout++ > 5000)  // 超时计数
				return;  // 直接退出函数
		}
		
		timeout = 0;
		// 等待高电平结束，带超时  
		while(DHT11_DATA_IN() == GPIO_PIN_SET)
		{
			if(timeout++ > 5000)  // 超时计数
				return;  // 直接退出函数
		}

		data[0] = ReadDht11Byte();		// 获取湿度整数数据

		data[1] = ReadDht11Byte();		// 获取湿度小数数据

		data[2] = ReadDht11Byte();		// 获取温度整数数据

		data[3] = ReadDht11Byte();		// 获取温度小数数据

		data[4] = ReadDht11Byte();		// 获取校验和数据

		Dht11ModeOutPP();
		DHT11_DATA_OUT(HIGH);
		
		/* 判断数据是否正确接收 */
		if (data[4] == data[0] + data[1] + data[2] + data[3])
		{												
			g_humiData = data[0];						// 湿度数据没有小数直接赋值
			g_tempData = data[2] + data[3] * 0.1;		// 将温度整数和小数进行合并
		}
	}
}

/**
***********************************************************
* @brief 获取温度传感器数据
* @param
* @return 温度数据，小数
***********************************************************
*/
float GetTempData(void)
{
	return g_tempData;
}

/**
***********************************************************
* @brief 获取湿度传感器数据
* @param
* @return 湿度数据，无符号整数
***********************************************************
*/
uint8_t GetHumiData(void)
{
	return g_humiData;
}
