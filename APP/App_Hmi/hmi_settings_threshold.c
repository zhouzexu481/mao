#include <stdint.h>
#include <stdio.h>
#include <hmi_settings.h>
#include "oled_drv.h"
#include "key_drv.h"
#include "threshold_control.h"

/* 阈值设置最大显示行数 */
#define THRESHOLD_MAX_ROW   4
#define THRESHOLD_COUNT     THRESHOLD_TYPE_COUNT

/* 用于存储阈值数据 */
static ThresholdData_t g_thresholdData;

/* 当前选中索引（全局阈值列表中的位置） */
static uint8_t g_selectedIndex = 0;
/* 滚动偏移量 */
static uint8_t g_scrollOffset = 0;

/**
*******************************************************************
* @function 对某一列显示内容取反
* @param    row, 指定行数
* @return   
*******************************************************************
*/
static void ReversalShowThresholdPageNRow(uint8_t row)
{
    if (row <= (THRESHOLD_MAX_ROW - 1))
    {
        OledReverseArea(81, 16 * row, 40, 16);          
    }
    else
    {
        OledReverseArea(81, 16 * (row - THRESHOLD_MAX_ROW), 40, 16);        
    }
}

/**
*******************************************************************
* @function 显示阈值页指定行
* @param    row, 指定行数
* @param    name, 对应的执行器名称，这里显示的是中文的
* @param    isChinese, 指示名称是否为中文
* @param    threshold, 阈值数值
* @param    xOffset, ':' 显示的 X 偏移
* @return   
*******************************************************************
*/
static void ShowThresholdRow(uint8_t row, const char* name, uint8_t isChinese, uint16_t threshold, uint8_t xOffset)
{
    char buffer[32];
    
    if (isChinese) 
    {
        OledShowChinese(0, 16 * row, (char *)name); // 显示中文名称
    } 
    else 
    {
        OledShowString(0, 16 * row, (char *)name); // 显示英文名称
    }
    
    OledShowChar(xOffset, 16 * row, ':'); // 显示 ':'

    sprintf(buffer, " %d   ", threshold);       
    OledShowString(77, 16 * row, buffer);                           // 显示阈值数据
}

/**
*******************************************************************
* @function 显示阈值设置页
* @param
* @return   
*******************************************************************
*/
static void ShowThresholdPage(void)
{
    GetThreshold(&g_thresholdData);  // 获取当前阈值数据
    OledClear();
    
    for (uint8_t i = 0; i < THRESHOLD_MAX_ROW && i < THRESHOLD_COUNT; i++)
    {
        uint8_t index = (g_scrollOffset + i);
        if (index >= THRESHOLD_COUNT) break;
        
        switch (index)
        {
            case TEMP_UP_THRESHOLD:
                ShowThresholdRow(i, "温度上限", 1, g_thresholdData.tempUpThreshold, 64);
                break;
            case TEMP_DOWN_THRESHOLD:
                ShowThresholdRow(i, "温度下限", 1, g_thresholdData.tempDownThreshold, 64);
                break;
            case HUMI_UP_THRESHOLD:
                ShowThresholdRow(i, "湿度上限", 1, g_thresholdData.humiUpThreshold, 64);
                break;
            case SOIL_HUMI_DOWN_THRESHOLD:
                ShowThresholdRow(i, "土湿上限", 1, g_thresholdData.soilHumiDownThreshold, 64);
                break;			
            case LIGHT_UP_THRESHOLD:
                ShowThresholdRow(i, "光强上限", 1, g_thresholdData.lightUpThreshold, 64);
                break;
            case LIGHT_DOWN_THRESHOLD:
                ShowThresholdRow(i, "光强下限", 1, g_thresholdData.lightDownThreshold, 64);
                break;			
            case CO2_UP_THRESHOLD:
                ShowThresholdRow(i, "二氧化碳", 1, g_thresholdData.co2UpThreshold, 64);
                break;				
			
            default:
                break;
        }
    }

    // 计算当前选中行在屏幕上的行号
    uint8_t highlightRow = (g_selectedIndex - g_scrollOffset + THRESHOLD_COUNT) % THRESHOLD_COUNT;
    ReversalShowThresholdPageNRow(highlightRow);
}

