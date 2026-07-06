/* XPT2046 电阻触摸驱动 — 软件 SPI 位敲 */
#include "touch.h"
#include "debug.h"

/* 控制字节 */
#define CMD_X_READ  0xD0   /* X通道, 12bit, 差分 */
#define CMD_Y_READ  0x90   /* Y通道, 12bit, 差分 */

/* ========== 软件 SPI 宏 ========== */
#define TCLK_H()  (GPIOA->BSHR = GPIO_Pin_5)
#define TCLK_L()  (GPIOA->BCR  = GPIO_Pin_5)
#define TCS_L()   (GPIOA->BCR  = GPIO_Pin_4)
#define TCS_H()   (GPIOA->BSHR = GPIO_Pin_4)
#define TMOSI_H() (GPIOA->BSHR = GPIO_Pin_7)
#define TMOSI_L() (GPIOA->BCR  = GPIO_Pin_7)
#define TMISO_R() ((GPIOA->INDR >> 6) & 1)

static void tp_delay(void)
{
    __NOP(); __NOP();
}

/* ====================================================================
 * 软件 SPI 收发 1 字节
 * ==================================================================== */
static uint8_t TP_SW_SPI_RW(uint8_t data)
{
    uint8_t i, val = 0;

    for(i = 0; i < 8; i++) {
        /* MOSI 置位 */
        if(data & 0x80)
            TMOSI_H();
        else
            TMOSI_L();
        data <<= 1;

        TCLK_H();                           /* SCK ↑ */
        tp_delay();
        val = (val << 1) | TMISO_R();        /* 读 MISO */
        TCLK_L();                           /* SCK ↓ */
        tp_delay();
    }
    return val;
}

/* ====================================================================
 * 读 12bit ADC
 * ==================================================================== */
static uint16_t TP_ReadADC(uint8_t cmd)
{
    uint16_t val;

    TCS_L();
    TP_SW_SPI_RW(cmd);
    uint8_t h = TP_SW_SPI_RW(0xFF);
    uint8_t l = TP_SW_SPI_RW(0xFF);
    TCS_H();

    val = ((uint16_t)h << 8) | l;
    val >>= 4;          /* 12bit 右对齐 */
    return val;
}

/* ====================================================================
 * 公有接口
 * ==================================================================== */
void Touch_Init(void)
{
    GPIO_InitTypeDef g;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /* PA5(SCK), PA7(MOSI), PA4(CS) — 推挽输出 */
    g.GPIO_Pin   = GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_7;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOA, &g);

    /* PA6(MISO) — 浮空输入 */
    g.GPIO_Pin   = GPIO_Pin_6;
    g.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &g);

    /* PA3(IRQ) — 上拉输入 */
    g.GPIO_Pin   = GPIO_Pin_3;
    g.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &g);

    /* 初始态 */
    TCS_H();
    TCLK_L();
}

uint8_t Touch_IsPressed(void)
{
    return (GPIO_ReadInputDataBit(TP_IRQ_PORT, TP_IRQ_PIN) == Bit_RESET);
}

uint16_t Touch_ReadX(void)
{
    uint16_t v1 = TP_ReadADC(CMD_X_READ);
    uint16_t v2 = TP_ReadADC(CMD_X_READ);
    uint16_t v3 = TP_ReadADC(CMD_X_READ);
    /* 中位值 */
    if(v1 > v2) { uint16_t t=v1; v1=v2; v2=t; }
    if(v2 > v3) { uint16_t t=v2; v2=v3; v3=t; }
    if(v1 > v2) { uint16_t t=v1; v1=v2; v2=t; }
    return v2;
}

uint16_t Touch_ReadY(void)
{
    uint16_t v1 = TP_ReadADC(CMD_Y_READ);
    uint16_t v2 = TP_ReadADC(CMD_Y_READ);
    uint16_t v3 = TP_ReadADC(CMD_Y_READ);
    if(v1 > v2) { uint16_t t=v1; v1=v2; v2=t; }
    if(v2 > v3) { uint16_t t=v2; v2=v3; v3=t; }
    if(v1 > v2) { uint16_t t=v1; v1=v2; v2=t; }
    return v2;
}

uint8_t Touch_ReadXY(uint16_t *x, uint16_t *y)
{
    if(!Touch_IsPressed()) return 0;
    *x = Touch_ReadX();
    *y = Touch_ReadY();
    return 1;
}
