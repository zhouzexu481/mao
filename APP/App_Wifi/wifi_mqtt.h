#ifndef _WIFI_MQTT_H_
#define _WIFI_MQTT_H_

#include "wifi_at.h"

/* 
	MQTT客户端相关常量定义 
	字符串中的\\，第一个\用于编译器转义，第二个\用于AT指令，以确保正确传输反斜杠
*/
#define MQTT_CLIENT_ID 				"G1"
#define MQTT_USER_NAME				"qwe0R1B2B1"
#define MQTT_PWD					"version=2018-10-31&res=products%2Fqwe0R1B2B1%2Fdevices%2FG1&et=1798732800&method=md5&sign=kG%2Bdys3cQwasZ%2BO8P3MO7g%3D%3D"
#define MQTT_URL					"mqtts.heclouds.com"
#define MQTT_SUB_CMD_TOPIC_SET		"$sys/qwe0R1B2B1/G1/thing/property/set"	    	// 订阅Topic
#define MQTT_SUB_CMD_TOPIC_POST 	"$sys/qwe0R1B2B1/G1/thing/property/post"		// 发布Topic
#define MQTT_SUB_CMD_TOPIC_REPLY	"$sys/qwe0R1B2B1/G1/thing/property/set_reply"	// 响应Topic

// 定义MQTT发布命令类型枚举
typedef enum 
{
	AT_MQTTPUB_SENSOR = 0,		// 传感器数据发布命令
	AT_MQTTPUB_SENSOR_2,		// 传感器数据发布命令2
	AT_MQTTPUB_ACTUATOR, 	    // 执行器发布命令
	AT_MQTTPUB_ACTUATOR_2, 	    // 执行器发布命令
	AT_MQTTPUB_THRESHOLD, 		// 阈值发布命令1	
	AT_MQTTPUB_THRESHOLD_2, 	// 阈值发布命令2	
	AT_MQTTPUB_RESPONSE, 	    // 响应服务器
	AT_MQTTPUB_COUNT			// 发布命令总数
} AtCommMqttCmdType;

// MQTT发布命令表
extern AtCmdInfo_t g_commMqttCmdTable[];
// 定义一个函数指针类型
typedef WifiCommState_t (*RetryFunc_t)(void);

/**
***********************************************************
* @brief 连接到MQTT服务器的函数
* @param
* @return 
***********************************************************
*/
WifiCommState_t ConnectMqttServer(void);

/**
***********************************************************
* @brief 订阅主题的函数
* @param
* @return 
***********************************************************
*/
WifiCommState_t SubscribeMqttCmdTopic(void);

/**
***********************************************************
* @brief 上报设备数据
* @param cmdType, 发布命令类型
* @return 
***********************************************************
*/
WifiCommState_t MqttPublishDeviceData(AtCommMqttCmdType cmdType);

#endif

