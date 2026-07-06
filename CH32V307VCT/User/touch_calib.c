/**
 * @file touch_calib.c
 * 五点触摸校准 — 原始 ADC → 屏幕坐标
 *
 * 默认值基于 3.5" ILI9488 横屏 + XPT2046 的典型范围，
 * 实际值需要跑校准流程微调。
 */
#include "touch_calib.h"
#include "touch.h"
#include "lcd.h"
#include <stdio.h>

/* 当前校准参数 */
static TouchCalib_t calib;

/* 默认校准值（典型 XPT2046 + 3.5" ILI9488 横屏）
 * 原始 ADC 范围约 200~3900，屏幕 480×320
 * swap_xy=1: 触摸 X → 屏幕 Y, 触摸 Y → 屏幕 X
 * x_inv=1:   X 轴镜像
 */
static void Calib_LoadDefaults(void)
{
    calib.x_offset = -200;
    calib.y_offset = -200;
    calib.x_scale  = 480.0f / 3700.0f;   /* 3900-200=3700 → 480 */
    calib.y_scale  = 320.0f / 3700.0f;   /* 3900-200=3700 → 320 */
    calib.x_inv    = 0;
    calib.y_inv    = 1;                    /* Y 轴翻转（屏幕 Y=0 在顶部） */
    calib.swap_xy  = 1;                    /* 触摸面板 XY 和屏幕 XY 交换 */
}

void TouchCalib_Init(void)
{
    /* TODO: 从 flash 加载校准数据 */
    Calib_LoadDefaults();
}

void TouchCalib_Map(uint16_t raw_x, uint16_t raw_y,
                    uint16_t *scr_x, uint16_t *scr_y)
{
    float fx = (float)raw_x + calib.x_offset;
    float fy = (float)raw_y + calib.y_offset;

    if(calib.x_inv) fx = 3700.0f - fx;
    if(calib.y_inv) fy = 3700.0f - fy;

    uint16_t x, y;
    if(calib.swap_xy) {
        x = (uint16_t)(fy * calib.y_scale);
        y = (uint16_t)(fx * calib.x_scale);
    } else {
        x = (uint16_t)(fx * calib.x_scale);
        y = (uint16_t)(fy * calib.y_scale);
    }

    /* 限幅 */
    if(x >= 480) x = 479;
    if(y >= 320) y = 319;

    *scr_x = x;
    *scr_y = y;
}

TouchCalib_t* TouchCalib_Get(void)
{
    return &calib;
}

/* ====================================================================
 * 五点校准流程
 * 在屏幕上显示 5 个十字准星，用户依次点击，
 * 采集原始 ADC 值，计算校准参数。
 * ==================================================================== */
#define CALIB_POINT_RADIUS  15
#define CALIB_CROSS_LEN     10

static uint8_t WaitTouch(uint16_t *raw_x, uint16_t *raw_y)
{
    uint16_t timeout = 5000;
    while(!Touch_IsPressed() && timeout--) {
        Delay_Ms(10);
    }
    if(timeout == 0) return 0;

    Delay_Ms(50);  /* 消抖 */
    *raw_x = Touch_ReadX();
    *raw_y = Touch_ReadY();

    /* 等待松手 */
    while(Touch_IsPressed()) Delay_Ms(10);
    Delay_Ms(50);

    return 1;
}

/* 校准点的屏幕坐标 (5 个点: 4 角 + 中心) */
static const uint16_t calib_screen_x[5] = {  40, 440,  40, 440, 240 };
static const uint16_t calib_screen_y[5] = {  30,  30, 290, 290, 160 };

void TouchCalib_Calibrate(void)
{
    uint16_t raw_x[5], raw_y[5];

    printf("[CALIB] 五点校准开始\r\n");

    /* 等待触摸稳定 */
    Delay_Ms(500);

    for(int i = 0; i < 5; i++) {
        /* 画十字 */
        LCD_Fill(calib_screen_x[i] - CALIB_CROSS_LEN, calib_screen_y[i],
                 calib_screen_x[i] + CALIB_CROSS_LEN, calib_screen_y[i], COLOR_RED);
        LCD_Fill(calib_screen_x[i], calib_screen_y[i] - CALIB_CROSS_LEN,
                 calib_screen_x[i], calib_screen_y[i] + CALIB_CROSS_LEN, COLOR_RED);
        LCD_Fill(calib_screen_x[i] - 2, calib_screen_y[i] - 2,
                 calib_screen_x[i] + 2, calib_screen_y[i] + 2, COLOR_RED);

        printf("[CALIB] 请点击第 %d/5 个点 (%d, %d)\r\n",
               i + 1, calib_screen_x[i], calib_screen_y[i]);

        if(!WaitTouch(&raw_x[i], &raw_y[i])) {
            printf("[CALIB] 超时，使用默认校准\r\n");
            Calib_LoadDefaults();
            return;
        }

        printf("[CALIB] 点 %d: raw=(%u, %u)\r\n", i + 1, raw_x[i], raw_y[i]);

        /* 擦除十字 */
        LCD_Fill(calib_screen_x[i] - CALIB_CROSS_LEN - 1, calib_screen_y[i] - 1,
                 calib_screen_x[i] + CALIB_CROSS_LEN + 1, calib_screen_y[i] + 1, COLOR_BLACK);
        LCD_Fill(calib_screen_x[i] - 1, calib_screen_y[i] - CALIB_CROSS_LEN - 1,
                 calib_screen_x[i] + 1, calib_screen_y[i] + CALIB_CROSS_LEN + 1, COLOR_BLACK);

        Delay_Ms(300);
    }

    /* ===== 计算校准参数 =====
     * 用 4 个角点做线性回归:
     *   screen_x = raw_x * x_scale + x_offset
     *   screen_y = raw_y * y_scale + y_offset
     *
     * 简化: 用左上和右下两点计算 scale 和 offset
     */
    float raw_dx = (float)raw_x[3] - (float)raw_x[0];  /* 右下 - 左上 */
    float raw_dy = (float)raw_y[3] - (float)raw_y[0];
    float scr_dx = (float)calib_screen_x[3] - (float)calib_screen_x[0];
    float scr_dy = (float)calib_screen_y[3] - (float)calib_screen_y[0];

    if(raw_dx < 0) raw_dx = -raw_dx;
    if(raw_dy < 0) raw_dy = -raw_dy;
    if(raw_dx < 100) raw_dx = 3700.0f;
    if(raw_dy < 100) raw_dy = 3700.0f;

    calib.x_scale = scr_dx / raw_dx;
    calib.y_scale = scr_dy / raw_dy;
    calib.x_offset = (float)calib_screen_x[0] - (float)raw_x[0] * calib.x_scale;
    calib.y_offset = (float)calib_screen_y[0] - (float)raw_y[0] * calib.y_scale;
    calib.x_inv = 0;
    calib.y_inv = 0;
    calib.swap_xy = 0;

    printf("[CALIB] 完成! scale=(%.4f, %.4f) offset=(%.1f, %.1f)\r\n",
           calib.x_scale, calib.y_scale, calib.x_offset, calib.y_offset);

    /* TODO: 保存到 flash */

    /* 清屏 */
    LCD_Fill(0, 0, 479, 319, COLOR_BLACK);
}
