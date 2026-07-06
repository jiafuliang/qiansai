#include "cdc.h"
#include "USB_Device/ch32v30x_usbfs_device.h"
#include "string.h"

/* ========== 环形接收缓冲区 ========== */
#define CDC_RX_BUF_SIZE  256

static uint8_t  rx_buf[CDC_RX_BUF_SIZE];
static volatile uint16_t rx_head;
static uint16_t rx_tail;

/* ========== 发送状态 ========== */
static volatile uint8_t tx_busy;

void CDC_Init(void)
{
    rx_head = 0;
    rx_tail = 0;
    tx_busy = 0;
}

/* ── USB 中断中调用：压入接收数据 ── */
void CDC_RxCallback(const uint8_t *data, uint16_t len)
{
    for(uint16_t i = 0; i < len; i++) {
        uint16_t next = (rx_head + 1) % CDC_RX_BUF_SIZE;
        if(next != rx_tail) {
            rx_buf[rx_head] = data[i];
            rx_head = next;
        }
    }
}

/* ── USB 中断中调用：发送完成回调 ── */
void CDC_TxComplete(void)
{
    tx_busy = 0;
}

uint16_t CDC_Available(void)
{
    if(rx_head >= rx_tail)
        return rx_head - rx_tail;
    else
        return CDC_RX_BUF_SIZE - rx_tail + rx_head;
}

uint16_t CDC_Read(void *buf, uint16_t maxlen)
{
    uint16_t cnt = 0;
    uint8_t *p = (uint8_t *)buf;

    while(cnt < maxlen && rx_tail != rx_head) {
        p[cnt++] = rx_buf[rx_tail];
        rx_tail = (rx_tail + 1) % CDC_RX_BUF_SIZE;
    }
    return cnt;
}

void CDC_Write(const void *buf, uint16_t len)
{
    if(len == 0 || len > 64) return;
    if(tx_busy) return;

    tx_busy = 1;
    USBFS_Endp_DataUp(DEF_UEP3, (uint8_t *)buf, len, DEF_UEP_CPY_LOAD);
}

void CDC_WriteString(const char *str)
{
    CDC_Write(str, (uint16_t)strlen(str));
}

uint8_t CDC_IsTxBusy(void)
{
    return tx_busy;
}
