/* USER CODE BEGIN Header */
/**
******************************************************************************
* File Name          : freertos.c
* Description        : Code for freertos applications
******************************************************************************
* @attention
*
* Copyright (c) 2026 STMicroelectronics.
* All rights reserved.
*
* This software is licensed under terms that can be found in the LICENSE file
* in the root directory of this software component.
* If no LICENSE file comes with this software, it is provided AS-IS.
*
******************************************************************************
*/
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_proto.h"
#include "bsp_oled.h"
#include "bsp_key.h"
#include "bsp_lm75a.h"
#include "app_ui.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
TempData_t g_temp_data = {0};

osMutexId_t g_tempMutex = NULL;
osMutexId_t g_histMutex = NULL;
osMutexId_t g_canTxMutex = NULL;

/// 按键队列，存放 KeyId_t
osMessageQueueId_t keyQueueHandle = NULL;

/// 双通道统一收包队列，存放 LinkPacket_t
osMessageQueueId_t linkRxQueueHandle = NULL;

/// ACK 回执队列，存放 uint8_t
osMessageQueueId_t ackQueueHandle = NULL;
/* USER CODE END Variables */

/* Definitions for KeyTask */
osThreadId_t KeyTaskHandle;
const osThreadAttr_t KeyTask_attributes = {
    .name = "KeyTask",
    .stack_size = 128 * 4,
    .priority = (osPriority_t)osPriorityNormal,
};
/* Definitions for LinkRxTask */
osThreadId_t LinkRxTaskHandle;
const osThreadAttr_t LinkRxTask_attributes = {
    .name = "LinkRxTask",
    .stack_size = 256 * 4,
    .priority = (osPriority_t)osPriorityAboveNormal,
};
/* Definitions for UiTask */
osThreadId_t UiTaskHandle;
const osThreadAttr_t UiTask_attributes = {
    .name = "UiTask",
    .stack_size = 256 * 4,
    .priority = (osPriority_t)osPriorityNormal,
};
/* Definitions for TempTask */
osThreadId_t TempTaskHandle;
const osThreadAttr_t TempTask_attributes = {
    .name = "TempTask",
    .stack_size = 128 * 4,
    .priority = (osPriority_t)osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartKeyTask(void *argument);
void StartLinkRxTask(void *argument);
void StartUiTask(void *argument);
void StartTempTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
 * @brief  FreeRTOS initialization
 * @param  None
 * @retval None
 */
void MX_FREERTOS_Init(void)
{
    /* USER CODE BEGIN Init */

    /* USER CODE END Init */

    /* USER CODE BEGIN RTOS_MUTEX */
    /* add mutexes, ... */
    g_tempMutex = osMutexNew(NULL);
    g_histMutex = osMutexNew(NULL);
    g_canTxMutex = osMutexNew(NULL);
    /* USER CODE END RTOS_MUTEX */

    /* USER CODE BEGIN RTOS_SEMAPHORES */
    /* add semaphores, ... */
    /* USER CODE END RTOS_SEMAPHORES */

    /* USER CODE BEGIN RTOS_TIMERS */
    /* start timers, add new ones, ... */
    /* USER CODE END RTOS_TIMERS */

    /* USER CODE BEGIN RTOS_QUEUES */
    /* add queues, ... */
    keyQueueHandle = osMessageQueueNew(16, sizeof(KeyId_t), NULL);
    linkRxQueueHandle = osMessageQueueNew(16, sizeof(LinkPacket_t), NULL);
    ackQueueHandle = osMessageQueueNew(16, sizeof(uint8_t), NULL);
    /* USER CODE END RTOS_QUEUES */

    /* Create the thread(s) */
    /* creation of KeyTask */
    KeyTaskHandle = osThreadNew(StartKeyTask, NULL, &KeyTask_attributes);

    /* creation of LinkRxTask */
    LinkRxTaskHandle = osThreadNew(StartLinkRxTask, NULL, &LinkRxTask_attributes);

    /* creation of UiTask */
    UiTaskHandle = osThreadNew(StartUiTask, NULL, &UiTask_attributes);

    /* creation of TempTask */
    TempTaskHandle = osThreadNew(StartTempTask, NULL, &TempTask_attributes);

    /* USER CODE BEGIN RTOS_THREADS */
    /* add threads, ... */
    /* USER CODE END RTOS_THREADS */

    /* USER CODE BEGIN RTOS_EVENTS */
    /* add events, ... */
    /* USER CODE END RTOS_EVENTS */
}

/* USER CODE BEGIN Header_StartKeyTask */
/**
 * @brief  Function implementing the KeyTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartKeyTask */
void StartKeyTask(void *argument)
{
    /* USER CODE BEGIN StartKeyTask */
    /* Infinite loop */
    for (;;) {
        Key_ScanOnce();
        osDelay(20);
    }
    /* USER CODE END StartKeyTask */
}

/* USER CODE BEGIN Header_StartLinkRxTask */
/**
 * @brief Function implementing the LinkRxTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartLinkRxTask */
void StartLinkRxTask(void *argument)
{
    /* USER CODE BEGIN StartLinkRxTask */
    /* Infinite loop */
    for (;;) {
        osDelay(1);
    }
    /* USER CODE END StartLinkRxTask */
}

/* USER CODE BEGIN Header_StartUiTask */
/**
 * @brief Function implementing the UiTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartUiTask */
void StartUiTask(void *argument)
{
    /* USER CODE BEGIN StartUiTask */
        /* Infinite loop */
        for (;;)
    {
        UI_TaskLoop();
        osDelay(1);
    }
    /* USER CODE END StartUiTask */
}

/* USER CODE BEGIN Header_StartTempTask */
/**
 * @brief Function implementing the TempTask thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartTempTask */
void StartTempTask(void *argument)
{
    /* USER CODE BEGIN StartTempTask */
    /* Infinite loop */
    for (;;) {
        int16_t raw = 0;
        if (LM75A_ReadRaw(&raw) == HAL_OK) {
            float floatData = LM75A_RawToFloat(raw); // 返回值是真的函数
            /// 开启互斥锁
            if (osMutexAcquire(g_tempMutex, 20) == osOK) {
                /// 互斥锁内
                g_temp_data.raw_temp = raw;
                g_temp_data.cur_temp = floatData;
                g_temp_data.is_valid = 1;
                osMutexRelease(g_tempMutex);
            }
        }
        osDelay(500);
    }
    /* USER CODE END StartTempTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */
