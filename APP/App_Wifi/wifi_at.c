#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "delay.h"
#include "system_time.h"
#include "wifi_drv.h"
#include "wifi_at.h"

#define DISABLE_FEATURE_NTP			0  
#define SMART_CONFIG_RECV_SSID_TIMEOUT   30000
#define SMART_CONFIG_RECV_GOTIP_TIMEOUT  5000
#define SMART_CONFIG_DELAY_TIMEOUT       5000
#define SMART_CONFIG_ENTIRE_TIMEOUT      (SMART_CONFIG_RECV_SSID_TIMEOUT + SMART_CONFIG_RECV_GOTIP_TIMEOUT + SMART_CONFIG_DELAY_TIMEOUT + 5)
#define WIFI_CMD_COUNT 3	

/*模组初始化命令集*/
static AtCmdInfo_t g_checkModuleCmdTable[] = {
	{
        .cmd = "AT+RST\r\n",        // 软复位
        .rsp = "ready",
		.timeoutMs = 3000,
    },
	{
		.cmd = NULL,                 // 只为等待
		.rsp = "XXXXXXXXXX",
		.timeoutMs = 2000,
	},
    {
        .cmd = "ATE0\r\n",       	 // 关闭回显
        .rsp = "OK",
		.timeoutMs = 2000,
    },
	{
        .cmd = "AT+CWMODE=1\r\n",	// 设置WiFi模式为1（Station模式）
        .rsp = "OK",
		.timeoutMs = 2000,	
	},
};

typedef enum 
{
	AT_RST,					// 软复位命令
	AT_RST_DELAY,			// 复位延迟
    AT_E0,					// 关闭回显
	AT_CWMODE_1,			// 设置WiFi模式为1（Station模式）
} AtCheckModuleCmdType;

/**
***********************************************************
* @brief 检查WiFi模块是否工作正常
* @param
* @return 
***********************************************************
*/
WifiCommState_t CheckWifiModuleWork(void)
{
	WifiCommState_t commState;		// 当前通信状态
	static uint8_t retryCount = 0;	// 重试次数
	static AtCheckModuleCmdType cmdType = AT_RST;	// 当前命令类型

	switch (cmdType)
	{
		case AT_RST:
			/* 发送复位命令并检查响应 */
			commState = AtCmdHandle(g_checkModuleCmdTable[AT_RST].cmd, g_checkModuleCmdTable[AT_RST].rsp, 
								 g_checkModuleCmdTable[AT_RST].timeoutMs);
			
			if (commState == WIFI_COMM_OK)
			{
				retryCount = 0;
				cmdType = AT_RST_DELAY;	// 切换到复位延迟命令
				printf("WIFI模块复位成功\n");
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				retryCount++;
				if (retryCount == 3)	// 重试3次失败，返回通信失败
				{
					retryCount = 0;
					printf("WIFI模块复位失败\n");
					return WIFI_COMM_FAIL;
				}
			}
			break;
			
		/* 以下类似的逻辑处理不同的命令 */
		case AT_RST_DELAY:
			commState = AtCmdHandle(g_checkModuleCmdTable[AT_RST_DELAY].cmd, g_checkModuleCmdTable[AT_RST_DELAY].rsp, 
								 g_checkModuleCmdTable[AT_RST_DELAY].timeoutMs);
			
			if (commState == WIFI_COMM_OK)
			{
				cmdType = AT_E0;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				cmdType = AT_E0;
			}
			break;	
			
		case AT_E0:
			commState = AtCmdHandle(g_checkModuleCmdTable[AT_E0].cmd, g_checkModuleCmdTable[AT_E0].rsp, 
								 g_checkModuleCmdTable[AT_E0].timeoutMs);
			if (commState == WIFI_COMM_OK)
			{
				retryCount = 0;
				cmdType = AT_CWMODE_1;
				printf("WIFI模块关闭回显成功\n");
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				retryCount++;
				if (retryCount == 3)
				{
					retryCount = 0;
					printf("WIFI模块关闭回显失败\n");
					return WIFI_COMM_FAIL;
				}

			}
			break;
		case AT_CWMODE_1:
			commState = AtCmdHandle(g_checkModuleCmdTable[AT_CWMODE_1].cmd, g_checkModuleCmdTable[AT_CWMODE_1].rsp, 
								 g_checkModuleCmdTable[AT_CWMODE_1].timeoutMs);
			if (commState == WIFI_COMM_OK)
			{
				cmdType = AT_RST;
				printf("WIFI模块开启Station模式成功\n");
				return WIFI_COMM_OK;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				printf("WIFI模块开启Station模式失败\n");
				return WIFI_COMM_FAIL;
			}
			break;
	}
	return WIFI_COMM_WAIT;
}

