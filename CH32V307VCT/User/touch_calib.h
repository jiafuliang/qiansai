/**
 * @file touch_calib.h
 * 五点触摸校准 — 原始 ADC → 屏幕坐标
 */
#ifndef TOUCH_CALIB_H
#define TOUCH_CALIB_H

#include "ch32v30x.h"

/* 校准数据（保存到 flash 或默认值） */
typedef struct {
    int16_t x_offset;
    int16_t y_offset;
    float   x_scale;
    float   y_scale;
    uint8_t x_inv;      /* X 轴是否翻转 */
    uint8_t y_inv;      /* Y 轴是否翻转 */
    uint8_t swap_xy;    /* XY 是否交换 */
} TouchCalib_t;

/* 初始化校准（加载默认值或从 flash 恢复） */
void TouchCalib_Init(void);

/* 用校准值转换原始 ADC → 屏幕坐标 */
void TouchCalib_Map(uint16_t raw_x, uint16_t raw_y,
                    uint16_t *scr_x, uint16_t *scr_y);

/* 五点校准流程（会显示十字准星，需要用户点击） */
void TouchCalib_Calibrate(void);

/* 获取当前校准数据（供保存） */
TouchCalib_t* TouchCalib_Get(void);

#endif
