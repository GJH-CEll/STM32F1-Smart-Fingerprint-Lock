#ifndef __UI_H
#define __UI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

void UI_Init(void);
void UI_ShowInput(uint8_t password_length);
void UI_ShowWrong(void);
void UI_ShowUnlocked(void);
void UI_ShowRfidCard(const uint8_t *uid, uint8_t uid_len, uint8_t status);
void UI_ShowRfidError(void);
void UI_ShowBluetoothOk(void);
void UI_ShowBluetoothDenied(void);
void UI_ShowFingerprintPrompt(const char *line1, const char *line2);
void UI_ShowFingerprintOk(uint16_t id, uint16_t score);
void UI_ShowFingerprintDenied(void);
void UI_ShowFingerprintError(const char *message);
void UI_ShowFingerprintErrorCode(uint8_t code);
void UI_ShowFingerprintAdded(uint16_t id);
void UI_ShowFingerprintStatus(uint8_t ready, uint16_t count, uint32_t addr);

#ifdef __cplusplus
}
#endif

#endif /* __UI_H */
