#ifndef __SERVO_H
#define __SERVO_H

#include "config.h"

void Servo_Init(void);
void Servo_SetPWM(uint8_t ch, uint16_t pulse_us, uint16_t time_ms);
void Servo_Stop(uint8_t ch);
void Servo_StopAll(void);
void Servo_Reset(void);
void Servo_Tick(void);
uint16_t Servo_GetPWM(uint8_t ch);

#endif
