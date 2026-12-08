#include "bluetooth.h"
#include <string.h>

/*
 * HC-08 Bluetooth module:
 *   module RXD -> PA9  (USART1_TX)
 *   module TXD -> PA10 (USART1_RX)
 *   VCC        -> 5V
 *   GND        -> GND
 *
 * USART1 is configured for 9600 8N1, matching the reference project.
 * A received frame ends with '\r', '\n' or ':'. The phone can send:
 *   456789\r:
 *   456789\r\n
 *   456789\n
 */

static UART_HandleTypeDef huart1;

static volatile uint8_t bt_buffer[BT_RX_LEN];
static volatile uint8_t bt_length;
static volatile uint8_t bt_frame_ready;

void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  if (huart->Instance != USART1)
  {
    return;
  }

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART1_CLK_ENABLE();

  /* PA9 = USART1_TX */
  GPIO_InitStruct.Pin = GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* PA10 = USART1_RX */
  GPIO_InitStruct.Pin = GPIO_PIN_10;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

static void Bluetooth_RxByte(uint8_t ch)
{
  if (bt_frame_ready)
  {
    return;
  }

  if ((ch == '\r') || (ch == '\n') || (ch == ':'))
  {
    if (bt_length > 0U)
    {
      bt_buffer[bt_length] = '\0';
      bt_frame_ready = 1U;
    }
    return;
  }

  if (bt_length < (BT_RX_LEN - 1U))
  {
    bt_buffer[bt_length++] = ch;
  }
  else
  {
    bt_length = 0U;
  }
}

void USART1_IRQHandler(void)
{
  uint32_t status = USART1->SR;

  if (status & (USART_SR_RXNE | USART_SR_ORE))
  {
    uint8_t ch = (uint8_t)(USART1->DR & 0xFFU);

    if (status & USART_SR_RXNE)
    {
      Bluetooth_RxByte(ch);
    }
  }
}

void Bluetooth_Init(void)
{
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;

  HAL_UART_Init(&huart1);

  __HAL_UART_ENABLE_IT(&huart1, UART_IT_RXNE);

  HAL_NVIC_SetPriority(USART1_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
}

uint8_t Bluetooth_ReadLine(char *out, uint8_t max_len)
{
  uint8_t len;

  if ((!bt_frame_ready) || (max_len == 0U))
  {
    return 0;
  }

  __disable_irq();

  len = bt_length;
  if (len >= max_len)
  {
    len = (uint8_t)(max_len - 1U);
  }

  for (uint8_t i = 0; i < len; i++)
  {
    out[i] = (char)bt_buffer[i];
  }
  out[len] = '\0';

  bt_length = 0;
  bt_frame_ready = 0;

  __enable_irq();

  return 1;
}

void Bluetooth_SendString(const char *str)
{
  while (*str != '\0')
  {
    while (!(USART1->SR & USART_SR_TXE))
    {
    }
    USART1->DR = (uint8_t)(*str++);
  }

  while (!(USART1->SR & USART_SR_TC))
  {
  }
}
