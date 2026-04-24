#include <stdio.h>
#include <string.h>
#include "wifi_at.h"
#include "wifi_mqtt.h"
#include "actuator_drv.h"
#include "threshold_control.h"
#include "sensor_drv.h"
#include "hmi_mode.h"
#include "delay.h"

static SensorData_t g_sensorData;
static ActuatorState g_actuatorState[ACTUATOR_COUNT];
static ThresholdData_t g_thresholdConfig;

/* MQTT连接命令表 */
static AtCmdInfo_t g_connectMqttCmdTable[] = {
	{
        .cmd = "AT+MQTTUSERCFG=0,1,\"%s\",\"%s\",\"%s\",0,0,\"\"\r\n",
        .rsp = "OK",
		.timeoutMs = 2000,	
	},
	{
		.cmd = "AT+MQTTCONN=0,\"%s\",1883,1\r\n",
		.rsp = "OK",
		.timeoutMs = 5000,
	},
};

/* 定义MQTT连接命令类型枚举 */
typedef enum 
{
	AT_MQTTUSERCFG = 0,		// 配置MQTT用户信息命令
	AT_MQTTCONN,			// 连接MQTT服务器命令
} AtConnectMqttCmdType;

/**
***********************************************************
* @brief 连接到MQTT服务器的函数
* @param
* @return 
***********************************************************
*/
WifiCommState_t ConnectMqttServer(void)
{
	WifiCommState_t commState;		// 当前通信状态
	static uint8_t retryCount = 0;	// 重试次数
	static AtConnectMqttCmdType cmdType = AT_MQTTUSERCFG;	// 当前命令类型
	static char cmdStrBuf[256] = {0};		// 命令字符串缓冲区

	switch (cmdType)
	{
		case AT_MQTTUSERCFG:
			/* 格式化MQTT用户配置命令，填充客户端ID、用户名和密码 */
			sprintf(cmdStrBuf, g_connectMqttCmdTable[AT_MQTTUSERCFG].cmd, MQTT_CLIENT_ID, MQTT_USER_NAME, MQTT_PWD);

			/* 发送配置命令并检查响应*/
			commState = AtCmdHandle(cmdStrBuf, g_connectMqttCmdTable[AT_MQTTUSERCFG].rsp, 
								 g_connectMqttCmdTable[AT_MQTTUSERCFG].timeoutMs);
			if (commState == WIFI_COMM_OK)
			{
				cmdType = AT_MQTTCONN;	// 切换到连接MQTT服务器命令
				printf("MQTT服务器接收用户信息命令成功\n");
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				printf("MQTT服务器接收用户信息命令失败\n");
				return WIFI_COMM_FAIL;	// 配置失败，返回失败状态
			}
			break;		
		case AT_MQTTCONN:
			/* 格式化连接MQTT服务器命令，填充MQTT URL */
			sprintf(cmdStrBuf, g_connectMqttCmdTable[AT_MQTTCONN].cmd, MQTT_URL);
			/* 发送连接命令并检查响应 */
			commState = AtCmdHandle(cmdStrBuf, g_connectMqttCmdTable[AT_MQTTCONN].rsp, 
								 g_connectMqttCmdTable[AT_MQTTCONN].timeoutMs);
			if (commState == WIFI_COMM_OK)
			{
				retryCount = 0;          // 重置重试次数
				cmdType = AT_MQTTUSERCFG; // 切换回配置命令类型
				printf("MQTT服务器接收地址及端口命令成功\n");
				return WIFI_COMM_OK;     // 连接成功
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				retryCount++;            // 增加重试次数
				if (retryCount == 3)     // 达到最大重试次数
				{
					cmdType = AT_MQTTUSERCFG; // 切换回配置命令类型
					retryCount = 0;           // 重置重试次数
					printf("MQTT服务器接收地址及端口命令失败\n");
					return WIFI_COMM_FAIL;    // 返回失败状态
				}
			}
			break;
		default:
			break;
	}
	return WIFI_COMM_WAIT;
}



