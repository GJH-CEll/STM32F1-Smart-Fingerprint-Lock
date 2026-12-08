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

#ifdef __cplusplus
}
#endif

#endif /* __UI_H */
