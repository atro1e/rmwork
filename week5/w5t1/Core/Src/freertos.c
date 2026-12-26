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
  #include "cmsis_os.h"
  #include "main.h"
  #include "task.h"
  /* Private includes ----------------------------------------------------------*/
  /* USER CODE BEGIN Includes */
  #include "adc.h"
  #include "tim.h"
  #include "usart.h"
  #include "CRCs.h"
  #include <stdio.h>
  #include "string.h"
  /* USER CODE END Includes */

  /* Private typedef -----------------------------------------------------------*/
  /* USER CODE BEGIN PTD */
  typedef enum{
    initialState = 0,
    handCtrl,
    machineCtrl,
  }Mode_t ;
  /* USER CODE END PTD */

  /* Private define ------------------------------------------------------------*/
  /* USER CODE BEGIN PD */

  /* USER CODE END PD */

  /* Private macro -------------------------------------------------------------*/
  /* USER CODE BEGIN PM */

  /* USER CODE END PM */

  /* Private variables ---------------------------------------------------------*/
  /* USER CODE BEGIN Variables */
  volatile float angle = 90;
  volatile float angleTemp = 90;

  volatile Mode_t mode = initialState;

  uint8_t rx_buf = 0;
  uint8_t rxOrder[3];
  uint8_t rxOrderLoc = 0;
  volatile uint8_t isReceived = 0; 


  volatile float angleFromUart = 90;

  /* USER CODE END Variables */

  /* Definitions for InputTask */
  osThreadId_t InputTaskHandle;
  const osThreadAttr_t InputTask_attributes = {
      .name = "InputTask",
      .stack_size = 128 * 4,
      .priority = (osPriority_t)osPriorityNormal,
  };
  /* Definitions for ServoTask */
  osThreadId_t ServoTaskHandle;
  const osThreadAttr_t ServoTask_attributes = {
      .name = "ServoTask",
      .stack_size = 128 * 4,
      .priority = (osPriority_t)osPriorityAboveNormal,
  };
  /* Definitions for CommTask */
  osThreadId_t CommTaskHandle;
  const osThreadAttr_t CommTask_attributes = {
      .name = "CommTask",
      .stack_size = 256 * 4,
      .priority = (osPriority_t)osPriorityNormal,
  };
  /* Definitions for LedTask */
  osThreadId_t LedTaskHandle;
  const osThreadAttr_t LedTask_attributes = {
      .name = "LedTask",
      .stack_size = 128 * 4,
      .priority = (osPriority_t)osPriorityLow,
  };

  /* Private function prototypes -----------------------------------------------*/
  /* USER CODE BEGIN FunctionPrototypes */
  float AdcToAngle(uint16_t adcVal);
  void AdcReadAvg(uint32_t adcVal);
  uint16_t AngleToCCR(float angle);
  void LedShineNhz(uint16_t Nhz);

  /* USER CODE END FunctionPrototypes */

  void StartInputTask(void *argument);
  void StartServoTask(void *argument);
  void StartCommTask(void *argument);
  void StartLedTask(void *argument);

  void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

  /**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
  void MX_FREERTOS_Init(void) {
    /* USER CODE BEGIN Init */

    /* USER CODE END Init */

    /* USER CODE BEGIN RTOS_MUTEX */
    /* add mutexes, ... */
    /* USER CODE END RTOS_MUTEX */

    /* USER CODE BEGIN RTOS_SEMAPHORES */
    /* add semaphores, ... */
    /* USER CODE END RTOS_SEMAPHORES */

    /* USER CODE BEGIN RTOS_TIMERS */
    /* start timers, add new ones, ... */
    /* USER CODE END RTOS_TIMERS */

    /* USER CODE BEGIN RTOS_QUEUES */
    /* add queues, ... */
    /* USER CODE END RTOS_QUEUES */

    /* Create the thread(s) */
    /* creation of InputTask */
    InputTaskHandle = osThreadNew(StartInputTask, NULL, &InputTask_attributes);

    /* creation of ServoTask */
    ServoTaskHandle = osThreadNew(StartServoTask, NULL, &ServoTask_attributes);

    /* creation of CommTask */
    CommTaskHandle = osThreadNew(StartCommTask, NULL, &CommTask_attributes);

    /* creation of LedTask */
    LedTaskHandle = osThreadNew(StartLedTask, NULL, &LedTask_attributes);

    /* USER CODE BEGIN RTOS_THREADS */
    /* add threads, ... */
    /* USER CODE END RTOS_THREADS */

    /* USER CODE BEGIN RTOS_EVENTS */
    /* add events, ... */
    /* USER CODE END RTOS_EVENTS */
  }

  /* USER CODE BEGIN Header_StartInputTask */
  /**
  * @brief  Function implementing the InputTask thread.
  * @param  argument: Not used
  * @retval None
  */
  /* USER CODE END Header_StartInputTask */
  void StartInputTask(void *argument) {
    /* USER CODE BEGIN StartInputTask */
    /* Infinite loop */
    for (;;) {
      /////////ADC 电位器//////////////
      HAL_ADC_Start(&hadc1);
      if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
        uint32_t adc_val = HAL_ADC_GetValue(&hadc1);
        AdcReadAvg(adc_val);
        if (angleTemp - angle > 1.0f || angleTemp - angle < -1.0f) {
          angle = angleTemp;
        }
      }
      /////////ADC END////////////////

      /////////Button Input///////////
      static uint8_t lastKey = GPIO_PIN_SET;
      if (lastKey == GPIO_PIN_SET && HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET) {
        vTaskDelay(pdMS_TO_TICKS(20));
        if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET) {
        mode = (mode + 1) % 3;
        }
      }
      lastKey = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1);
      /////////Button  End////////////
      osDelay(1);
    }
    /* USER CODE END StartInputTask */
  }

  /* USER CODE BEGIN Header_StartServoTask */
  /**
  * @brief Function implementing the ServoTask thread.
  * @param argument: Not used
  * @retval None
  */
  /* USER CODE END Header_StartServoTask */
  void StartServoTask(void *argument) {
    /* USER CODE BEGIN StartServoTask */
    TickType_t lastTime = xTaskGetTickCount();

    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    /* Infinite loop */
    for (;;) {
      switch (mode) {
      case initialState:
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, AngleToCCR(90));
        break;

      case handCtrl: {
        uint16_t ccr = AngleToCCR(angle);
        if (ccr >= 500 && ccr <= 2500) {
          __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, ccr);
        }
        break;
      }

      case machineCtrl: {
        uint16_t ccr = AngleToCCR(angleFromUart);
        if (ccr >= 500 && ccr <= 2500) {
          __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, ccr);
        }
      }
      }
      vTaskDelayUntil(&lastTime, 20);
    }
    /* USER CODE END StartServoTask */
  }

  /* USER CODE BEGIN Header_StartCommTask */
  /**
  * @brief Function implementing the CommTask thread.
  * @param argument: Not used
  * @retval None
  */
  /* USER CODE END Header_StartCommTask */
  void StartCommTask(void *argument) {
    /* USER CODE BEGIN StartCommTask */
      HAL_UART_Receive_IT(&huart1, &rx_buf, 1);
    /* Infinite loop */
    
    for (;;) {
      if (isReceived == 1) {
        isReceived = 0;
        uint8_t toSend = rxOrder[1];
        uint8_t tx_buf[20];
        snprintf((char*)tx_buf,sizeof(tx_buf),"Angle:%d\n",toSend);
        HAL_UART_Transmit(&huart1, tx_buf, strlen((char *)tx_buf), 100);
      }

      osDelay(1);
    }
    /* USER CODE END StartCommTask */
  }

  /* USER CODE BEGIN Header_StartLedTask */
  /**
  * @brief Function implementing the LedTask thread.
  * @param argument: Not used
  * @retval None
  */
  /* USER CODE END Header_StartLedTask */
  void StartLedTask(void *argument) {
    /* USER CODE BEGIN StartLedTask */
    /* Infinite loop */
    for (;;) {
      switch (mode) {
      case initialState:
        LedShineNhz(1);
        break;
      case handCtrl:
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);  
        break;
      case machineCtrl:
        LedShineNhz(5);
      }
      osDelay(1);
    }
    /* USER CODE END StartLedTask */
  }

  /* Private application code --------------------------------------------------*/
  /* USER CODE BEGIN Application */

  /// Return Angle:电位器ADC转角度函数
  float AdcToAngle(uint16_t adcVal)
  {
    if (adcVal == 0) {
      return 0;
    }
    return (adcVal / 4095.0f * 180.0f );
  }
  ///Return Angle END//////

  /// 电位器ADC滤波/////
  void AdcReadAvg(uint32_t adcVal)
  {
    static uint8_t inputCnt = 0;
    static uint32_t inputSum = 0;

    inputCnt ++;
    inputSum += adcVal;

    if (inputCnt == 10) {
      angleTemp = AdcToAngle(inputSum / 10);
      inputCnt = 0;
      inputSum = 0;
    }
  }
  ///END/////////////////

  ///角度转舵机CCR//////
  uint16_t AngleToCCR(float angle)
  {
    return (100.0f / 9.0f) * angle + 500.0f; 
  }
  ///END////////////////

  ///////UART中断回调函数BEGIN///////////
  void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart == &huart1) {
      /* TODO: 解析 rx_buf */
      if (rxOrderLoc == 0 && rx_buf != 0xA5) {
        ;//丢弃掉首位非法值
      } else {
        rxOrder[rxOrderLoc] = rx_buf;
        rxOrderLoc++;

        if (rxOrderLoc >= 2 + 1) {
          if (CRC08_Verify(rxOrder,3)) { 
            angleFromUart = rxOrder[1];
            isReceived = 1;
          }
          rxOrderLoc = 0;
        }
      }

      /* 重新开启下一次接收 */
      HAL_UART_Receive_IT(&huart1, &rx_buf, sizeof(rx_buf));
    }
  }
///////END/////////////////////////////

void LedShineNhz(uint16_t Nhz)
{
  if (Nhz == 0) {
    return;
  }
  static TickType_t lastLedTime = 0;
  TickType_t nowLedTime = xTaskGetTickCount();
  TickType_t  waitTimeMs = pdMS_TO_TICKS(500 / Nhz);
  if (( nowLedTime - lastLedTime) >= waitTimeMs) {
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
    lastLedTime = nowLedTime;
  }
}
/* USER CODE END Application */