/**
*******************************************************************
* @function 移动光标向下
* @return   
*******************************************************************
*/
static void MoveCursorDown(void)
{
    if (g_selectedIndex < THRESHOLD_COUNT - 1)
    {
        g_selectedIndex++;
        if (g_selectedIndex >= g_scrollOffset + THRESHOLD_MAX_ROW)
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

///**
//*******************************************************************
//* @function 移动光标向上
//* @return   
//*******************************************************************
//*/
//static void MoveCursorUp(void)
//{
//    if (g_selectedIndex > 0)
//    {
//        g_selectedIndex--;
//        if (g_selectedIndex < g_scrollOffset)
//        {
//            g_scrollOffset--;
//        }
//    }
//    else
//    {
//        g_selectedIndex = THRESHOLD_COUNT - 1;
//        g_scrollOffset = (THRESHOLD_COUNT > THRESHOLD_MAX_ROW) ? 
//                         THRESHOLD_COUNT - THRESHOLD_MAX_ROW : 0;
//    }
//}

/* 阈值配置结构体 */
typedef struct 
{
    uint16_t *value;     // 指向阈值数据的指针
    uint16_t maxValue;   // 阈值最大值
    uint16_t stepValue;  // 阈值步进值
} ThresholdConfig_t;

/* 阈值配置表的字段一一对应 */
static const ThresholdConfig_t g_thresholdConfig[] = 
{
    { &g_thresholdData.tempUpThreshold,        	100,   	1},   
    { &g_thresholdData.tempDownThreshold,     	100,  	1},  
	{ &g_thresholdData.humiUpThreshold,        	100,  	1},
    { &g_thresholdData.soilHumiDownThreshold,   100,  	1}, 
	{ &g_thresholdData.lightUpThreshold,        2001,  10}, 
    { &g_thresholdData.lightDownThreshold,      2001,  10},  
	{ &g_thresholdData.co2UpThreshold,        	2001,  10}, 
};

/**
 * @brief 调整指定类型的阈值
 * @param type 阈值类型，枚举值
 * @param increase 是否增加阈值，1为增加，0为减少
 */
void AdjustThreshold(Threshold type, bool increase) 
{
    if (type >= THRESHOLD_COUNT) 
    {
        return; // 无效参数
    }

    /* 获取对应配置 */
    const ThresholdConfig_t *config = &g_thresholdConfig[type];
    uint16_t *value = config->value;

    if (increase) 
    {
        /* 增加阈值 */
        *value += config->stepValue;
        if (*value >= config->maxValue) 
        {
            *value = 0; // 超过最大值则循环回0
        }
    } 
    else 
    {
        /* 减少阈值 */
        if (*value < config->stepValue) 
        {
            *value = config->maxValue - 1; // 小于步进值时循环到最大值减1
        } 
        else 
        {
            *value -= config->stepValue;
        }
    }
    SetThreshold(&g_thresholdData);     // 保存阈值数据
}

/**
*******************************************************************
* @function 处理阈值设置页的按键事件
* @param    key, 按键值
* @return   
*******************************************************************
*/
void HmiSettingsThresholdHandleKey(uint8_t key) 
{   
    if (key == KEY1_SHORT_PRESS)
    {
        /* 向下移动光标 */
        MoveCursorDown();
        ShowThresholdPage();
    }
    else if (key == KEY3_SHORT_PRESS)
    {
        /* 增加当前选中阈值 */
        AdjustThreshold((Threshold)g_selectedIndex, 1);
        ShowThresholdPage();
    }
    else if (key == KEY4_SHORT_PRESS)
    {
        /* 减少当前选中阈值 */
        AdjustThreshold((Threshold)g_selectedIndex, 0);
        ShowThresholdPage();
    }
}

/**
*******************************************************************
* @function 更新阈值设置页
* @param 
* @return   
*******************************************************************
*/
void HmiSettingsThresholdUpdate(void)
{
    ShowThresholdPage();
}
