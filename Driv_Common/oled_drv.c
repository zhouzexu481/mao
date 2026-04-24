#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <math.h>
#include "i2c.h"
#include "stm32f1xx_hal.h" 
#include "main.h"  
#include "oled_drv.h"
#include "oled_font_drv.h"

/* 定义I2C结构体变量 */
static I2cGpio_t s_oledGpio = {OLED_SCL_GPIO_Port, OLED_SDA_GPIO_Port, OLED_SCL_Pin, OLED_SDA_Pin};

/**
*******************************************************************
* @function OLED写命令
* @param    Command 要写入的命令值，范围：0x00~0xFF
* @return   
*******************************************************************
*/
static void OledWriteCommand(uint8_t command)
{
	I2CStart(&s_oledGpio);					// I2C起始
	I2CSendByte(&s_oledGpio, 0x78);			// 发送OLED的I2C从机地址
	I2CWaitACK(&s_oledGpio);					// 等待应答信号，暂不处理
	I2CSendByte(&s_oledGpio, 0x00);			// 控制字节，给0x00，表示即将写命令
	I2CWaitACK(&s_oledGpio);					// 等待应答信号，暂不处理
	I2CSendByte(&s_oledGpio, command);		// 写入指定的命令
	I2CWaitACK(&s_oledGpio);					// 等待应答信号，暂不处理
	I2CStop(&s_oledGpio);						// I2C终止
}

/**
*******************************************************************
* @function OLED写数据
* @param    data 要写入数据的起始地址
* @param    count 要写入数据的数量
* @return   
*******************************************************************
*/
static void OledWriteData(uint8_t *data, uint8_t count)
{
	I2CStart(&s_oledGpio);					// I2C起始
	I2CSendByte(&s_oledGpio, 0x78);			// 发送OLED的I2C从机地址
	I2CWaitACK(&s_oledGpio);					// 等待应答信号，暂不处理
	I2CSendByte(&s_oledGpio, 0x40);			// 控制字节，给0x40，表示即将写数据
	I2CWaitACK(&s_oledGpio);					// 等待应答信号，暂不处理
	
	/*循环count次，进行连续的数据写入*/
	for (uint8_t i = 0; i < count; i ++)
	{
		I2CSendByte(&s_oledGpio, data[i]);	// 依次发送Data的每一个数据
		I2CWaitACK(&s_oledGpio);				// 等待应答信号，暂不处理
	}
	I2CStop(&s_oledGpio);						// I2C终止	
}

static uint8_t g_DisplayBuf[8][128];			// OLED显存数组

/**
*******************************************************************
* @function OLED显存数组全部清零
* @param    
* @return   
*******************************************************************
*/
void OledClear(void)
{
	/* OLED显存数组都全部清零*/
	memset(g_DisplayBuf, 0, sizeof(g_DisplayBuf));
}

/**
*******************************************************************
* @function OLED显存数组部分清零
* @param    x 指定区域左上角的横坐标，屏幕区域：0~127
* @param  	y 指定区域左上角的纵坐标，屏幕区域：0~63
* @param    Width 指定区域的宽度，范围：0~128
* @param  	Height 指定区域的高度，范围：0~64
* @return   
*******************************************************************
*/
void OledClearArea(int16_t x, int16_t Y, uint8_t width, uint8_t height)
{
	int16_t i, j;
	
	for (j = Y; j < Y + height; j ++)		// 遍历指定页
	{
		for (i = x; i < x + width; i ++)	// 遍历指定列
		{
			if (i >= 0 && i <= 127 && j >=0 && j <= 63)				// 超出屏幕的内容不显示
			{
				g_DisplayBuf[j / 8][i] &= ~(0x01 << (j % 8));		// 将显存数组指定数据清零
			}
		}
	}
}

