#include "bsp_oled.h"
#include "can.h"
#include "cmsis_os.h"
#include "gpio.h"
#include "i2c.h"
#include "main.h"
#include "oledfont.h"
#include "usart.h"
#include <string.h>

static const uint8_t s_oled_init_cmds[] = {
    0xAE,       // 关闭显示
    0xD5, 0x80, // 设置默认时钟分频
    0xA8, 0x3F, // 设置总行数 = 64 行（0x3F + 1）
    0xD3, 0x00, // 显示偏移为 0
    0x40,       // 起始行为第 0 行
    0x8D, 0x14, // 开启内部电荷泵
    0x20, 0x02, // 设为页寻址模式
    0xA1, 0xC8, // 左右、上下正常扫描方向
    0xDA, 0x12, // 128x64 硬件引脚配置
    0x81, 0xCF, // 设置亮度对比度
    0xD9, 0xF1, // 设置预充电周期
    0xDB, 0x40, // 设置 VCOMH 电平
    0xA4,       // 按显存内容正常显示
    0xA6,       // 正常黑底白字（0xA7 为整屏反色）
    0xAF        // 开启显示
};

// 全局静态 1KB 显存数组（位于全局静态区，占 20KB SRAM 中的 1KB，不要放在任务函数内部）
static uint8_t s_oled_buf[8][128];

/// oled写单个控制命令:给命令解释器,进行开关显示（0xAE/0xAF）、设置页号/列号、开启电荷泵、调整亮度等
void OLED_WriteCmd(uint8_t cmd) {
  HAL_I2C_Mem_Write(&hi2c1, OLED_I2C_ADDR, 0x00, I2C_MEMADD_SIZE_8BIT, &cmd, 1,
                    100);
}

/// oled写像素数据:给GDDRAM（显存）,写字符点阵、画图片等
void OLED_WriteData(uint8_t data) {
  HAL_I2C_Mem_Write(&hi2c1, OLED_I2C_ADDR, 0x40, I2C_MEMADD_SIZE_8BIT, &data, 1,
                    100);
}

/// 将内部指针定位到(页,栏)
void OLED_SetPos(uint8_t page, uint8_t col) {
  if (page >= 8 || col >= 128) {
    return;
  }
  uint8_t col_low = col % 16;
  uint8_t col_high = col / 16;
  OLED_WriteCmd(0xB0 + page);
  OLED_WriteCmd(0x00 + col_low);
  OLED_WriteCmd(0x10 + col_high);
}

/// 直接法将整个OLED的显存置0(无视本地显存,存在问题)
void OLED_Clear(void) {
  for (uint8_t page = 0; page < 8; page++) {
    OLED_SetPos(page, 0);
    // 定位到本页第 0 列
    for (uint8_t col = 0; col < 128; col++) {
      OLED_WriteData(0x00);
      // 连写 128 字节 0x00 熄灭本页全部像素
    }
  }
}

void OLED_Init(void) {
  HAL_Delay(100);
  uint32_t count = sizeof(s_oled_init_cmds);
  for (uint32_t i = 0; i < count; i++) {
    OLED_WriteCmd(s_oled_init_cmds[i]);
  }
  OLED_Clear(); // 清除刚上电时候的随机噪点
}

///在(page,col)画单个大小为8*16的字符ch(使用缓存版),1使用反白
void OLED_BufShowChar8x16(uint8_t page, uint8_t col, char ch, uint8_t invert) {
    if (page > 6 || col > 120 || ch < ' ' || ch > '~') { return; }
    uint8_t idx = (uint8_t)(ch - ' ');
    for (uint8_t i = 0; i < 8; i++) {
        uint8_t top_byte = F8x16[idx][i];
        uint8_t bot_byte = F8x16[idx][i + 8];
        if (invert == 1) {
            top_byte = (uint8_t)(~top_byte);    // 反白高亮
            bot_byte = (uint8_t)(~bot_byte);
        }
        s_oled_buf[page][col + i]     = top_byte;
        s_oled_buf[page + 1][col + i] = bot_byte;
    }
}

///在(page,col)画大小为8*16的字符串str(使用缓存版),1使用反白
void OLED_BufShowString8x16(uint8_t page, uint8_t col, const char *str, uint8_t invert) {
    uint8_t i = 0;
    while (str[i] != '\0') {
        OLED_BufShowChar8x16(page, col, str[i], invert);
        col = col + 8;
        i++;
    }
}

///在(page,col)画单个大小为的6*8字符ch(使用缓存版)
void OLED_BufShowChar6x8(uint8_t page, uint8_t col, char ch, uint8_t invert) {
    if (page >= 8 || col > 122 || ch < ' ' || ch > '~') { return; }
    uint8_t idx = (uint8_t)(ch - ' ');
    for (uint8_t i = 0; i < 6; i++) {
        uint8_t b = F6x8[idx][i];
        if (invert == 1) { b = (uint8_t)(~b); }
        s_oled_buf[page][col + i] = b;
    }
}


///在(page,col)画大小为6*8的字符串str(使用缓存版)
void OLED_BufShowString6x8(uint8_t page, uint8_t col, const char *str, uint8_t invert) {
    uint8_t i = 0;
    while (str[i] != '\0') {
        OLED_BufShowChar6x8(page, col, str[i], invert);
        col = col + 6;
        i++;
    }
}

///从page0,col0画出的宽为w 高为h(8的整数倍) 驱魔软件给出的数组为bmp的贴图
void OLED_BufDrawBitmap(uint8_t page0, uint8_t col0, uint8_t w, uint8_t h, const uint8_t *bmp) {
    if (col0 >= 128 || bmp == NULL) { return; }
    uint8_t pages = h / 8;
    for (uint8_t p = 0; p < pages; p++) {
        if (page0 + p >= 8) { break; }
        uint8_t copy_w = w;
        if (col0 + w > 128) { copy_w = 128 - col0; }
        memcpy(&s_oled_buf[page0 + p][col0], &bmp[p * w], copy_w);
    }
}

///清空整个显存缓冲区
void OLED_BufClear(void) {
    memset(s_oled_buf, 0x00, sizeof(s_oled_buf));
}

/// 在缓存中点亮(on=1)或熄灭(on=0)单个像素点
void OLED_BufDrawPixel(uint8_t x, uint8_t y, uint8_t on) {
    if (x >= 128 || y >= 64) { return; }
    uint8_t page = y / 8;
    uint8_t bit  = y % 8;
    uint8_t mask = (uint8_t)(1 << bit);
    if (on == 1) {
        s_oled_buf[page][x] |= mask;
    } else {
        s_oled_buf[page][x] &= (uint8_t)(~mask);
    }
}

/// 将 1KB 本地缓存一次性整屏刷入 OLED（每页连发 128 字节）
void OLED_Refresh(void) {
    for (uint8_t page = 0; page < 8; page++) {
        OLED_SetPos(page, 0);
        HAL_I2C_Mem_Write(&hi2c1, OLED_I2C_ADDR, 0x40, I2C_MEMADD_SIZE_8BIT,
                          s_oled_buf[page], 128, 100);
    }
}
