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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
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
SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
uint8_t tx_buf[50] = {0};

uint8_t JEDECID[4] = {0x00};

uint8_t Flash_Buf[34] = {0};//第一位若是 0xa5 则已经写过数据 第二位是数字长度 从第三位开始就是接受的数据

volatile uint8_t LenOfData = 0;
uint8_t LocOfFlashBuf = 2;
uint8_t TempOfUartInput = 0;

volatile uint8_t cmd_is_ready = 0; //接受完了上位机发来的指令才能改为一继续
volatile uint8_t cmd_of_uart = 0;  //给下位机发送的命令

uint8_t DataReading[50] = {0};
volatile uint8_t DataIsReady = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_USART1_UART_Init(void);
/* USER CODE BEGIN PFP */
void FlashCS_High(void);
void FlashCS_Low(void); 
void Get_JEDECID(uint8_t *JEDECID);
void FlashWriteEnable(void);
void WaitFlashBusy(void);
void EreaseSector(uint32_t addr);
void PageProgram(uint32_t addr, uint8_t *data, uint16_t len);
void ReadData(uint32_t addr,uint8_t *data,uint16_t len);
void UartTransmitStr(uint8_t *arr,uint16_t arr_lenth);
void UartReceiveStr(uint8_t *arr,uint16_t arr_lenth);
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart);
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
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  Get_JEDECID(JEDECID);
  HAL_UART_Receive_IT(&huart1, &TempOfUartInput, 1);

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1) {
    if (cmd_of_uart != 0) {
      switch (cmd_of_uart) {
      case 1: {
        Get_JEDECID(JEDECID);
        uint16_t len = snprintf((char *)tx_buf, sizeof(tx_buf),
                                "JEDCEID IS %02x %02x %02x\n", JEDECID[0],
                                JEDECID[1], JEDECID[2]);
        HAL_UART_Transmit(&huart1, tx_buf, len, 100);
        break;
      }
      case 2:
        EreaseSector(0x00);
        UartTransmitStr((uint8_t *)"Clear Successfully.",
                        strlen("Clear Successfully."));
        break;

      case 3:

        while (DataIsReady == 0) {
          ;
        }
        if (Flash_Buf[0] != 0xa5) {
          Flash_Buf[0] = 0xa5;
        } else {
          char *ErrorPrint = "Disk has already used.Please Erease.";
          UartTransmitStr((uint8_t *)ErrorPrint, strlen(ErrorPrint));
          DataIsReady = 0;
          break;
        }
        Flash_Buf[0] = 0xa5;
        Flash_Buf[1] = LenOfData;
        PageProgram(0x00, &Flash_Buf[0], LenOfData + 2);

        UartTransmitStr((uint8_t *)"Write Successfully.",
                        strlen("Write Successfully."));
        DataIsReady = 0;
        break;

      case 4:
        ReadData(0x00, DataReading, 2);
        if (DataReading[0] == 0xa5) {
          ReadData(0x00 + 2, DataReading + 2, DataReading[1]);
          UartTransmitStr(DataReading + 2, DataReading[1]);
        }else {
        UartTransmitStr((uint8_t *)"Data Transmit Error\n", strlen("Data Transmit Error\n"));
        }
        break;
      }
      cmd_of_uart =  0;
      cmd_is_ready = 0; 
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
}

/**
 * @brief SPI1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_SPI1_Init(void) {

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK) {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */
}

/**
 * @brief USART1 Initialization Function
 * @param None
 * @retval None
 */
static void MX_USART1_UART_Init(void) {

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK) {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */
}

/**
 * @brief GPIO Initialization Function
 * @param None
 * @retval None
 */
static void MX_GPIO_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(FLASH_CS_GPIO_Port, FLASH_CS_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin : FLASH_CS_Pin */
  GPIO_InitStruct.Pin = FLASH_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(FLASH_CS_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void FlashCS_High(void) //拉高CS电平
{
  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET);
}

void FlashCS_Low(void) //拉低CS电平
{
  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET);
}

