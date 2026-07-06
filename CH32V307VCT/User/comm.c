#include "comm.h"
#include "bci_ctrl.h"
#include "motion.h"
#include <string.h>

/* ========== 命令帧接收缓冲区 ========== */
#define RX_BUF_SIZE  256

static uint8_t  rx_buf[RX_BUF_SIZE];
static uint16_t rx_idx = 0;
static volatile uint8_t  rx_ok  = 0;
static uint8_t  rx_mode = 0;   /* 0=空闲 1=$  2=#  3=[ */

/* 单字符命令 */
static void short_cmd(uint8_t byte)
{
    switch(byte) {
        case 'q': BCI_TriggerAction(1);  Comm_Send("[ok,q]\r\n"); break;
        case 'w': BCI_TriggerAction(2);  Comm_Send("[ok,w]\r\n"); break;
        case 'a': BCI_TriggerAction(3);  Comm_Send("[ok,a]\r\n"); break;
        case 's': BCI_TriggerAction(4);  Comm_Send("[ok,s]\r\n"); break;
        case 'z': BCI_TriggerAction(5);  Comm_Send("[ok,z]\r\n"); break;
        case 'x': BCI_TriggerAction(6);  Comm_Send("[ok,x]\r\n"); break;
        case 'e': BCI_TriggerAction(7);  Comm_Send("[ok,e]\r\n"); break;
        case 'r': BCI_TriggerAction(8);  Comm_Send("[ok,r]\r\n"); break;
        case 'c': BCI_TriggerAction(9);  Comm_Send("[ok,c]\r\n"); break;
        case 'v': BCI_TriggerAction(10); Comm_Send("[ok,v]\r\n"); break;
        case 'o': BCI_TriggerAction(11); Comm_Send("[ok,o]\r\n"); break;
        case 'p': BCI_TriggerAction(12); Comm_Send("[ok,p]\r\n"); break;
        case '0': BCI_TriggerAction(0);  Comm_Send("[ok,0]\r\n"); break;
        case 'h': Motion_Play(SEQ_HOME); Comm_Send("[ok,h]\r\n"); break;
        default: break;
    }
}

/* 命令帧起始字符检测 */
static void feed_byte(uint8_t byte)
{
    if(rx_mode == 0) {
        if(byte == '[')      rx_mode = 3;
        else if(byte == '$') rx_mode = 1;
        else if(byte == '#') rx_mode = 2;
        else { short_cmd(byte); return; }
        rx_idx = 0;
    }

    if(rx_idx < RX_BUF_SIZE - 1)
        rx_buf[rx_idx++] = byte;

    /* 帧结束检测 */
    if((rx_mode == 3 && byte == ']') ||
       (rx_mode == 1 && byte == '!') ||
       (rx_mode == 2 && (byte == '!' || byte == '\n' || byte == '\r')))
    {
        rx_buf[rx_idx] = '\0';
        rx_ok = 1;
    }

    /* 溢出保护 */
    if(rx_idx >= RX_BUF_SIZE - 1) { rx_idx = 0; rx_mode = 0; }
}

void Comm_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    /* PA9 = TX (复用推挽) */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA10 = RX (上拉输入) */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate = CFG.uart_baud;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART1, &USART_InitStructure);

    /* 开 RX 中断 */
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USART1, ENABLE);
}

void Comm_Send(const char *str)
{
    while(*str) {
        USART_SendData(USART1, (uint8_t)*str++);
        while(USART_GetFlagStatus(USART1, USART_FLAG_TC) == RESET);
    }
}

uint8_t Comm_Available(void)
{
    return rx_ok;
}

uint8_t *Comm_GetCmd(void)
{
    rx_ok = 0;
    rx_mode = 0;   /* ← 复位帧模式，下一帧从头开始 */
    return rx_buf;
}

uint8_t Comm_GetMode(void)
{
    return rx_mode;
}

void Comm_Poll(void)
{
    /* 中断模式，无需轮询 */
}

/* ── 中断中调用 ── */
void Comm_IRQ_Handler(uint8_t byte)
{
    feed_byte(byte);
}
