#include "ui.h"
#include "oled.h"
#include "password.h"
#include "as608.h"

static void UI_Header(void)
{
  OLED_ShowStringCentered(0, "SMART LOCK", 16);
  for (uint8_t x = 0; x < 128; x++)
  {
    OLED_DrawPoint(x, 17, 1);
  }
}

static void UI_FormatUInt(char *buf, uint16_t value)
{
  char tmp[6];
  uint8_t n = 0;
  uint8_t i;

  if (value == 0)
  {
    buf[0] = '0';
    buf[1] = '\0';
    return;
  }

  while ((value > 0) && (n < 5U))
  {
    tmp[n++] = (char)('0' + (value % 10U));
    value /= 10U;
  }

  for (i = 0; i < n; i++)
  {
    buf[i] = tmp[n - 1U - i];
  }
  buf[n] = '\0';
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
  OLED_ShowStringCentered(48, "0-9 #OK  B:ADD", 8);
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

void UI_ShowBluetoothOk(void)
{
  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(22, "BLUETOOTH", 8);
  OLED_ShowStringCentered(36, "UNLOCK OK", 16);
  OLED_ShowStringCentered(56, "PHONE OPEN", 8);
  OLED_Refresh();
}

void UI_ShowBluetoothDenied(void)
{
  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(22, "BLUETOOTH", 8);
  OLED_ShowStringCentered(36, "WRONG PWD", 16);
  OLED_ShowStringCentered(56, "TRY AGAIN", 8);
  OLED_Refresh();
}

void UI_ShowFingerprintPrompt(const char *line1, const char *line2)
{
  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(22, line1, 16);
  OLED_ShowStringCentered(48, line2, 8);
  OLED_Refresh();
}

void UI_ShowFingerprintOk(uint16_t id, uint16_t score)
{
  char text[12];
  char num[6];

  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(20, "FP MATCH", 16);

  UI_FormatUInt(num, id);
  text[0] = 'I'; text[1] = 'D'; text[2] = ':'; text[3] = ' ';
  text[4] = num[0];
  text[5] = num[1];
  text[6] = num[2];
  text[7] = '\0';
  OLED_ShowStringCentered(44, text, 8);

  UI_FormatUInt(num, score);
  text[0] = 'S'; text[1] = 'C'; text[2] = 'O'; text[3] = 'R'; text[4] = 'E'; text[5] = ':'; text[6] = ' ';
  text[7] = num[0];
  text[8] = num[1];
  text[9] = num[2];
  text[10] = '\0';
  OLED_ShowStringCentered(54, text, 8);

  OLED_Refresh();
}

void UI_ShowFingerprintDenied(void)
{
  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(20, "NO MATCH", 16);
  OLED_ShowStringCentered(48, "TRY AGAIN", 8);
  OLED_Refresh();
}

void UI_ShowFingerprintError(const char *message)
{
  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(20, "FP ERROR", 16);
  OLED_ShowStringCentered(48, message, 8);
  OLED_Refresh();
}

void UI_ShowFingerprintErrorCode(uint8_t code)
{
  char text[12];
  const char hex[] = "0123456789ABCDEF";

  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(20, "FP ERROR", 16);
  OLED_ShowStringCentered(42, EnsureMessage(code), 8);

  text[0] = 'C'; text[1] = 'O'; text[2] = 'D'; text[3] = 'E'; text[4] = ':'; text[5] = ' ';
  text[6] = hex[code >> 4];
  text[7] = hex[code & 0x0FU];
  text[8] = '\0';
  OLED_ShowStringCentered(52, text, 8);

  OLED_Refresh();
}

void UI_ShowFingerprintStatus(uint8_t ready, uint16_t count, uint32_t addr)
{
  char text[16];
  char num[6];
  const char hex[] = "0123456789ABCDEF";

  OLED_ClearBuffer();
  UI_Header();

  if (ready)
  {
    OLED_ShowStringCentered(20, "AS608 OK", 16);
  }
  else
  {
    OLED_ShowStringCentered(20, "AS608 FAIL", 16);
  }

  UI_FormatUInt(num, count);
  text[0] = 'C'; text[1] = 'O'; text[2] = 'U'; text[3] = 'N'; text[4] = 'T'; text[5] = ':'; text[6] = ' ';
  text[7] = num[0];
  text[8] = num[1];
  text[9] = num[2];
  text[10] = '\0';
  OLED_ShowStringCentered(44, text, 8);

  text[0] = 'A'; text[1] = 'D'; text[2] = 'D'; text[3] = 'R'; text[4] = ':'; text[5] = ' ';
  for (uint8_t i = 0; i < 8; i++)
  {
    text[6 + i] = hex[(addr >> (28U - (i * 4U))) & 0x0FU];
  }
  text[14] = '\0';
  OLED_ShowStringCentered(54, text, 8);

  OLED_Refresh();
}

void UI_ShowFingerprintAdded(uint16_t id)
{
  char text[10];
  char num[6];

  OLED_ClearBuffer();
  UI_Header();
  OLED_ShowStringCentered(20, "FP SAVED", 16);

  UI_FormatUInt(num, id);
  text[0] = 'I'; text[1] = 'D'; text[2] = ':'; text[3] = ' ';
  text[4] = num[0];
  text[5] = num[1];
  text[6] = num[2];
  text[7] = '\0';
  OLED_ShowStringCentered(48, text, 8);

  OLED_Refresh();
}
