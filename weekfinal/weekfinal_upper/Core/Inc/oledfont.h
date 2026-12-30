#ifndef __OLEDFONT_H__
#define __OLEDFONT_H__

#include <stdint.h>

/*
 * STM32 0.96 寸 OLED (SSD1315 / SSD1306) 标准 ASCII 点阵字库 (0x20 ' ' ~ 0x7E '~'，共 95 字符)
 * 取模格式：阴码 (1=亮, 0=灭) + 列行式 + 逆向 (低位在上 LSB-Top)
 * 与本地 Lopaka 的「8x16 点阵 (F8x16)」/「6x8 点阵 (F6x8)」以及讲义 bsp_oled.c 100% 像素一致。
 *
 * 使用方法（Keil MDK）：
 *   1. 将 oledfont.h 放入 Core/Inc，将 oledfont.c 放入 Core/Src 并加入 Keil 工程编译；
 *   2. 在 bsp_oled.c 顶部添加 #include "oledfont.h"；
 *   3. 两个数组均带 const，存放在 64KB Flash (RO-data) 中，共占 2090 字节 Flash，0 字节 SRAM。
 */

extern const uint8_t F6x8[95][6];
extern const uint8_t F8x16[95][16];

#endif /* __OLEDFONT_H__ */
