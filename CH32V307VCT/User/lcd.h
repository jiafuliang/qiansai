#ifndef __LCD_H
#define __LCD_H

#include "ch32v30x.h"

/* ========== GPIO 模拟 8bit 8080 并口 ==========
 * PD8-PD15 → DB0-DB7  (数据总线)
 * PD4      → RS       (0=命令, 1=数据)
 * PD5      → WR       (写选通, 上升沿锁存)
 * PE0      → RST
 * PE1      → BL
 * CS → GND (永久使能)
 * RD → 3.3V(禁读)
 */
/* RS / WR 引脚 */
#define LCD_RS_PORT   GPIOD
#define LCD_RS_PIN    GPIO_Pin_4
#define LCD_WR_PORT   GPIOD
#define LCD_WR_PIN    GPIO_Pin_5

/* RST / BL 引脚 */
#define LCD_RST_PORT  GPIOE
#define LCD_RST_PIN   GPIO_Pin_0
#define LCD_BL_PORT   GPIOE
#define LCD_BL_PIN    GPIO_Pin_1

/* 分辨率 */
#define LCD_WIDTH     480
#define LCD_HEIGHT    320

/* RGB565 颜色 */
#define RGB565(r,g,b) (((r>>3)<<11) | ((g>>2)<<5) | (b>>3))
#define COLOR_BLACK   0x0000
#define COLOR_WHITE   0xFFFF
#define COLOR_RED     0xF800
#define COLOR_GREEN   0x07E0
#define COLOR_BLUE    0x001F
#define COLOR_YELLOW  0xFFE0
#define COLOR_CYAN    0x07FF
#define COLOR_MAGENTA 0xF81F
#define COLOR_ORANGE  0xFC00

/* ===== 公有接口 ===== */
void LCD_Init(void);
void LCD_Backlight(uint8_t on);

/* 底层 */
void LCD_WriteCmd(uint8_t cmd);
void LCD_WriteData(uint8_t data);
void LCD_WriteData16(uint16_t data);
void LCD_WriteBuffer(const uint8_t *buf, uint32_t len);

/* 绘图 */
void LCD_SetCursor(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void LCD_SetWindow(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void LCD_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void LCD_Fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void LCD_DrawImage(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                   const uint8_t *img);

#endif
