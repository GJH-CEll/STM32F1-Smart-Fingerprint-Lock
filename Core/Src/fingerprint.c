#include "fingerprint.h"
#include "as608.h"
#include "ui.h"

static uint8_t WaitFinger(uint8_t present, uint32_t timeout_ms)
{
  uint32_t start = HAL_GetTick();

  while ((HAL_GetTick() - start) < timeout_ms)
  {
    if (AS608_IsFingerPresent() == present)
    {
      return 1;
    }
    HAL_Delay(20);
  }

  return 0;
}

uint8_t Fingerprint_Init(void)
{
  return AS608_Init();
}

uint8_t Fingerprint_IsFingerPresent(void)
{
  return AS608_IsFingerPresent();
}

uint8_t Fingerprint_TryUnlock(uint16_t *id, uint16_t *score)
{
  SearchResult result;
  uint8_t ensure;

  ensure = PS_GetImage();
  if (ensure != 0)
  {
    return FP_ERROR;
  }

  ensure = PS_GenChar(CharBuffer1);
  if (ensure != 0)
  {
    return FP_ERROR;
  }

  ensure = PS_HighSpeedSearch(CharBuffer1, 0, AS608Para.PS_max, &result);
  if (ensure == 0)
  {
    *id = result.pageID;
    *score = result.mathscore;
    return FP_OK;
  }

  if ((ensure == 0x08U) || (ensure == 0x09U))
  {
    return FP_NO_MATCH;
  }

  return FP_ERROR;
}

uint8_t Fingerprint_Add(void)
{
  uint8_t ensure;
  uint16_t id;

  UI_ShowFingerprintPrompt("ADD FINGER", "PLACE FINGER");

  if (!WaitFinger(1, 5000))
  {
    UI_ShowFingerprintErrorCode(0xFE);
    HAL_Delay(1500);
    return 0xFE;
  }

  ensure = PS_GetImage();
  if (ensure == 0)
  {
    ensure = PS_GenChar(CharBuffer1);
  }

  if (ensure != 0)
  {
    UI_ShowFingerprintErrorCode(ensure);
    HAL_Delay(1500);
    return ensure;
  }

  UI_ShowFingerprintPrompt("ADD FINGER", "REMOVE FINGER");
  if (!WaitFinger(0, 5000))
  {
    UI_ShowFingerprintErrorCode(0xFD);
    HAL_Delay(1500);
    return 0xFD;
  }

  UI_ShowFingerprintPrompt("ADD FINGER", "PLACE AGAIN");
  if (!WaitFinger(1, 5000))
  {
    UI_ShowFingerprintErrorCode(0xFE);
    HAL_Delay(1500);
    return 0xFE;
  }

  ensure = PS_GetImage();
  if (ensure == 0)
  {
    ensure = PS_GenChar(CharBuffer2);
  }

  if (ensure != 0)
  {
    UI_ShowFingerprintErrorCode(ensure);
    HAL_Delay(1500);
    return ensure;
  }

  UI_ShowFingerprintPrompt("ADD FINGER", "MATCHING");
  ensure = PS_Match();
  if (ensure == 0)
  {
    ensure = PS_RegModel();
  }

  if (ensure != 0)
  {
    UI_ShowFingerprintErrorCode(ensure);
    HAL_Delay(1500);
    return ensure;
  }

  (void)PS_ValidTempleteNum(&ValidN);
  id = ValidN;

  ensure = PS_StoreChar(CharBuffer2, id);
  if (ensure != 0)
  {
    UI_ShowFingerprintErrorCode(ensure);
    HAL_Delay(1500);
    return ensure;
  }

  (void)PS_ValidTempleteNum(&ValidN);
  UI_ShowFingerprintAdded(id);
  HAL_Delay(1500);

  return 0;
}

uint8_t Fingerprint_DeleteAll(void)
{
  uint8_t ensure = PS_Empty();

  if (ensure == 0)
  {
    (void)PS_ValidTempleteNum(&ValidN);
  }

  return ensure;
}

uint16_t Fingerprint_GetCount(void)
{
  (void)PS_ValidTempleteNum(&ValidN);
  return ValidN;
}

uint16_t Fingerprint_GetCapacity(void)
{
  return AS608Para.PS_max;
}
