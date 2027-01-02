#ifndef __APP_PROTO_H   // 1. 问编译器：有没有定义过 __APP_PROTO_H 这个标签？
#define __APP_PROTO_H   // 2. 如果没有，立刻贴上这个标签，然后正常编译下面的内容

#include <stdint.h>
#include "cmsis_os.h"

/////////////////////////////////////////////////////////////////////////////////
///CAN阶段
///CAN ID
#define CAN_ID_UP_TO_DOWN 0x110U
#define CAN_ID_DOWN_TO_UP 0x120U

///扩展任务2 备用串口帧头
#define UART2_HEAD_0 0xAAU
#define UART2_HEAD_1 0x55U

///板卡角色
#define BOARD_ROLE_UPPER 1
//#define BOARD_ROLE_LOWER 2

///双板通信两个路子:主CAN 和 UART
typedef enum{
    CH_CAN = 0,
    CH_UART2  ,
}LinkCh_t;

///双通道统一业务包结构体:两板发包携带的内容
typedef struct{
    ///数据来自CAN / UART2
    LinkCh_t src;
    ///发送的命令,和ProtoCmd_t的命令一一对应
    uint8_t  cmd;
    ///防重放与核对回执的包序号
    uint8_t  seq;
    ///历史记录下标 idx = index 用来标明当前传的是 5 条历史温度里的第几条（用不到下标的命令填 0）
    uint8_t  idx;
    ///原始数据的高位
    uint8_t  raw_hi;
    ///原始数据的低位
    uint8_t  raw_lo;
}LinkPacket_t;


/////////////////////////////////////////////////////////////////////////////////
///enum阶段 
///上下板通信命令(Proto:Protocol 协议)
typedef enum {
    ///上板 → 下板，要求写入第 idx（0～4）条原始温度
    CMD_WRITE_TEMP = 0x01,
    ///上板 → 下板，请求按顺序回传 5 条历史温度
    CMD_READ_HIST        ,
    ///CMD_HIST_ITEM (0x03)：下板 → 上板，回传第 idx（0～4）条历史温度
    CMD_HIST_ITEM        ,
    ///CMD_ACK (0x04)：双向通用回执，确认已经收到编号为 seq 的包
    CMD_ACK              ,
    ///CMD_NO_DATA (0x05)：下板 → 上板，通知上板 Flash 为空或校验无效，当前没有历史数据
    CMD_NO_DATA          ,
}ProtoCmd_t;

///温度数据
typedef struct{
    ///给“显示和打印”用 存放已经换算好的摄氏度小数（比如 25.375f）
    float   cur_temp;
    ///LM75A 传来的原始11位有符号整数
    int16_t raw_temp;
    ///防止刚开机显示假温度0,1代表数据有效,0就是无效
    uint8_t is_valid;
}TempData_t;

///物理按键枚举 
typedef enum{
    KEY_SELECT  = 0,
    KEY_CONFIRM = 1,
    KEY_BACK    = 2,
    ///////////////////////有效的就是前三个 最后一个是按键总数
    KEY_COUNT   = 3
}KeyId_t;


/////////////////////////////////////////////////////////////////////////////////
///RTOS阶段
///双通道统一收包队列，专门用来存放 LinkPacket_t 结构体
extern osMessageQueueId_t linkRxQueueHandle;
extern osMutexId_t g_canTxMutex;

#ifdef BOARD_ROLE_UPPER 
extern osMessageQueueId_t keyQueueHandle;
extern osMessageQueueId_t ackQueueHandle;

extern osMutexId_t g_tempMutex;
extern osMutexId_t g_histMutex;

extern TempData_t g_temp_data;
#endif
/////////////////////////////////////////////////////////////////////////////////
///杂项

///下板传来的历史记录数量
#define HIST_RECORD_COUNT 5U
#endif                  // 3. 保护范围到此结束
