#ifndef __APP_UI_H 
#define __APP_UI_H 
#include "app_proto.h"

///当前页面的标识符
typedef enum{
    PAGE_MAIN_MENU = 0,
    PAGE_FUNC1_LIVE,
    PAGE_FUNC2_SUBMENU,
    PAGE_FUNC2_RECORD,
    PAGE_FUNC2_READ,
    PAGE_FUNC3_UPLOAD,
    PAGE_SHOW_BITMAP,
    PAGE_CNT
}PageId_t;

void UI_TaskLoop(void);
void UART1_SendStr(const char *str);

#endif
