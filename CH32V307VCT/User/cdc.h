#ifndef __CDC_H
#define __CDC_H

#include "config.h"

void CDC_Init(void);

/* 接收 */
uint16_t CDC_Available(void);
uint16_t CDC_Read(void *buf, uint16_t maxlen);

/* 发送 */
void CDC_Write(const void *buf, uint16_t len);
void CDC_WriteString(const char *str);
uint8_t CDC_IsTxBusy(void);

/* 供 USB 中断调用 */
void CDC_RxCallback(const uint8_t *data, uint16_t len);
void CDC_TxComplete(void);

#endif
