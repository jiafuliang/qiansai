#include "servo.h"
#include "pca9685.h"
#include <math.h>

/* ========== 舵机状态机 ========== */
typedef struct {
    uint16_t aim;
    uint16_t cur;
    uint16_t time;
    float    inc;
} duoji_t;

static duoji_t servo[SERVO_CH_MAX];

void Servo_Init(void)
{
    for(int i = 0; i < SERVO_CH_MAX; i++) {
        servo[i].aim  = CFG.pulse_mid;
        servo[i].cur  = CFG.pulse_mid;
        servo[i].inc  = 0;
        servo[i].time = 0;
    }
    PCA9685_Init();

    /* 写初始中位到所有通道，否则 PCA9685 上电全关舵机不动 */
    for(int i = 0; i < SERVO_CH_MAX; i++)
        PCA9685_SetPulse(i, CFG.pulse_mid);
}

static uint16_t clamp_pulse(uint8_t ch, uint16_t pulse_us)
{
    if(ch >= SERVO_CH_MAX) return pulse_us;
    if(pulse_us < CFG.limit_min[ch]) pulse_us = CFG.limit_min[ch];
    if(pulse_us > CFG.limit_max[ch]) pulse_us = CFG.limit_max[ch];
    if(pulse_us < CFG.pulse_min)      pulse_us = CFG.pulse_min;
    if(pulse_us > CFG.pulse_max)      pulse_us = CFG.pulse_max;
    return pulse_us;
}

void Servo_SetPWM(uint8_t ch, uint16_t pulse_us, uint16_t time_ms)
{
    if(ch >= SERVO_CH_MAX) return;

    pulse_us = clamp_pulse(ch, pulse_us);

    if(time_ms < 20) {
        servo[ch].aim = pulse_us;
        servo[ch].cur = pulse_us;
        servo[ch].inc = 0;
        PCA9685_SetPulse(ch, pulse_us);
    } else {
        servo[ch].aim  = pulse_us;
        servo[ch].time = time_ms;
        servo[ch].inc  = (float)((int)pulse_us - (int)servo[ch].cur)
                       / (time_ms / 20.0f);
    }
}

void Servo_Stop(uint8_t ch)
{
    if(ch >= SERVO_CH_MAX) return;
    servo[ch].inc = 0;
    servo[ch].aim = servo[ch].cur;
}

void Servo_StopAll(void)
{
    for(int i = 0; i < SERVO_CH_MAX; i++) Servo_Stop(i);
}

void Servo_Reset(void)
{
    for(int i = 0; i < SERVO_CH_MAX; i++)
        Servo_SetPWM(i, CFG.pulse_mid, 2000);
}

uint16_t Servo_GetPWM(uint8_t ch)
{
    if(ch >= SERVO_CH_MAX) return 1500;
    return servo[ch].cur;
}

void Servo_Tick(void)
{
    for(int i = 0; i < SERVO_CH_MAX; i++) {
        if(servo[i].inc == 0) continue;

        float diff = (float)servo[i].aim - servo[i].cur;
        if(fabsf(diff) <= fabsf(servo[i].inc * 2)) {
            servo[i].cur = servo[i].aim;
            servo[i].inc = 0;
        } else {
            servo[i].cur += servo[i].inc;
        }
        PCA9685_SetPulse(i, (uint16_t)servo[i].cur);
    }
}
