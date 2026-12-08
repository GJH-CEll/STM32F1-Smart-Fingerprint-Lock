#ifndef __SERVO_H
#define __SERVO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/* Servo signal: PA0 = TIM2_CH1 */
void Servo_Init(void);
void Servo_SetAngle(uint8_t angle);

#ifdef __cplusplus
}
#endif

#endif /* __SERVO_H */
