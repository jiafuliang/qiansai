/**
 * @file lv_port_disp.c
 * LVGL 显示接口 — CH32V307 + ILI9488 GPIO 模拟 8bit 并口
 *
 * 内存策略: 行缓冲 (10行 = 480×10×2 = 9.6KB)
 * 适合 64KB SRAM 的 CH32V307VCT
 */
#include "lv_port_disp.h"
#include "lcd.h"

/* 屏幕分辨率 */
#define MY_DISP_HOR_RES  480
#define MY_DISP_VER_RES  320

/* 行缓冲大小 — 每次渲染 10 行像素 */
#define BUF_LINES        10
#define BUF_SIZE         (MY_DISP_HOR_RES * BUF_LINES)

/* LVGL 显存缓冲 — 单缓冲，64KB SRAM 紧张 */
static lv_color_t buf1[BUF_SIZE];

/* ====================================================================
 * flush 回调 — LVGL 渲染完一块区域后调用此函数写入 LCD
 * ==================================================================== */
static void disp_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area,
                          lv_color_t *color_p)
{
    uint16_t x1 = area->x1;
    uint16_t y1 = area->y1;
    uint16_t x2 = area->x2;
    uint16_t y2 = area->y2;

    /* 设置 LCD 绘图窗口 */
    LCD_SetWindow(x1, y1, x2, y2);

    /* 计算像素总数 */
    uint32_t size = (uint32_t)(x2 - x1 + 1) * (y2 - y1 + 1);

    /* 逐像素写入 — LVGL 的 color 是 RGB565 小端，ILI9488 要大端 */
    for(uint32_t i = 0; i < size; i++) {
        uint16_t c = lv_color_to16(*color_p);
        LCD_WriteData((uint8_t)(c >> 8));   /* 高字节先 */
        LCD_WriteData((uint8_t)(c & 0xFF)); /* 低字节后 */
        color_p++;
    }

    /* 告诉 LVGL 刷新完成 */
    lv_disp_flush_ready(drv);
}

/* ====================================================================
 * 初始化 — 注册显示驱动到 LVGL
 * ==================================================================== */
void lv_port_disp_init(void)
{
    /* 初始化绘图缓冲 */
    static lv_disp_draw_buf_t draw_buf;
    lv_disp_draw_buf_init(&draw_buf, buf1, NULL, BUF_SIZE);

    /* 初始化显示驱动 */
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);

    disp_drv.hor_res   = MY_DISP_HOR_RES;
    disp_drv.ver_res   = MY_DISP_VER_RES;
    disp_drv.flush_cb  = disp_flush_cb;
    disp_drv.draw_buf  = &draw_buf;
    disp_drv.full_refresh = 0;   /* 只刷新脏区域，省 CPU */

    /* 注册到 LVGL */
    lv_disp_drv_register(&disp_drv);
}
