/**
 * @file w25qxx.h
 * W25QXX SPI Flash 驱动
 */
#ifndef __W25QXX_H
#define __W25QXX_H

#include "ch32v30x.h"

/* W25QXX 命令定义 */
#define W25QXX_CMD_WRITE_ENABLE        0x06
#define W25QXX_CMD_WRITE_DISABLE       0x04
#define W25QXX_CMD_READ_STATUS_REG1    0x05
#define W25QXX_CMD_READ_STATUS_REG2    0x35
#define W25QXX_CMD_WRITE_STATUS_REG    0x01
#define W25QXX_CMD_READ_DATA           0x03
#define W25QXX_CMD_FAST_READ           0x0B
#define W25QXX_CMD_PAGE_PROGRAM        0x02
#define W25QXX_CMD_SECTOR_ERASE        0x20
#define W25QXX_CMD_BLOCK_ERASE_32K     0x52
#define W25QXX_CMD_BLOCK_ERASE_64K     0xD8
#define W25QXX_CMD_CHIP_ERASE          0xC7
#define W25QXX_CMD_POWER_DOWN          0xB9
#define W25QXX_CMD_RELEASE_PD          0xAB
#define W25QXX_CMD_DEVICE_ID           0xAB
#define W25QXX_CMD_JEDEC_ID            0x9F
#define W25QXX_CMD_UNIQUE_ID           0x4B

/* W25QXX 状态寄存器位 */
#define W25QXX_STATUS_BUSY             0x01
#define W25QXX_STATUS_WEL              0x02

/* W25QXX 定义 */
#define W25QXX_PAGE_SIZE               256
#define W25QXX_SECTOR_SIZE             4096
#define W25QXX_BLOCK_SIZE_32K          (32 * 1024)
#define W25QXX_BLOCK_SIZE_64K          (64 * 1024)

/* SPI 引脚定义 — SPI2 (PB12-PB15) */
#define W25QXX_SPI                     SPI2
#define W25QXX_SPI_CLK                 RCC_APB1Periph_SPI2
#define W25QXX_SPI_GPIO_CLK            RCC_APB2Periph_GPIOB
#define W25QXX_SPI_CS_PORT             GPIOB
#define W25QXX_SPI_CS_PIN              GPIO_Pin_12
#define W25QXX_SPI_SCK_PORT            GPIOB
#define W25QXX_SPI_SCK_PIN             GPIO_Pin_13
#define W25QXX_SPI_MISO_PORT           GPIOB
#define W25QXX_SPI_MISO_PIN            GPIO_Pin_14
#define W25QXX_SPI_MOSI_PORT           GPIOB
#define W25QXX_SPI_MOSI_PIN            GPIO_Pin_15

/* CS 控制宏 */
#define W25QXX_CS_LOW()    GPIO_ResetBits(W25QXX_SPI_CS_PORT, W25QXX_SPI_CS_PIN)
#define W25QXX_CS_HIGH()   GPIO_SetBits(W25QXX_SPI_CS_PORT, W25QXX_SPI_CS_PIN)

/* 函数声明 */
void W25QXX_Init(void);
uint32_t W25QXX_ReadID(void);
uint8_t W25QXX_ReadSR(uint8_t reg);
void W25QXX_WriteSR(uint8_t reg, uint8_t val);
void W25QXX_WriteEnable(void);
void W25QXX_WriteDisable(void);
void W25QXX_WaitBusy(void);
void W25QXX_ReadData(uint32_t addr, uint8_t *buf, uint32_t len);
void W25QXX_WritePage(uint32_t addr, const uint8_t *buf, uint16_t len);
void W25QXX_WriteData(uint32_t addr, const uint8_t *buf, uint32_t len);
void W25QXX_EraseSector(uint32_t addr);
void W25QXX_EraseBlock32K(uint32_t addr);
void W25QXX_EraseBlock64K(uint32_t addr);
void W25QXX_EraseChip(void);

#endif /* __W25QXX_H */
