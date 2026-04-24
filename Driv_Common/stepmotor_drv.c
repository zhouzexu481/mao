#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"
#include "main.h"
#include "tim.h"

typedef struct
{
	GPIO_TypeDef *gpio;
	uint32_t pin;	
} StepmotorGpio_t;

static StepmotorGpio_t g_stepmotorGpioList[] = 
{
	{BYJ_IN1_GPIO_Port, BYJ_IN1_Pin},	// MOTOR_A
	{BYJ_IN2_GPIO_Port, BYJ_IN2_Pin},	// MOTOR_B
	{BYJ_IN3_GPIO_Port, BYJ_IN3_Pin},	// MOTOR_C
	{BYJ_IN4_GPIO_Port, BYJ_IN4_Pin},	// MOTOR_D	
}; 

typedef enum
{
	MOTOR_A = 0,
	MOTOR_B,
	MOTOR_C,
	MOTOR_D,
} StepmotorPhase;

#define MOTORPHASE_NUM_MAX	(sizeof(g_stepmotorGpioList) / sizeof(g_stepmotorGpioList[0]))

/* 定义电机运行方向枚举类型 */
typedef enum {
    MOTOR_DIRECTION_CW  = 0, // 顺时针
    MOTOR_DIRECTION_CCW = 1  // 逆时针
} MotorDirection;

typedef struct
{
	MotorDirection motorDirection;				// 方向
	float degrees;								// 角度
	volatile uint32_t uintmotorTargetCount; 	// 目标步数
	volatile uint32_t uintmotorCurrentCount; 	// 当前步数
	uint8_t phaseIndex;                         // 当前相位索引
} StepmotorState_t;

static StepmotorState_t g_stepmotorState = {MOTOR_DIRECTION_CW, 0, 0, 0, 0};

/* 顺时针和逆时针的相位序列 */
uint8_t PhaseCW[8]  = {0x08, 0x0C, 0x04, 0x06, 0x02, 0x03, 0x01, 0x09}; // 顺时针
uint8_t PhaseCCW[8] = {0x09, 0x01, 0x03, 0x02, 0x06, 0x04, 0x0C, 0x08}; // 逆时针

/* 定义步进电机每转所需的步数（步距角5.625度，减速比1/64，总步数64*64=4096步） */
/* 定义步进电机每转所需的步数（减速比1/64）*/
#define STEPS_PER_REVOLUTION 4096
#define DEGREES_PER_REVOLUTION 360.0f
#define STEPS_PER_DEGREE (STEPS_PER_REVOLUTION / DEGREES_PER_REVOLUTION) // 每度对应的步数 ≈11.3778

/**
***********************************************************
* @brief 设置电机各相状态
* @param
* @return 
***********************************************************
*/
static void StepmotorSet(uint8_t inputData)
{
//    // 设置或复位 MOTOR_A
//    HAL_GPIO_WritePin(g_stepmotorGpioList[MOTOR_A].gpio, g_stepmotorGpioList[MOTOR_A].pin, (inputData & 0x01) ? GPIO_PIN_SET : GPIO_PIN_RESET);
//    // 设置或复位 MOTOR_B
//    HAL_GPIO_WritePin(g_stepmotorGpioList[MOTOR_B].gpio, g_stepmotorGpioList[MOTOR_B].pin, (inputData & 0x02) ? GPIO_PIN_SET : GPIO_PIN_RESET);
//    // 设置或复位 MOTOR_C
//    HAL_GPIO_WritePin(g_stepmotorGpioList[MOTOR_C].gpio, g_stepmotorGpioList[MOTOR_C].pin, (inputData & 0x04) ? GPIO_PIN_SET : GPIO_PIN_RESET);
//    // 设置或复位 MOTOR_D
//    HAL_GPIO_WritePin(g_stepmotorGpioList[MOTOR_D].gpio, g_stepmotorGpioList[MOTOR_D].pin, (inputData & 0x08) ? GPIO_PIN_SET : GPIO_PIN_RESET);	
	
	g_stepmotorGpioList[MOTOR_A].gpio->BRR = g_stepmotorGpioList[MOTOR_A].pin;	// 重置 MOTOR_A
	g_stepmotorGpioList[MOTOR_B].gpio->BRR = g_stepmotorGpioList[MOTOR_B].pin;	// 重置 MOTOR_B
	g_stepmotorGpioList[MOTOR_C].gpio->BRR = g_stepmotorGpioList[MOTOR_C].pin;	// 重置 MOTOR_C
	g_stepmotorGpioList[MOTOR_D].gpio->BRR = g_stepmotorGpioList[MOTOR_D].pin;	// 重置 MOTOR_D
	
	g_stepmotorGpioList[MOTOR_A].gpio->BSRR = (inputData & 0x01) ? g_stepmotorGpioList[MOTOR_A].pin : 0;
	g_stepmotorGpioList[MOTOR_B].gpio->BSRR = (inputData & 0x02) ? g_stepmotorGpioList[MOTOR_B].pin : 0;
	g_stepmotorGpioList[MOTOR_C].gpio->BSRR = (inputData & 0x04) ? g_stepmotorGpioList[MOTOR_C].pin : 0;
	g_stepmotorGpioList[MOTOR_D].gpio->BSRR = (inputData & 0x08) ? g_stepmotorGpioList[MOTOR_D].pin : 0;
}

