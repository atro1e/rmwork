#include "bsp_lm75a.h" // 1. 先包含自己的 .h（顺带引入了 uint8_t/int16_t）
#include "i2c.h"       // 2. 提供 hi2c1/hi2c2，且 i2c.h 内部已经包含了 main.h（HAL_OK、GPIOC 等都在里面）

/// 专心走 I2C 读出那 11 位补码原值写进 *out_raw，返回 HAL_StatusTypeDef
/// 告诉调用方成功还是失败
HAL_StatusTypeDef LM75A_ReadRaw(int16_t *out_raw)
{
    uint8_t buff_arr[2] = {0};
    HAL_StatusTypeDef ret = HAL_I2C_Mem_Read(&hi2c2, 0x48 << 1, 0x00, I2C_MEMADD_SIZE_8BIT, buff_arr, 2, 100);
    if ( ret == HAL_OK) {
        ;
    } else {
        return ret;
    }

    int16_t raw_data = (int16_t)((buff_arr[0] << 8) | buff_arr[1]);
    *out_raw = raw_data >> 5;

    return HAL_OK;
}
/// 纯数学计算，返回 (float)raw * 0.125f
float LM75A_RawToFloat(int16_t raw)
{
    return (float)raw * 0.125f;
}
