#include "ui.h"
#include "oled.h"
#include "password.h"

static void UI_Header(void)
{
  OLED_ShowStringCentered(0, "SMART LOCK", 16);
  for (uint8_t x = 0; x < 128; x++)
  {
    OLED_DrawPoint(x, 17, 1);
  }
}

void UI_Init(void)
{
  OLED_Init();

  OLED_Clear();
  OLED_ShowStringCentered(8, "SMART", 16);
  OLED_ShowStringCentered(26, "LOCK", 16);
  OLED_ShowStringCentered(48, "SYSTEM READY", 8);
  OLED_ShowStringCentered(56, "V1.0", 8);
  OLED_Refresh();
  HAL_Delay(1000);
}

void UI_ShowInput(uint8_t password_length)
{
  char mask[PASSWORD_LENGTH + 1];

  if (password_length > PASSWORD_LENGTH)
  {
    password_length = PASSWORD_LENGTH;
  }

  for (uint8_t i = 0; i < PASSWORD_LENGTH; i++)
  {
    mask[i] = (i < password_length) ? '*' : '-';
  }
  mask[PASSWORD_LENGTH] = '\0';

  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(20, "ENTER PASSWORD", 8);
  OLED_ShowStringCentered(30, mask, 16);
  OLED_ShowStringCentered(48, "0-9 INPUT  # OK", 8);
  OLED_ShowStringCentered(56, "* CLEAR", 8);
  OLED_Refresh();
}

void UI_ShowWrong(void)
{
  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(22, "WRONG PASSWORD", 8);
  OLED_ShowStringCentered(34, "TRY AGAIN", 16);
  OLED_ShowStringCentered(54, "PLEASE WAIT", 8);
  OLED_Refresh();
}

void UI_ShowUnlocked(void)
{
  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(24, "UNLOCKED", 16);
  OLED_ShowStringCentered(44, "WELCOME", 8);
  OLED_ShowStringCentered(54, "DOOR OPEN", 8);
  OLED_Refresh();
}

void UI_ShowRfidCard(const uint8_t *uid, uint8_t uid_len, uint8_t status)
{
  char uid_text[20];
  const char hex[] = "0123456789ABCDEF";
  uint8_t pos = 4;

  uid_text[0] = 'U';
  uid_text[1] = 'I';
  uid_text[2] = 'D';
  uid_text[3] = ':';

  if (uid_len > 4)
  {
    uid_len = 4;
  }

  for (uint8_t i = 0; i < uid_len; i++)
  {
    uid_text[pos++] = ' ';
    uid_text[pos++] = hex[uid[i] >> 4];
    uid_text[pos++] = hex[uid[i] & 0x0FU];
  }
  uid_text[pos] = '\0';

  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(22, "RFID CARD", 8);
  OLED_ShowStringCentered(34, uid_text, 8);

  if (status == 1)
  {
    OLED_ShowStringCentered(46, "ACCESS OK", 16);
  }
  else if (status == 2)
  {
    OLED_ShowStringCentered(46, "CARD BOUND", 16);
  }
  else
  {
    OLED_ShowStringCentered(46, "DENIED", 16);
  }

  OLED_Refresh();
}

void UI_ShowRfidError(void)
{
  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(24, "RFID ERROR", 16);
  OLED_ShowStringCentered(50, "CHECK RC522", 8);
  OLED_Refresh();
}