static AtCmdInfo_t g_mqttSubCmdCmdTable[] = {
	{
        .cmd = "AT+MQTTSUB=0,\"%s\",1\r\n", // 订阅主题，QoS 设置为 1（至少一次）
        .rsp = "OK",
		.timeoutMs = 5000,
	},
};

/* 定义MQTT连接命令类型枚举 */
typedef enum 
{
	AT_MQTTSET = 0,		// 订阅MQTT报文
} AtSubscribeMqttCmdType;


/**
***********************************************************
* @brief 订阅主题的函数
* @param
* @return 
***********************************************************
*/
WifiCommState_t SubscribeMqttCmdTopic(void)
{
	WifiCommState_t commState;		// 当前通信状态
	static uint8_t retryCount = 0;	// 重试次数
	static AtSubscribeMqttCmdType cmdType = AT_MQTTSET;	// 当前命令类型
	static char cmdStrBuf[256] = {0};		// 命令字符串缓冲区

	switch (cmdType)
	{
		case AT_MQTTSET:
			/* 格式化订阅命令 */
			sprintf(cmdStrBuf, g_mqttSubCmdCmdTable[0].cmd, MQTT_SUB_CMD_TOPIC_SET);
			/* 发送订阅命令并检查响应 */
			commState = AtCmdHandle(cmdStrBuf, g_mqttSubCmdCmdTable[0].rsp, 
									g_mqttSubCmdCmdTable[0].timeoutMs);
			if (commState == WIFI_COMM_OK)
			{
				printf("MQTT服务器接收报文订阅命令成功\n");
				return WIFI_COMM_OK;     // 连接成功
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				retryCount++;            // 增加重试次数
				if (retryCount == 3)     // 达到最大重试次数
				{
					retryCount = 0;           // 重置重试次数
					printf("MQTT服务器接收报文订阅命令失败\n");
					return WIFI_COMM_FAIL;    // 返回失败状态
				}
			}
			break;		
			
		default:
			break;
	}
	return WIFI_COMM_WAIT;
}


