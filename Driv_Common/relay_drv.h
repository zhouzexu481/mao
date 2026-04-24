#ifndef _RELAY_DRV_H_
#define _RELAY_DRV_H_

#include <stdint.h>

typedef enum
{
	FAN = 0,				// 风扇
	WATER_PUMP,				// 水泵
	HEATING_SHEET,			// 加热片
} RelayType;
				
/**
***********************************************************
* @brief 开启继电器
* @param relayNo，继电器标号
* @return 
***********************************************************
*/
void TurnOnRelay(RelayType relayNo);

/**
***********************************************************
* @brief 关闭继电器
* @param relayNo，继电器标号
* @return 
***********************************************************
*/
void TurnOffRelay(RelayType relayNo);

/**
***********************************************************
* @brief 继电器状态取反
* @param relayNo，继电器标号
* @return 
***********************************************************
*/
void ToggleRelay(RelayType relayNo);

#endif
