#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "oled_drv.h"
#include "key_drv.h"

#include "alarm_app.h"

/* 报警提醒页面总数 */
#define ALARM_PAGE_COUNT 		2
/* 报警提醒页面最大显示行数 */
#define MANUAL_CONTROL_MAX_ROW	3

/* 保存阈值报警状态 */
static AlarmThreshold_t  g_alarmThreshold[ALARM_THRESHOLD_COUNT];
/* 保存阈值报警顺序 */
static uint8_t g_alarmOrderBuf[ALARM_THRESHOLD_COUNT] = {0};

/* 当前报警提醒页面索引 */
static uint8_t g_currentPage;

#define ALARM_BUF_SKEWING(i)		((i) + 1) 	// 偏移量

/**
*******************************************************************
* @function 获取当前报警的顺序
* @param    orderBuf, 传入保存阈值报警顺序的数组
* @param    bufSize, 传入数组最大值
* @return   
*******************************************************************
*/
static uint8_t GetAlarmThresholdIDs(uint8_t *orderBuf, uint8_t bufSize)
{
    uint8_t x = 0;

    // 遍历所有报警数据
    for (uint8_t i = 0; i < ALARM_THRESHOLD_COUNT; i++)
    {
        // 如果报警状态为 ON，记录其偏移量
        if (g_alarmThreshold[i].alarmState == ALARM_TYPE_ON)
        {
            if (x < bufSize) // 防止写入越界
            {
                orderBuf[x++] = ALARM_BUF_SKEWING(i);
            }
        }
    }

    // 填充剩余空间为 0
    for (uint8_t i = x; i < bufSize; i++)
    {
        orderBuf[i] = 0;
    }

    return x; // 返回有效报警数量
}

/**
*******************************************************************
* @function 映射报警信息到对应字符串
* @param    id, 传入报警ID
* @return   
*******************************************************************
*/
static const char *GetAlarmMessage(AlarmThresholdID id)
{
    switch (id)
    {
        case ALARM_TEMP_UP:  		return "温度上限报警";
        case ALARM_TEMP_DOWN: 		return "温度下限报警";
        case ALARM_HUMI_UP:  		return "湿度上限报警";
        case ALARM_SOIL_HUMI_DOWN: 	return "土湿下限报警";
        case ALARM_LIGHT_UP: 		return "光强上限报警";
        case ALARM_LIGHT_DOWN:  	return "光强下限报警";
        case ALARM_CO2_UP: 			return "二氧化碳报警";
        default: return NULL; // 无效报警 ID
    }
}

/**
*******************************************************************
* @function 显示单条报警信息
* @param    row, 传入显示的行
* @param    id, 传入报警信息
* @return   
*******************************************************************
*/
static void DisplayAlarm(uint8_t row, AlarmThresholdID id)
{
    const char *message = GetAlarmMessage(id);
    if (message != NULL)
    {
        // 显示报警中文信息
        OledShowChinese(12, 16 * row, message);
        // 显示报警符号
        OledShowChar(108, 16 * row, '!');
    }
}

/**
*******************************************************************
* @function 显示报警行信息
* @param    page, 传入页面索引
* @return   
*******************************************************************
*/
static void ShowAlarmRow(uint8_t page)
{
    // 计算起始索引和最大显示行数
    uint8_t startIndex = (page == 0) ? 0 : MANUAL_CONTROL_MAX_ROW;
    uint8_t maxRow = MANUAL_CONTROL_MAX_ROW; // 每页最大显示行数固定为3

    // 清除对应页面的显示区域
    if (page == 0) {
        OledClearArea(0, 16, 128, 16 * MANUAL_CONTROL_MAX_ROW);
    } else {
        // 第二页显示区域从第4行开始
        OledClearArea(0, 16 * ALARM_BUF_SKEWING(0), 128, 16 * (ALARM_THRESHOLD_COUNT - MANUAL_CONTROL_MAX_ROW));
    }

    // 从第1行开始显示报警信息
    for (uint8_t i = 0; i < maxRow && (startIndex + i) < ALARM_THRESHOLD_COUNT; i++)
    {
        uint8_t alarmIndex = g_alarmOrderBuf[startIndex + i];

        // 行号从第1行开始显示
        uint8_t row = ALARM_BUF_SKEWING(i);

        // 检查是否有报警需要显示
        if (alarmIndex != 0)
        {
            // 显示报警内容，alarmIndex - 1 转为 AlarmThresholdID
            DisplayAlarm(row, (AlarmThresholdID)(alarmIndex - 1));
        }
        else
        {
            // 如果没有报警内容，清除该行显示
            OledClearArea(0, 16 * row, 128, 16);
        }
    }
}

/**
*******************************************************************
* @function 给第一行标题取反
* @param    row, 指定行索引
* @return   
*******************************************************************
*/
static void ReversalShowPageTitle(void)
{
	OledReverseArea(0, 0, 16, 16);	
	OledReverseArea(111, 0, 16, 16);			
}

/**
*******************************************************************
* @function 显示阈值页面标题
* @param    x, 传入x坐标
* @param    name, 行对应的执行器名称
* @return   
*******************************************************************
*/
static void ShowAlarmTitle(uint8_t x,const char* name)
{
	OledShowChinese(0, 0, "←");
	OledShowChinese(111, 0, "→");
	
	OledShowChinese(x, 0, (char *)name); // 显示中文名称
}

/**
*******************************************************************
* @function 显示报警提醒页面
* @param
* @return   
*******************************************************************
*/
static void ShowAlarmPage(uint8_t pageIndex)
{
	switch (g_currentPage)
	{
		case 0:
			ShowAlarmTitle(24, "报警界面一");
			ShowAlarmRow(0);
            break;	
		
		case 1:
			ShowAlarmTitle(24, "报警界面二");
			ShowAlarmRow(1);
			break;

		default:
			break;
	}
	ReversalShowPageTitle();
}

/**
*******************************************************************
* @function 切换报警提醒页面
* @param direction, 是否切换方向，0为右边，1为左边
* @return   
*******************************************************************
*/
static void NextCurrentPage(bool direction) 
{
    if(direction)
	{
        g_currentPage = (g_currentPage - 1 + ALARM_PAGE_COUNT) % ALARM_PAGE_COUNT;
        OledClear();
        ShowAlarmPage(g_currentPage);		
	}
	else
	{
		g_currentPage = (g_currentPage + 1) % (ALARM_PAGE_COUNT);
		OledClear();
		ShowAlarmPage(g_currentPage);				
	}
}

/**
*******************************************************************
* @function 处理报警提醒页面的按键事件
* @param	key, 按键值
* @return   
*******************************************************************
*/
void HmiSettingsAlarmHandleKey(uint8_t key) 
{	
	if (key == KEY3_SHORT_PRESS)
	{
		NextCurrentPage(1);
	}
	else if (key == KEY4_SHORT_PRESS)
	{

		NextCurrentPage(0);

	}
}

/**
*******************************************************************
* @function 更新报警提醒页面
* @param 
* @return   
*******************************************************************
*/
void HmiSettingsAlarmUpdate(void)
{
    
    GetAllAlarmState(g_alarmThreshold);		// 获取所有报警状态
	GetAlarmThresholdIDs(g_alarmOrderBuf ,ALARM_THRESHOLD_COUNT);	// 计算当前有效报警的 ID 顺序
	ShowAlarmPage(g_currentPage);
}
