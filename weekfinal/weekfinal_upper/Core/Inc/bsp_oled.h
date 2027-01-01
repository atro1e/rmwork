#ifndef __BSP_OLED_H__
#define __BSP_OLED_H__

#include <stdint.h>

#define OLED_I2C_ADDR 0x78

/* 基础与直接写屏函数 */
void OLED_WriteCmd(uint8_t cmd);
void OLED_WriteData(uint8_t data);
void OLED_SetPos(uint8_t page, uint8_t col);
void OLED_Clear(void);
void OLED_Init(void);
void OLED_ShowChar8x16(uint8_t page, uint8_t col, char ch);
void OLED_ShowString8x16(uint8_t page, uint8_t col, const char *str);

/* 1KB 本地显存缓存函数（在 bsp_oled.c 补齐实现后即可直接调用） */
void OLED_BufClear(void);
void OLED_BufDrawPixel(uint8_t x, uint8_t y, uint8_t on);
void OLED_BufShowChar8x16(uint8_t page, uint8_t col, char ch, uint8_t invert);
void OLED_BufShowString8x16(uint8_t page, uint8_t col, const char *str, uint8_t invert);
void OLED_BufShowChar6x8(uint8_t page, uint8_t col, char ch, uint8_t invert);
void OLED_BufShowString6x8(uint8_t page, uint8_t col, const char *str, uint8_t invert);
void OLED_BufDrawBitmap(uint8_t page0, uint8_t col0, uint8_t w, uint8_t h, const uint8_t *bmp);
void OLED_Refresh(void);

#endif /* __BSP_OLED_H__ */