// MQTT发布命令表
AtCmdInfo_t g_commMqttCmdTable[] = {
	{
        .cmd = "AT+MQTTPUB=0,\"%s\",\""
               "{\\\"id\\\":\\\"123\\\"\\,"
               "\\\"params\\\":{"
               "\\\"temp\\\":{\\\"value\\\":%d\\}\\,"
               "\\\"humi\\\":{\\\"value\\\":%d\\}\\,"
               "\\\"co2\\\":{\\\"value\\\":%d\\}"
               "}}\",0,0\r\n",
        /* 特别注意：转义字符\的数量

		   发送的AT命令：
		   AT+MQTTPUB=0,"/sys/k0tp7kBek08/board1/thing/event/property/post","{\"params\": {\"temp\": 10.5}}",0,0\r\n
		*/
		.rsp = "OK",
		.timeoutMs = 5000,	
	},
	{
        .cmd = "AT+MQTTPUB=0,\"%s\",\""
               "{\\\"id\\\":\\\"123\\\"\\,"
               "\\\"params\\\":{"
               "\\\"soilTemp\\\":{\\\"value\\\":%d\\}\\,"
		       "\\\"soilHumi\\\":{\\\"value\\\":%d\\}\\,"
               "\\\"light\\\":{\\\"value\\\":%d\\}"
               "}}\",0,0\r\n",
        /* 特别注意：转义字符\的数量

		   发送的AT命令：
		   AT+MQTTPUB=0,"/sys/k0tp7kBek08/board1/thing/event/property/post","{\"params\": {\"temp\": 10.5}}",0,0\r\n
		*/
		.rsp = "OK",
		.timeoutMs = 5000,	
	},
	{
		.cmd = "AT+MQTTPUB=0,\"%s\",\""
			   "{\\\"id\\\":\\\"123\\\"\\,"
			   "\\\"params\\\":{"
			   "\\\"mode\\\":{\\\"value\\\":%d\\}\\,"
			   "\\\"fan\\\":{\\\"value\\\":%s\\}\\,"
			   "\\\"led\\\":{\\\"value\\\":%s\\}\\,"
			   "\\\"buzzer\\\":{\\\"value\\\":%s\\}"
				"}}\",0,0\r\n",
		.rsp = "OK",
		.timeoutMs = 5000,	
	},
	{
		.cmd = "AT+MQTTPUB=0,\"%s\",\""
			   "{\\\"id\\\":\\\"123\\\"\\,"
			   "\\\"params\\\":{"
			   "\\\"waterPump\\\":{\\\"value\\\":%s\\}\\,"
			   "\\\"heatingSheet\\\":{\\\"value\\\":%s\\}\\,"
			   "\\\"stepmotor\\\":{\\\"value\\\":%s\\}\\}"
				"}}\",0,0\r\n",
		.rsp = "OK",
		.timeoutMs = 5000,	
	},
	{
		.cmd = "AT+MQTTPUB=0,\"%s\",\""
			   "{\\\"id\\\":\\\"123\\\"\\,"
			   "\\\"params\\\":{"
			   "\\\"tempUpTh\\\":{\\\"value\\\":%d\\}\\,"
			   "\\\"tempDownTh\\\":{\\\"value\\\":%d\\}\\,"
			   "\\\"humiUpTh\\\":{\\\"value\\\":%d\\}"
				"}}\",0,0\r\n",
		.rsp = "OK",
		.timeoutMs = 5000,	
	},
	{
		.cmd = "AT+MQTTPUB=0,\"%s\",\""
			   "{\\\"id\\\":\\\"123\\\"\\,"
			   "\\\"params\\\":{"
			   "\\\"soilHumiDownTh\\\":{\\\"value\\\":%d\\}\\,"
			   "\\\"lightUpTh\\\":{\\\"value\\\":%d\\}\\,"
			   "\\\"lightDownTh\\\":{\\\"value\\\":%d\\}\\,"
			   "\\\"co2UpTh\\\":{\\\"value\\\":%d\\}"
				"}}\",0,0\r\n",
		.rsp = "OK",
		.timeoutMs = 5000,	
	},
	{
				
		.cmd = "AT+MQTTPUB=0,\"%s\",\"{\\\"id\\\":\\\"%s\\\"\\,\\\"code\\\":200\\,\\\"msg\\\":\\\"success\\\"}\",0,0\r\n",
		.rsp = "OK",
		.timeoutMs = 5000,	
	}	
};



