#include "bsp_key.h"
#include "main.h"

typedef struct {
    /// e.g:KEY_CONFIRM
    KeyId_t KeyId;
    /// e.g:GPIOA
    GPIO_TypeDef *GPIO_PORT;
    /// e.g:	GPIO_PIN_0
    uint16_t GPIO_PIN;
    /// e.g:0
    uint8_t state;
} KeyObj_t;

/// 0=KEY_SELECT;1=KEY_CONFIRM;2=KEY_BACK
static KeyObj_t s_keys[KEY_COUNT] = {
    {KEY_SELECT, GPIOB, GPIO_PIN_0, 0}, {KEY_CONFIRM, GPIOB, GPIO_PIN_1, 0}, {KEY_BACK, GPIOB, GPIO_PIN_12, 0}};

    ///"返回值"是消息队列的内容,输入是直接读引脚
void Key_ScanOnce(void)
{
    for (uint8_t i = 0; i < KEY_COUNT; i++) {

        // 本部分只检查电平 不直接影响状态(state)
        uint8_t is_reset = 0;
        if (HAL_GPIO_ReadPin(s_keys[i].GPIO_PORT, s_keys[i].GPIO_PIN) == GPIO_PIN_RESET) {
            is_reset = 1;
        }
        switch (s_keys[i].state) {
        case 0: { // 等第一次按下阶段
            if (is_reset == 1) {
                s_keys[i].state = 1;
            }
            break;
        }
        case 1: { // 20ms的等消抖阶段
            if (is_reset == 1) {
                //发送按键按下的信号
                osMessageQueuePut(keyQueueHandle, &s_keys[i].KeyId, 0, 0);
                s_keys[i].state = 2;
            } else {
                s_keys[i].state = 0;
            }
            break;
        }
        case 2: { // 等抬手阶段
            if (is_reset == 0) {
                s_keys[i].state = 0;
            }
            break;
        }
        }
    }
}
