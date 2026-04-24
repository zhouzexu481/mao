#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "wifi_drv.h"
#include "wifi_at.h"
#include "wifi_mqtt.h"
#include "wifi_mqtt_parser.h"
#include "wifi_app.h"
#include "system_time.h"
#include "delay.h"
#include "cjson.h"
#include "actuator_drv.h"
#include "threshold_control.h"
#include "sensor_drv.h"
#include "hmi_mode.h"
#include "system_time.h"

#define   MQTT_PUB_PERIOD   5000UL    // 上传数据周期，单位ms，不需要太频繁，减少服务器的负担

// 定义WiFi工作状态的枚举类型
typedef enum
{
	CHECK_WIFI_MODULE,    // 检查WiFi模块状态
	CHECK_WIFI_CONNECT,   // 检查WiFi是否已连接
	NTP_CALIBRATION,	  // NTP时间校准
	CONNECT_MQTT_SERVER,  // 连接到MQTT服务器
	SUBSCRI_MQTT_SERVER,  // 订阅MQTT服务器
	COMM_MQTT_INIT,       // 向MQTT服务器发送初始化数据
	COMM_MQTT_SERVER,     // 发送和处理MQTT服务器数据
	SMARTCONFIG_WIFI,     // 进行WIFI接入的智能配置
	HWRESET_WIFI_MODULE,  // 硬件复位WiFi模块
	WIWI_MODULE_ERROR,    // WiFi模块错误状态
} WifiWorkState;

static WifiWorkState g_wifiWorkState = CHECK_WIFI_MODULE; // 当前工作状态
static WifiConnectState g_wifiConnectState = WIFI_CONNECT_NWK_ING;	// 当前WiFi连接状态

// 获取当前WiFi连接状态的函数
WifiConnectState GetWifiConnectState(void)
{
	return g_wifiConnectState;
}



