#include "system_time.h"
#include "stm32f1xx_hal.h"

// 保存上一次的时间戳
static uint32_t g_lastTick = 0;
// 高位计数器，用于扩展 32 位 Tick 为 64 位
static uint32_t g_tickHigh = 0;

/**
***********************************************************
* @brief 获取系统运行时间
* @param
* @return 以1ms为单位
***********************************************************
*/
uint64_t GetSysRunTime(void)
{
    uint32_t currentTick = HAL_GetTick(); // 获取当前系统 Tick 值

    // 检测 32 位溢出情况
    if (currentTick < g_lastTick) {
        // 溢出发生，高位计数器加 1
        g_tickHigh++;
    }
    g_lastTick = currentTick; // 更新上一次的 Tick 值

    // 组合高位计数器和当前 Tick，生成 64 位运行时间
    return ((uint64_t)g_tickHigh << 32) | currentTick;
}
