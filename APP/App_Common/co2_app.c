#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "co2_drv.h"
#include "sensor_drv.h"

#define FRAME_HEAD			0x2C				// 帧头
#define CO2_DATA_LEN		2					// 数据域长度
#define PACKET_DATA_LEN		(CO2_DATA_LEN + 4)	// 包长度

#define MAX_BUF_SIZE	12

static uint8_t co2DataBuf[MAX_BUF_SIZE];	// 数据包数组
static bool pktRcvd = false;				// 数据包接收标志位
static uint16_t g_co2Data;					// 存放C02数据

/**
***********************************************************************
包格式：帧头  CO2高位  CO2低位  满量程高位  满量程低位  校验和
        0x2C   0xXX     0xXX      0x03        0xFF       0xXX
***********************************************************************
*/

/**
***********************************************************
* @brief 将数据存入数组并判断帧头以及包长度是否正确
* @param data, 传入的数据
* @return
***********************************************************
*/
static void ProcCo2Data(uint8_t data)
{
	static uint8_t index = 0;
	co2DataBuf[index++] = data;
	
	switch (index)
	{
		case 1:
			if (co2DataBuf[0] != FRAME_HEAD)
			{
				index = 0;
			}

			break;
		
		case PACKET_DATA_LEN:
			pktRcvd = true;
			index = 0;
			break;
		
		default:
			break;
	}
}

/**
***********************************************************
* @brief 对数据进行校验和运算
* @param data, 存储数组的首地址
* @param len, 要计算的元素的个数
* @return 校验和运算结果
***********************************************************
*/
static inline uint8_t CheckSum(const uint8_t *data, uint32_t len)
{
	uint16_t checkSum = 0;
	for (uint32_t i = 0; i < len; i++)
	{
		checkSum += data[i];
	}
	return (uint8_t)checkSum;
}

/**
***********************************************************
* @brief CO2任务处理函数
* @param
* @return 
***********************************************************
*/
static uint16_t CO2Task(void)
{
	static uint16_t temp = 0;
	
	if (pktRcvd == true)
	{
		pktRcvd = false;
		
		/* 完成数据和校验 */
		if (CheckSum(co2DataBuf, PACKET_DATA_LEN - 1) == co2DataBuf[PACKET_DATA_LEN - 1])
		{
			temp = (co2DataBuf[CO2_DATA_LEN -1] << 8) + co2DataBuf[CO2_DATA_LEN];
		}		
	}
	
	return temp;
}

/**
***********************************************************
* @brief 触发驱动转换CO2数据
* @param
* @return 
***********************************************************
*/
static void Co2SensorProc(void)
{
	g_co2Data = CO2Task();
}

/**
***********************************************************
* @brief 获取CO2数据
* @param
* @return CO2数据，整数
***********************************************************
*/
uint16_t GetCo2Data(void)
{
	return g_co2Data;
}

/**
***********************************************************
* @brief CO2回调函数初始化
* @param
* @return 
***********************************************************
*/
void Co2CallbackInit(void)
{
	regCo2Cb(ProcCo2Data);				// 判断帧头以及包长度回调函数
	regCo2SensorProcCb(Co2SensorProc);	// 触发驱动转换回调函数
	regGetCo2DataCb(GetCo2Data);		// 获取CO2数据回调函数
}

