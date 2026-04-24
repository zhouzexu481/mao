#ifndef _ACTUATOR_DRV_H_
#define _ACTUATOR_DRV_H_

#include <stdint.h>

/* 定义执行器类型 */
typedef enum 
{
	ACTUATOR_FAN,						// 风扇
	ACTUATOR_LED,						// 补光灯
	ACTUATOR_WATER_PUMP,				// 水泵
	ACTUATOR_HEATING_SHEET,				// 加热片
	ACTUATOR_STEPMOTOR,				    // 步进电机
	ACTUATOR_BUZZER,					// 蜂鸣器
	ACTUATOR_COUNT
} Actuator;

/* 定义执行器状态 */
typedef enum 
{
    ACTUATOR_OFF,	// 关闭
    ACTUATOR_ON		// 开启
} ActuatorState;

/**
***********************************************************
* @brief 设置执行器的运行
* @param actuator，传入执行器类型
* @param state，传入执行器状态
* @return 
***********************************************************
*/
void SetActuatorState(Actuator actuator, ActuatorState state);

/**
***********************************************************
* @brief 获取当前执行器的状态
* @param actuator，传入执行器类型
* @return 返回执行器状态
***********************************************************
*/
ActuatorState GetActuatorState(Actuator actuator);

/**
*******************************************************************
* @function 获取全部执行器的状态
* @param 	actuatorState，传递指针
* @return   
*******************************************************************
*/
void GetActuatorStatic(ActuatorState *actuatorState); 
	
/**
***********************************************************
* @brief 将执行器的状态取反
* @param actuator，传入执行器类型
* @return 
***********************************************************
*/
void ToggleActuatorState(Actuator actuator);

/**
*******************************************************************
* @function 将执行器的状态全部设置为关闭
* @param 	
* @return   
*******************************************************************
*/
void ClearAllActuatorState(void);
#endif
