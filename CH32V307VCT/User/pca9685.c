#include "pca9685.h"
#include "debug.h"

/* 软件 I2C 位敲 — Push-Pull + SDA 方向切换 (参考 STM32 验证方案)
   PB6=SCL, PB7=SDA, 推挽输出 50MHz */

/* ── 寄存器级操作 (更快, 避免 GPIO_Init 反复调用) ── */
/* PB6 → CFGLR[27:24], PB7 → CFGLR[31:28] */
#define PB7_OUT()  (GPIOB->CFGLR = (GPIOB->CFGLR & ~0xF0000000) | 0x30000000)  /* PP 50MHz */
#define PB7_IN()   do{ GPIOB->BSHR = GPIO_Pin_7; \
    GPIOB->CFGLR = (GPIOB->CFGLR & ~0xF0000000) | 0x80000000; } while(0)       /* IPU */

#define SCL_H()  (GPIOB->BSHR = (uint32_t)GPIO_Pin_6)
#define SCL_L()  (GPIOB->BCR  = (uint32_t)GPIO_Pin_6)
#define SDA_H()  (GPIOB->BSHR = (uint32_t)GPIO_Pin_7)
#define SDA_L()  (GPIOB->BCR  = (uint32_t)GPIO_Pin_7)
#define SDA_R()  ((GPIOB->INDR >> 7) & 1)

static void i2c_delay(void) { Delay_Us(5); }

static void i2c_start(void)
{
    PB7_OUT();
    SDA_H(); SCL_H(); i2c_delay();
    SDA_L(); i2c_delay();
    SCL_L();
}

static void i2c_stop(void)
{
    PB7_OUT();
    SDA_L(); i2c_delay();
    SCL_H(); i2c_delay();
    SDA_H(); i2c_delay();
}

/* 写 1 字节 + ACK 检测, 返回 0=ACK 1=NACK/超时 */
static int i2c_write(uint8_t data)
{
    int tout;

    PB7_OUT();
    for(int i = 0; i < 8; i++) {
        SCL_L();                            /* SCL 低 → 设置数据 */
        if(data & 0x80) SDA_H(); else SDA_L();
        i2c_delay();
        SCL_H(); i2c_delay();               /* SCL 高 → 从机采样 */
        SCL_L();
        data <<= 1;
    }

    /* ── ACK 阶段 ── */
    SDA_H();                                /* 先驱动高, 再释放 */
    PB7_IN();                               /* 切输入等从机拉低 */
    i2c_delay();
    SCL_H(); i2c_delay();
    tout = 100;
    while(SDA_R() && --tout) i2c_delay();   /* 等 ACK (0=低) */
    SCL_L();
    PB7_OUT();
    return (tout == 0);                     /* 1 = 无应答 */
}

/* ── I2C 总线恢复：9 个 SCL 脉冲 + STOP ── */
static void I2C_Recover(void)
{
    GPIO_InitTypeDef g;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    g.GPIO_Pin   = GPIO_Pin_6 | GPIO_Pin_7;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOB, &g);

    SDA_H();
    for(int i = 0; i < 9; i++) {
        SCL_H(); i2c_delay();
        SCL_L(); i2c_delay();
    }
    i2c_stop();
}

/* ── GPIO 初始化 (Push-Pull) ── */
static void PCA9685_I2C_Init(void)
{
    GPIO_InitTypeDef g;

    I2C_Recover();

    g.GPIO_Pin   = GPIO_Pin_6 | GPIO_Pin_7;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOB, &g);
    SDA_H(); SCL_H();
}

/* ── 寄存器写 ── */
static void PCA9685_WriteReg(uint8_t reg, uint8_t data)
{
    i2c_start();
    i2c_write(PCA9685_ADDR);
    i2c_write(reg);
    i2c_write(data);
    i2c_stop();
}

/* ── 多字节写 (Auto-Increment) ── */
static void PCA9685_WriteMulti(uint8_t reg, uint8_t *buf, uint8_t len)
{
    i2c_start();
    i2c_write(PCA9685_ADDR);
    i2c_write(reg);
    for(uint8_t i = 0; i < len; i++) i2c_write(buf[i]);
    i2c_stop();
}

/* ── 初始化 PCA9685 ── */
void PCA9685_Init(void)
{
    uint8_t prescale;

    PCA9685_I2C_Init();

    prescale = (uint8_t)((float)25000000 / (PCA9685_STEPS * PCA9685_SERVO_FREQ) - 0.5f);

    PCA9685_WriteReg(PCA9685_MODE1, 0x00);      /* 唤醒复位 */
    Delay_Us(500);
    PCA9685_WriteReg(PCA9685_MODE1, 0x10);      /* sleep (写分频前必须) */
    PCA9685_WriteReg(PCA9685_PRESCALE, prescale);
    PCA9685_WriteReg(PCA9685_MODE1, 0x00);      /* 唤醒 */
    Delay_Ms(5);                                 /* 等振荡器稳定 */
    PCA9685_WriteReg(PCA9685_MODE1, 0xA0);      /* AI=1 + RESTART=1 */
}

/* ── 设置脉宽 (μs) ── */
void PCA9685_SetPulse(uint8_t ch, uint16_t pulse_us)
{
    uint16_t off;
    uint8_t  buf[4];

    if(ch > 15 || pulse_us > PCA9685_PERIOD_US) return;

    off = (uint16_t)((uint32_t)pulse_us * PCA9685_STEPS / PCA9685_PERIOD_US);

    buf[0] = 0;                          /* LED_ON_L  = 0 */
    buf[1] = 0;                          /* LED_ON_H  = 0 */
    buf[2] = off & 0xFF;                 /* LED_OFF_L */
    buf[3] = (off >> 8) & 0x0F;          /* LED_OFF_H (12-bit) */

    PCA9685_WriteMulti(0x06 + ch * 4, buf, 4);
}

void PCA9685_SetAngle(uint8_t ch, uint16_t angle)
{
    uint16_t pulse_us;

    if(angle > SERVO_ANGLE_MAX) angle = SERVO_ANGLE_MAX;

    pulse_us = SERVO_PULSE_MIN + (uint16_t)((uint32_t)angle * (SERVO_PULSE_MAX - SERVO_PULSE_MIN) / SERVO_ANGLE_MAX);
    PCA9685_SetPulse(ch, pulse_us);
}
