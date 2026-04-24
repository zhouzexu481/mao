#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h" 
 #include "usart.h"

static void (*pProcCo2DataFunc)(uint8_t data);		//函数指针变量，保存应用层回调函数地址
static uint8_t rxData;  // 用于接收单字节数据

/**
***********************************************************
* @brief 注册CO2传感器回调函数
* @param pFunc，函数指针变量，接收传入的回调函数地址
* @return 
* @brief 此函数用于注册一个回调函数，该回调函数将数据存入数组并判断帧头以及包长度是否正确。
***********************************************************
*/
void regCo2Cb(void (*pFunc)(uint8_t data))
{
	pProcCo2DataFunc = pFunc;
}

/**
***********************************************************
* @brief CO2传感器硬件初始化
* @param
* @return 
***********************************************************
*/
void Co2DrvInit(void)
{
	HAL_UART_Receive_IT(&huart3, &rxData, 1);
}

/**
***********************************************************
* @brief UART接收完成回调函数
* @param huart，UART句柄指针
* @return 
***********************************************************
*/
void Co2UartRxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART3)
    {
        // 处理接收到的数据
        if(pProcCo2DataFunc != NULL)
        {
            pProcCo2DataFunc(rxData);
        }
        // 重新启动接收中断
        HAL_UART_Receive_IT(huart, &rxData, 1);
    }
}
