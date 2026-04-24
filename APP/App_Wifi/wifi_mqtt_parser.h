#ifndef _WIFI_MQTT_PARSER_H_
#define _WIFI_MQTT_PARSER_H_

#include <stdint.h>
#include <stdbool.h>

// 处理接收的 MQTT 消息
void MqttCmdMessageHandle(void);

void JsonReportTask(void);

// 启动执行器状态上报
void StartActuatorStatusReport(void);

// 启动阈值状态上报
void StartThresholdStatusReport(void);

// 检查状态机是否空闲
bool IsReportStateMachineIdle(void);
#endif