/**
*******************************************************************
* @function OLED设置显示光标位置
* @param    page 指定光标所在的页，范围：0~7
* @param    x 指定光标所在的X轴坐标，范围：0~127
* @return   
*******************************************************************
*/
static void OledSetCursor(uint8_t page, uint8_t x)
{
	/* 通过指令设置页地址和列地址 */
	OledWriteCommand(0xB0 | page);					// 设置页位置
	OledWriteCommand(0x10 | ((x & 0xF0) >> 4));		// 设置X位置高4位
	OledWriteCommand(0x00 | (x & 0x0F));			// 设置X位置低4位	
}

/**
  * 函    数：次方函数
  * 参    数：X 底数
  * 参    数：Y 指数
  * 返 回 值：等于X的Y次方
  */
static uint32_t OledPow(uint32_t x, uint32_t y)
{
	uint32_t result = 1;	//结果默认为1
	while (y --)			//累乘Y次
	{
		result *= x;		//每次把X累乘到结果上
	}
	return result;
}

/**
*******************************************************************
* @function OLED显存数组更新到OLED屏幕
* @param    
* @return
* @brief    对OLED的显示操作都需要调用该函数进行显示更新
*******************************************************************
*/
void OledUpdate(void)
{
	for (uint8_t i = 0; i < 8; i++)
	{
		/* 设置光标位置为每一页的第一列 */
		OledSetCursor(i, 0);
		/* 连续写入128个数据，将显存数组的数据写入到OLED硬件 */
		OledWriteData(g_DisplayBuf[i], 128);
	}
}

/**
*******************************************************************
* @function 将OLED显存数组部分取反
* @param    x 指定图像左上角的横坐标，屏幕区域：0~127
* @param  	y 指定图像左上角的纵坐标，屏幕区域：0~63
* @param  	width 指定图像的宽度，范围：0~128
* @param  	height 指定图像的高度，范围：0~64
* @return
*******************************************************************
*/
void OledReverseArea(int16_t X, int16_t Y, uint8_t Width, uint8_t Height)
{
	int16_t i, j;
	
	for (j = Y; j < Y + Height; j ++)		//遍历指定页
	{
		for (i = X; i < X + Width; i ++)	//遍历指定列
		{
			if (i >= 0 && i <= 127 && j >=0 && j <= 63)			//超出屏幕的内容不显示
			{
				g_DisplayBuf[j / 8][i] ^= 0x01 << (j % 8);	//将显存数组指定数据取反
			}
		}
	}
}

/**
*******************************************************************
* @function OLED显示图像
* @param    x 指定图像左上角的横坐标，屏幕区域：0~127
* @param  	y 指定图像左上角的纵坐标，屏幕区域：0~63
* @param  	width 指定图像的宽度，范围：0~128
* @param  	height 指定图像的高度，范围：0~64
* @param  	image 指定要显示的图像
* @return
*******************************************************************
*/
void OledShowImage(int16_t x, int16_t y, uint8_t width, uint8_t height, const uint8_t *image)
{
	uint8_t i = 0, j = 0;
	int16_t Page, Shift;
	
	/* 将图像所在区域清空 */
	OledClearArea(x, y, width, height);
	
	/* 遍历指定图像涉及的相关页 */
	/* (Height - 1) / 8 + 1的目的是Height / 8并向上取整 */
	for (j = 0; j < (height - 1) / 8 + 1; j ++)
	{
		/* 遍历指定图像涉及的相关列 */
		for (i = 0; i < width; i ++)
		{
			if (x + i >= 0 && x + i <= 127)		// 超出屏幕的内容不显示
			{
				/* 负数坐标在计算页地址和移位时需要加一个偏移 */
				Page = y / 8;
				Shift = y % 8;
				if (y < 0)
				{
					Page -= 1;
					Shift += 8;
				}
				
				if (Page + j >= 0 && Page + j <= 7)		// 超出屏幕的内容不显示
				{
					/* 显示图像在当前页的内容 */
					g_DisplayBuf[Page + j][x + i] |= image[j * width + i] << (Shift);
				}
				
				if (Page + j + 1 >= 0 && Page + j + 1 <= 7)		// 超出屏幕的内容不显示
				{					
					/* 显示图像在下一页的内容 */
					g_DisplayBuf[Page + j + 1][x + i] |= image[j * width + i] >> (8 - Shift);
				}
			}
		}
	}
}

