#include "door_lock.h"
#include "servo.h"
#include "buzzer.h"

/*
 * Locked:   servo at 0 degree, buzzer silent.
 * Unlock:   servo to 90 degrees, one short beep, hold 2 seconds,
 *           then back to 0 degrees. Buzzer stays silent afterwards.
 */

#define UNLOCK_ANGLE       90U
#define LOCK_ANGLE         0U
#define UNLOCK_HOLD_MS     2000U
#define UNLOCK_BEEP_MS     200U

void DoorLock_Init(void)
{
  Buzzer_Init();
  Servo_SetAngle(LOCK_ANGLE);
  Buzzer_Off();
}

void DoorLock_Unlock(void)
{
  Servo_SetAngle(UNLOCK_ANGLE);

  Buzzer_Beep(UNLOCK_BEEP_MS);
  HAL_Delay(UNLOCK_HOLD_MS - UNLOCK_BEEP_MS);

  Servo_SetAngle(LOCK_ANGLE);
  Buzzer_Off();
}