static AtCmdInfo_t g_checkConnectCmdTable[] = {
	{
        .cmd = "AT+CWSTATE?\r\n",		// 查询当前WiFi连接状态
        .rsp = "CWSTATE:2",				// 期望的响应，表示已连接到WIFI
		.timeoutMs = 2000,				// 超时时间为2000毫秒
	},
};

// 定义WiFi连接检查命令类型枚举
typedef enum 
{
	AT_CWSTATE = 0,		// 查询WiFi状态命令
} AtcheckConnectCmdType;

/**
***********************************************************
* @brief 检查WiFi是否已连接到网络
* @param
* @return 
***********************************************************
*/
WifiCommState_t CheckWifiConnect(void)
{
    WifiCommState_t commState;        // 当前通信状态
    static uint8_t retryCount = 0;    // 重试计数
    static AtcheckConnectCmdType cmdType = AT_CWSTATE;    // 当前命令类型

    switch (cmdType)
    {
        case AT_CWSTATE:
            /* 发送查询WiFi状态的AT指令并等待响应 */
            commState = AtCmdHandle(g_checkConnectCmdTable[AT_CWSTATE].cmd, g_checkConnectCmdTable[AT_CWSTATE].rsp, 
                                 g_checkConnectCmdTable[AT_CWSTATE].timeoutMs);
            if (commState == WIFI_COMM_OK)
            {
                retryCount = 0;    // 清除重试计数
                cmdType = AT_CWSTATE;    // 重置当前命令类型
                printf("WIFI模块连接wifi成功\n");
                return WIFI_COMM_OK;    // WiFi已成功连接
            }
            else if (commState == WIFI_COMM_FAIL)
            {
                retryCount++;            // 增加重试计数
                if (retryCount >= 3)     // 达到最大重试次数
                {
                    retryCount = 0;           // 清除重试计数
                    cmdType = AT_CWSTATE;     // 重置命令类型
                    printf("WIFI模块连接wifi失败\n");
                    return WIFI_COMM_FAIL;    // 返回失败状态
                }
                return WIFI_COMM_WAIT;    // WiFi连接失败，等待重试
            }
            break;
            
        default:
            cmdType = AT_CWSTATE;  // 确保状态重置
            break;
    }
    return WIFI_COMM_WAIT;    // 等待响应
}

/* 全局变量 */
static WifiConfigMode g_wifiConfigMode = WIFI_CONFIG_SMARTCONFIG; // 默认智能配网

/**
***********************************************************
* @brief 设置配网模式
* @param
* @return 
***********************************************************
*/
static void SetWifiConfigMode(WifiConfigMode mode)
{
    g_wifiConfigMode = mode;
}

/**
***********************************************************
* @brief 获取当前配网模式
* @param
* @return 
***********************************************************
*/
WifiConfigMode GetWifiConfigMode(void)
{
    return g_wifiConfigMode;
}

static bool g_wifiConfigTrigger = false;		// 标志位，指示是否需要触发WIFI配网

/**
***********************************************************
* @brief 设置WIFI配网标志位
* @param state, 配网标志位状态
* @return 
***********************************************************
*/
void SetWifiConfiguration(bool state)
{
	g_wifiConfigTrigger = state;	// 设置标志位
}

/**
***********************************************************
* @brief 获取WIFI配网标志位状态
* @param
* @return 返回WIFI配网标志位
***********************************************************
*/
bool GetWifiConfiguration(void)
{
	return g_wifiConfigTrigger;
}

