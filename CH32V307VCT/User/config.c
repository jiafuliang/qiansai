#include "config.h"

const arm_config_t CFG = {
    /* 舵机脉宽范围 */
    .pulse_min   = 500,
    .pulse_max   = 2500,
    .pulse_mid   = 1500,
    .angle_range = 270,

    /* 每通道机械限位 (μs) */
    .limit_min   = { 800, 1000,  800,  900,  500, 1000 },
    .limit_max   = { 2200, 2100, 2200, 2100, 2500, 2000 },

    /* 爪手 */
    .grip_open   = 1000,
    .grip_close  = 2000,

    /* 臂长 (mm) */
    .L0 =  98,
    .L1 = 105,
    .L2 =  96,
    .L3 = 140,

    /* PCA9685 */
    .i2c_addr = 0x80,

    /* 串口（WCH无线串口 115200） */
    .uart_baud = 115200,
};
