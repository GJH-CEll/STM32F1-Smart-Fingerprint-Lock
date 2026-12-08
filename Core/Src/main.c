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
#include "servo.h"
#include "keypad.h"
#include "buzzer.h"
#include "password.h"
#include "door_lock.h"
#include "ui.h"
#include "rc522.h"
#include "bluetooth.h"
#include "as608.h"
#include "fingerprint.h"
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
static uint8_t rfid_ready;
static uint32_t last_rfid_tick;
static uint8_t card_present;
static uint8_t authorized_uid[4];
static uint8_t authorized;
static uint8_t fingerprint_ready;
static uint8_t finger_present;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  /* USER CODE BEGIN 2 */
  Servo_Init();
  Buzzer_Init();
  Keypad_Init();
  Password_Init();
  Servo_SetAngle(0);
  Buzzer_Off();

  UI_Init();

  Bluetooth_Init();

  rfid_ready = MFRC522_Init();
  if (!rfid_ready)
  {
    UI_ShowRfidError();
    HAL_Delay(1500);
  }

  fingerprint_ready = Fingerprint_Init();
  UI_ShowFingerprintStatus(fingerprint_ready, ValidN, AS608Addr);
  HAL_Delay(1500);

  UI_ShowInput(0);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    char key = Keypad_GetKey();

    if (key != '\0')
    {
      if (key == 'B')
      {
        (void)Fingerprint_Add();
        finger_present = Fingerprint_IsFingerPresent();
        UI_ShowInput(0);
        continue;
      }

      Password_Event event = Password_HandleKey(key);

      if (event == PASSWORD_EVENT_OK)
      {
        UI_ShowUnlocked();
        DoorLock_Unlock();
        UI_ShowInput(0);
      }
      else if (event == PASSWORD_EVENT_ERROR)
      {
        UI_ShowWrong();
        HAL_Delay(1500);
        UI_ShowInput(0);
      }
      else
      {
        UI_ShowInput(Password_GetLength());
      }
    }

    if (rfid_ready && ((HAL_GetTick() - last_rfid_tick) >= 200U))
    {
      uint8_t uid[4];
      uint8_t uid_len;

      last_rfid_tick = HAL_GetTick();

      if (MFRC522_ReadCardUID(uid, &uid_len))
      {
        if (!card_present)
        {
          card_present = 1;

          if (!authorized)
          {
            memcpy(authorized_uid, uid, 4);
            authorized = 1;
            UI_ShowRfidCard(uid, uid_len, 2);
            HAL_Delay(800);
            DoorLock_Unlock();
            UI_ShowInput(0);
          }
          else if (memcmp(uid, authorized_uid, 4) == 0)
          {
            UI_ShowRfidCard(uid, uid_len, 1);
            HAL_Delay(500);
            DoorLock_Unlock();
            UI_ShowInput(0);
          }
          else
          {
            UI_ShowRfidCard(uid, uid_len, 0);
            HAL_Delay(1500);
            UI_ShowInput(0);
          }
        }
      }
      else
      {
        card_present = 0;
      }
    }

    {
      char bt_line[BT_RX_LEN];

      if (Bluetooth_ReadLine(bt_line, sizeof(bt_line)))
      {
        if (Password_VerifyText(bt_line))
        {
          UI_ShowBluetoothOk();
          Bluetooth_SendString("OK\r\n");
          HAL_Delay(500);
          DoorLock_Unlock();
          UI_ShowInput(0);
        }
        else
        {
          UI_ShowBluetoothDenied();
          Bluetooth_SendString("ERR\r\n");
          HAL_Delay(1500);
          UI_ShowInput(0);
        }
      }
    }

    if (fingerprint_ready)
    {
      if (Fingerprint_IsFingerPresent())
      {
        if (!finger_present)
        {
          uint16_t fp_id;
          uint16_t fp_score;
          uint8_t fp_result;

          finger_present = 1;
          fp_result = Fingerprint_TryUnlock(&fp_id, &fp_score);

          if (fp_result == FP_OK)
          {
            UI_ShowFingerprintOk(fp_id, fp_score);
            HAL_Delay(500);
            DoorLock_Unlock();
            UI_ShowInput(0);
          }
          else if (fp_result == FP_NO_MATCH)
          {
            UI_ShowFingerprintDenied();
            HAL_Delay(1500);
            UI_ShowInput(0);
          }
          else
          {
            UI_ShowFingerprintError("TRY AGAIN");
            HAL_Delay(1500);
            UI_ShowInput(0);
          }
        }
      }
      else
      {
        finger_present = 0;
      }
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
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
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
