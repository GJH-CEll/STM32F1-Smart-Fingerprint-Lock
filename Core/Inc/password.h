#ifndef __PASSWORD_H
#define __PASSWORD_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define PASSWORD_LENGTH       6U
#define PASSWORD_INPUT_MAX    32U

typedef enum
{
  PASSWORD_EVENT_NONE = 0,
  PASSWORD_EVENT_OK,
  PASSWORD_EVENT_ERROR
} Password_Event;

void Password_Init(void);
Password_Event Password_HandleKey(char key);
void Password_Reset(void);
uint8_t Password_GetLength(void);
uint8_t Password_VerifyText(const char *text);

#ifdef __cplusplus
}
#endif

#endif /* __PASSWORD_H */
