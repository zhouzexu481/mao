#ifndef _STEPMOTOR_DRV_H_
#define _STEPMOTOR_DRV_H_ 

#include <stdint.h>
#include <stdbool.h>
#include <usart.h>

#define CLOCKWISE				0		// 顺时针
#define ANTICLOCKWISE			1		// 逆时针

/**
***********************************************************
* @brief 控制步进电机的方向和角度
* @param direction，设置步进电机旋转的方向
* @param degrees，设置步进电机旋转的角度
* @return
***********************************************************
*/
void StepmotorDirectionAngle(bool direction, float degrees);

/**
***********************************************************
* @brief 停止步进电机的运行
* @param
* @return 
***********************************************************
*/
void StepmotorStop(void);

/**
***********************************************************
* @brief 定时器4中断回调函数
* @param
* @return 
***********************************************************
*/
void StepmotorTimPeriodElapsedCallback(TIM_HandleTypeDef *htim);
#endif
