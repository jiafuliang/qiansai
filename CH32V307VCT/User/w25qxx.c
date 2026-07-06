/**
 * @file w25qxx.c
 * W25QXX SPI Flash 驱动实现
 */
#include "w25qxx.h"
#include "debug.h"

/* ====================================================================
 * SPI 底层驱动
 * ==================================================================== */
static void W25QXX_SPI_Init(void)
{
    SPI_InitTypeDef  SPI_InitStructure;
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能时钟 - SPI2用APB1, GPIO用APB2 */
    RCC_APB1PeriphClockCmd(W25QXX_SPI_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(W25QXX_SPI_GPIO_CLK, ENABLE);

    /* SPI GPIO 配置: SCK(PB13), MISO(PB14), MOSI(PB15) */
    GPIO_InitStructure.GPIO_Pin   = W25QXX_SPI_SCK_PIN | W25QXX_SPI_MOSI_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(W25QXX_SPI_SCK_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin   = W25QXX_SPI_MISO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(W25QXX_SPI_MISO_PORT, &GPIO_InitStructure);

    /* CS 引脚: PB12, 推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = W25QXX_SPI_CS_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(W25QXX_SPI_CS_PORT, &GPIO_InitStructure);

    W25QXX_CS_HIGH();

    /* SPI 配置 - SPI2时钟36MHz, /4 = 9MHz */
    SPI_InitStructure.SPI_Direction         = SPI_Direction_2Lines_FullDuplex;
    SPI_InitStructure.SPI_Mode              = SPI_Mode_Master;
    SPI_InitStructure.SPI_DataSize          = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPOL              = SPI_CPOL_High;
    SPI_InitStructure.SPI_CPHA              = SPI_CPHA_2Edge;
    SPI_InitStructure.SPI_NSS               = SPI_NSS_Soft;
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;  /* 36MHz/4 = 9MHz */
    SPI_InitStructure.SPI_FirstBit          = SPI_FirstBit_MSB;
    SPI_InitStructure.SPI_CRCPolynomial     = 7;
    SPI_Init(W25QXX_SPI, &SPI_InitStructure);

    SPI_Cmd(W25QXX_SPI, ENABLE);
}

static uint8_t W25QXX_SPI_ReadWriteByte(uint8_t data)
{
    uint8_t retry = 0;
    while(SPI_I2S_GetFlagStatus(W25QXX_SPI, SPI_I2S_FLAG_TXE) == RESET) {
        if(++retry > 200) return 0;
    }
    SPI_I2S_SendData(W25QXX_SPI, data);
    retry = 0;
    while(SPI_I2S_GetFlagStatus(W25QXX_SPI, SPI_I2S_FLAG_RXNE) == RESET) {
        if(++retry > 200) return 0;
    }
    return SPI_I2S_ReceiveData(W25QXX_SPI);
}

/* ====================================================================
 * W25QXX 基本操作
 * ==================================================================== */
void W25QXX_Init(void)
{
    W25QXX_SPI_Init();
    W25QXX_CS_HIGH();
    W25QXX_WriteEnable();
    W25QXX_ReleasePowerDown();
    Delay_Ms(10);
}

uint32_t W25QXX_ReadID(void)
{
    uint32_t id = 0;

    W25QXX_CS_LOW();
    W25QXX_SPI_ReadWriteByte(W25QXX_CMD_JEDEC_ID);
    id  = W25QXX_SPI_ReadWriteByte(0xFF) << 16;
    id |= W25QXX_SPI_ReadWriteByte(0xFF) << 8;
    id |= W25QXX_SPI_ReadWriteByte(0xFF);
    W25QXX_CS_HIGH();

    return id;
}

uint8_t W25QXX_ReadSR(uint8_t reg)
{
    uint8_t val = 0;

    W25QXX_CS_LOW();
    if(reg == 1)
        W25QXX_SPI_ReadWriteByte(W25QXX_CMD_READ_STATUS_REG1);
    else
        W25QXX_SPI_ReadWriteByte(W25QXX_CMD_READ_STATUS_REG2);
    val = W25QXX_SPI_ReadWriteByte(0xFF);
    W25QXX_CS_HIGH();

    return val;
}

void W25QXX_WriteSR(uint8_t reg, uint8_t val)
{
    W25QXX_CS_LOW();
    if(reg == 1)
        W25QXX_SPI_ReadWriteByte(W25QXX_CMD_WRITE_STATUS_REG);
    else
        W25QXX_SPI_ReadWriteByte(W25QXX_CMD_WRITE_STATUS_REG);
    W25QXX_SPI_ReadWriteByte(val);
    W25QXX_CS_HIGH();
}

void W25QXX_WriteEnable(void)
{
    W25QXX_CS_LOW();
    W25QXX_SPI_ReadWriteByte(W25QXX_CMD_WRITE_ENABLE);
    W25QXX_CS_HIGH();
}

void W25QXX_WriteDisable(void)
{
    W25QXX_CS_LOW();
    W25QXX_SPI_ReadWriteByte(W25QXX_CMD_WRITE_DISABLE);
    W25QXX_CS_HIGH();
}

void W25QXX_WaitBusy(void)
{
    uint32_t timeout = 0;
    while((W25QXX_ReadSR(1) & W25QXX_STATUS_BUSY) == 0x01) {
        if(++timeout > 0xFFFFFF) break;
    }
}

void W25QXX_ReleasePowerDown(void)
{
    W25QXX_CS_LOW();
    W25QXX_SPI_ReadWriteByte(W25QXX_CMD_RELEASE_PD);
    W25QXX_CS_HIGH();
}

/* ====================================================================
 * 数据读写
 * ==================================================================== */
void W25QXX_ReadData(uint32_t addr, uint8_t *buf, uint32_t len)
{
    uint32_t i;

    W25QXX_CS_LOW();
    W25QXX_SPI_ReadWriteByte(W25QXX_CMD_READ_DATA);
    W25QXX_SPI_ReadWriteByte((addr >> 16) & 0xFF);
    W25QXX_SPI_ReadWriteByte((addr >> 8)  & 0xFF);
    W25QXX_SPI_ReadWriteByte(addr & 0xFF);
    for(i = 0; i < len; i++) {
        buf[i] = W25QXX_SPI_ReadWriteByte(0xFF);
    }
    W25QXX_CS_HIGH();
}

void W25QXX_WritePage(uint32_t addr, const uint8_t *buf, uint16_t len)
{
    uint16_t i;

    W25QXX_WriteEnable();
    W25QXX_CS_LOW();
    W25QXX_SPI_ReadWriteByte(W25QXX_CMD_PAGE_PROGRAM);
    W25QXX_SPI_ReadWriteByte((addr >> 16) & 0xFF);
    W25QXX_SPI_ReadWriteByte((addr >> 8)  & 0xFF);
    W25QXX_SPI_ReadWriteByte(addr & 0xFF);
    for(i = 0; i < len; i++) {
        W25QXX_SPI_ReadWriteByte(buf[i]);
    }
    W25QXX_CS_HIGH();
    W25QXX_WaitBusy();
}

void W25QXX_WriteData(uint32_t addr, const uint8_t *buf, uint32_t len)
{
    uint32_t page_remain;

    while(len > 0) {
        page_remain = W25QXX_PAGE_SIZE - (addr % W25QXX_PAGE_SIZE);
        if(len > page_remain)
            len -= page_remain;
        else
            page_remain = len;

        W25QXX_WritePage(addr, buf, page_remain);
        addr += page_remain;
        buf  += page_remain;
        len   = (len > page_remain) ? (len - page_remain) : 0;
    }
}

void W25QXX_EraseSector(uint32_t addr)
{
    addr *= W25QXX_SECTOR_SIZE;

    W25QXX_WriteEnable();
    W25QXX_CS_LOW();
    W25QXX_SPI_ReadWriteByte(W25QXX_CMD_SECTOR_ERASE);
    W25QXX_SPI_ReadWriteByte((addr >> 16) & 0xFF);
    W25QXX_SPI_ReadWriteByte((addr >> 8)  & 0xFF);
    W25QXX_SPI_ReadWriteByte(addr & 0xFF);
    W25QXX_CS_HIGH();
    W25QXX_WaitBusy();
}

void W25QXX_EraseBlock32K(uint32_t addr)
{
    W25QXX_WriteEnable();
    W25QXX_CS_LOW();
    W25QXX_SPI_ReadWriteByte(W25QXX_CMD_BLOCK_ERASE_32K);
    W25QXX_SPI_ReadWriteByte((addr >> 16) & 0xFF);
    W25QXX_SPI_ReadWriteByte((addr >> 8)  & 0xFF);
    W25QXX_SPI_ReadWriteByte(addr & 0xFF);
    W25QXX_CS_HIGH();
    W25QXX_WaitBusy();
}

void W25QXX_EraseBlock64K(uint32_t addr)
{
    W25QXX_WriteEnable();
    W25QXX_CS_LOW();
    W25QXX_SPI_ReadWriteByte(W25QXX_CMD_BLOCK_ERASE_64K);
    W25QXX_SPI_ReadWriteByte((addr >> 16) & 0xFF);
    W25QXX_SPI_ReadWriteByte((addr >> 8)  & 0xFF);
    W25QXX_SPI_ReadWriteByte(addr & 0xFF);
    W25QXX_CS_HIGH();
    W25QXX_WaitBusy();
}

void W25QXX_EraseChip(void)
{
    W25QXX_WriteEnable();
    W25QXX_CS_LOW();
    W25QXX_SPI_ReadWriteByte(W25QXX_CMD_CHIP_ERASE);
    W25QXX_CS_HIGH();
    W25QXX_WaitBusy();
}
