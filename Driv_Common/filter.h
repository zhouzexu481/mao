#ifndef _FILTER_H_
#define _FILTER_H_

#include <stdint.h>

/**
***********************************************************
* @brief 算术平均滤波
* @param arr，数组首地址
* @param len，元素个数
* @return 平均运算结果
***********************************************************
*/
uint16_t ArithAvgFltr(uint16_t *arr, uint32_t len);

/**
***********************************************************
* @brief 中位值平均滤波
* @param arr，数组首地址
* @param len，元素个数，需要大于等于3个
* @return 平均运算结果
***********************************************************
*/
uint16_t MedianAvgFltr(uint16_t *arr, uint32_t len);

#endif
