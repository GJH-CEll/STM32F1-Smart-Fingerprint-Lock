#ifndef __BLUETOOTH_H
#define __BLUETOOTH_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define BT_RX_LEN   64U

void Bluetooth_Init(void);
uint8_t Bluetooth_ReadLine(char *out, uint8_t max_len);
void Bluetooth_SendString(const char *str);

#ifdef __cplusplus
}
#endif

#endif /* __BLUETOOTH_H */
