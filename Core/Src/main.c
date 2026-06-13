/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body — Lab 7: ADC Voltage Monitor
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
ADC_HandleTypeDef hadc1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */

/* ── ADC raw result ─────────────────────────────────────────────────────────
 * Inspect 'value' and 'volt' in the debugger Variables window (Step 4).      */
unsigned int value    = 0;       // Raw 12-bit ADC result (0 – 4095)
float halfVolts       = 0.0f;    // Voltage measured at PA1 (after divider)
float volt            = 0.0f;    // Reconstructed actual voltage (battery / USB)

/* ── Constants ──────────────────────────────────────────────────────────────*/
float sourceVolt      = 3.3f;    // ADC reference = VDDA = 3.3 V

/* ── Resistor values (Steps 5 – 7) ─────────────────────────────────────────
 * Procedure Step 5: Measure R1 and R2 with a multimeter.
 * Procedure Step 7: Replace the nominal values below with your measured ones.
 * Example: if you measure R1 = 986312 Ω and R2 = 977291 Ω, write:
 *   float R1 = 986312.0f;
 *   float R2 = 977291.0f;                                                    */
float R1              = 1000000.0f;  // 1 MΩ nominal  ← update after Step 5
float R2              = 1000000.0f;  // 1 MΩ nominal  ← update after Step 5
float scaleFactor     = 2.0f;        // (R1 + R2) / R2  ← recalculate after Step 5

/* ── UART debug buffer ───────────────────────────────────────────────────────*/
char debug_buf[80];

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART1_UART_Init(void);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/**
 * @brief  Perform a single ADC conversion on PA1 (ADC1 Channel 1).
 *         Updates globals: value, halfVolts, volt.
 *         Used for: Procedure Steps 4, 8, 9.
 */
void ADC_Read(void)
{
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);   // 10 ms timeout
    value     = HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);

    halfVolts = (value * sourceVolt) / 4096.0f;   // Convert raw to voltage at PA1
    volt      = halfVolts * scaleFactor;           // Compensate for voltage divider
}

/**
 * @brief  Software-averaged ADC reading (10 samples, 10 ms apart).
 *         Updates globals: value (last raw), halfVolts (last), volt (averaged).
 *         Used for: Procedure Steps 10, 11, 12.
 */
void ADC_Read_Averaged(void)
{
    float summation = 0.0f;

    for (int i = 0; i < 10; i++)
    {
        HAL_ADC_Start(&hadc1);
        HAL_ADC_PollForConversion(&hadc1, 10);
        value     = HAL_ADC_GetValue(&hadc1);
        HAL_ADC_Stop(&hadc1);

        halfVolts  = (value * sourceVolt) / 4096.0f;
        volt       = halfVolts * scaleFactor;
        summation += volt;

        HAL_Delay(10);   // 10 ms gap reduces correlated noise between samples
    }

    volt = summation / 10.0f;   // Final averaged voltage
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration -------------------------------------------------------*/
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_USART1_UART_Init();

  /* USER CODE BEGIN 2 */

  /* Recalculate scale factor from R1 and R2.
   * After Step 5 (measuring resistors), update R1 and R2 in PV section above.
   * This line picks up the new values automatically on every flash.           */
  scaleFactor = (R1 + R2) / R2;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    /* =========================================================
     * STEPS 4, 8, 9  —  Single ADC reading (no averaging)
     * =========================================================
     * Set a BREAKPOINT on the HAL_Delay(1000) line below.
     * Each time you press F8 (Resume), execution stops here.
     * In the Variables window, record:
     *   value     = raw ADC integer (0–4095)
     *   halfVolts = voltage at PA1 pin
     *   volt      = reconstructed battery or USB voltage
     *
     * For Steps 8 & 9: press F8 five times, recording 'volt' each time.      */

    ADC_Read();

    snprintf(debug_buf, sizeof(debug_buf),
             "value=%4u | halfVolts=%.4fV | volt=%.4fV\r\n",
             value, (double)halfVolts, (double)volt);
    HAL_UART_Transmit(&huart1, (uint8_t *)debug_buf, strlen(debug_buf), 100);

    HAL_Delay(1000);   /* <<< SET BREAKPOINT ON THIS LINE for Steps 4, 8, 9 */


    /* =========================================================
     * STEPS 10, 11, 12  —  Software averaging (10 samples)
     * =========================================================
     * To switch to averaging:
     *   1. Comment out the ADC_Read() block above (lines up to HAL_Delay).
     *   2. Uncomment the ADC_Read_Averaged() block below.
     *   3. Rebuild (Ctrl+B) and reflash (F11).
     *   4. Set breakpoint on HAL_Delay inside this block.
     *   5. Press F8 five times and record 'volt' each time.                  */

    /*
    ADC_Read_Averaged();

    snprintf(debug_buf, sizeof(debug_buf),
             "[AVG] value=%4u | halfVolts=%.4fV | volt=%.4fV\r\n",
             value, (double)halfVolts, (double)volt);
    HAL_UART_Transmit(&huart1, (uint8_t *)debug_buf, strlen(debug_buf), 100);

    HAL_Delay(1000);
    */

    /* USER CODE END 3 */
  }
}

/**
  * @brief System Clock Configuration
  * @retval None
  *
  * Clock summary (verified):
  *   HSE  =   8 MHz  (X2 crystal on RT-Spark board)
  *   PLL  = HSE / 4 * 168 / 2  =  168 MHz  SYSCLK
  *   HCLK =  168 MHz  (AHB  / 1)
  *   PCLK1 = 42 MHz  (APB1 / 4)   ← TIM2/3/4 source
  *   PCLK2 = 84 MHz  (APB2 / 2)   ← ADC source → /4 = 21 MHz ADC clock
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  RCC_OscInitStruct.OscillatorType      = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState            = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState        = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource       = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM            = 4;
  RCC_OscInitStruct.PLL.PLLN            = 168;
  RCC_OscInitStruct.PLL.PLLP            = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ            = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                   | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @retval None
  *
  * ADC summary (verified):
  *   Pin            : PA1  (ADC1 Channel 1)
  *   Clock prescaler: PCLK2 / 4  =  21 MHz ADC clock
  *   Resolution     : 12-bit  (0 – 4095)
  *   Sampling time  : 480 cycles  (~22.9 µs) — required for 500 kΩ source impedance
  *   Trigger        : Software start
  *   Mode           : Single conversion, polling
  */
static void MX_ADC1_Init(void)
{
  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  hadc1.Instance                   = ADC1;
  hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode          = DISABLE;
  hadc1.Init.ContinuousConvMode    = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion       = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel      = ADC_CHANNEL_1;          // PA1
  sConfig.Rank         = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */
}

/**
  * @brief USART1 Initialization Function
  * @retval None
  *
  * USART1: PA9 (TX) / PA10 (RX) → STLink VCP
  * Open any serial terminal at 115200 8N1 to see live readings.
  */
static void MX_USART1_UART_Init(void)
{
  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */

  huart1.Instance          = USART1;
  huart1.Init.BaudRate     = 115200;
  huart1.Init.WordLength   = UART_WORDLENGTH_8B;
  huart1.Init.StopBits     = UART_STOPBITS_1;
  huart1.Init.Parity       = UART_PARITY_NONE;
  huart1.Init.Mode         = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */
}

/**
  * @brief GPIO Initialization Function
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  __HAL_RCC_GPIOH_CLK_ENABLE();   // PH0/PH1 — HSE crystal pins
  __HAL_RCC_GPIOA_CLK_ENABLE();   // PA1 (ADC), PA9/PA10 (USART1)

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  Error Handler
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
