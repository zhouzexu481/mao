#ifndef _WIFI_AT_H_
#define _WIFI_AT_H_

#include <stdint.h>
#include <stdbool.h>

/* 固定热点配置 */
#define FIXED_HOTSPOT_SSID      	"STM32"
#define FIXED_HOTSPOT_PASSWORD		"123456789"

typedef struct {
    /* 要发送的AT命令 */
    char *cmd;
    /* 期望的应答数据，默认处理匹配到该字符串认为命令执行成功 */
    char *rsp;
    /* 得到应答的超时时间，达到超时时间为执行失败，单位ms*/
    uint32_t timeoutMs;
} AtCmdInfo_t;

/* 定义WiFi通信状态的枚举类型 */
typedef enum
{
	WIFI_COMM_WAIT,	// 等待应答
	WIFI_COMM_OK,	// 通信成功
	WIFI_COMM_FAIL,	// 通信失败
} WifiCommState_t;

/* 配网模式枚举 */
typedef enum 
{
    WIFI_CONFIG_SMARTCONFIG,    // 智能配网模式
    WIFI_CONFIG_FIXED_STA       // 固定热点连接模式（STA模式）
} WifiConfigMode;

/* 定义WiFi配网标志位的枚举类型 */
typedef enum {
    WIFI_CONFIG_DISABLE = 0,
    WIFI_CONFIG_ENABLE
} WifiConfigState_t;

WifiCommState_t AtCmdHandle(char *cmd, char *rsp, uint32_t timeoutMs);
	
/**
***********************************************************
* @brief 检查WiFi模块是否工作正常
* @param
* @return 
***********************************************************
*/
WifiCommState_t CheckWifiModuleWork(void);
	
/**
***********************************************************
* @brief 检查WiFi是否已连接到网络
* @param
* @return 
***********************************************************
*/
WifiCommState_t CheckWifiConnect(void);

/**
 * @brief 运行 NTP 校时流程
 */
WifiCommState_t NtpCalibration(void);

/**
***********************************************************
* @brief 设置WIFI配网标志位
* @param state, 配网标志位状态
* @return 
***********************************************************
*/
void SetWifiConfiguration(bool state);

/**
***********************************************************
* @brief 获取WIFI配网标志位状态
* @param
* @return 返回WIFI配网标志位
***********************************************************
*/
bool GetWifiConfiguration(void);
	
/**
***********************************************************
* @brief 配置为热点配网模式
* @param
* @return 
***********************************************************
*/
void StartFixedHotspot(void);

/**
***********************************************************
* @brief 配置为智能配网模式
* @param
* @return 
***********************************************************
*/
void StartSmartConfig(void);

/**
***********************************************************
* @brief 获取当前配网模式
* @param
* @return 
***********************************************************
*/
WifiConfigMode GetWifiConfigMode(void);

/**
***********************************************************
* @brief 固定热点连接处理函数
* @param
* @return 
***********************************************************
*/
WifiCommState_t ConnectToFixedHotspotHandler(void);

/**
***********************************************************
* @brief 智能配置（SmartConfig）连接处理函数
* @param
* @return 
***********************************************************
*/
WifiCommState_t SmartConfigHandle(void);
#endif
