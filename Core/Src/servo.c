#include "servo.h"

/*
 * Servo PWM:
 *   PA0 -> TIM2_CH1
 *   50 Hz (20 ms period), pulse 0.5 ms .. 2.5 ms
 *   0 deg -> 0.5 ms, 90 deg -> 1.5 ms, 180 deg -> 2.5 ms
 *
 * TIM2 clock is 8 MHz (HSI), prescaler 8 -> 1 MHz counter.
 * 1 counter tick = 1 us, so the compare value is the pulse width in us.
 */

#define SERVO_TIM                 TIM2
#define SERVO_TIM_CHANNEL         TIM_CHANNEL_1

#define SERVO_GPIO_PORT           GPIOA
#define SERVO_GPIO_PIN            GPIO_PIN_0

#define SERVO_TIM_PRESCALER       (8U - 1U)       /* 8 MHz / 8 = 1 MHz */
#define SERVO_TIM_PERIOD          (20000U - 1U)   /* 20 ms -> 50 Hz */
#define SERVO_MIN_PULSE_US        500U            /* 0.5 ms -> 0 deg */
#define SERVO_MAX_PULSE_US        2500U           /* 2.5 ms -> 180 deg */
#define SERVO_MAX_ANGLE           180U

static TIM_HandleTypeDef hservo_tim;

void HAL_TIM_PWM_MspInit(TIM_HandleTypeDef *htim)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  if (htim->Instance != SERVO_TIM)
  {
    return;
  }

  __HAL_RCC_TIM2_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  GPIO_InitStruct.Pin = SERVO_GPIO_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(SERVO_GPIO_PORT, &GPIO_InitStruct);
}

void Servo_Init(void)
{
  TIM_OC_InitTypeDef sConfigOC = {0};

  hservo_tim.Instance = SERVO_TIM;
  hservo_tim.Init.Prescaler = SERVO_TIM_PRESCALER;
  hservo_tim.Init.CounterMode = TIM_COUNTERMODE_UP;
  hservo_tim.Init.Period = SERVO_TIM_PERIOD;
  hservo_tim.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  hservo_tim.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  if (HAL_TIM_PWM_Init(&hservo_tim) != HAL_OK)
  {
    Error_Handler();
  }

  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = SERVO_MIN_PULSE_US;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&hservo_tim, &sConfigOC, SERVO_TIM_CHANNEL) != HAL_OK)
  {
    Error_Handler();
  }

  /* Start at 0 deg to avoid a sudden jump at power-on. */
  __HAL_TIM_SET_COMPARE(&hservo_tim, SERVO_TIM_CHANNEL, SERVO_MIN_PULSE_US);
  if (HAL_TIM_PWM_Start(&hservo_tim, SERVO_TIM_CHANNEL) != HAL_OK)
  {
    Error_Handler();
  }
}

void Servo_SetAngle(uint8_t angle)
{
  uint32_t pulse;

  if (angle > SERVO_MAX_ANGLE)
  {
    angle = SERVO_MAX_ANGLE;
  }

  pulse = SERVO_MIN_PULSE_US +
          ((SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US) * angle) / SERVO_MAX_ANGLE;

  __HAL_TIM_SET_COMPARE(&hservo_tim, SERVO_TIM_CHANNEL, pulse);
}