/**
***********************************************************
* @brief 停止步进电机的运行
* @param
* @return 
***********************************************************
*/
void StepmotorStop(void)
{
	/* GPIO设为高电平 */
	HAL_GPIO_WritePin(g_stepmotorGpioList[MOTOR_A].gpio, g_stepmotorGpioList[MOTOR_A].pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(g_stepmotorGpioList[MOTOR_B].gpio, g_stepmotorGpioList[MOTOR_B].pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(g_stepmotorGpioList[MOTOR_C].gpio, g_stepmotorGpioList[MOTOR_C].pin, GPIO_PIN_RESET);		
	HAL_GPIO_WritePin(g_stepmotorGpioList[MOTOR_D].gpio, g_stepmotorGpioList[MOTOR_D].pin, GPIO_PIN_RESET);
	
	HAL_TIM_Base_Stop_IT(&htim4); // 停止 TIM4 中断
	g_stepmotorState.uintmotorCurrentCount = 0; // 步数计数清零
	g_stepmotorState.phaseIndex = 0; // 重置相位索引	
}

/**
***********************************************************
* @brief 控制步进电机的方向和角度
* @param direction，设置步进电机旋转的方向
* @param degrees，设置步进电机旋转的角度
* @return
***********************************************************
*/
void StepmotorDirectionAngle(bool direction, float degrees)
{
    if(degrees <= 0.0f)
        return; // 无效的角度
	
    /* 计算需要的步数，四舍五入到最近的整数 */
    g_stepmotorState.uintmotorTargetCount = (uint16_t)(degrees * STEPS_PER_DEGREE + 0.5f);

    /* 设置旋转方向 */
    g_stepmotorState.motorDirection = (MotorDirection)direction;
	
	g_stepmotorState.uintmotorCurrentCount = 0;	 // 清零步数
	g_stepmotorState.phaseIndex = 0;             // 重置相位索引
	__HAL_TIM_SET_COUNTER(&htim4, 0);    // 重置计数器
	HAL_TIM_Base_Start_IT(&htim4);       // 启动 TIM4 并使能中断

}

/**
***********************************************************
* @brief 定时器4中断回调函数
* @param
* @return 
***********************************************************
*/
void StepmotorTimPeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM4) // 判断是否是 TIM4 中断
    {
		/* 步数计数 */
		g_stepmotorState.uintmotorCurrentCount++;
		
		if (g_stepmotorState.uintmotorCurrentCount <= g_stepmotorState.uintmotorTargetCount) // 判断是否达到目标步数
		{
				/* 设置当前相位 */
				StepmotorSet(g_stepmotorState.motorDirection == MOTOR_DIRECTION_CW ? PhaseCW[g_stepmotorState.phaseIndex] : PhaseCCW[g_stepmotorState.phaseIndex]);

				/* 更新相位索引 */
				g_stepmotorState.phaseIndex++;
				if (g_stepmotorState.phaseIndex >= 8) 	// 8 步序列
				{
						g_stepmotorState.phaseIndex = 0;
				}
		}

		if(g_stepmotorState.uintmotorCurrentCount >= g_stepmotorState.uintmotorTargetCount) // 达到或超过指定步数
		{
			HAL_TIM_Base_Stop_IT(&htim4); // 停止 TIM4 中断
			StepmotorStop(); // 停止电机
			g_stepmotorState.uintmotorCurrentCount = 0; // 步数计数清零
			g_stepmotorState.phaseIndex = 0; // 重置相位索引
		}
    }
}


