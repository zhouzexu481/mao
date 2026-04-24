#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "wifi_mqtt.h"
#include "wifi_drv.h"
#include "cJSON.h"
#include "actuator_drv.h"
#include "threshold_control.h"
#include "hmi_mode.h"
#include "delay.h"
#include "alarm_app.h"
#include "automatic_app.h"
#include "wifi_app.h"

static ThresholdData_t g_thresholdData;
static bool actuatorType = false;	// 执行器指令触发
static bool thresholdType = false;	// 阈值指令触发

// 启动执行器状态上报
void StartActuatorStatusReport(void);
// 启动阈值状态上报
void StartThresholdStatusReport(void);
// 检查状态机是否空闲
bool IsReportStateMachineIdle(void);
	
/* ==== 配置表类型 ==== */
typedef enum {
    FIELD_TYPE_BOOL,       // 执行器
    FIELD_TYPE_MODE,       // 系统模式
    FIELD_TYPE_THRESHOLD,  // 阈值
    FIELD_TYPE_SECURITY    // 安防模式
} FieldType_t;

/* ==== 字段映射表 ==== */
typedef struct {
    const char *key;
    FieldType_t type;
    void *ptr;  // 执行器传 id，模式传 NULL，阈值传结构体成员地址
} FieldMap_t;

/* ==== 字段映射 ==== */
static const FieldMap_t g_fieldMap[] = {
    {"fan",    				FIELD_TYPE_BOOL,    	(void *)ACTUATOR_FAN},
    {"led",    				FIELD_TYPE_BOOL,    	(void *)ACTUATOR_LED},
    {"waterPump",    		FIELD_TYPE_BOOL,    	(void *)ACTUATOR_WATER_PUMP},
    {"heatingSheet",    	FIELD_TYPE_BOOL,    	(void *)ACTUATOR_HEATING_SHEET},
    {"stepmotor",    		FIELD_TYPE_BOOL,    	(void *)ACTUATOR_STEPMOTOR},
    {"buzzer", 				FIELD_TYPE_BOOL,     	(void *)ACTUATOR_BUZZER},
	
    {"mode",   				FIELD_TYPE_MODE,      	NULL},

    {"tempUpTh", 			FIELD_TYPE_THRESHOLD, 	&g_thresholdData.tempUpThreshold},
    {"tempDownTh",   		FIELD_TYPE_THRESHOLD, 	&g_thresholdData.tempDownThreshold},
    {"humiUpTh", 			FIELD_TYPE_THRESHOLD, 	&g_thresholdData.humiUpThreshold},
    {"soilHumiDownTh",  	FIELD_TYPE_THRESHOLD, 	&g_thresholdData.soilHumiDownThreshold},	
    {"lightUpTh", 			FIELD_TYPE_THRESHOLD, 	&g_thresholdData.lightUpThreshold},
    {"lightDownTh",   		FIELD_TYPE_THRESHOLD, 	&g_thresholdData.lightDownThreshold},	
    {"co2UpTh",   			FIELD_TYPE_THRESHOLD, 	&g_thresholdData.co2UpThreshold},		
};

void ParseCloudData(cJSON *params)
{
    int fieldCount = sizeof(g_fieldMap) / sizeof(g_fieldMap[0]);
    bool localActuatorType = false;    // 局部变量
    bool localThresholdType = false;   // 局部变量
    
	
    if (params == NULL) return; // 参数检查
    
    for (int i = 0; i < fieldCount; i++)
    {
		
        const FieldMap_t *f = &g_fieldMap[i];
        cJSON *item = cJSON_GetObjectItem(params, f->key);
        
        if (item == NULL) continue; // 参数检查

        switch (f->type)
        {
			case FIELD_TYPE_BOOL:
				if (cJSON_IsBool(item)) {
					SetActuatorState((Actuator)(uintptr_t)f->ptr, (ActuatorState)(cJSON_IsTrue(item) ? 1 : 0));
					localActuatorType = true;
				}
				break;

			case FIELD_TYPE_MODE:
				if (cJSON_IsNumber(item)) {
					SetSystemMode((SystemMode_t)item->valuedouble);
					localActuatorType = true;
					
					/* 系统切换手动模式时, 关闭所有执行器 */
					if (GetSystemMode() == SETTINGS_MODE_MANUAL)
					{
						ClearAllActuatorState();    // 关闭所有执行器
						ClearAllAlarmStates();      // 清除所有报警状态
						SetAlarmPageJumpEnabled(true);	// 使能报警跳转
					}
				}
				break;

			case FIELD_TYPE_THRESHOLD:
			{
				cJSON *valueItem = item;
				if (cJSON_IsObject(item)) {
					valueItem = cJSON_GetObjectItem(item, "value");
				}
				
				if (valueItem && cJSON_IsNumber(valueItem)) 
				{
					*(uint16_t *)(f->ptr) = (uint16_t)valueItem->valuedouble;
					localThresholdType = true;
				}
				break;
			}
			
			default:
				break;
        }
    }
    
    // 只有在处理了相关字段后才更新全局标志
    if(localActuatorType) actuatorType = true;
    if(localThresholdType) thresholdType = true;
}