void Get_JEDECID(uint8_t *JEDECID) //得到FLASH的JEDEC ID
{
  uint8_t cmd = 0x9F;
  FlashCS_Low();
  HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
  HAL_SPI_Receive(&hspi1, JEDECID, 3, 100);
  FlashCS_High();

  JEDECID[3] = '\0';
}

void FlashWriteEnable(void)//0x06  使可以擦除和写入
{
  uint8_t cmd = 0x06;
  FlashCS_Low();
  HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
  FlashCS_High();
}

void WaitFlashBusy(void)//等待写入或擦取成功
{
  uint8_t cmd = 0x05;
  uint8_t receive=0x01;
  FlashCS_Low();
  HAL_SPI_Transmit(&hspi1, &cmd, 1, 100);
  while((receive&0x01) != 0)
  {
    HAL_SPI_Receive(&hspi1, &receive, 1, 100);
  }
  FlashCS_High();
}

void EreaseSector(uint32_t addr)//擦除addr地址所在的扇区数据
{
  uint8_t cmd[4];
  cmd[0] = 0x20;
  cmd[1] = addr >> 16;
  cmd[2] = (addr >> 8) & 0xff;
  cmd[3] = addr & 0xff;
  FlashWriteEnable();
  FlashCS_Low();
  HAL_SPI_Transmit(&hspi1, cmd, 4, 100);
  FlashCS_High();
  WaitFlashBusy(); 

  LocOfFlashBuf = 2;
  LenOfData = 0;

  cmd_is_ready = 0; //接受完了上位机发来的指令才能改为一继续
  cmd_of_uart = 0;  //给下位机发送的命令
  Flash_Buf[0] = 0;
  Flash_Buf[1] = 0;
}

void PageProgram(uint32_t addr, uint8_t *data, uint16_t len) //在addr地址从data数组写进len长度的数据
{
  uint8_t cmd[4];
  cmd[0] = 0x02;
  cmd[1] = addr >> 16;
  cmd[2] = (addr >> 8) & 0xff;
  cmd[3] = addr & 0xff;

  FlashWriteEnable();
  FlashCS_Low();
  HAL_SPI_Transmit(&hspi1, cmd, 4, 100);
  HAL_SPI_Transmit(&hspi1, data, len, 100);
  FlashCS_High();
  WaitFlashBusy();
}

void ReadData(uint32_t addr,uint8_t *data,uint16_t len) //从addr地址读取len长度的字节放进data数组
{
  uint8_t cmd[4];
  cmd[0] = 0x03;
  cmd[1] = addr >> 16;
  cmd[2] = (addr >> 8) & 0xff;
  cmd[3] = addr & 0xff;
  FlashCS_Low();
  HAL_SPI_Transmit(&hspi1, cmd, 4, 100);
  HAL_SPI_Receive(&hspi1, data, len, 100);
  FlashCS_High();

  data[len] = '\0';
}

//以上是函数驱动部分///////////////////////////////////////////////////////////////////////////////////////////////////
void UartTransmitStr(uint8_t *arr,uint16_t arr_lenth)  
{
  uint16_t len = snprintf((char *)tx_buf,sizeof(tx_buf),"%s\n",arr);
  HAL_UART_Transmit(&huart1, tx_buf, len, 100);
}

void UartReceiveStr(uint8_t *arr,uint16_t arr_lenth)
{
  uint16_t len = snprintf((char *)tx_buf,sizeof(arr_lenth),"%s",arr);
  HAL_UART_Receive(&huart1, tx_buf, len, 100);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1) {
    if (cmd_is_ready == 0) {

      cmd_of_uart = TempOfUartInput;
      cmd_is_ready = 1;
    }
    else if (cmd_is_ready == 1 && cmd_of_uart == 3) {
      switch (TempOfUartInput) {
      case '\n':
        Flash_Buf[LocOfFlashBuf] = '\0';
        DataIsReady = 1;
        break;
      case '\r':
        break;
      default:
      {
        Flash_Buf[LocOfFlashBuf] = TempOfUartInput;
        LenOfData ++;
      }
        LocOfFlashBuf++;
      }
    }
  }
  HAL_UART_Receive_IT(&huart1, &TempOfUartInput, 1);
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
