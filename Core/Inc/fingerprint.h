#ifndef __FINGERPRINT_H
#define __FINGERPRINT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define FP_OK          0U
#define FP_NO_MATCH    1U
#define FP_ERROR       2U

uint8_t Fingerprint_Init(void);
uint8_t Fingerprint_IsFingerPresent(void);
uint8_t Fingerprint_TryUnlock(uint16_t *id, uint16_t *score);
uint8_t Fingerprint_Add(void);
uint8_t Fingerprint_DeleteAll(void);
uint16_t Fingerprint_GetCount(void);
uint16_t Fingerprint_GetCapacity(void);

#ifdef __cplusplus
}
#endif

#endif /* __FINGERPRINT_H */
