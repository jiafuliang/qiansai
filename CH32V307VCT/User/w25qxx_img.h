/**
 * @file w25qxx_img.h
 * W25QXX 图片存储管理
 */
#ifndef __W25QXX_IMG_H
#define __W25QXX_IMG_H

#include "w25qxx.h"
#include "lvgl.h"

/* 图片存储地址定义 */
#define IMG_ADDR_ROBOT     0x000000    /* 机器人图标地址 */
#define IMG_ADDR_BRAIN     0x000800    /* 大脑图标地址 */
#define IMG_ADDR_USER1     0x001000    /* 用户自定义图片1 */
#define IMG_ADDR_USER2     0x001800    /* 用户自定义图片2 */

/* 图片最大尺寸 */
#define IMG_MAX_SIZE       2048        /* 最大图片数据大小 */

/* 函数声明 */
void W25QXX_IMG_WriteData(uint32_t addr, const uint8_t *data, uint32_t len);
void W25QXX_IMG_ReadData(uint32_t addr, uint8_t *data, uint32_t len);

/* LVGL图片加载函数 */
const lv_img_dsc_t* W25QXX_IMG_LoadRobot(void);
const lv_img_dsc_t* W25QXX_IMG_LoadBrain(void);

/* 通用图片加载 */
const lv_img_dsc_t* W25QXX_IMG_Load(uint32_t addr);

#endif /* __W25QXX_IMG_H */
