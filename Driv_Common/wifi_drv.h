#ifndef _WIFI_DRV_H_
#define _WIFI_DRV_H_

#include <stdint.h>

void WifiDrvInit(void);
char *RecvWifiModuleStr(void);
void ClearRecvWifiStr(void);
void SendWifiModuleStr(const char *sendStr);
void HwresetWifiModule(void);
extern void GetAtSendTime(void);

/**
 * @brief 初始化 WiFi 模块驱动
 */
void WifiModuleDrvInit(void);
#endif