/**
*******************************************************************
* @function OLED显示一个字符
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    data 指定要显示的字符，范围：ASCII码可见字符
* @return
*******************************************************************
*/
void OledShowChar(int16_t x, int16_t y, char data)
{
	/* 将ASCII字模库OLED_F8x16的指定数据以8*16的图像格式显示 */
	OledShowImage(x, y, 8, 16, OLED_F8x16[data - ' ']);
}

/**
*******************************************************************
* @function OLED显示一个字符(可选字体版)
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    data 指定要显示的字符，范围：ASCII码可见字符
* @param    fontSize, 字体大小
* @return
*******************************************************************
*/
void OledShowCharFontSize(int16_t x, int16_t y, char data, uint8_t fontSize)
{
	if (fontSize == OLED_8X16)		//字体为宽8像素，高16像素
	{
		/*将ASCII字模库OLED_F8x16的指定数据以8*16的图像格式显示*/
		OledShowImage(x, y, 8, 16, OLED_F8x16[data - ' ']);
	}
	else if(fontSize == OLED_6X8)	//字体为宽6像素，高8像素
	{
		/*将ASCII字模库OLED_F6x8的指定数据以6*8的图像格式显示*/
		OledShowImage(x, y, 6, 8, OLED_F6x8[data - ' ']);
	}
	else if(fontSize == OLED_16X32)	//字体为宽16像素，高32像素
	{
		/*将ASCII字模库OLED_F16x32的指定数据以16*32的图像格式显示*/
		OledShowImage(x, y, 16, 32, OLED_F16x32[data - ' ']);		
	}
}

/**
*******************************************************************
* @function OLED显示一个16*32字符
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    data 指定要显示的字符，范围：ASCII码可见字符
* @return
*******************************************************************
*/
void OledShowLargeChar(int16_t x, int16_t y, char data)
{
	/* 将ASCII字模库OLED_F16x32的指定数据以16*32的图像格式显示 */
	OledShowImage(x, y, 16, 32, OLED_F16x32[data - ' ']);
}

/**
*******************************************************************
* @function OLED显示一个字符串
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    String 指定要显示的字符串，范围：ASCII码可见字符组成的字符串
* @return
*******************************************************************
*/
void OledShowString(int16_t x, int16_t y, const char *string)
{
	for (uint8_t i = 0; string[i] != '\0'; i++)		//遍历字符串的每个字符
	{
		/* 调用OLED_ShowChar函数，依次显示每个字符 */
		OledShowChar(x + i * 8, y, string[i]);
	}
}

/**
*******************************************************************
* @function OLED显示一个字符串(可选字体版)
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    String 指定要显示的字符串，范围：ASCII码可见字符组成的字符串
* @param    fontSize 指定要显示的字符串，范围：ASCII码可见字符组成的字符串
* @return
*******************************************************************
*/
void OledShowStringFontSize(int16_t x, int16_t y, char *string, uint8_t fontSize)
{
	for (uint8_t i = 0; string[i] != '\0'; i++)		//遍历字符串的每个字符
	{
		/* 调用OLED_ShowChar函数，依次显示每个字符 */
		OledShowCharFontSize(x + i * fontSize, y, string[i], fontSize);
	}
}

/**
*******************************************************************
* @function OLED显示数字（十进制，正整数）
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    number 指定要显示的数字，范围：0~4294967295
* @param    length 指定数字的长度，范围：0~10
* @return
*******************************************************************
*/
void OledShowNum(int16_t x, int16_t y, uint32_t number, uint8_t length)
{
	OLED_SetHead();
	for (uint8_t i = 0; i < length; i++)		// 遍历数字的每一位							
	{
		/* 调用OLED_ShowChar函数，依次显示每个数字 */
		/* Number / OLED_Pow(10, Length - i - 1) % 10 可以十进制提取数字的每一位 */
		/* + '0' 可将数字转换为字符格式 */
		OledShowChar(x + i * 8, y, number / (uint32_t)pow(10, length - i - 1) % 10 + '0');
	}
}

