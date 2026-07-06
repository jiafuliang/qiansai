#ifndef __PCA9685_H
#define __PCA9685_H

#include "ch32v30x.h"

#define PCA9685_ADDR     0x80  /* 7bit: 0x40, A0/A1/A2 全接 GND */

#define PCA9685_MODE1     0x00
#define PCA9685_PRESCALE  0xFE

#define PCA9685_SERVO_FREQ  50  /* Hz */
#define PCA9685_STEPS       4096
#define PCA9685_PERIOD_US   20000

#define SERVO_PULSE_MIN   500   /* μs, 0° */
#define SERVO_PULSE_MAX   2500  /* μs, 270° */
#define SERVO_ANGLE_MAX   270

void PCA9685_Init(void);
void PCA9685_SetPulse(uint8_t ch, uint16_t pulse_us);
void PCA9685_SetAngle(uint8_t ch, uint16_t angle);

#endif
