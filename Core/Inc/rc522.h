#ifndef __RC522_H
#define __RC522_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

uint8_t RC522_Init(void);
uint8_t RC522_ReadCardUID(uint8_t *uid, uint8_t *uid_len);

#ifdef __cplusplus
}
#endif

#endif /* __RC522_H */
