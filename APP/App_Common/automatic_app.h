#ifndef _AUTOMATIC_APP_H_
#define _AUTOMATIC_APP_H_

#include <stdbool.h>

/**
***********************************************************
* @brief 自动控制任务处理函数
* @param 
* @return 
***********************************************************
*/
void AutomaticTask(void);

/**
 * @brief 报警页面跳转状态
 */
bool GetAlarmPageJumpState(void);

/**
 * @brief 报警页面跳转使能
 */
void SetAlarmPageJumpEnabled(bool state);



#endif