/**
*******************************************************************
* @function OLED显示数字（十进制，正整数）(可选字体版)
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    number 指定要显示的数字，范围：0~4294967295
* @param    length 指定数字的长度，范围：0~10
* @return
*******************************************************************
*/
void OledShowNumFontSize(int16_t x, int16_t y, uint32_t number, uint8_t length, uint8_t fontSize)
{
	OLED_SetHead();
	for (uint8_t i = 0; i < length; i++)		// 遍历数字的每一位							
	{
		/* 调用OLED_ShowChar函数，依次显示每个数字 */
		/* Number / OLED_Pow(10, Length - i - 1) % 10 可以十进制提取数字的每一位 */
		/* + '0' 可将数字转换为字符格式 */
		OledShowCharFontSize(x + i * fontSize, y, number / (uint32_t)pow(10, length - i - 1) % 10 + '0', fontSize);
	}
}

/**
*******************************************************************
* @function OLED显示16*32数字（十进制，正整数）
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    number 指定要显示的数字，范围：0~4294967295
* @param    length 指定数字的长度，范围：0~10
* @return
*******************************************************************
*/
void OledShowLargeNum(int16_t x, int16_t y, uint32_t number, uint8_t length)
{
	OLED_SetHead();
	for (uint8_t i = 0; i < length; i++)		// 遍历数字的每一位							
	{
		/* 调用OLED_ShowChar函数，依次显示每个数字 */
		/* Number / OLED_Pow(10, Length - i - 1) % 10 可以十进制提取数字的每一位 */
		/* + '0' 可将数字转换为字符格式 */
		OledShowLargeChar(x + i * 16, y, number / (uint32_t)pow(10, length - i - 1) % 10 + '0');
	}
}

/**
*******************************************************************
* @function OLED显示有符号数字（十进制，整数）
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    number 指定要显示的数字，范围：-2147483648~2147483647
* @param    length 指定数字的长度，范围：0~10
* @return
*******************************************************************
*/
void OledShowSignedNum(int16_t x, int16_t y, int32_t number, uint8_t length)
{
	uint8_t i;
	uint32_t Number1;
	
	if (number >= 0)						// 数字大于等于0
	{
		OledShowChar(x, y, '+');			// 显示+号
		Number1 = number;					// Number1直接等于Number
	}
	else									// 数字小于0
	{
		OledShowChar(x, y, '-');			// 显示-号
		Number1 = -number;					// Number1等于Number取负
	}
	
	for (i = 0; i < length; i++)			// 遍历数字的每一位								
	{
		/* 调用OLED_ShowChar函数，依次显示每个数字 */
		/* Number1 / OLED_Pow(10, Length - i - 1) % 10 可以十进制提取数字的每一位 */
		/* + '0' 可将数字转换为字符格式 */
		OledShowChar(x + (i + 1) * 8, y, Number1 / (uint32_t)pow(10, length - i - 1) % 10 + '0');
	}
}

