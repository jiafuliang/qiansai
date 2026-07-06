#ifndef __TOUCH_H
#define __TOUCH_H

#include "ch32v30x.h"

/* ========== XPT2046 引脚 (SPI1) ========== */
#define TP_SCK_PORT   GPIOA
#define TP_SCK_PIN    GPIO_Pin_5
#define TP_MOSI_PORT  GPIOA
#define TP_MOSI_PIN   GPIO_Pin_7
#define TP_MISO_PORT  GPIOA
#define TP_MISO_PIN   GPIO_Pin_6
#define TP_CS_PORT    GPIOA
#define TP_CS_PIN     GPIO_Pin_4
#define TP_IRQ_PORT   GPIOA
#define TP_IRQ_PIN    GPIO_Pin_3

/* ===== 公有接口 ===== */
void Touch_Init(void);
uint8_t Touch_IsPressed(void);
uint16_t Touch_ReadX(void);
uint16_t Touch_ReadY(void);
uint8_t Touch_ReadXY(uint16_t *x, uint16_t *y);

#endif