/* 固定热点配网命令表 */
static AtCmdInfo_t g_fixedStaCmdTable[] = 
{
    {
        .cmd = "AT+CWJAP=\"" FIXED_HOTSPOT_SSID "\",\"" FIXED_HOTSPOT_PASSWORD "\"\r\n",
        .rsp = "OK",
        .timeoutMs = 10000, // 连接热点需要更长时间
    }
};

/**
***********************************************************
* @brief 固定热点连接处理函数
* @param
* @return 
***********************************************************
*/
WifiCommState_t ConnectToFixedHotspotHandler(void) 
{
    static uint8_t retryCount = 0;
    WifiCommState_t commState = AtCmdHandle
	(
        g_fixedStaCmdTable[0].cmd, 
        g_fixedStaCmdTable[0].rsp,
        g_fixedStaCmdTable[0].timeoutMs
    );
    
    if (commState == WIFI_COMM_OK) 
	{
        retryCount = 0;
        printf("[固定热点] 已连接至 %s\n", FIXED_HOTSPOT_SSID);
        return WIFI_COMM_OK;
    } 
    
    if (commState == WIFI_COMM_FAIL && ++retryCount >= 3) 
	{
        retryCount = 0;
        printf("[固定热点] 连接失败（已重试3次）\n");
    }
    return commState;
}

/**
***********************************************************
* @brief 配置为热点配网模式
* @param
* @return 
***********************************************************
*/
void StartFixedHotspot(void)
{
    SetWifiConfigMode(WIFI_CONFIG_FIXED_STA);
    g_wifiConfigTrigger = true; // 触发配网流程
}

/**
***********************************************************
* @brief 配置为智能配网模式
* @param
* @return 
***********************************************************
*/
void StartSmartConfig(void)
{
    SetWifiConfigMode(WIFI_CONFIG_SMARTCONFIG);
    g_wifiConfigTrigger = true;
}

/* SmartConfig（智能配置）命令表，用于通过手机应用配置WiFi */
static AtCmdInfo_t g_smartCfgCmdTable[] = 
{
	{
		.cmd = "AT+CWSTARTSMART\r\n", 
		.rsp = "ssid",               // 因为AT+CWSTARTSMART响应有多个包，驱动使用空闲中断，第一包数据包含热点账号密码 
		.timeoutMs = SMART_CONFIG_RECV_SSID_TIMEOUT,
	},
	{
		.cmd = NULL,                 // 因为AT+CWSTARTSMART响应有多个包，驱动使用空闲中断，第三包数据包含"GOT IP",不发送具体命令，只为解析响应
		.rsp = "GOT IP",
		.timeoutMs = SMART_CONFIG_RECV_GOTIP_TIMEOUT,
	},
	{
		.cmd = NULL,                 // 接收到第三包数据包含"GOT IP",等待一会再去发送STOP命令，不然手机侧提示失败，只为等待
		.rsp = "XXXXX",
		.timeoutMs = SMART_CONFIG_DELAY_TIMEOUT,
	},
	{
        .cmd = "AT+CWSTOPSMART\r\n", // 停止智能配置模式
        .rsp = "OK",
		.timeoutMs = 60000,	
	},
};

// 定义SmartConfig命令类型枚举
typedef enum 
{
	AT_CWSTARTSMART,          // 启动智能配置命令
	AT_CWSTARTSMART_RECV,     // 等待接收SSID响应
	AT_CWSTARTSMART_DELAY,    // 延迟后发送停止命令
	AT_CWSTOPSMART,           // 停止智能配置命令
} AtSmartCfgCmdType;