/**
*******************************************************************
* @function OLED显示浮点数字（十进制，小数）
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    number 指定要显示的数字，范围：-4294967295.0~4294967295.0
* @param    length 指定数字的长度，范围：0~10
* @param    fraLength 指定数字的小数位长度，范围：0~9，小数进行四舍五入显示
* @return
*******************************************************************
*/
void OledShowFloatNum(int16_t x, int16_t y, double number, uint8_t intLength, uint8_t fraLength)
{
	uint32_t powNum, intNum, fraNum;
	
	if (number >= 0)						// 数字大于等于0
	{
		OledShowChar(x, y, '+');			// 显示+号
	}
	else									// 数字小于0
	{
		OledShowChar(x, y, '-');			// 显示-号
		number = -number;					// Number取负
	}
	
	/* 提取整数部分和小数部分 */
	intNum = number;						// 直接赋值给整型变量，提取整数
	number -= intNum;						// 将Number的整数减掉，防止之后将小数乘到整数时因数过大造成错误
	powNum = (uint32_t)pow(10, fraLength);	// 根据指定小数的位数，确定乘数
	fraNum = round(number * powNum);		// 将小数乘到整数，同时四舍五入，避免显示误差
	intNum += fraNum / powNum;				// 若四舍五入造成了进位，则需要再加给整数
	
	/*显示整数部分*/
	OledShowNum(x + 8, y, intNum, intLength);
	
	/*显示小数点*/
	OledShowChar(x + (intLength + 1) * 8, y, '.');
	
	/*显示小数部分*/
	OledShowNum(x + (intLength + 2) * 8, y, fraNum, fraLength);
}

/**
*******************************************************************
* @function OLED显示汉字串
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    Chinese 指定要显示的汉字串，范围：必须全部为汉字或者全角字符，不要加入任何半角字符
*           显示的汉字需要在Oled_DrvData.c里的OLED_CF16x16数组定义
* @param    length 指定数字的长度，范围：0~10
* @param    fraLength 指定数字的小数位长度，范围：0~9，小数进行四舍五入显示
* @return
*******************************************************************
*/
void OledShowChinese(int16_t x, int16_t y, const char *chinese)
{
	uint8_t pChinese = 0;
	uint8_t pIndex;
	uint8_t i;
	char SingleChinese[OLED_CHN_CHAR_WIDTH + 1] = {0};				
	OLED_SetHead();
	for (i = 0; chinese[i] != '\0'; i ++)		// 遍历汉字串
	{
		SingleChinese[pChinese] = chinese[i];	// 提取汉字串数据到单个汉字数组
		pChinese ++;							// 计次自增
		
		/* 当提取次数到达OLED_CHN_CHAR_WIDTH时，即代表提取到了一个完整的汉字 */
		if (pChinese >= OLED_CHN_CHAR_WIDTH)
		{
			pChinese = 0;		//计次归零
			
			/*遍历整个汉字字模库，寻找匹配的汉字*/
			/*如果找到最后一个汉字（定义为空字符串），则表示汉字未在字模库定义，停止寻找*/
			for (pIndex = 0; strcmp(OLED_CF16x16[pIndex].Index, "") != 0; pIndex ++)
			{
				/*找到匹配的汉字*/
				if (strcmp(OLED_CF16x16[pIndex].Index, SingleChinese) == 0)
				{
					break;		//跳出循环，此时pIndex的值为指定汉字的索引
				}
			}
			
			/*将汉字字模库OLED_CF16x16的指定数据以16*16的图像格式显示*/
			OledShowImage(x + ((i + 1) / OLED_CHN_CHAR_WIDTH - 1) * 16, y, 16, 16, OLED_CF16x16[pIndex].Data);
		}
	}
}

/**
*******************************************************************
* @function OLED使用printf函数打印格式化字符串
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    format 指定要显示的格式化字符串，范围：ASCII码可见字符组成的字符串
* @param    ... 格式化字符串参数列表
* @return
*******************************************************************
*/
void OledPrintf(int16_t X, int16_t Y, char *format, ...)
{
	char String[256];						//定义字符数组
	va_list arg;							//定义可变参数列表数据类型的变量arg
	va_start(arg, format);					//从format开始，接收参数列表到arg变量
	vsprintf(String, format, arg);			//使用vsprintf打印格式化字符串和参数列表到字符数组中
	va_end(arg);							//结束变量arg
	OledShowString(X, Y, String);			//OLED显示字符数组（字符串）
}

