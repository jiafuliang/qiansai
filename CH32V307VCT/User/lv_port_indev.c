/**
 * @file lv_port_indev.c
 * LVGL 触摸输入接口 — XPT2046 + 校准
 */
#include "lv_port_indev.h"
#include "touch.h"
#include "touch_calib.h"
#include "lcd.h"

/* ====================================================================
 * LVGL 触摸读取回调
 * ==================================================================== */
static void touchpad_read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    static uint16_t last_x = 0, last_y = 0;

    uint8_t pressed = Touch_IsPressed();

    if(pressed) {
        data->state = LV_INDEV_STATE_PRESSED;

        uint16_t raw_x = Touch_ReadX();
        uint16_t raw_y = Touch_ReadY();

        /* DEBUG: 在屏幕右上角画红点，直接验证触摸是否读到值 */
        static uint8_t dbg_cnt = 0;
        if(dbg_cnt++ >= 5) {
            uint16_t sx = raw_x * 480 / 4096;
            uint16_t sy = raw_y * 320 / 4096;
            if(sx > 470) sx = 470;
            if(sy > 310) sy = 310;
            LCD_Fill(sx-2, sy-2, sx+2, sy+2, COLOR_RED);
            dbg_cnt = 0;
        }

        /* 校准转换 */
        TouchCalib_Map(raw_x, raw_y, &last_x, &last_y);

        data->point.x = last_x;
        data->point.y = last_y;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
        data->point.x = last_x;
        data->point.y = last_y;
    }
}

/* ====================================================================
 * 初始化触摸输入设备
 * ==================================================================== */
void lv_port_indev_init(void)
{
    /* 先初始化校准 */
    TouchCalib_Init();

    /* 注册输入设备驱动 */
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);

    indev_drv.type    = LV_INDEV_TYPE_POINTER;    /* 触摸屏 */
    indev_drv.read_cb = touchpad_read;

    lv_indev_drv_register(&indev_drv);
}