/**
***********************************************************
* @brief 智能配置（SmartConfig）连接处理函数
* @param
* @return 
***********************************************************
*/
WifiCommState_t SmartConfigHandle(void)
{
	WifiCommState_t commState;                       // 当前通信状态
	static AtSmartCfgCmdType cmdType = AT_CWSTARTSMART; // 当前命令类型
	static uint8_t retryCount = 0;                   // 重试次数
	
	switch (cmdType)
	{
		case AT_CWSTARTSMART:
			/* 发送启动智能配置的AT命令并检查响应 */
			commState = AtCmdHandle(g_smartCfgCmdTable[AT_CWSTARTSMART].cmd, g_smartCfgCmdTable[AT_CWSTARTSMART].rsp, 
								 g_smartCfgCmdTable[AT_CWSTARTSMART].timeoutMs);
		
			if (commState == WIFI_COMM_OK)
			{
				RecvWifiModuleStr();	// 接收响应数据			
				cmdType = AT_CWSTARTSMART_RECV;		// 切换到等待接收SSID响应
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				cmdType = AT_CWSTARTSMART_DELAY;	// 切换到延迟状态
			}
			break;
		case AT_CWSTARTSMART_RECV:
			/* 等待接收SSID响应 */
			commState = AtCmdHandle(g_smartCfgCmdTable[AT_CWSTARTSMART_RECV].cmd, g_smartCfgCmdTable[AT_CWSTARTSMART_RECV].rsp, 
								 g_smartCfgCmdTable[AT_CWSTARTSMART_RECV].timeoutMs);
		
			if (commState == WIFI_COMM_OK)
			{
				cmdType = AT_CWSTARTSMART_DELAY;	// 切换到延迟状态
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				cmdType = AT_CWSTARTSMART_DELAY;	// 切换到延迟状态
			}
			break;
		case AT_CWSTARTSMART_DELAY:
			/* 延迟一段时间后发送停止智能配置命令 */
			commState = AtCmdHandle(g_smartCfgCmdTable[AT_CWSTARTSMART_DELAY].cmd, g_smartCfgCmdTable[AT_CWSTARTSMART_DELAY].rsp, 
								 g_smartCfgCmdTable[AT_CWSTARTSMART_DELAY].timeoutMs);
		
			if (commState == WIFI_COMM_OK)
			{
				cmdType = AT_CWSTOPSMART;		// 切换到停止智能配置命令
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				cmdType = AT_CWSTOPSMART;		// 切换到停止智能配置命令
			}
			break;
		case AT_CWSTOPSMART:
			/* 发送停止智能配置的AT命令并检查响应 */
			commState = AtCmdHandle(g_smartCfgCmdTable[AT_CWSTOPSMART].cmd, g_smartCfgCmdTable[AT_CWSTOPSMART].rsp, 
								 g_smartCfgCmdTable[AT_CWSTOPSMART].timeoutMs);
		
			if (commState == WIFI_COMM_OK)
			{
				retryCount = 0;                   // 重置重试次数
				cmdType = AT_CWSTARTSMART;        // 切换回启动智能配置命令类型
				return WIFI_COMM_OK;              // 智能配置完成
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				retryCount++;                     // 增加重试次数
				if (retryCount == 3)              // 达到最大重试次数
				{
					cmdType = AT_CWSTARTSMART;    // 切换回启动智能配置命令类型
					retryCount = 0;               // 重置重试次数
					return WIFI_COMM_FAIL;        // 返回失败状态
				}
			}
			break;
	}
	return WIFI_COMM_WAIT;	
}

#if DISABLE_FEATURE_NTP
/*NTP校准命令集*/
static AtCmdInfo_t g_NtpCalibrationCmdTable[] = {
	{
        .cmd = "AT+CIPSNTPCFG=1,8,\"ntp1.aliyun.com\"\r\n",        
//		.cmd = "AT+CIPSNTPCFG=1,8,\"ntp.ntsc.ac.cn\"\r\n",     
        .rsp = "OK",
		.timeoutMs = 3000,
    },
	{
		.cmd = NULL,                 // 只为等待
		.rsp = "XXXXX",
		.timeoutMs = 5000,
	},
	{
        .cmd = "AT+CIPSNTPTIME?\r\n",	
        .rsp = NULL,
		.timeoutMs = 3000,	
	},
};

/**
 * @brief 解析 ESP8266 返回的 NTP 时间字符串
 * @param ntpStr NTP 返回字符串，例如 "+CIPSNTPTIME:Thu Aug 08 12:34:56 2025"
 * @param outTime 输出解析后的时间结构体
 * @return true = 成功，false = 失败
 */
