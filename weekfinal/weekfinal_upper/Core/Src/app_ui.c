#include "app_ui.h"
#include "bsp_oled.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>

///当前的页面,默认是PAGE_MAIN_MENU
static PageId_t s_cur_page = PAGE_MAIN_MENU;
///主菜单PAGE_MAIN_MENU当前的光标位置 0 = 1.Live Temp ; 1 = 2.Flash Log ; 2 = 3.PC Upload;
static uint8_t s_main_cursor = 0;
///BOOL;按需刷新屏幕,如果屏幕有内容需要变动就置1把屏幕刷新
static uint8_t s_need_draw = 1;
///获取基准时间,static 特性使得需要初始化函数来初始化变量
static uint32_t s_last_sec_tick = 0;

///BOOL;对于功能1实时温度页面 PAGE_FUNC1_LIVE 的变量,若置1就是"冻住了屏幕画面,即使仍在测温也不再动屏幕内容"
static uint8_t s_f1_paused = 0;
///任务一当前屏幕上显示的温度(被冻住了)
static float s_f1_shown_temp = 0.0f;

///任务三10秒的倒计时,从10开始到0
static uint8_t s_f3_left = 10; 
///任务三上传时显示的温度
static 


/*
建议放在 UI_TaskLoop() 开头执行（或者改成 static 私有函数在 UI_TaskLoop() 里调）
不要把它暴露出去在 main.c 里调。
因为 main.c 执行时 FreeRTOS 调度器（osKernelStart()）还没启动，系统的毫秒心跳还没开始跑；
直接把 s_last_sec_tick = osKernelGetTickCount(); 放在 UI_TaskLoop() 进 for(;;) 之前的初始化区里（和 OLED_Init() 放一起），既能保证系统时钟已经跑起来了，又不用在 app_ui.h 里多加一条声明。
*/
void Init_app_ui(void)
{
    s_last_sec_tick = osKernelGetTickCount();
}

