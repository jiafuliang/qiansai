/**
 * @file w25qxx_img.c
 * W25QXX 图片存储管理实现
 */
#include "w25qxx_img.h"
#include <string.h>

/* ====================================================================
 * 基本读写操作
 * ==================================================================== */
void W25QXX_IMG_WriteData(uint32_t addr, const uint8_t *data, uint32_t len)
{
    /* 先擦除扇区（4KB对齐） */
    uint32_t sector = addr / W25QXX_SECTOR_SIZE;
    W25QXX_EraseSector(sector);

    /* 写入数据 */
    W25QXX_WriteData(addr, data, len);
}

void W25QXX_IMG_ReadData(uint32_t addr, uint8_t *data, uint32_t len)
{
    W25QXX_ReadData(addr, data, len);
}

/* ====================================================================
 * 图片写入函数（用于编程器/调试）
 * ==================================================================== */
void W25QXX_IMG_WriteRobot(const uint8_t *data, uint32_t len)
{
    W25QXX_IMG_WriteData(IMG_ADDR_ROBOT, data, len);
}

void W25QXX_IMG_WriteBrain(const uint8_t *data, uint32_t len)
{
    W25QXX_IMG_WriteData(IMG_ADDR_BRAIN, data, len);
}