static bool ParseNtpTime(const char *ntpStr, RtcTime_t *outTime)
{
    if (ntpStr == NULL || outTime == NULL)
        return false;

    // 查找时间字符串起始位置
    const char *datePtr = strstr(ntpStr, "+CIPSNTPTIME:");
    if (datePtr == NULL)
        return false;

    // 月份映射表
    const char *monthStrs[] = {
        "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"
    };

    char monthStr[4] = {0};
    int day, hour, minute, second, year;

    // 按格式解析
    // 格式: +CIPSNTPTIME:Thu Aug 08 12:34:56 2025
    if (sscanf(datePtr, "+CIPSNTPTIME:%*s %3s %d %d:%d:%d %d",
               monthStr, &day, &hour, &minute, &second, &year) != 6)
    {
        return false;
    }

    // 转换月份
    int month = 0;
    for (int i = 0; i < 12; i++)
    {
        if (strcmp(monthStr, monthStrs[i]) == 0)
        {
            month = i + 1;
            break;
        }
    }
    if (month == 0) return false;

    // 填充 RtcTime_t
    outTime->year   = (uint16_t)year;
    outTime->month  = (uint8_t)month;
    outTime->day    = (uint8_t)day;
    outTime->hour   = (uint8_t)hour;
    outTime->minute = (uint8_t)minute;
    outTime->second = (uint8_t)second;

    return true;
}

/**
 * @brief 运行 NTP 校时流程
 */
WifiCommState_t NtpCalibration(void)
{
	static uint8_t step = 0;
	static uint64_t sendTime = 0;
	static bool sent = false;
	
    if (step < WIFI_CMD_COUNT - 1)
    {
        WifiCommState_t state = AtCmdHandle((char*)g_NtpCalibrationCmdTable[step].cmd,
                                            (char*)g_NtpCalibrationCmdTable[step].rsp,
                                            g_NtpCalibrationCmdTable[step].timeoutMs);
		
        if (state == WIFI_COMM_OK)
        {
            step++;
            return WIFI_COMM_WAIT;  // 继续下一步，任务未完成
        }
        else if (state == WIFI_COMM_FAIL)
        {
			if (step)
			{
				step++;
				return WIFI_COMM_WAIT;  // 继续下一步，任务未完成
			}
			else
			{
				step = 0;
			}
            return WIFI_COMM_FAIL;  // 失败，任务终止
        }
        else
        {
            return WIFI_COMM_WAIT;  // 仍在等待回应
        }
    }
    else if (step == WIFI_CMD_COUNT - 1)
    {
        if (!sent)
        {
            SendWifiModuleStr((char*)g_NtpCalibrationCmdTable[step].cmd);
			printf("发送AT指令：%s", g_NtpCalibrationCmdTable[step].cmd);
            sendTime = GetSysRunTime();
            sent = true;
            return WIFI_COMM_WAIT;
        }
        else
        {
            if ((GetSysRunTime() - sendTime) < g_NtpCalibrationCmdTable[step].timeoutMs)
            {
                char *recvStrBuf = RecvWifiModuleStr();
                if (recvStrBuf && strstr(recvStrBuf, "+CIPSNTPTIME:"))
                {
                    RtcTime_t rtcTime;
                    if (ParseNtpTime(recvStrBuf, &rtcTime))
                    {
                        SetRtcTime(&rtcTime);
                        printf("NTP 对时成功: %04d-%02d-%02d %02d:%02d:%02d\n",
                               rtcTime.year, rtcTime.month, rtcTime.day,
                               rtcTime.hour, rtcTime.minute, rtcTime.second);
                    }
                    ClearRecvWifiStr();
                    step = 0;
                    sent = false;
                    return WIFI_COMM_OK;  // 任务成功完成
                }
                return WIFI_COMM_WAIT;  // 继续等待
            }
            else
            {
                printf("NTP 对时超时\n");
                step = 0;
                sent = false;
                return WIFI_COMM_FAIL; // 超时失败
            }
        }
    }
    return WIFI_COMM_WAIT;
}
#endif
