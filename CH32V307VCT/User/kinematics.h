#ifndef __KINEMATICS_H
#define __KINEMATICS_H

#include "config.h"

void Kinematics_Init(void);
int  Kinematics_Move(float x, float y, float z, float wrist_roll, uint16_t time_ms);
void Gripper_Set(uint16_t pulse_us, uint16_t time_ms);
float Kinematics_GetWristRoll(void);

#endif
