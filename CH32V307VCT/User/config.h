#ifndef __CONFIG_H
#define __CONFIG_H

#include "ch32v30x.h"

/* ========== 机械臂物理参数（根据实际硬件修改） ========== */
typedef struct {
    /* 舵机脉宽范围 (μs) */
    uint16_t pulse_min;
    uint16_t pulse_max;
    uint16_t pulse_mid;

    /* 舵机角度范围 */
    uint16_t angle_range;

    /* 每通道机械限位 (μs) */
    uint16_t limit_min[6];
    uint16_t limit_max[6];

    /* 爪手 */
    uint16_t grip_open;
    uint16_t grip_close;

    /* 臂长 (mm) */
    float L0;
    float L1;
    float L2;
    float L3;

    /* PCA9685 地址 */
    uint8_t i2c_addr;

    /* 串口波特率 */
    uint32_t uart_baud;
} arm_config_t;

extern const arm_config_t CFG;

/* 通道号定义 */
#define CH_BASE     0
#define CH_SHOULDER 1
#define CH_ELBOW    2
#define CH_WRIST_P  3
#define CH_WRIST_R  4
#define CH_GRIPPER  5
#define SERVO_CH_MAX  6

#endif
