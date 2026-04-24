#ifndef __OLED_FONT_DRV_H_
#define __OLED_FONT_DRV_H_

#include <stdint.h>

/* 中文字符字节宽度 */
#define OLED_CHN_CHAR_WIDTH			2		//UTF-8编码格式给3，GB2312编码格式给2

/* 字模基本单元 */
typedef struct 
{
	char Index[OLED_CHN_CHAR_WIDTH + 1];	//汉字索引
	uint8_t Data[32];						//字模数据
} ChineseCell_t;


/**
*******************************************************************
* @function ASCII 6 * 8字模数据
* @param    
* @return
*******************************************************************
*/
extern const uint8_t OLED_F6x8[][6];
	
/**
*******************************************************************
* @function ASCII 8 * 16字模数据
* @param    
* @return
*******************************************************************
*/
extern const uint8_t OLED_F8x16[][16];

/**
*******************************************************************
* @function ASCII 16 * 32字模数据
* @param    
* @return
*******************************************************************
*/
extern const uint8_t OLED_F16x32[][64];

/**
*******************************************************************
* @function 汉字字模数据
* @param    
* @return
*******************************************************************
*/
extern const ChineseCell_t OLED_CF16x16[];

/*图像数据声明*/
extern const uint8_t lock[];
extern const uint8_t unlock[];
extern const uint8_t starMap[];
extern const uint8_t lineMap[];
extern const uint8_t rfidMap[];
extern const uint8_t alarmMap[];
extern const uint8_t fingerprintMap[];
extern const uint8_t wifiMap[];
#endif

