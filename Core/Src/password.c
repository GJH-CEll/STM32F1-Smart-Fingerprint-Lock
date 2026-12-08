#include "password.h"
#include <string.h>

/*
 * Initial password: 456789
 * Keypad: 0-9 input, '*' clears, '#' confirms.
 *
 * The buffer is intentionally longer than 6 digits so virtual-password
 * support can be added later without changing the key handling code.
 */

static char password[PASSWORD_LENGTH + 1] = "456789";
static char input[PASSWORD_INPUT_MAX + 1];
static uint8_t input_length;

void Password_Init(void)
{
  Password_Reset();
}

void Password_Reset(void)
{
  input_length = 0;
  input[0] = '\0';
}

uint8_t Password_GetLength(void)
{
  return input_length;
}

uint8_t Password_VerifyText(const char *text)
{
  if (text == NULL)
  {
    return 0;
  }

  return ((strlen(text) == PASSWORD_LENGTH) && (strcmp(text, password) == 0)) ? 1U : 0U;
}

static int Password_IsCorrect(void)
{
  if (input_length != PASSWORD_LENGTH)
  {
    return 0;
  }

  return (strcmp(input, password) == 0) ? 1 : 0;
}

Password_Event Password_HandleKey(char key)
{
  if (key >= '0' && key <= '9')
  {
    if (input_length < PASSWORD_INPUT_MAX)
    {
      input[input_length++] = key;
      input[input_length] = '\0';
    }
    return PASSWORD_EVENT_NONE;
  }

  if (key == '*')
  {
    Password_Reset();
    return PASSWORD_EVENT_NONE;
  }

  if (key == '#')
  {
    if (Password_IsCorrect())
    {
      Password_Reset();
      return PASSWORD_EVENT_OK;
    }

    Password_Reset();
    return PASSWORD_EVENT_ERROR;
  }

  return PASSWORD_EVENT_NONE;
}