/**
***********************************************************
* @brief 上报设备数据
* @param cmdType, 发布命令类型
* @return 
***********************************************************
*/
WifiCommState_t MqttPublishDeviceData(AtCommMqttCmdType cmdType)
{
	static WifiCommState_t commState[AT_MQTTPUB_COUNT - 1] = {WIFI_COMM_OK};  		// 当前通信状态
	static uint8_t retryCount[AT_MQTTPUB_COUNT - 1] = {0};                     		// 重试次数
	static char cmdStrBuf[AT_MQTTPUB_COUNT - 1][256] = {0};                       // 命令字符串缓冲区

    // 使用 cmdType 作为索引
    uint8_t index = (uint8_t)cmdType;
    
    // 检查索引有效性
    if (index >= AT_MQTTPUB_COUNT - 1) 
	{
        return WIFI_COMM_FAIL;
    }	
	
	switch (cmdType)
	{
		case AT_MQTTPUB_SENSOR:

			GetSensorData(&g_sensorData);			// 获取传感器数据

			/* 格式化发布命令，填充主题和传感器数据 */
			sprintf(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_SENSOR].cmd, MQTT_SUB_CMD_TOPIC_POST, 
					g_sensorData.temp, g_sensorData.humi,g_sensorData.co2);

			/* 发送发布命令并检查响应 */
			commState[index] = AtCmdHandle(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_SENSOR].rsp, 
								 g_commMqttCmdTable[AT_MQTTPUB_SENSOR].timeoutMs);
			if (commState[index] == WIFI_COMM_OK)
			{
				retryCount[index] = 0;    // 重置重试次数
				return WIFI_COMM_OK; // 发布成功
			}
			else if (commState[index] == WIFI_COMM_FAIL)
			{
				retryCount[index]++;      // 增加重试次数
				if (retryCount[index] >= 3) // 达到最大重试次数
				{
					retryCount[index] = 0;              // 重置重试次数
					commState[index] = WIFI_COMM_FAIL;
					return commState[index];       // 返回失败状态
				}
			}
			break;	
			
		case AT_MQTTPUB_SENSOR_2:	

			GetSensorData(&g_sensorData);			// 获取传感器数据

			/* 格式化发布命令，填充主题和传感器数据 */
			sprintf(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_SENSOR_2].cmd, MQTT_SUB_CMD_TOPIC_POST, 
					g_sensorData.soilTemp, g_sensorData.soilHumi, 
					g_sensorData.light);			

			/* 发送发布命令并检查响应 */
			commState[index] = AtCmdHandle(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_SENSOR_2].rsp, 
								 g_commMqttCmdTable[AT_MQTTPUB_SENSOR_2].timeoutMs);
			if (commState[index] == WIFI_COMM_OK)
			{
				retryCount[index] = 0;    // 重置重试次数
				return WIFI_COMM_OK; // 发布成功
			}
			else if (commState[index] == WIFI_COMM_FAIL)
			{
				retryCount[index]++;      // 增加重试次数
				if (retryCount[index] >= 3) // 达到最大重试次数
				{
					retryCount[index] = 0;              // 重置重试次数
					commState[index] = WIFI_COMM_FAIL;
					return commState[index];       // 返回失败状态
				}
			}			
			break;	
			
		case AT_MQTTPUB_ACTUATOR:	
		{
			/* 获取数据 */
			GetActuatorStatic(g_actuatorState);		// 获取执行器状态
			
			const char *fanStateStr = g_actuatorState[ACTUATOR_FAN] ? "true" : "false";
			const char *ledStateStr = g_actuatorState[ACTUATOR_LED] ? "true" : "false";
			const char *buzzerStateStr = g_actuatorState[ACTUATOR_BUZZER] ? "true" : "false";
			
			/* 格式化发布命令，填充主题和数据 */
			sprintf(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_ACTUATOR].cmd, MQTT_SUB_CMD_TOPIC_POST, 
					GetSystemMode(), 
					fanStateStr, ledStateStr, buzzerStateStr);
			
			/* 发送发布命令并检查响应 */
			commState[index] = AtCmdHandle(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_ACTUATOR].rsp, 
								 g_commMqttCmdTable[AT_MQTTPUB_ACTUATOR].timeoutMs);
			
			if (commState[index] == WIFI_COMM_OK)
			{
				retryCount[index] = 0;    // 重置重试次数
				return WIFI_COMM_OK; // 发布成功
			}
			else if (commState[index] == WIFI_COMM_FAIL)
			{
				retryCount[index]++;      // 增加重试次数
				if (retryCount[index] >= 3) // 达到最大重试次数
				{
					retryCount[index] = 0;              // 重置重试次数
					commState[index] = WIFI_COMM_FAIL;
					return commState[index];       // 返回失败状态
				}
			}			
			break;
		}
		case AT_MQTTPUB_ACTUATOR_2:		
		{
			/* 获取数据 */
			GetActuatorStatic(g_actuatorState);		// 获取执行器状态
			
			const char *waterPumpStr = g_actuatorState[ACTUATOR_WATER_PUMP] ? "true" : "false";
			const char *heatingSheetStateStr = g_actuatorState[ACTUATOR_HEATING_SHEET] ? "true" : "false";
			const char *stepmotorStateStr = g_actuatorState[ACTUATOR_STEPMOTOR] ? "true" : "false";
			
			/* 格式化发布命令，填充主题和数据 */
			sprintf(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_ACTUATOR_2].cmd, MQTT_SUB_CMD_TOPIC_POST, 
					waterPumpStr, heatingSheetStateStr,
					stepmotorStateStr);
			
			/* 发送发布命令并检查响应 */
			commState[index] = AtCmdHandle(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_ACTUATOR_2].rsp, 
								 g_commMqttCmdTable[AT_MQTTPUB_ACTUATOR_2].timeoutMs);
			
			if (commState[index] == WIFI_COMM_OK)
			{
				retryCount[index] = 0;    // 重置重试次数
				return WIFI_COMM_OK; // 发布成功
			}
			else if (commState[index] == WIFI_COMM_FAIL)
			{
				retryCount[index]++;      // 增加重试次数
				if (retryCount[index] >= 3) // 达到最大重试次数
				{
					retryCount[index] = 0;              // 重置重试次数
					commState[index] = WIFI_COMM_FAIL;
					return commState[index];       // 返回失败状态
				}
			}		
			break;
		}
		case AT_MQTTPUB_THRESHOLD:	
			/* 获取数据 */
			GetThreshold(&g_thresholdConfig);		// 获取系统阈值

			/* 格式化发布命令，填充主题和数据 */
			sprintf(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_THRESHOLD].cmd, MQTT_SUB_CMD_TOPIC_POST, 
					g_thresholdConfig.tempUpThreshold, g_thresholdConfig.tempDownThreshold,
					g_thresholdConfig.humiUpThreshold);	
			
			/* 发送发布命令并检查响应 */
			commState[index] = AtCmdHandle(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_THRESHOLD].rsp, 
								 g_commMqttCmdTable[AT_MQTTPUB_THRESHOLD].timeoutMs);
			
			if (commState[index] == WIFI_COMM_OK)
			{
				retryCount[index] = 0;    // 重置重试次数
				return WIFI_COMM_OK; // 发布成功
			}
			else if (commState[index] == WIFI_COMM_FAIL)
			{
				retryCount[index]++;      // 增加重试次数
				if (retryCount[index] >= 3) // 达到最大重试次数
				{
					retryCount[index] = 0;              // 重置重试次数
					commState[index] = WIFI_COMM_FAIL;
					return commState[index];       // 返回失败状态
				}
			}			
			break;
		
		case AT_MQTTPUB_THRESHOLD_2:	
			/* 获取数据 */
			GetThreshold(&g_thresholdConfig);		// 获取系统阈值

			/* 格式化发布命令，填充主题和数据 */
			sprintf(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_THRESHOLD_2].cmd, MQTT_SUB_CMD_TOPIC_POST, 
					g_thresholdConfig.soilHumiDownThreshold, g_thresholdConfig.lightUpThreshold,
					g_thresholdConfig.lightDownThreshold, g_thresholdConfig.co2UpThreshold);	
			
			/* 发送发布命令并检查响应 */
			commState[index] = AtCmdHandle(cmdStrBuf[index], g_commMqttCmdTable[AT_MQTTPUB_THRESHOLD_2].rsp, 
								 g_commMqttCmdTable[AT_MQTTPUB_THRESHOLD_2].timeoutMs);
			
			if (commState[index] == WIFI_COMM_OK)
			{
				retryCount[index] = 0;    // 重置重试次数
				return WIFI_COMM_OK; // 发布成功
			}
			else if (commState[index] == WIFI_COMM_FAIL)
			{
				retryCount[index]++;      // 增加重试次数
				if (retryCount[index] >= 3) // 达到最大重试次数
				{
					retryCount[index] = 0;              // 重置重试次数
					commState[index] = WIFI_COMM_FAIL;
					return commState[index];       // 返回失败状态
				}
			}			
			break;
		
		default:
			break;
	}
	return WIFI_COMM_WAIT;
}

