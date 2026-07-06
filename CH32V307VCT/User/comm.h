#ifndef __COMM_H
#define __COMM_H

#include "config.h"

void Comm_Init(void);
void Comm_Send(const char *str);
uint8_t Comm_Available(void);
uint8_t *Comm_GetCmd(void);
uint8_t Comm_GetMode(void);
void Comm_Poll(void);

/* USART1 中断接收 — 在 ch32v30x_it.c 中调用 */
void Comm_IRQ_Handler(uint8_t byte);

#endif