/**
*******************************************************************
* @function OLED显示十六进制数字（十六进制，正整数）
* @param    x 指定字符左上角的横坐标，屏幕区域：0~127
* @param    y 指定字符左上角的纵坐标，屏幕区域：0~63
* @param    num 指定要显示的数字，范围：0x00000000~0xFFFFFFFF
* @param    length 指定数字的长度，范围：0~8
* @param    fontSize 指定字体大小
* @return
*******************************************************************
*/
void OledShowHexNum(int16_t x, int16_t y, uint32_t num, uint8_t length, uint8_t fontSize)
{
	uint8_t i, SingleNumber;
	for (i = 0; i < length; i++)		//遍历数字的每一位
	{
		/*以十六进制提取数字的每一位*/
		SingleNumber = num / OledPow(16, length - i - 1) % 16;
		
		if (SingleNumber < 10)			//单个数字小于10
		{
			/*调用OLED_ShowChar函数，显示此数字*/
			/*+ '0' 可将数字转换为字符格式*/
			OledShowCharFontSize(x + i * fontSize, y, SingleNumber + '0', fontSize);
		}
		else							//单个数字大于10
		{
			/*调用OLED_ShowChar函数，显示此数字*/
			/*+ 'A' 可将数字转换为从A开始的十六进制字符*/
			OledShowCharFontSize(x + i * fontSize, y, SingleNumber - 10 + 'A', fontSize);
		}
	}
}

/**
***********************************************************
* @brief OLED显示UID数组（4字节，十六进制显示）
* @param x       起始横坐标
* @param y       起始纵坐标
* @param uid     指向UID数组（长度为4）
* @param fontSize 字体大小（宽度应为8的倍数）
* @return 
***********************************************************
*/
void OledShowUID(int16_t x, int16_t y, const uint8_t* uid, uint8_t fontSize)
{
    for (uint8_t i = 0; i < 4; i++) 
    {
        // 每个字节显示为两位十六进制
        OledShowHexNum(x + i * (fontSize * 2), y, uid[i], 2, fontSize);
    }
}

/**
*******************************************************************
* @function OLED模块初始化
* @param  
* @return   
*******************************************************************
*/
void OledDrvInit(void)
{
	/* 写入一系列的命令，对OLED进行初始化配置 */
	OledWriteCommand(0xAE);		//设置显示开启/关闭，0xAE关闭，0xAF开启
	
	OledWriteCommand(0xD5);		// 设置显示时钟分频比/振荡器频率
	OledWriteCommand(0x80);		// 0x00~0xFF
	
	OledWriteCommand(0xA8);		// 设置多路复用率
	OledWriteCommand(0x3F);		// 0x0E~0x3F
	
	OledWriteCommand(0xD3);		// 设置显示偏移
	OledWriteCommand(0x00);		// 0x00~0x7F
	
	OledWriteCommand(0x40);		// 设置显示开始行，0x40~0x7F
	
	OledWriteCommand(0xA1);		// 设置左右方向，0xA1正常，0xA0左右反置
	
	OledWriteCommand(0xC8);		// 设置上下方向，0xC8正常，0xC0上下反置

	OledWriteCommand(0xDA);		// 设置COM引脚硬件配置
	OledWriteCommand(0x12);
	
	OledWriteCommand(0x81);		// 设置对比度
	OledWriteCommand(0xCF);		// 0x00~0xFF

	OledWriteCommand(0xD9);		// 设置预充电周期
	OledWriteCommand(0xF1);

	OledWriteCommand(0xDB);		// 设置VCOMH取消选择级别
	OledWriteCommand(0x30);

	OledWriteCommand(0xA4);		// 设置整个显示打开/关闭

	OledWriteCommand(0xA6);		// 设置正常/反色显示，0xA6正常，0xA7反色

	OledWriteCommand(0x8D);		// 设置充电泵
	OledWriteCommand(0x14);

	OledWriteCommand(0xAF);		// 开启显示

	OledClear();				//清空显存数组
	OledUpdate();				//更新显示，清屏，防止初始化后未显示内容时花屏	
}
