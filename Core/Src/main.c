/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "iwdg.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "stm32f1xx_it.h"
#include "delay.h"
#include "sensor_drv.h"
#include "oled_drv.h"
#include "wifi_drv.h"
#include "co2_drv.h"
#include "actuator_drv.h"
#include "stepmotor_drv.h"
#include "co2_app.h"
#include "hmi_app.h"
#include "sensor_app.h"
#include "hmi_wifi_setup.h"
#include "threshold_control.h"
#include "automatic_app.h"
#include "wifi_app.h"
#include "wifi_mqtt_parser.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

typedef struct
{
	uint8_t run;                    // 调度标志，1：调度，0：挂起
	uint16_t timCount;              // 时间片计数值
	uint16_t timRload;              // 时间片重载值
	void (*pTaskFuncCb)(void);      // 函数指针变量，用来保存业务功能模块函数地址
} TaskComps_t;


/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define TASK_NUM_MAX (sizeof(taskComps) / sizeof(taskComps[0]))
#define DEBOUNCE_DELAY 50  // 防抖延时，单位：ms


/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static void IwdgRefresh(void);

static TaskComps_t taskComps[] =
{
	{0, 5, 5, HmiTask},
	{0, 3000, 50, WifiNetworkTask},	
	{0, 500, 500, SensorTask},
	{0, 1000, 1000, AutomaticTask},
	{0, 100, 100, JsonReportTask},	
	{0, 3000, 3000, IwdgRefresh},	
	/* 添加业务功能模块 */
};

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void CheckForKeyPress(void);

/**
***********************************************************
* @brief 任务处理函数，当任务标志位为1时， 
         将标志位清零并执行调度业务功能模块
* @param
* @return 
***********************************************************
*/
static void TaskHandler(void)
{
    for (uint8_t i = 0; i < TASK_NUM_MAX; i++)
    {
        if (taskComps[i].run)                  // 判断时间片标志
        {
            taskComps[i].run = 0;              // 标志清零
            if (taskComps[i].pTaskFuncCb == NULL)
            {
                continue;
            }
            taskComps[i].pTaskFuncCb();        // 执行调度业务功能模块
        }
    }
}

/**
***********************************************************
* @brief 在定时器中断服务函数中被间接调用，设置时间片标记， 
         需要定时器1ms产生1次中断
* @param
* @return 
***********************************************************
*/
static void TaskScheduleCb(void)
{
    for (uint8_t i = 0; i < TASK_NUM_MAX; i++)
    {
        if (taskComps[i].timCount)
        {
            taskComps[i].timCount--;
            if (taskComps[i].timCount == 0)
            {
                taskComps[i].run = 1;
                taskComps[i].timCount = taskComps[i].timRload;
            }
        }
    }
}

/**
***********************************************************
* @brief 喂狗函数
* @param
* @return 
***********************************************************
*/
static void IwdgRefresh(void)
{
	HAL_IWDG_Refresh(&hiwdg);
}

/**
***********************************************************
* @brief 驱动层初始化
* @param
* @return 
***********************************************************
*/
static void DrvInit(void)
{
	DelayInit();
	OledDrvInit();
	SensorDrvInit();
	WifiModuleDrvInit();	
}

/**
***********************************************************
* @brief 应用层初始化
* @param
* @return 
***********************************************************
*/
static void AppInit(void)
{
	TaskScheduleCbReg(TaskScheduleCb);
	ThresholdInit();
	Co2CallbackInit();
}

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_USART3_UART_Init();
  MX_IWDG_Init();
  MX_TIM4_Init();
  /* USER CODE BEGIN 2 */
	AppInit();
	DrvInit();
	CheckForKeyPress();		// 配网按键触发检测
	HAL_Delay(1000);
	printf("硬件初始化完成!\n");

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		TaskHandler();
	  
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI|RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

static void CheckForKeyPress(void)
{
    if (HAL_GPIO_ReadPin(KEY3_GPIO_Port, KEY3_Pin) == GPIO_PIN_RESET)  // 按键3按下
    {
        HAL_Delay(DEBOUNCE_DELAY);  // 防抖延时
        if (HAL_GPIO_ReadPin(KEY3_GPIO_Port, KEY3_Pin) == GPIO_PIN_RESET)  // 再次确认按键按下
        {
			SetWifiSetupMode(WIFI_FIXED_HOTSPOT);		// 设置页面
			SetHmiStatePage(HMI_STATE_WIFI_SETUP);	// 页面跳转
        }
    }
    else if (HAL_GPIO_ReadPin(KEY4_GPIO_Port, KEY4_Pin) == GPIO_PIN_RESET)  // 按键4按下
    {
        HAL_Delay(DEBOUNCE_DELAY);  // 防抖延时
        if (HAL_GPIO_ReadPin(KEY4_GPIO_Port, KEY4_Pin) == GPIO_PIN_RESET)  // 再次确认按键按下
        {
			SetWifiSetupMode(WIFI_SMART_CONFIG);		// 设置页面
			SetHmiStatePage(HMI_STATE_WIFI_SETUP);	// 页面跳转
        }
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	Co2UartRxCpltCallback(huart);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	StepmotorTimPeriodElapsedCallback(htim);
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