// 处理接收的 MQTT 消息
// 处理收到的 MQTT 消息
void MqttCmdMessageHandle(void)
{   
    const char *rawStr = RecvWifiModuleStr();
    if (rawStr == NULL) return;

    // 找到第一个 '{'
    const char *jsonStr = strchr(rawStr, '{');
    if (jsonStr == NULL) return;

    cJSON *root = cJSON_Parse(jsonStr);
    if (root == NULL)
    {
        return;
    }
	
    /* 解析指令并执行 */
    cJSON *params = cJSON_GetObjectItem(root, "params");
  	ClearRecvWifiStr(); // 清空接收缓存
	
    ParseCloudData(params);
	if (actuatorType)
	{
		StartActuatorStatusReport();
	}
	else if (thresholdType)
	{
		StartThresholdStatusReport();
		SetThreshold(&g_thresholdData);  // 更新阈值数据
		WriteThresholdToFlash();         // 保存到Flash
	}
    
    /* 获取 id 用于回应服务器 */
    cJSON *idItem = cJSON_GetObjectItem(root, "id");    
    if (cJSON_IsString(idItem)) 
    {
        static char cmdStrBuf[256]; // 指令缓存
		
        /* 格式化回应指令，确保能正确回应服务器 */
        sprintf(cmdStrBuf, g_commMqttCmdTable[AT_MQTTPUB_RESPONSE].cmd, MQTT_SUB_CMD_TOPIC_REPLY, idItem->valuestring);
        printf("发送AT执行:%s", cmdStrBuf);
        /* 发送回应指令不检查响应 */
        SendWifiModuleStr(cmdStrBuf);   
    }  
    cJSON_Delete(root);
}

static AtCommMqttCmdType g_ReportState;

// 启动执行器状态上报
void StartActuatorStatusReport(void)
{
    g_ReportState = AT_MQTTPUB_ACTUATOR;
}

// 启动阈值状态上报
void StartThresholdStatusReport(void)
{
    g_ReportState = AT_MQTTPUB_THRESHOLD;
}

// 检查状态机是否空闲
bool IsReportStateMachineIdle(void)
{
    return (g_ReportState == AT_MQTTPUB_RESPONSE);
}

void JsonReportTask(void)
{
	WifiCommState_t commState;
	
	if (GetWifiConnectState() != WIFI_CONNECT_MQTT_SUCESS) return;
	
	switch (g_ReportState)
	{
		case AT_MQTTPUB_RESPONSE:
			break;
		
		case AT_MQTTPUB_ACTUATOR:
			printf("准备上报执行器状态\n");
		
			// 重试机制
			commState = MqttPublishDeviceData(AT_MQTTPUB_ACTUATOR);
			printf("上报执行器1状态结果: %s\n", commState == WIFI_COMM_OK ? "成功" : "失败");
			if (commState == WIFI_COMM_OK)
			{
				g_ReportState = AT_MQTTPUB_ACTUATOR_2;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				g_ReportState = AT_MQTTPUB_ACTUATOR_2;
			}
			break;		
		
		case AT_MQTTPUB_ACTUATOR_2:
			
			// 重试机制
			commState = MqttPublishDeviceData(AT_MQTTPUB_ACTUATOR_2);
			printf("上报执行器2状态结果: %s\n", commState == WIFI_COMM_OK ? "成功" : "失败");
			if (commState == WIFI_COMM_OK)
			{
				g_ReportState = AT_MQTTPUB_RESPONSE;
				actuatorType = false;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				g_ReportState = AT_MQTTPUB_RESPONSE;
				actuatorType = false;
			}
			break;
		
		case AT_MQTTPUB_THRESHOLD:
			printf("准备上报阈值状态\n");
			// 重试机制
			commState = MqttPublishDeviceData(AT_MQTTPUB_THRESHOLD);
			printf("上报阈值1状态最终结果: %s\n", commState == WIFI_COMM_OK ? "成功" : "失败");	
			if (commState == WIFI_COMM_OK)
			{
				g_ReportState = AT_MQTTPUB_THRESHOLD_2;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				g_ReportState = AT_MQTTPUB_THRESHOLD_2;
			}		
			break;
		case AT_MQTTPUB_THRESHOLD_2:
			commState = MqttPublishDeviceData(AT_MQTTPUB_THRESHOLD_2);
			printf("上报阈值2状态最终结果: %s\n", commState == WIFI_COMM_OK ? "成功" : "失败");	
			if (commState == WIFI_COMM_OK)
			{
				g_ReportState = AT_MQTTPUB_RESPONSE;
				thresholdType = false;
			}
			else if (commState == WIFI_COMM_FAIL)
			{
				g_ReportState = AT_MQTTPUB_RESPONSE;
				thresholdType = false;
			}
			break;	
		default:
			break;
	}	
}
