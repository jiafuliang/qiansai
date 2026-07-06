/**
 * @file lhe7909.h
 * LHE7909 脑电芯片驱动
 *
 * 国产8通道24位EEG ADC，SPI接口
 * 类似ADS1299，但为中国制造
 */
#ifndef __LHE7909_H
#define __LHE7909_H

#include "ch32v30x.h"

/* ====================================================================
 * SPI引脚定义 (可根据实际硬件修改)
 * ==================================================================== */
#define LHE7909_SPI                     SPI2
#define LHE7909_SPI_CLK                 RCC_APB1Periph_SPI2
#define LHE7909_SPI_GPIO_CLK            RCC_APB2Periph_GPIOB
#define LHE7909_SPI_CS_PORT             GPIOB
#define LHE7909_SPI_CS_PIN              GPIO_Pin_12
#define LHE7909_SPI_SCK_PORT            GPIOB
#define LHE7909_SPI_SCK_PIN             GPIO_Pin_13
#define LHE7909_SPI_MISO_PORT           GPIOB
#define LHE7909_SPI_MISO_PIN            GPIO_Pin_14
#define LHE7909_SPI_MOSI_PORT           GPIOB
#define LHE7909_SPI_MOSI_PIN            GPIO_Pin_15

/* 控制引脚 */
#define LHE7909_DRDY_PORT               GPIOB
#define LHE7909_DRDY_PIN                GPIO_Pin_8
#define LHE7909_RESET_PORT              GPIOB
#define LHE7909_RESET_PIN               GPIO_Pin_9
#define LHE7909_START_PORT              GPIOB
#define LHE7909_START_PIN               GPIO_Pin_10

/* CS控制宏 */
#define LHE7909_CS_LOW()    GPIO_ResetBits(LHE7909_SPI_CS_PORT, LHE7909_SPI_CS_PIN)
#define LHE7909_CS_HIGH()   GPIO_SetBits(LHE7909_SPI_CS_PORT, LHE7909_SPI_CS_PIN)

/* DRDY读取 */
#define LHE7909_DRDY()      GPIO_ReadInputDataBit(LHE7909_DRDY_PORT, LHE7909_DRDY_PIN)

/* ====================================================================
 * SPI命令定义
 * ==================================================================== */
#define LHE7909_CMD_WAKEUP      0x02    /* 唤醒 */
#define LHE7909_CMD_STANDBY     0x04    /* 待机 */
#define LHE7909_CMD_RESET       0x06    /* 复位 */
#define LHE7909_CMD_START       0x08    /* 启动转换 */
#define LHE7909_CMD_STOP        0x0A    /* 停止转换 */
#define LHE7909_CMD_RDATAC      0x10    /* 连续读取数据 */
#define LHE7909_CMD_SDATAC      0x11    /* 停止连续读取 */
#define LHE7909_CMD_RDATA       0x12    /* 读取数据 */
#define LHE7909_CMD_RREG        0x20    /* 读寄存器 */
#define LHE7909_CMD_WREG        0x40    /* 写寄存器 */

/* ====================================================================
 * 寄存器地址
 * ==================================================================== */
#define LHE7909_REG_ID          0x00    /* ID寄存器 */
#define LHE7909_REG_CONFIG1     0x01    /* 配置1: 数据速率 */
#define LHE7909_REG_CONFIG2     0x02    /* 配置2: 测试信号 */
#define LHE7909_REG_CONFIG3     0x03    /* 配置3: 偏置驱动 */
#define LHE7909_REG_LOFF        0x04    /* 导联脱落 */
#define LHE7909_REG_CH1SET      0x05    /* 通道1设置 */
#define LHE7909_REG_CH2SET      0x06    /* 通道2设置 */
#define LHE7909_REG_CH3SET      0x07    /* 通道3设置 */
#define LHE7909_REG_CH4SET      0x08    /* 通道4设置 */
#define LHE7909_REG_CH5SET      0x09    /* 通道5设置 */
#define LHE7909_REG_CH6SET      0x0A    /* 通道6设置 */
#define LHE7909_REG_CH7SET      0x0B    /* 通道7设置 */
#define LHE7909_REG_CH8SET      0x0C    /* 通道8设置 */

/* ====================================================================
 * 数据速率定义 (CONFIG1)
 * ==================================================================== */
#define LHE7909_DR_250SPS       0x00    /* 250SPS */
#define LHE7909_DR_500SPS       0x01    /* 500SPS */
#define LHE7909_DR_1KSPS        0x02    /* 1000SPS */
#define LHE7909_DR_2KSPS        0x03    /* 2000SPS */
#define LHE7909_DR_4KSPS        0x04    /* 4000SPS */
#define LHE7909_DR_8KSPS        0x05    /* 8000SPS */
#define LHE7909_DR_16KSPS       0x06    /* 16000SPS */
#define LHE7909_DR_32KSPS       0x07    /* 32000SPS */

/* ====================================================================
 * 增益定义 (CHnSET)
 * ==================================================================== */
#define LHE7909_GAIN_1          0x00
#define LHE7909_GAIN_2          0x01
#define LHE7909_GAIN_3          0x02
#define LHE7909_GAIN_4          0x03
#define LHE7909_GAIN_6          0x04
#define LHE7909_GAIN_8          0x05
#define LHE7909_GAIN_12         0x06
#define LHE7909_GAIN_24         0x07

/* ====================================================================
 * 通道输入模式 (CHnSET MUX位)
 * ==================================================================== */
#define LHE7909_MUX_NORMAL      0x00    /* 正常输入 */
#define LHE7909_MUX_SHORTED     0x01    /* 短接测试 */
#define LHE7909_MUX_BIAS_MEAS   0x02    /* 偏置测量 */
#define LHE7909_MUX_MVDD        0x03    /* 电源测量 */
#define LHE7909_MUX_TEMP        0x04    /* 温度测量 */
#define LHE7909_MUX_TEST        0x05    /* 测试信号 */
#define LHE7909_MUX_BIAS_DRP    0x06    /* 偏置驱动正 */
#define LHE7909_MUX_BIAS_DRN    0x07    /* 偏置驱动负 */

/* ====================================================================
 * 数据包定义
 * ==================================================================== */
#define LHE7909_CHANNELS        8       /* 通道数 */
#define LHE7909_BYTES_PER_CH    3       /* 每通道字节数 */
#define LHE7909_STATUS_BYTES    3       /* 状态字节数 */
#define LHE7909_DATA_SIZE       (LHE7909_STATUS_BYTES + LHE7909_CHANNELS * LHE7909_BYTES_PER_CH)

/* ====================================================================
 * 函数声明
 * ==================================================================== */
void LHE7909_Init(void);
void LHE7909_Reset(void);
void LHE7909_Start(void);
void LHE7909_Stop(void);

/* SPI通信 */
uint8_t LHE7909_SendCmd(uint8_t cmd);
void LHE7909_WriteReg(uint8_t reg, uint8_t val);
uint8_t LHE7909_ReadReg(uint8_t reg);

/* 数据读取 */
uint8_t LHE7909_WaitDRDY(uint32_t timeout);
void LHE7909_ReadData(uint8_t *buf);

/* 配置 */
void LHE7909_SetDataRate(uint8_t dr);
void LHE7909_SetGain(uint8_t ch, uint8_t gain);
void LHE7909_SetMux(uint8_t ch, uint8_t mux);

/* 数据处理 */
int32_t LHE7909_ParseChannel(const uint8_t *buf, uint8_t ch);
float LHE7909_ConvertToUv(int32_t raw, uint8_t gain);

#endif /* __LHE7909_H */
