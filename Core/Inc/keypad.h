#ifndef __KEYPAD_H
#define __KEYPAD_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

void Keypad_Init(void);
char Keypad_GetKey(void);

#ifdef __cplusplus
}
#endif

#endif /* __KEYPAD_H */
