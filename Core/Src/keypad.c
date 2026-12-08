#include "keypad.h"

/*
 * 4x4 matrix keypad, according to the actual module and PCB wiring:
 *
 *   module pin 8 = R1 -> PB11   (abandoned, not scanned)
 *   module pin 7 = R2 -> PB10
 *   module pin 6 = R3 -> PB1
 *   module pin 5 = R4 -> PB0
 *   module pin 4 = C1 -> PA7
 *   module pin 3 = C2 -> PA6
 *   module pin 2 = C3 -> PA5
 *   module pin 1 = C4 -> PA4
 *
 * Because R1/PB11 is abandoned, the top row 1 2 3 A is unavailable.
 * Remaining key layout:
 *
 *   4 5 6 B
 *   7 8 9 C
 *   * 0 # D
 */

static GPIO_TypeDef *const row_ports[3] = {GPIOB, GPIOB, GPIOB};
static const uint16_t row_pins[3] = {
  GPIO_PIN_10, GPIO_PIN_1, GPIO_PIN_0      /* R2, R3, R4 */
};

static GPIO_TypeDef *const col_ports[4] = {GPIOA, GPIOA, GPIOA, GPIOA};
static const uint16_t col_pins[4] = {
  GPIO_PIN_7, GPIO_PIN_6, GPIO_PIN_5, GPIO_PIN_4   /* C1..C4 */
};

static const char key_map[3][4] = {
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

static void Keypad_AllRowsHigh(void)
{
  for (uint8_t r = 0; r < 3; r++)
  {
    HAL_GPIO_WritePin(row_ports[r], row_pins[r], GPIO_PIN_SET);
  }
}

void Keypad_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* Rows R2-R4: push-pull outputs, idle high. */
  Keypad_AllRowsHigh();
  GPIO_InitStruct.Pin = GPIO_PIN_10 | GPIO_PIN_1 | GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* Columns C1-C4: inputs with internal pull-ups. */
  GPIO_InitStruct.Pin = GPIO_PIN_7 | GPIO_PIN_6 | GPIO_PIN_5 | GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* Abandoned R1/PB11: keep it as a pulled-up input. */
  GPIO_InitStruct.Pin = GPIO_PIN_11;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

char Keypad_GetKey(void)
{
  for (uint8_t r = 0; r < 3; r++)
  {
    Keypad_AllRowsHigh();
    HAL_GPIO_WritePin(row_ports[r], row_pins[r], GPIO_PIN_RESET);
    HAL_Delay(1);

    for (uint8_t c = 0; c < 4; c++)
    {
      if (HAL_GPIO_ReadPin(col_ports[c], col_pins[c]) == GPIO_PIN_RESET)
      {
        /* Debounce. */
        HAL_Delay(20);
        if (HAL_GPIO_ReadPin(col_ports[c], col_pins[c]) == GPIO_PIN_RESET)
        {
          char key = key_map[r][c];

          /* Wait until the key is released. */
          while (HAL_GPIO_ReadPin(col_ports[c], col_pins[c]) == GPIO_PIN_RESET)
          {
          }

          Keypad_AllRowsHigh();
          return key;
        }
      }
    }
  }

  Keypad_AllRowsHigh();
  return 0;
}
