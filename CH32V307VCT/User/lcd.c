/* ILI9488 驱动 —— GPIO 模拟 8bit 8080 并口
 * 硬件连接:
 *   PD4(RS)  PD5(WR)
 *   PD8~PD15 → DB0~DB7
 *   PE0(RST)  PE1(BL)
 *   CS→GND   RD→3.3V
 */
#include "lcd.h"
#include "debug.h"

/* ====================================================================
 * GPIO 初始化
 * ==================================================================== */
static void LCD_GPIO_Init(void)
{
    GPIO_InitTypeDef g;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD |
                           RCC_APB2Periph_GPIOE, ENABLE);

    /* PD4(RS), PD5(WR), PD8~PD15(DB0~DB7) — PP 50MHz */
    g.GPIO_Pin   = GPIO_Pin_4 | GPIO_Pin_5 |
                   GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11 |
                   GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOD, &g);

    /* PE0(RST), PE1(BL) — PP 50MHz */
    g.GPIO_Pin   = GPIO_Pin_0 | GPIO_Pin_1;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOE, &g);

    /* 初始状态: RS=0, WR=高, RST=高, BL=高 */
    GPIO_ResetBits(LCD_RS_PORT, LCD_RS_PIN);
    GPIO_SetBits(LCD_WR_PORT, LCD_WR_PIN);
    GPIO_SetBits(LCD_RST_PORT, LCD_RST_PIN);
    GPIO_SetBits(LCD_BL_PORT, LCD_BL_PIN);
}

/* ====================================================================
 * 底层写入 — 位敲
 * ==================================================================== */

/* 将 8bit data 放到 PD8~PD15 总线 */
static inline void LCD_SetDataBus(uint8_t data)
{
    GPIOD->BCR  = 0xFF00;                        /* 清 PD8~PD15 */
    GPIOD->BSHR = ((uint16_t)data << 8) & 0xFF00; /* 置位对应位 */
}

/* 写入 1 字节，is_data=1 → 数据，is_data=0 → 命令 */
static void LCD_Write(uint8_t is_data, uint8_t data)
{
    /* RS 电平 */
    if(is_data)
        GPIO_SetBits(LCD_RS_PORT, LCD_RS_PIN);
    else
        GPIO_ResetBits(LCD_RS_PORT, LCD_RS_PIN);

    /* 放数据到总线 */
    LCD_SetDataBus(data);

    /* WR 负脉冲 (数据在上升沿锁存) */
    GPIO_ResetBits(LCD_WR_PORT, LCD_WR_PIN);     /* WR ↓ */
    __NOP(); __NOP(); __NOP();                   /* ≥15ns @144MHz */
    GPIO_SetBits(LCD_WR_PORT, LCD_WR_PIN);       /* WR ↑ */
}

void LCD_WriteCmd(uint8_t cmd)
{
    LCD_Write(0, cmd);
}

void LCD_WriteData(uint8_t data)
{
    LCD_Write(1, data);
}

void LCD_WriteData16(uint16_t data)
{
    LCD_Write(1, (uint8_t)(data >> 8));          /* 高字节先发 */
    LCD_Write(1, (uint8_t)(data & 0xFF));        /* 低字节 */
}

void LCD_WriteBuffer(const uint8_t *buf, uint32_t len)
{
    for(uint32_t i = 0; i < len; i++)
        LCD_Write(1, buf[i]);
}

/* ====================================================================
 * ILI9488 初始化
 * ==================================================================== */
static void LCD_ILI9488_Reset(void)
{
    GPIO_ResetBits(LCD_RST_PORT, LCD_RST_PIN);   /* RST ↓ */
    Delay_Ms(10);
    GPIO_SetBits(LCD_RST_PORT, LCD_RST_PIN);     /* RST ↑ */
    Delay_Ms(120);
}

static void LCD_ILI9488_InitSeq(void)
{
    LCD_WriteCmd(0x01);                           /* Software Reset */
    Delay_Ms(120);

    LCD_WriteCmd(0x11);                           /* Sleep Out */
    Delay_Ms(120);

    LCD_WriteCmd(0x36);                           /* MADCTL */
    LCD_WriteData(0x28);   /* MV=1, MY=1, BGR=1 → 横屏 */

    LCD_WriteCmd(0x3A);                           /* COLMOD */
    LCD_WriteData(0x55);   /* RGB565 16bit */

    /* Power */
    LCD_WriteCmd(0xC0);
    LCD_WriteData(0x0D);
    LCD_WriteData(0x14);

    LCD_WriteCmd(0xC1);
    LCD_WriteData(0x0B);

    LCD_WriteCmd(0xC5);
    LCD_WriteData(0x28);
    LCD_WriteData(0x28);

    /* Gamma */
    LCD_WriteCmd(0xE0);
    const uint8_t gp[] = { 0x0F,0x1F,0x1C,0x0C,0x0F,0x08,0x48,0x98,
                           0x37,0x0A,0x13,0x04,0x11,0x0D,0x00 };
    for(int i=0;i<15;i++) LCD_WriteData(gp[i]);

    LCD_WriteCmd(0xE1);
    const uint8_t gn[] = { 0x0F,0x32,0x2E,0x0B,0x0D,0x05,0x47,0x75,
                           0x37,0x06,0x10,0x03,0x27,0x3F,0x00 };
    for(int i=0;i<15;i++) LCD_WriteData(gn[i]);

    LCD_WriteCmd(0x29);                           /* Display ON */
    Delay_Ms(50);
}

/* ====================================================================
 * 公有接口
 * ==================================================================== */
void LCD_Init(void)
{
    LCD_GPIO_Init();
    LCD_ILI9488_Reset();
    LCD_ILI9488_InitSeq();
    LCD_Fill(0, 0, LCD_WIDTH-1, LCD_HEIGHT-1, COLOR_BLACK);
}

void LCD_Backlight(uint8_t on)
{
    if(on)
        GPIO_SetBits(LCD_BL_PORT, LCD_BL_PIN);
    else
        GPIO_ResetBits(LCD_BL_PORT, LCD_BL_PIN);
}

/* ====================================================================
 * 绘图原语
 * ==================================================================== */
void LCD_SetCursor(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    LCD_WriteCmd(0x2A);
    LCD_WriteData16(x1);
    LCD_WriteData16(x2);

    LCD_WriteCmd(0x2B);
    LCD_WriteData16(y1);
    LCD_WriteData16(y2);
}

void LCD_SetWindow(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    LCD_SetCursor(x1, y1, x2, y2);
    LCD_WriteCmd(0x2C);
}

void LCD_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    LCD_SetWindow(x, y, x, y);
    LCD_WriteData16(color);
}

void LCD_Fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    uint32_t pixels = (uint32_t)(x2 - x1 + 1) * (y2 - y1 + 1);
    LCD_SetWindow(x1, y1, x2, y2);
    for(uint32_t i = 0; i < pixels; i++)
        LCD_WriteData16(color);
}

void LCD_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                   const uint8_t *img)
{
    uint32_t pixels = (uint32_t)w * h;
    LCD_SetWindow(x, y, x + w - 1, y + h - 1);
    for(uint32_t i = 0; i < pixels; i++) {
        LCD_WriteData(img[i*2]);
        LCD_WriteData(img[i*2 + 1]);
    }
}
