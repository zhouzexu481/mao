#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "stm32f1xx_hal.h" 
#include "delay.h"

#define MAX_BUF_SIZE           512
static uint8_t  g_recvDataBuf[MAX_BUF_SIZE];
static uint8_t  g_appDataBuf[MAX_BUF_SIZE];

typedef struct
{
	USART_TypeDef *uartNo;
	GPIO_TypeDef *gpio;
	uint32_t txPin;
	uint32_t rxPin;
	IRQn_Type irq;
} UartHwInfo_t;

static UartHwInfo_t s_uart2HwInfo = {USART2, GPIOA, GPIO_PIN_2, GPIO_PIN_3, USART2_IRQn};

static UART_HandleTypeDef g_uart2Handle;

static void WifiGpioInit(void)
{
	GPIO_InitTypeDef  gpioInitStruct;
	__HAL_RCC_GPIOA_CLK_ENABLE();

	/* 配置Tx引脚为复用功能  */
	gpioInitStruct.Pin = s_uart2HwInfo.txPin;
	gpioInitStruct.Mode = GPIO_MODE_AF_PP;
	gpioInitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
	HAL_GPIO_Init(s_uart2HwInfo.gpio, &gpioInitStruct);

	/* 配置Rx引脚为复用功能 */
	gpioInitStruct.Pin = s_uart2HwInfo.rxPin;
	gpioInitStruct.Mode = GPIO_MODE_AF_INPUT;
	gpioInitStruct.Pull = GPIO_PULLUP; 
	HAL_GPIO_Init(s_uart2HwInfo.gpio, &gpioInitStruct); 
}

static void WifiUartInit(uint32_t baudRate)
{
	 __USART2_CLK_ENABLE();
	 
	g_uart2Handle.Instance = s_uart2HwInfo.uartNo;
	g_uart2Handle.Init.BaudRate = baudRate;
	g_uart2Handle.Init.WordLength = UART_WORDLENGTH_8B;
	g_uart2Handle.Init.StopBits = UART_STOPBITS_1;
	g_uart2Handle.Init.Parity = UART_PARITY_NONE;
	g_uart2Handle.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	g_uart2Handle.Init.Mode = UART_MODE_TX_RX;
	
	HAL_UART_Init(&g_uart2Handle);
	
	__HAL_UART_ENABLE_IT(&g_uart2Handle, UART_IT_IDLE);
	
	HAL_NVIC_SetPriority(s_uart2HwInfo.irq, 0, 0);	      // 抢占优先级0，子优先级0
	HAL_NVIC_EnableIRQ(s_uart2HwInfo.irq);		          // 使能USART2中断通道
}

static DMA_HandleTypeDef s_dmaUart2Handle;  // 必须是全局的，因为在HAL_LINKDMA时会将它的地址保存给g_adcHandle

static void WifiDmaInit(void)
{
    __HAL_RCC_DMA1_CLK_ENABLE();
    
    s_dmaUart2Handle.Instance = DMA1_Channel6;
    s_dmaUart2Handle.Init.Direction = DMA_PERIPH_TO_MEMORY;
    s_dmaUart2Handle.Init.PeriphInc = DMA_PINC_DISABLE;
    s_dmaUart2Handle.Init.MemInc = DMA_MINC_ENABLE;
    s_dmaUart2Handle.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    s_dmaUart2Handle.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    s_dmaUart2Handle.Init.Mode = DMA_NORMAL;
    s_dmaUart2Handle.Init.Priority = DMA_PRIORITY_HIGH;
    HAL_DMA_Init(&s_dmaUart2Handle);
    
	/* 将 DMA 句柄关联到 UART 接收 */
    __HAL_LINKDMA(&g_uart2Handle, hdmarx, s_dmaUart2Handle);
	HAL_UART_Receive_DMA(&g_uart2Handle, g_recvDataBuf, MAX_BUF_SIZE);
}

/**
 * @brief 初始化 WiFi 模块驱动
 */
void WifiModuleDrvInit(void)
{
    WifiGpioInit();
    WifiUartInit(115200);
    WifiDmaInit();
}

/**
 * @brief 获取接收到的 WiFi 模块字符串
 * @return 接收到的字符串指针
 */
char *RecvWifiModuleStr(void)
{
    return (char *)g_appDataBuf;
}

/**
 * @brief 清除接收缓冲区
 */
void ClearRecvWifiStr(void)
{
    memset(g_appDataBuf, 0, MAX_BUF_SIZE);
}

/**
 * @brief 发送字符串到 WiFi 模块
 * @param sendStr 要发送的字符串
 */
void SendWifiModuleStr(const char *sendStr)
{
    HAL_StatusTypeDef status = HAL_UART_Transmit(&g_uart2Handle, (uint8_t *)sendStr, strlen(sendStr), 1000);
    
    if (status != HAL_OK) {
        printf("UART发送失败，状态码: %d\n", status);
    }
}
// 全局变量记录有效数据长度
static volatile uint16_t g_validDataLen = 0;
static volatile uint16_t g_appDataLen = 0;

/**
 * @brief USART2 中断服务程序
 */
void USART2_IRQHandler(void)
{
    // 检查是否为空闲中断
    if (__HAL_UART_GET_FLAG(&g_uart2Handle, UART_FLAG_IDLE))
    {
        __HAL_UART_CLEAR_IDLEFLAG(&g_uart2Handle);
        HAL_UART_DMAStop(&g_uart2Handle);
        
        // 计算本次接收的数据长度
        uint16_t newDataLen = MAX_BUF_SIZE - __HAL_DMA_GET_COUNTER(g_uart2Handle.hdmarx);
        
        if (newDataLen > 0 && newDataLen < MAX_BUF_SIZE)
        {
            memcpy(g_appDataBuf, g_recvDataBuf, newDataLen);
            g_appDataBuf[newDataLen] = '\0';
            g_appDataLen = newDataLen;

//            // 限制打印长度，避免阻塞
//            if (newDataLen > 0 && newDataLen <= 256) {
//                // 只打印合理长度的数据
//                printf("%.*s", newDataLen, g_recvDataBuf);
//            }
        }

        // 重新启动 DMA 接收
        HAL_UART_Receive_DMA(&g_uart2Handle, g_recvDataBuf, MAX_BUF_SIZE);
    }
    
    HAL_UART_IRQHandler(&g_uart2Handle);
}
