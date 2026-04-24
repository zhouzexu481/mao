#include <stdint.h>
#include <hmi_settings.h>
#include "oled_drv.h"
#include "key_drv.h"
#include "actuator_drv.h"
#include "wifi_mqtt.h"
#include "wifi_app.h"
#include "wifi_mqtt_parser.h"

#define MANUAL_CONTROL_MAX_ROW   4
#define ACTUATOR_MAX_NUM         (ACTUATOR_COUNT)

static uint8_t g_selectedIndex = 0;   // 光标选中项（全局列表索引）
static uint8_t g_scrollOffset = 0;    // 当前窗口第一行的索引
static ActuatorState g_actuatorState[ACTUATOR_COUNT];

/**
*******************************************************************
* @function 给某一行显示的内容取反
* @param    row, 指定行索引
* @return   
*******************************************************************
*/
static void ReversalShowSettingsPageNRow(uint8_t row)
{
	if (row <= (MANUAL_CONTROL_MAX_ROW -1))
	{
		OledReverseArea(77, 16 * row, 32, 16);			
	}
	else
	{
		OledReverseArea(77, 16 * (row - MANUAL_CONTROL_MAX_ROW), 32, 16);		
	}

}

/**
*******************************************************************
* @function 显示设置页面指定行
* @param    row, 指定行索引
* @param    name, 行对应的执行器名称（可以是中文或英文）
* @param    isChinese, 指示名称是否为中文
* @param    type, 行对应的执行器类型
* @param    xOffset, ':' 显示的 X 偏移
* @return   
*******************************************************************
*/
static void ShowSettingsRow(uint8_t row, const char* name, uint8_t isChinese, Actuator type, uint8_t xOffset)
{
    if (isChinese) 
	{
        OledShowChinese(0, 16 * row, (char *)name); // 显示中文名称
    } 
	else 
	{
        OledShowString(0, 16 * row, (char *)name); // 显示英文名称
    }
    
    OledShowChar(xOffset, 16 * row, ':'); // 显示 ':'

    if (g_actuatorState[type] == ACTUATOR_OFF) 
	{
        OledShowChinese(77, 16 * row, "关闭");
    } 
	else 
	{
        OledShowChinese(77, 16 * row, "开启");
    }
}

/**
*******************************************************************
* @function 显示系统设置页面
* @param
* @return   
*******************************************************************
*/
static void ShowSettingsPage(void)
{
    GetActuatorStatic(g_actuatorState);
	OledClear();
	
    for (uint8_t i = 0; i < MANUAL_CONTROL_MAX_ROW; i++)
    {
        uint8_t index = (g_scrollOffset + i) % ACTUATOR_MAX_NUM;
        switch (index)
        {
            case ACTUATOR_FAN:
                ShowSettingsRow(i, "风扇", 1, ACTUATOR_FAN, 32);
                break;
            case ACTUATOR_LED:
                ShowSettingsRow(i, "LED", 0, ACTUATOR_LED, 24);
                break;			
            case ACTUATOR_WATER_PUMP:
                ShowSettingsRow(i, "水泵", 1, ACTUATOR_WATER_PUMP, 32);
                break;
            case ACTUATOR_HEATING_SHEET:
                ShowSettingsRow(i, "加热片", 1, ACTUATOR_HEATING_SHEET, 48);
                break;
            case ACTUATOR_STEPMOTOR:
                ShowSettingsRow(i, "步进电机", 1, ACTUATOR_STEPMOTOR, 64);
                break;		
            case ACTUATOR_BUZZER:
                ShowSettingsRow(i, "蜂鸣器", 1, ACTUATOR_BUZZER, 48);
                break;
			default:
				break;
        }
    }

    // 高亮当前光标所在行（相对窗口的行号）
    uint8_t highlightRow = (g_selectedIndex - g_scrollOffset + ACTUATOR_MAX_NUM) % ACTUATOR_MAX_NUM;
    ReversalShowSettingsPageNRow(highlightRow);
}

// 光标移动函数
static void MoveCursorDown(void)
{
    if (g_selectedIndex < ACTUATOR_MAX_NUM - 1)
    {
        g_selectedIndex++;
        if (g_selectedIndex >= g_scrollOffset + MANUAL_CONTROL_MAX_ROW)
        {
            g_scrollOffset++;
        }
    }
    else
    {
        g_selectedIndex = 0;
        g_scrollOffset = 0;
    }
}

/**
*******************************************************************
* @function 处理系统设置页面的按键事件
* @param	key, 按键值
* @return   
*******************************************************************
*/
void HmiSettingsManualControlHandleKey(uint8_t key) 
{
    if (key == KEY1_SHORT_PRESS) // 向下
    {
		MoveCursorDown();
        ShowSettingsPage();
    }
    else if (key == KEY3_SHORT_PRESS || key == KEY4_SHORT_PRESS) // 改状态
    {
        ToggleActuatorState((Actuator)g_selectedIndex);
        ShowSettingsPage();
		StartActuatorStatusReport();
    }
}

/**
*******************************************************************
* @function 更新系统设置页面
* @param 
* @return   
*******************************************************************
*/
void HmiSettingsManualControlUpdate(void)
{
	ShowSettingsPage();
	
}
