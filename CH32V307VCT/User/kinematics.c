#include "kinematics.h"
#include "servo.h"
#include <math.h>

#define PI 3.1415926f

/* ========== 内部状态 ========== */
typedef struct {
    float L0, L1, L2, L3;       /* 臂长 (mm, 内部×10) */
    float servo_pwm[6];          /* 最近一次计算的 PWM */
    float wrist_roll;            /* 当前腕旋转角 (0-270) */
} kinematics_state_t;

static kinematics_state_t ik;

void Kinematics_Init(void)
{
    ik.L0 = CFG.L0 * 10;
    ik.L1 = CFG.L1 * 10;
    ik.L2 = CFG.L2 * 10;
    ik.L3 = CFG.L3 * 10;
    ik.wrist_roll = CFG.angle_range / 2.0f;  /* 居中 */
    ik.servo_pwm[CH_GRIPPER] = CFG.grip_open;
    Servo_SetPWM(CH_GRIPPER, CFG.grip_open, 1000);
}

float Kinematics_GetWristRoll(void)
{
    return ik.wrist_roll;
}

/* 4 轴逆运动学 + 腕旋转 */
static int analysis(float x, float y, float z, float alpha, float wrist_roll)
{
    float theta3, theta4, theta5, theta6;
    float l0, l1, l2, l3;
    float aaa, bbb, ccc, zf_flag;

    x *= 10; y *= 10; z *= 10;
    l0 = ik.L0; l1 = ik.L1;
    l2 = ik.L2; l3 = ik.L3;

    if(x == 0) theta6 = 0;
    else if(fabsf(y) < 0.01f) theta6 = 90.0f;  /* 防 x/0 */
    else theta6 = atanf(x / y) * 180.0f / PI;

    y = sqrtf(x*x + y*y);
    y = y - l3 * cosf(alpha * PI / 180.0f);
    z = z - l0 - l3 * sinf(alpha * PI / 180.0f);
    if(z < -l0) return 1;
    if(sqrtf(y*y + z*z) > (l1 + l2)) return 2;

    ccc = acosf(y / sqrtf(y*y + z*z));
    bbb = (y*y+z*z+l1*l1-l2*l2) / (2*l1*sqrtf(y*y+z*z));
    if(bbb > 1 || bbb < -1) return 5;

    zf_flag = (z < 0) ? -1.0f : 1.0f;
    theta5 = ccc * zf_flag + acosf(bbb);
    theta5 = theta5 * 180.0f / PI;
    if(theta5 > 180.0f || theta5 < 0.0f) return 6;

    aaa = -(y*y+z*z-l1*l1-l2*l2) / (2*l1*l2);
    if(aaa > 1 || aaa < -1) return 3;

    theta4 = acosf(aaa);
    theta4 = 180.0f - theta4 * 180.0f / PI;
    if(theta4 > 135.0f || theta4 < -135.0f) return 4;

    theta3 = alpha - theta5 + theta4;
    if(theta3 > 90.0f || theta3 < -90.0f) return 7;

    /* 角度 → PWM: 0°=500μs, 135°=1500μs, 270°=2500μs
       用 int 中间变量避免 float→uint16_t 未定义行为 */
    {
        int tmp;
        tmp = (int)(CFG.pulse_mid - 2000.0f * theta6 / CFG.angle_range + 0.5f);
        if(tmp < 500) tmp = 500; if(tmp > 2500) tmp = 2500;
        Servo_SetPWM(CH_BASE, (uint16_t)tmp, 0);
    }
    {
        int tmp;
        tmp = (int)(CFG.pulse_mid + 2000.0f * (theta5 - 90.0f) / CFG.angle_range + 0.5f);
        if(tmp < 500) tmp = 500; if(tmp > 2500) tmp = 2500;
        Servo_SetPWM(CH_SHOULDER, (uint16_t)tmp, 0);
    }
    {
        int tmp;
        tmp = (int)(CFG.pulse_mid + 2000.0f * theta4 / CFG.angle_range + 0.5f);
        if(tmp < 500) tmp = 500; if(tmp > 2500) tmp = 2500;
        Servo_SetPWM(CH_ELBOW, (uint16_t)tmp, 0);
    }
    {
        int tmp;
        tmp = (int)(CFG.pulse_mid - 2000.0f * theta3 / CFG.angle_range + 0.5f);
        if(tmp < 500) tmp = 500; if(tmp > 2500) tmp = 2500;
        Servo_SetPWM(CH_WRIST_P, (uint16_t)tmp, 0);
    }
    {
        int tmp;
        tmp = (int)(CFG.pulse_min + 2000.0f * wrist_roll / CFG.angle_range + 0.5f);
        if(tmp < 500) tmp = 500; if(tmp > 2500) tmp = 2500;
        Servo_SetPWM(CH_WRIST_R, (uint16_t)tmp, 0);
    }

    ik.wrist_roll = wrist_roll;
    return 0;
}

int Kinematics_Move(float x, float y, float z, float wrist_pwm, uint16_t time_ms)
{
    int i, min = 0, ok = 0;
    /* PWM → 角度: 500μs→0°, 2500μs→270° */
    float wrist_deg = (wrist_pwm - CFG.pulse_min)
                    * CFG.angle_range / (CFG.pulse_max - CFG.pulse_min);

    for(i = 0; i >= -135; i--) {
        if(analysis(x, y, z, (float)i, wrist_deg) == 0) {
            if(i < min) min = i;
            ok = 1;
        }
    }

    if(ok) {
        /* 用最佳 Alpha 重算，走平滑斜坡 */
        analysis(x, y, z, (float)min, wrist_deg);
        return 1;
    }
    return 0;
}

void Gripper_Set(uint16_t pulse_us, uint16_t time_ms)
{
    /* 不管 open/close 大小顺序，取二者为范围边界 */
    uint16_t lo = CFG.grip_open, hi = CFG.grip_close;
    if(lo > hi) { uint16_t t = lo; lo = hi; hi = t; }
    if(pulse_us > hi) pulse_us = hi;
    if(pulse_us < lo) pulse_us = lo;
    Servo_SetPWM(CH_GRIPPER, pulse_us, time_ms);
}
