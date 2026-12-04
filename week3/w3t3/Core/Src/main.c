/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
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
#include "main.h"
#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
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

/* USER CODE BEGIN PV */
uint8_t UartReceiveByte = 0;
volatile uint8_t RecciveArr1_loc = 0;
volatile uint8_t RecciveArr2_loc = 0;
volatile uint8_t CurrentReceiveID = 1; // 1:收第1行, 2:收第2行, 0:收齐了等主循环算
uint8_t UartReceiveArray1[33] = {0};
uint8_t UartReceiveArray2[33] = {0};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
/* USER CODE BEGIN PFP */
void Line_FeedByte(uint8_t byte);
char *FindLongestStr(uint8_t *arr1, uint8_t size1, uint8_t *arr2, uint8_t size2);
void USB_SendData(const uint8_t *buf, uint16_t len);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick.
   */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USB_DEVICE_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1) {
  if (CurrentReceiveID == 0) {
  char *str = FindLongestStr(UartReceiveArray1, RecciveArr1_loc,UartReceiveArray2, RecciveArr2_loc);
  
  USB_SendData((uint8_t *)str, strlen(str));
  USB_SendData((uint8_t *)"\r\n", 2); 
  // 算完发完后复位，准备接下一组
  RecciveArr1_loc = 0;
  RecciveArr2_loc = 0;
  CurrentReceiveID = 1;
  }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
   * in the RCC_OscInitTypeDef structure.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
  PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_PLL_DIV1_5;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
    Error_Handler();
  }
}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void) {
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
/* 1. 接货口：不管串口还是 USB，拆成单字节往这里喂就行 */
void Line_FeedByte(uint8_t byte) {
  switch (CurrentReceiveID) {
  case 1:
    if (byte == '\r') {
      // 棍母
    } else if (byte == '\n') {
      if (RecciveArr1_loc > 0) { // 防空回车
        CurrentReceiveID = 2;
      }
    } else if (RecciveArr1_loc < 32) {
      UartReceiveArray1[RecciveArr1_loc++] = byte;
    }
    break;

  case 2:
    if (byte == '\r') {
      // !?棍棍?!
    } else if (byte == '\n') {
      if (RecciveArr2_loc > 0) {
        CurrentReceiveID = 0;
      }
    } else if (RecciveArr2_loc < 32) {
      UartReceiveArray2[RecciveArr2_loc++] = byte;
    }
    break;

  default:
    // CurrentReceiveID == 0 时主循环正在算，新来的字节先无视
    break;
  }
}

/* 2. 动态规划法求最长公共子串 */
char* FindLongestStr(uint8_t *arr1, uint8_t size1, uint8_t *arr2, uint8_t size2) {
  static uint8_t dp[33][33];
  memset(dp, 0, sizeof(dp));

  uint8_t max_len = 0;
  uint8_t last_combo_loc = 0;
  static char out_str[35];

  for (int i = 1; i <= size1; i++) {
    for (int j = 1; j <= size2; j++) {
      if (*(arr1 + i - 1) == *(arr2 + j - 1)) {
        dp[i][j] = dp[i - 1][j - 1] + 1;

        if (dp[i][j] > max_len) {
          max_len = dp[i][j];
          last_combo_loc = i;
        }
      }
    }
  }

  if (max_len == 0) {
    strcpy(out_str, "NONE");
  } // 扎啤吧根本没有相同的子字符串这下有得笑了
  else {
    memcpy(out_str, arr1 + last_combo_loc - max_len, max_len);
    out_str[max_len] = '\0';
  }
  return out_str;
}

/* 3. 防 USBD_BUSY 丢包的安全版 USB 发送函数 */
void USB_SendData(const uint8_t *buf, uint16_t len) {
  static uint8_t safe_tx_buf[128];
  if (len == 0) return;
  if (len > sizeof(safe_tx_buf)) len = sizeof(safe_tx_buf);

  uint32_t t0 = HAL_GetTick();
  while (CDC_Transmit_FS(safe_tx_buf, 0) == USBD_BUSY) {
    if (HAL_GetTick() - t0 > 50) return;
  }

  memcpy(safe_tx_buf, buf, len);

  t0 = HAL_GetTick();
  while (CDC_Transmit_FS(safe_tx_buf, len) == USBD_BUSY) {
    if (HAL_GetTick() - t0 > 50) break;
  }
}
/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1) {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line) {
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line
     number, ex: printf("Wrong parameters value: file %s on line %d\r\n", file,
     line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
