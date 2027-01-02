#include "app_ui.h"
#include "bsp_oled.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>

/// 当前的页面,默认是PAGE_MAIN_MENU
static PageId_t s_cur_page = PAGE_MAIN_MENU;
/// 主菜单PAGE_MAIN_MENU当前的光标位置 0 = 1.Live Temp ; 1 = 2.Flash Log ; 2 = 3.PC Upload;
static uint8_t s_main_cursor = 0;
/// BOOL;按需刷新屏幕,如果屏幕有内容需要变动就置1把屏幕刷新
static uint8_t s_need_draw = 1;
/// 获取基准时间,static 特性使得需要初始化函数来初始化变量
static uint32_t s_last_sec_tick = 0;

/// BOOL;对于功能1实时温度页面 PAGE_FUNC1_LIVE 的变量,若置1就是"冻住了屏幕画面,即使仍在测温也不再动屏幕内容"
static uint8_t s_f1_paused = 0;
/// 任务一当前屏幕上显示的温度(被冻住了)
static float s_f1_shown_temp = 0.0f;

/// 任务三10秒的倒计时,从10开始到0
static uint8_t s_f3_left = 10;
/// 任务三上传时显示的温度
static float s_f3_shown_temp = 0.0f;

/// 三个一级子菜单 名字 字面串的 数组
static const char *s_main_names[3] = {"1.Live Temp", "2.Flash Log", "3.PC Upload"};

/*
建议放在 UI_TaskLoop() 开头执行（或者改成 static 私有函数在 UI_TaskLoop() 里调）
不要把它暴露出去在 main.c 里调。
因为 main.c 执行时 FreeRTOS 调度器（osKernelStart()）还没启动，系统的毫秒心跳还没开始跑；
直接把 s_last_sec_tick = osKernelGetTickCount(); 放在 UI_TaskLoop() 进 for(;;) 之前的初始化区里（和 OLED_Init()
放一起），既能保证系统时钟已经跑起来了，又不用在 app_ui.h 里多加一条声明。
*/

/// 向UART发送字符串str,硬编码UART1 (哈哈哈硬编码硬编码小菜狗)
void UART1_SendStr(const char *str)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)str, strlen(str), 100);
}

/// 用互斥锁快速读取结构体里面的温度,只取温度之后复杂的的发送操作之类的再说
static TempData_t UI_ReadTempSnapshot(void)
{
    TempData_t snap = {0.0f, 0, 0};
    if (osMutexAcquire(g_tempMutex, 20) == osOK) {
        // 在这里干活
        /*一个不佳的写法是这样,不如整体复制
        snap.cur_temp = g_temp_data.cur_temp;
        snap.raw_temp = g_temp_data.raw_temp;
        snap.is_valid = g_temp_data.is_valid;
        */
        snap = g_temp_data;
        osMutexRelease(g_tempMutex); // 赶紧关锁
    }
    return snap;
}

/// 页面跳转:只要发生了页面跳转(跳转到next_page),就调用这个函数
static void Page_Enter(PageId_t next_page)
{
    s_cur_page = next_page;
    if (next_page == PAGE_FUNC1_LIVE) {
        s_f1_paused = 0; // 要更新屏幕,不能冻住了
        TempData_t temp = UI_ReadTempSnapshot();
        s_f1_shown_temp = temp.cur_temp;
    } else if (next_page == PAGE_FUNC3_UPLOAD) {
        s_f3_left = 10;
        TempData_t temp = UI_ReadTempSnapshot();
        s_f3_shown_temp = temp.cur_temp;
    }
    s_need_draw = 1;                          // 切换页面以后显然需要重画屏幕
    s_last_sec_tick = osKernelGetTickCount(); // 切换页面后同步功能三的倒计时
}

/// 按键分发状态机:由当前的页面决定页面按键变化逻辑
static void Page_OnKey(KeyId_t key)
{
    switch (s_cur_page) {
    /// 主页面只有SELECT CONFIRM有操作逻辑 BACK为空
    case PAGE_MAIN_MENU: {
        switch (key) {
        case KEY_SELECT: {
            s_main_cursor = (s_main_cursor + 1) % 3; // 0变1 1变2 2变0
            s_need_draw = 1;
            break;
        }
        case KEY_CONFIRM: {
            switch (s_main_cursor) {
            case 0: // 魔法数字;这里本来应该是对于"UI上最上面的光标"
                Page_Enter(PAGE_FUNC1_LIVE);
                break;

            case 1:
                break; // 目前还只做了两个子选项 即功能一三 功能二下板等之后在做,这里先空着

            case 2:
                Page_Enter(PAGE_FUNC3_UPLOAD);
                break;
            }
        }
        default:
            break;
        }
        break;
    }

    /// 功能一页面仅CONFIRM BACK有操作逻辑 其余为空
    case PAGE_FUNC1_LIVE: {
        switch (key) {
        case KEY_CONFIRM:
            s_f1_paused = (s_f1_paused + 1) % 2; // CONFIRM键实现"冻住"和"解冻"交替
            s_need_draw = 1;
            s_last_sec_tick = osKernelGetTickCount();
            break;

        case KEY_BACK:
            Page_Enter(PAGE_MAIN_MENU);
            break;
        default:
            break;
        }
        break;
    }

    case PAGE_FUNC3_UPLOAD: {
        if (key == KEY_BACK) {
            Page_Enter(PAGE_MAIN_MENU);
        } else {
            ;
        }
    }

    default: 
        break;
    }
}

static void Page_Draw(void)
{
    OLED_BufClear();

    switch (s_cur_page) {
    case PAGE_MAIN_MENU:
        ////静态元素区
        //中央大字
        for (uint8_t i = 0; i < 3; i++){
            char str[30] = {0};
            snprintf(str, sizeof(str), "%s",s_main_names[i]);
            OLED_BufShowString8x16(2 * i,20,str,0);
        }
        //右下角的选项小字 "SEL:Move  OK:Enter"
        OLED_BufShowString6x8(7,56,"SEL:Move  OK:Enter", 0);

        ////动态元素区
        //中央大字前的光标
        OLED_BufShowChar8x16(s_main_cursor * 2, 8, '>', 1);

        break;
    case PAGE_FUNC1_LIVE:
        ///静态元素区:
        //左上角 Live Temp
        OLED_BufShowString8x16(0, 0, "Live Temp", 0);
        //右下角的选项小字 "SEL:Move  OK:Enter"
        OLED_BufShowString6x8(7,56,"SEL:Move  OK:Enter", 0);

        //
    }

    OLED_Refresh();
}