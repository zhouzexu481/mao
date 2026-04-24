#include <stdint.h>
#include <stdio.h>
#include "actuator_drv.h"
#include "buzzer_drv.h"
#include "relay_drv.h"
#include "stepmotor_drv.h"
#include "led_drv.h"

/* 存储每个执行器的当前状态 */
static ActuatorState g_actuatorState[ACTUATOR_COUNT] = {ACTUATOR_OFF};

/* 执行器硬件操作函数类型 */
typedef void (*ActuatorControlFunc)(ActuatorState state);

/* 硬件映射表 */
typedef struct 
{
    ActuatorControlFunc controlFunc; // 控制函数指针
} ActuatorHardwareMap;

/* 硬件操作函数声明 */
static void ControlFan(ActuatorState state);
static void ControlLed(ActuatorState state);
static void ControlWaterPump(ActuatorState state);
static void ControlHeatingSheet(ActuatorState state);
static void ControlStepmotor(ActuatorState state);
static void ControlBuzzer(ActuatorState state);

/* 硬件映射表 */
static const ActuatorHardwareMap g_actuatorMap[] = 
{
    [ACTUATOR_FAN]        	  = { .controlFunc = ControlFan },
    [ACTUATOR_LED]        	  = { .controlFunc = ControlLed },	
    [ACTUATOR_WATER_PUMP]     = { .controlFunc = ControlWaterPump },
    [ACTUATOR_HEATING_SHEET]  = { .controlFunc = ControlHeatingSheet },
    [ACTUATOR_STEPMOTOR]      = { .controlFunc = ControlStepmotor },	
    [ACTUATOR_BUZZER]         = { .controlFunc = ControlBuzzer },
};

/**
*******************************************************************
* @function 设置执行器的运行状态
* @param 	actuatorNo，执行器标号
* @param 	state，执行器新的状态
* @return   
*******************************************************************
*/
void SetActuatorState(Actuator actuatorNo, ActuatorState state) 
{
    if (actuatorNo >= ACTUATOR_COUNT) 
	{
        return; // 参数校验
    }

    /* 状态未改变时直接返回 */
    if (g_actuatorState[actuatorNo] == state) 
	{
        return;
    }

    /* 更新状态 */
    g_actuatorState[actuatorNo] = state;

    /* 调用对应的硬件控制函数 */
    if (g_actuatorMap[actuatorNo].controlFunc) 
	{
        g_actuatorMap[actuatorNo].controlFunc(state);
    }
}

/**
*******************************************************************
* @function 获取当前执行器的状态
* @param 	actuatorNo，执行器标号
* @return   
*******************************************************************
*/
ActuatorState GetActuatorState(Actuator actuatorNo) 
{
    if (actuatorNo < ACTUATOR_COUNT) 
	{
        return g_actuatorState[actuatorNo];
    }
    return ACTUATOR_OFF;
}

/**
*******************************************************************
* @function 获取全部执行器的状态
* @param 	actuatorState，传递指针
* @return   
*******************************************************************
*/
void GetActuatorStatic(ActuatorState *actuatorState) 
{
    if (actuatorState == NULL) 
    {
        return;
    }
	
	for (uint8_t i = 0; i < ACTUATOR_COUNT; i++)
	{
		actuatorState[i] = g_actuatorState[i];
	}
}

/**
*******************************************************************
* @function 将执行器的状态取反
* @param 	actuatorNo，执行器标号
* @return   
*******************************************************************
*/
void ToggleActuatorState(Actuator actuatorNo) 
{
    if (actuatorNo < ACTUATOR_COUNT) 
	{
        // 获取当前状态并反转
        ActuatorState currentState = g_actuatorState[actuatorNo];
        ActuatorState newState = (currentState == ACTUATOR_ON) ? ACTUATOR_OFF : ACTUATOR_ON;

        // 设置新的状态
        SetActuatorState(actuatorNo, newState);
    }
}

/**
*******************************************************************
* @function 将执行器的状态全部设置为关闭
* @param 	
* @return   
*******************************************************************
*/
void ClearAllActuatorState(void) 
{
	for (int i = 0; i < ACTUATOR_COUNT; i++)
    {
        SetActuatorState((Actuator)i, ACTUATOR_OFF);
    }
}

/* 以下为具体执行器的硬件控制函数 */
static void ControlFan(ActuatorState state)
{
    if (state == ACTUATOR_ON) 
	{
        TurnOnRelay(FAN);
    } 
	else 
	{
        TurnOffRelay(FAN);
    }
}

static void ControlLed(ActuatorState state)
{
    if (state == ACTUATOR_ON) 
	{
        TurnOnLed(0);
    } 
	else 
	{
        TurnOffLed(0);
    }
}

static void ControlWaterPump(ActuatorState state)
{
    if (state == ACTUATOR_ON) 
	{
        TurnOnRelay(WATER_PUMP);
    } 
	else 
	{
        TurnOffRelay(WATER_PUMP);
    }
}

static void ControlHeatingSheet(ActuatorState state)
{
    if (state == ACTUATOR_ON) 
	{
        TurnOnRelay(HEATING_SHEET);
    } 
	else 
	{
        TurnOffRelay(HEATING_SHEET);
    }
}

static void ControlStepmotor(ActuatorState state)
{
    if (state == ACTUATOR_ON) 
	{
        StepmotorDirectionAngle(0, 360);
    } 
	else 
	{
        StepmotorDirectionAngle(1, 360);
    }
}


static void ControlBuzzer(ActuatorState state)
{
    if (state == ACTUATOR_ON) 
	{
        TurnOnBuzzer();
    }
	else 
	{
        TurnOffBuzzer();
    }
}