/**
***********************************************************
* @brief WiFi网络任务函数，用于管理WiFi连接和MQTT通信的状态机
* @param
* @return 
***********************************************************
*/
void WifiNetworkTask(void)
{
	WifiCommState_t commState;                        // 当前通信状态
	static AtCommMqttCmdType g_mqttSendInitState = AT_MQTTPUB_ACTUATOR;
	static uint8_t hwresetCnt = 0;                     // 硬件复位次数
	static uint64_t lastSysTime = 0;                   // 上次发送传感器数据的时间戳
	bool wifiConfigTrigger = GetWifiConfiguration();	// 获取配网触发标志位状态

	/* 触发配网后进入配网模式 */
	if (wifiConfigTrigger && g_wifiWorkState != CHECK_WIFI_MODULE)
	{
		g_wifiWorkState = SMARTCONFIG_WIFI;	// 进入配网模式
	}

	switch (g_wifiWorkState)
	{
		case CHECK_WIFI_MODULE:
			g_wifiConnectState = WIFI_CONNECT_NWK_ING; // 设置连接状态为进行中
			commState = CheckWifiModuleWork();          // 检查WiFi模块是否正常工作
			if (commState == WIFI_COMM_OK)
			{
				g_wifiWorkState = CHECK_WIFI_CONNECT;        // 切换到检查连接状态
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				ClearRecvWifiStr();                  // 清空缓存
				g_wifiWorkState = HWRESET_WIFI_MODULE;       // 切换到硬件复位状态
			}
			break;
			
		case CHECK_WIFI_CONNECT:
			commState = CheckWifiConnect();             // 检查WiFi是否已连接

			if (commState == WIFI_COMM_OK)
			{
				// 重置MQTT相关状态
				g_mqttSendInitState = AT_MQTTPUB_ACTUATOR;
				g_wifiWorkState = CONNECT_MQTT_SERVER;        // 连接成功，切换到连接MQTT服务器状态
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				g_wifiWorkState = CHECK_WIFI_MODULE;         // 连接失败，重新检查WiFi模块
			}
			break;

		case CONNECT_MQTT_SERVER:
			commState = ConnectMqttServer();            // 尝试连接MQTT服务器

			if (commState == WIFI_COMM_OK)
			{
				g_wifiWorkState = SUBSCRI_MQTT_SERVER;           // 连接成功，切换到与MQTT通信状态
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				g_wifiWorkState = CHECK_WIFI_MODULE;          // 连接失败，重新检查WiFi模块
			}
			break;
			
		case SUBSCRI_MQTT_SERVER:
			commState = SubscribeMqttCmdTopic();		// 订阅MQTT服务器

			if (commState == WIFI_COMM_OK)
			{
				g_wifiConnectState = WIFI_CONNECT_MQTT_SUCESS; // 设置连接状态为MQTT连接成功
				g_wifiWorkState = COMM_MQTT_INIT;           // 继续与MQTT服务器通信

			}
			else if (commState == WIFI_COMM_FAIL)
			{
				g_wifiConnectState = WIFI_CONNECT_MQTT_FAIL;  // 设置连接状态为MQTT连接失败
				g_wifiWorkState = CHECK_WIFI_MODULE;          // 重新检查WiFi模块	
			}			
			break;
			
			case COMM_MQTT_INIT:
			{
				// 执行发布操作
				switch (g_mqttSendInitState)
				{
					case AT_MQTTPUB_ACTUATOR:    commState = MqttPublishDeviceData(AT_MQTTPUB_ACTUATOR); break;
					case AT_MQTTPUB_ACTUATOR_2:  commState = MqttPublishDeviceData(AT_MQTTPUB_ACTUATOR_2); break;
					case AT_MQTTPUB_THRESHOLD: commState = MqttPublishDeviceData(AT_MQTTPUB_THRESHOLD); break;
					case AT_MQTTPUB_THRESHOLD_2: commState = MqttPublishDeviceData(AT_MQTTPUB_THRESHOLD_2); break;
					default: break;
				}
				
				// 统一的成功处理
				if (commState == WIFI_COMM_OK)
				{
					switch (g_mqttSendInitState)
					{
						case AT_MQTTPUB_ACTUATOR:    g_mqttSendInitState = AT_MQTTPUB_ACTUATOR_2; break;
						case AT_MQTTPUB_ACTUATOR_2:  g_mqttSendInitState = AT_MQTTPUB_THRESHOLD; break;
						case AT_MQTTPUB_THRESHOLD: g_mqttSendInitState = AT_MQTTPUB_THRESHOLD_2; break;
						case AT_MQTTPUB_THRESHOLD_2: 
							g_mqttSendInitState = AT_MQTTPUB_RESPONSE;
							g_wifiConnectState = WIFI_CONNECT_MQTT_SUCESS;
							g_wifiWorkState = COMM_MQTT_SERVER;
							break;
						default: break;
					}
				}
				// 统一的失败处理
				else if (commState == WIFI_COMM_FAIL)
				{
					g_wifiConnectState = WIFI_CONNECT_MQTT_FAIL;
					g_wifiWorkState = CHECK_WIFI_MODULE;
					g_mqttSendInitState = AT_MQTTPUB_ACTUATOR; // 重置状态
				}
				break;
			}
			
		case COMM_MQTT_SERVER:
			MqttCmdMessageHandle();						// 处理服务器下发的指令
		
			switch (g_mqttSendInitState)
			{
				case AT_MQTTPUB_RESPONSE:
					if ((GetSysRunTime() - lastSysTime) < MQTT_PUB_PERIOD)
					{
						break;					
					}
					else 
					{
						lastSysTime = GetSysRunTime();	// 更新最后发送时间
						g_mqttSendInitState = AT_MQTTPUB_SENSOR;
					}
					
					break;
				case AT_MQTTPUB_SENSOR:
					commState = MqttPublishDeviceData(AT_MQTTPUB_SENSOR);
					if (commState == WIFI_COMM_OK)
					{
						g_mqttSendInitState = AT_MQTTPUB_SENSOR_2;
					}
					else if (commState == WIFI_COMM_FAIL)
					{
						g_wifiConnectState = WIFI_CONNECT_MQTT_FAIL;
						g_wifiWorkState = CONNECT_MQTT_SERVER;
					}
					break;
				case AT_MQTTPUB_SENSOR_2:
					commState = MqttPublishDeviceData(AT_MQTTPUB_SENSOR_2);
					if (commState == WIFI_COMM_OK)
					{
						g_mqttSendInitState = AT_MQTTPUB_ACTUATOR;
					}
					else if (commState == WIFI_COMM_FAIL)
					{
						g_wifiConnectState = WIFI_CONNECT_MQTT_FAIL;
						g_wifiWorkState = CONNECT_MQTT_SERVER;
					}					
					break;
				case AT_MQTTPUB_ACTUATOR:
					commState = MqttPublishDeviceData(AT_MQTTPUB_ACTUATOR);
					if (commState == WIFI_COMM_OK)
					{
						g_mqttSendInitState = AT_MQTTPUB_ACTUATOR_2;
					}
					else if (commState == WIFI_COMM_FAIL)
					{
						g_wifiConnectState = WIFI_CONNECT_MQTT_FAIL;
						g_wifiWorkState = CONNECT_MQTT_SERVER;
					}					
					break;
				case AT_MQTTPUB_ACTUATOR_2:
					commState = MqttPublishDeviceData(AT_MQTTPUB_ACTUATOR_2);
					if (commState == WIFI_COMM_OK)
					{
						g_mqttSendInitState = AT_MQTTPUB_THRESHOLD;
					}
					else if (commState == WIFI_COMM_FAIL)
					{
						g_wifiConnectState = WIFI_CONNECT_MQTT_FAIL;
						g_wifiWorkState = CONNECT_MQTT_SERVER;
					}					
					break;
				case AT_MQTTPUB_THRESHOLD:
					commState = MqttPublishDeviceData(AT_MQTTPUB_THRESHOLD);
					if (commState == WIFI_COMM_OK)
					{
						g_mqttSendInitState = AT_MQTTPUB_THRESHOLD_2;
					}
					else if (commState == WIFI_COMM_FAIL)
					{
						g_wifiConnectState = WIFI_CONNECT_MQTT_FAIL;
						g_wifiWorkState = CONNECT_MQTT_SERVER;
					}					
					break;
				case AT_MQTTPUB_THRESHOLD_2:
					commState = MqttPublishDeviceData(AT_MQTTPUB_THRESHOLD_2);
					if (commState == WIFI_COMM_OK)
					{
						g_mqttSendInitState = AT_MQTTPUB_RESPONSE;
					}
					else if (commState == WIFI_COMM_FAIL)
					{
						g_wifiConnectState = WIFI_CONNECT_MQTT_FAIL;
						g_wifiWorkState = CONNECT_MQTT_SERVER;
					}					
					break;
				default:
					break;
			}
			break;
			
		case SMARTCONFIG_WIFI:
			
			SetWifiConfiguration(WIFI_CONFIG_DISABLE);				 // 配网标志位清零
	
			if (GetWifiConfigMode() == WIFI_CONFIG_FIXED_STA)
			{
				g_wifiConnectState = WIFI_SMART_CONFIGING;   // 设置连接状态为WIFI配网
				commState = ConnectToFixedHotspotHandler();  // 处理固定热点配网流程
				if (commState == WIFI_COMM_OK)
				{
					g_wifiWorkState = CONNECT_MQTT_SERVER;        // 配网完成，连接MQTT服务器
				}
				else if (commState == WIFI_COMM_FAIL)
				{
					g_wifiWorkState = CHECK_WIFI_MODULE;          // 配网失败，重新检查WiFi模块
				}				
			}
			else if (GetWifiConfigMode() == WIFI_CONFIG_SMARTCONFIG)
			{
				g_wifiConnectState = WIFI_SMART_CONFIGING;   // 设置连接状态为WIFI配网
				commState = SmartConfigHandle();             // 处理智能配网流程
				if (commState == WIFI_COMM_OK)
				{
					g_wifiWorkState = CONNECT_MQTT_SERVER;        // 配网完成，连接MQTT服务器
				}
				else if (commState == WIFI_COMM_FAIL)
				{
					g_wifiWorkState = CHECK_WIFI_MODULE;          // 配网失败，重新检查WiFi模块
				}			
			}
			break;
		
		case HWRESET_WIFI_MODULE:
			if (hwresetCnt < 3)                          // 如果尚未进行硬件复位
			{			
				DelayNms(1000);                          // 延迟1000毫秒
				g_wifiWorkState = CHECK_WIFI_MODULE;     // 切换回检查WiFi模块状态
				hwresetCnt++;                             // 增加复位次数
			}
			else
			{
				printf("wifi module error!\n");           // 打印错误信息
				g_wifiWorkState = WIWI_MODULE_ERROR;      // 切换到WiFi模块错误状态
				// 如果硬件复位3次后，AT命令仍然不通，则不再执行WiFi任务的业务逻辑，直接退出，避免影响其他任务
			}
			break;
			
		default:
			break;
	}
}



