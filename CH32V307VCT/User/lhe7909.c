/**
 * @file lhe7909.c
 * LHE7909 脑电芯片驱动实现
 */
#include "lhe7909.h"
#include "debug.h"

/* ====================================================================
 * SPI底层驱动
 * ==================================================================== */
static void LHE7909_SPI_Init(void)
{
    SPI_InitTypeDef  SPI_InitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能时钟 */
    RCC_APB1PeriphClockCmd(LHE7909_SPI_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(LHE7909_SPI_GPIO_CLK, ENABLE);

    /* SPI GPIO配置: SCK(PB13), MISO(PB14), MOSI(PB15) */
    GPIO_InitStructure.GPIO_Pin   = LHE7909_SPI_SCK_PIN | LHE7909_SPI_MOSI_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(LHE7909_SPI_SCK_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin   = LHE7909_SPI_MISO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(LHE7909_SPI_MISO_PORT, &GPIO_InitStructure);

    /* CS引脚: PB12, 推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = LHE7909_SPI_CS_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(LHE7909_SPI_CS_PORT, &GPIO_InitStructure);

    LHE7909_CS_HIGH();

    /* 控制引脚配置 */
    /* DRDY(PB8): 上拉输入 */
    GPIO_InitStructure.GPIO_Pin   = LHE7909_DRDY_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init(LHE7909_DRDY_PORT, &GPIO_InitStructure);

    /* RESET(PB9), START(PB10): 推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = LHE7909_RESET_PIN | LHE7909_START_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(LHE7909_RESET_PORT, &GPIO_InitStructure);

    /* SPI配置 - CPOL=1, CPHA=1 (SPI Mode 3) */
    SPI_InitStructure.SPI_Direction         = SPI_Direction_2Lines_FullDuplex;
    SPI_InitStructure.SPI_Mode              = SPI_Mode_Master;
    SPI_InitStructure.SPI_DataSize          = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPOL              = SPI_CPOL_High;
    SPI_InitStructure.SPI_CPHA              = SPI_CPHA_2Edge;
    SPI_InitStructure.SPI_NSS               = SPI_NSS_Soft;
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;
    SPI_InitStructure.SPI_FirstBit          = SPI_FirstBit_MSB;
    SPI_InitStructure.SPI_CRCPolynomial     = 7;
    SPI_Init(LHE7909_SPI, &SPI_InitStructure);

    SPI_Cmd(LHE7909_SPI, ENABLE);
}

static uint8_t LHE7909_SPI_ReadWriteByte(uint8_t data)
{
    uint8_t retry = 0;
    while(SPI_I2S_GetFlagStatus(LHE7909_SPI, SPI_I2S_FLAG_TXE) == RESET) {
        if(++retry > 200) return 0;
    }
    SPI_I2S_SendData(LHE7909_SPI, data);
    retry = 0;
    while(SPI_I2S_GetFlagStatus(LHE7909_SPI, SPI_I2S_FLAG_RXNE) == RESET) {
        if(++retry > 200) return 0;
    }
    return SPI_I2S_ReceiveData(LHE7909_SPI);
}

/* ====================================================================
 * 基本操作
 * ==================================================================== */
void LHE7909_Init(void)
{
    LHE7909_SPI_Init();

    /* 复位芯片 */
    LHE7909_Reset();
    Delay_Ms(100);

    /* 配置为250SPS, 增益12 */
    LHE7909_SetDataRate(LHE7909_DR_250SPS);
    LHE7909_SetGain(0, LHE7909_GAIN_12);
    LHE7909_SetGain(1, LHE7909_GAIN_12);

    /* 启动转换 */
    LHE7909_Start();
}

void LHE7909_Reset(void)
{
    /* 硬件复位 */
    GPIO_ResetBits(LHE7909_RESET_PORT, LHE7909_RESET_PIN);
    Delay_Ms(10);
    GPIO_SetBits(LHE7909_RESET_PORT, LHE7909_RESET_PIN);
    Delay_Ms(100);

    /* 软件复位 */
    LHE7909_SendCmd(LHE7909_CMD_RESET);
    Delay_Ms(100);
}

void LHE7909_Start(void)
{
    /* 拉高START引脚 */
    GPIO_SetBits(LHE7909_START_PORT, LHE7909_START_PIN);
    LHE7909_SendCmd(LHE7909_CMD_START);
}

void LHE7909_Stop(void)
{
    GPIO_ResetBits(LHE7909_START_PORT, LHE7909_START_PIN);
    LHE7909_SendCmd(LHE7909_CMD_STOP);
}

/* ====================================================================
 * SPI通信
 * ==================================================================== */
uint8_t LHE7909_SendCmd(uint8_t cmd)
{
    LHE7909_CS_LOW();
    uint8_t result = LHE7909_SPI_ReadWriteByte(cmd);
    LHE7909_CS_HIGH();
    return result;
}

void LHE7909_WriteReg(uint8_t reg, uint8_t val)
{
    LHE7909_CS_LOW();
    LHE7909_SPI_ReadWriteByte(LHE7909_CMD_WREG | reg);
    Delay_Us(5);
    LHE7909_SPI_ReadWriteByte(0x00);  /* 写1个寄存器 */
    Delay_Us(5);
    LHE7909_SPI_ReadWriteByte(val);
    Delay_Us(5);
    LHE7909_CS_HIGH();
}

uint8_t LHE7909_ReadReg(uint8_t reg)
{
    LHE7909_CS_LOW();
    LHE7909_SPI_ReadWriteByte(LHE7909_CMD_RREG | reg);
    Delay_Us(5);
    LHE7909_SPI_ReadWriteByte(0x00);  /* 读1个寄存器 */
    Delay_Us(5);
    uint8_t val = LHE7909_SPI_ReadWriteByte(0x00);
    Delay_Us(5);
    LHE7909_CS_HIGH();
    return val;
}

/* ====================================================================
 * 数据读取
 * ==================================================================== */
uint8_t LHE7909_WaitDRDY(uint32_t timeout)
{
    uint32_t tick = 0;
    while(LHE7909_DRDY()) {
        if(++tick >= timeout) return 0;  /* 超时 */
        Delay_Us(10);
    }
    return 1;  /* 数据就绪 */
}

void LHE7909_ReadData(uint8_t *buf)
{
    LHE7909_CS_LOW();

    /* 发送RDATA命令 */
    LHE7909_SPI_ReadWriteByte(LHE7909_CMD_RDATA);
    Delay_Us(5);

    /* 读取数据: 3字节状态 + 8×3字节通道数据 = 27字节 */
    for(int i = 0; i < LHE7909_DATA_SIZE; i++) {
        buf[i] = LHE7909_SPI_ReadWriteByte(0x00);
    }

    LHE7909_CS_HIGH();
}

/* ====================================================================
 * 配置函数
 * ==================================================================== */
void LHE7909_SetDataRate(uint8_t dr)
{
    uint8_t config1 = LHE7909_ReadReg(LHE7909_REG_CONFIG1);
    config1 = (config1 & 0xF8) | (dr & 0x07);
    LHE7909_WriteReg(LHE7909_REG_CONFIG1, config1);
}

void LHE7909_SetGain(uint8_t ch, uint8_t gain)
{
    if(ch > 7) return;
    uint8_t reg = LHE7909_REG_CH1SET + ch;
    uint8_t val = LHE7909_ReadReg(reg);
    val = (val & 0x8F) | ((gain & 0x07) << 4);
    LHE7909_WriteReg(reg, val);
}

void LHE7909_SetMux(uint8_t ch, uint8_t mux)
{
    if(ch > 7) return;
    uint8_t reg = LHE7909_REG_CH1SET + ch;
    uint8_t val = LHE7909_ReadReg(reg);
    val = (val & 0xF8) | (mux & 0x07);
    LHE7909_WriteReg(reg, val);
}

/* ====================================================================
 * 数据处理
 * ==================================================================== */
int32_t LHE7909_ParseChannel(const uint8_t *buf, uint8_t ch)
{
    if(ch > 7) return 0;

    /* 跳过3字节状态，每通道3字节 */
    uint16_t offset = LHE7909_STATUS_BYTES + ch * LHE7909_BYTES_PER_CH;

    /* 24位二进制补码 */
    int32_t raw = ((int32_t)buf[offset] << 16) |
                  ((int32_t)buf[offset + 1] << 8) |
                  ((int32_t)buf[offset + 2]);

    /* 符号扩展 */
    if(raw & 0x800000) {
        raw |= 0xFF000000;
    }

    return raw;
}

float LHE7909_ConvertToUv(int32_t raw, uint8_t gain)
{
    /*
     * 计算公式:
     * LSB = (2 × VREF / Gain) / 2^24
     * VREF = 4V (内部基准)
     * 电压(uV) = raw × LSB × 1e6
     */
    float vref = 4.0f;
    float lsb = (2.0f * vref / (float)(1 << gain)) / (float)(1 << 24);
    return raw * lsb * 1e6f;
}
