#include "bsp_oled.h"
#include <stdint.h>
#include "main.h"
#include "cmsis_os.h"
#include "can.h"
#include "i2c.h"
#include "usart.h"
#include "gpio.h"

///oled写单个控制命令:给命令解释器,进行开关显示（0xAE/0xAF）、设置页号/列号、开启电荷泵、调整亮度等
void OLED_WriteCmd(uint8_t cmd) {
HAL_I2C_Mem_Write(&hi2c1, OLED_I2C_ADDR, 0x00, I2C_MEMADD_SIZE_8BIT, &cmd, 1, 100);
}

///oled写像素数据:给GDDRAM（显存）,写字符点阵、画图片等
void OLED_WriteData(uint8_t data) {
HAL_I2C_Mem_Write(&hi2c1, OLED_I2C_ADDR, 0x40, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
}

///定位
void OLED_SetPos(uint8_t page, uint8_t col) {
if (page >= 8 || col >= 128) {
return;                          
}
uint8_t col_low  = col % 16;         
uint8_t col_high = col / 16;         
OLED_WriteCmd(0xB0 + page);          
OLED_WriteCmd(0x00 + col_low);       
OLED_WriteCmd(0x10 + col_high);      
}

