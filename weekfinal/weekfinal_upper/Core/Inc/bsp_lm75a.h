#ifndef __bsp_lm75a_h
#define __bsp_lm75a_h

#include <stdint.h>
#include "stm32f1xx_hal.h"

HAL_StatusTypeDef LM75A_ReadRaw(int16_t *out_raw) ;
float LM75A_RawToFloat(int16_t raw);

#endif
