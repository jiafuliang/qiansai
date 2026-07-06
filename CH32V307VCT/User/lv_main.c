/**
 * @file lv_main.c
 * LVGL 控制面板 — 显示蓝牙接收的数据
 *
 * 界面布局 (480×320):
 * ┌────────────────────────────────────────────────────┐
 * │  🤖 Jibot1 Arm Controller               v1.0    │
 * ├────────────────────────────────────────────────────┤
 * │  ● READY                             ▶ Home       │
 * ├────────────────────────────────────────────────────┤
 * │  ┌─────────────────┐  ┌────────────────────────┐  │
 * │  │ 🔊 Received     │  │ ⚙ Servo Status        │  │
 * │  │ ┌─────────────┐ │  │ CH0 ████░░ 1500       │  │
 * │  │ │             │ │  │ CH1 ████░░ 1500       │  │
 * │  │ │    12345    │ │  │ CH2 ████░░ 1500       │  │
 * │  │ │             │ │  │ CH3 ████░░ 1500       │  │
 * │  │ └─────────────┘ │  │ CH4 ████░░ 1500       │  │
 * │  └─────────────────┘  │ CH5 ████░░ 1500       │  │
 * │                       └────────────────────────┘  │
 * ├────────────────────────────────────────────────────┤
 * │  🧠 BCI Status                                   │
 * │  ├─ Signal: ████░░░░ 75%                         │
 * │  ├─ Focus:  ████████ 92%                         │
 * │  └─ Command: [k,0,1]                             │
 * ├────────────────────────────────────────────────────┤
 * │  [🏠 Home]  [▶ Demo1]  [🔄 Demo2]  [⏻ Demo3]    │
 * │  📶 BCI: Waiting...                               │
 * └────────────────────────────────────────────────────┘
 */
#include "lv_main.h"
#include "lv_port_disp.h"
#include "lcd.h"
#include <stdio.h>
#include <string.h>

/* 16x16 机器人图标 (RGB565) */
static const uint8_t img_robot_16_map[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x00, 0x00, 0x07, 0xF1, 0x07, 0xF1, 0x00, 0x00, 0x00, 0x00, 0x07, 0xF1, 0x07, 0xF1, 0x00, 0x00, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x00, 0x00, 0x07, 0xF1, 0x07, 0xF1, 0x00, 0x00, 0x00, 0x00, 0x07, 0xF1, 0x07, 0xF1, 0x00, 0x00, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x06, 0xBF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const lv_img_dsc_t img_robot_16 = {
    .header.always_zero = 0, .header.w = 16, .header.h = 16,
    .data_size = 512, .data = img_robot_16_map,
};

/* 16x16 大脑图标 (RGB565) */
static const uint8_t img_brain_16_map[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x6A, 0xFC, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x00, 0x00, 0x6A, 0xFC, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x6A, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
static const lv_img_dsc_t img_brain_16 = {
    .header.always_zero = 0, .header.w = 16, .header.h = 16,
    .data_size = 512, .data = img_brain_16_map,
};

/* ===== 颜色定义 ===== */
#define CLR_BG          lv_color_hex(0x0F0F1A)
#define CLR_CARD_BG     lv_color_hex(0x1A1A2E)
#define CLR_CARD_BG2    lv_color_hex(0x252540)
#define CLR_TITLE       lv_color_hex(0x00D4FF)
#define CLR_ACCENT      lv_color_hex(0x6C5CE7)
#define CLR_STATUS_OK   lv_color_hex(0x00FF88)
#define CLR_STATUS_BUSY lv_color_hex(0xFFD700)
#define CLR_STATUS_ERR  lv_color_hex(0xFF4444)
#define CLR_TEXT        lv_color_hex(0xCCCCDD)
#define CLR_TEXT_DIM    lv_color_hex(0x666688)
#define CLR_GOLD        lv_color_hex(0xFFD700)
#define CLR_BTN_BG      lv_color_hex(0x2D2D44)
#define CLR_BTN_PRESS   lv_color_hex(0x4A4A6A)
#define CLR_BORDER      lv_color_hex(0x333355)
#define CLR_GRADIENT_1  lv_color_hex(0x00D4FF)
#define CLR_GRADIENT_2  lv_color_hex(0x6C5CE7)

/* ===== UI 句柄 ===== */
static lv_obj_t *label_status;
static lv_obj_t *status_dot;
static lv_obj_t *label_action;
static lv_obj_t *label_recv;      /* 大字显示接收数据 */
static lv_obj_t *label_bci;
static lv_obj_t *servo_bar[6];    /* 6轴舵机进度条 */
static lv_obj_t *servo_label[6];  /* 6轴舵机数值 */
static lv_obj_t *bci_signal_bar;  /* 脑电信号强度 */
static lv_obj_t *bci_focus_bar;   /* 脑电专注度 */
static lv_obj_t *bci_command;     /* 脑电指令 */

/* ===== 回调函数声明 ===== */
static void btn_event_cb(lv_event_t *e);

__attribute__((weak))
void LV_Action_Trigger(uint8_t id) {}

/* ====================================================================
 * 初始化 LVGL + 创建界面
 * ==================================================================== */
void LV_Main_Init(void)
{
    lv_init();
    lv_port_disp_init();

    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, CLR_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    /* ======== 标题栏（渐变背景） ======== */
    lv_obj_t *title_bar = lv_obj_create(scr);
    lv_obj_set_size(title_bar, 480, 40);
    lv_obj_set_style_bg_color(title_bar, CLR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(title_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(title_bar, 0, 0);
    lv_obj_set_style_radius(title_bar, 0, 0);
    lv_obj_set_style_pad_hor(title_bar, 15, 0);
    /* 底部渐变线 */
    lv_obj_set_style_border_width(title_bar, 2, 0);
    lv_obj_set_style_border_color(title_bar, CLR_GRADIENT_1, 0);
    lv_obj_clear_flag(title_bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(title_bar, LV_ALIGN_TOP_MID, 0, 0);

    /* 机器人图标（16x16） */
    lv_obj_t *img_robot = lv_img_create(title_bar);
    lv_img_set_src(img_robot, &img_robot_16);
    lv_obj_align(img_robot, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *lbl_title = lv_label_create(title_bar);
    lv_label_set_text(lbl_title, " Jibot1 Arm Controller");
    lv_obj_set_style_text_color(lbl_title, CLR_TITLE, 0);
    lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_16, 0);
    lv_obj_align(lbl_title, LV_ALIGN_LEFT_MID, 22, 0);

    lv_obj_t *lbl_ver = lv_label_create(title_bar);
    lv_label_set_text(lbl_ver, "v1.0");
    lv_obj_set_style_text_color(lbl_ver, CLR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(lbl_ver, &lv_font_montserrat_10, 0);
    lv_obj_align(lbl_ver, LV_ALIGN_RIGHT_MID, 0, 0);

    /* ======== 状态行 ======== */
    lv_obj_t *status_row = lv_obj_create(scr);
    lv_obj_set_size(status_row, 480, 28);
    lv_obj_set_style_bg_opa(status_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(status_row, 0, 0);
    lv_obj_set_style_radius(status_row, 0, 0);
    lv_obj_set_style_pad_hor(status_row, 15, 0);
    lv_obj_clear_flag(status_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(status_row, LV_ALIGN_TOP_MID, 0, 41);

    status_dot = lv_obj_create(status_row);
    lv_obj_set_size(status_dot, 10, 10);
    lv_obj_set_style_bg_color(status_dot, CLR_STATUS_OK, 0);
    lv_obj_set_style_bg_opa(status_dot, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(status_dot, 5, 0);
    lv_obj_set_style_border_width(status_dot, 0, 0);
    lv_obj_clear_flag(status_dot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(status_dot, LV_ALIGN_LEFT_MID, 2, 0);

    label_status = lv_label_create(status_row);
    lv_label_set_text(label_status, "WAITING");
    lv_obj_set_style_text_color(label_status, CLR_STATUS_OK, 0);
    lv_obj_set_style_text_font(label_status, &lv_font_montserrat_12, 0);
    lv_obj_align(label_status, LV_ALIGN_LEFT_MID, 20, 0);

    label_action = lv_label_create(status_row);
    lv_label_set_text(label_action, LV_SYMBOL_RIGHT " --");
    lv_obj_set_style_text_color(label_action, CLR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(label_action, &lv_font_montserrat_12, 0);
    lv_obj_align(label_action, LV_ALIGN_RIGHT_MID, 0, 0);

    /* ======== 分隔线（带渐变效果） ======== */
    lv_obj_t *divider = lv_obj_create(scr);
    lv_obj_set_size(divider, 460, 2);
    lv_obj_set_style_bg_color(divider, CLR_GRADIENT_1, 0);
    lv_obj_set_style_bg_opa(divider, LV_OPA_50, 0);
    lv_obj_set_style_border_width(divider, 0, 0);
    lv_obj_set_style_radius(divider, 1, 0);
    lv_obj_align(divider, LV_ALIGN_TOP_MID, 0, 70);

    /* ======== 左侧：接收数据显示区 ======== */
    lv_obj_t *left_panel = lv_obj_create(scr);
    lv_obj_set_size(left_panel, 200, 150);
    lv_obj_set_style_bg_color(left_panel, CLR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(left_panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(left_panel, CLR_BORDER, 0);
    lv_obj_set_style_border_width(left_panel, 1, 0);
    lv_obj_set_style_radius(left_panel, 12, 0);
    lv_obj_clear_flag(left_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(left_panel, LV_ALIGN_TOP_LEFT, 10, 80);

    lv_obj_t *lbl_recv_title = lv_label_create(left_panel);
    lv_label_set_text(lbl_recv_title, LV_SYMBOL_AUDIO " Received");
    lv_obj_set_style_text_color(lbl_recv_title, CLR_TITLE, 0);
    lv_obj_set_style_text_font(lbl_recv_title, &lv_font_montserrat_12, 0);
    lv_obj_align(lbl_recv_title, LV_ALIGN_TOP_MID, 0, 10);

    /* 大字显示框 */
    lv_obj_t *recv_box = lv_obj_create(left_panel);
    lv_obj_set_size(recv_box, 180, 80);
    lv_obj_set_style_bg_color(recv_box, CLR_CARD_BG2, 0);
    lv_obj_set_style_bg_opa(recv_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(recv_box, CLR_BORDER, 0);
    lv_obj_set_style_border_width(recv_box, 1, 0);
    lv_obj_set_style_radius(recv_box, 8, 0);
    lv_obj_clear_flag(recv_box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(recv_box, LV_ALIGN_TOP_MID, 0, 35);

    label_recv = lv_label_create(recv_box);
    lv_label_set_text(label_recv, "---");
    lv_obj_set_style_text_color(label_recv, CLR_GOLD, 0);
    lv_obj_set_style_text_font(label_recv, &lv_font_montserrat_20, 0);
    lv_obj_center(label_recv);

    /* ======== 右侧：6轴舵机状态区 ======== */
    lv_obj_t *right_panel = lv_obj_create(scr);
    lv_obj_set_size(right_panel, 270, 150);
    lv_obj_set_style_bg_color(right_panel, CLR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(right_panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(right_panel, CLR_BORDER, 0);
    lv_obj_set_style_border_width(right_panel, 1, 0);
    lv_obj_set_style_radius(right_panel, 12, 0);
    lv_obj_clear_flag(right_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(right_panel, LV_ALIGN_TOP_RIGHT, -10, 80);

    lv_obj_t *servo_title = lv_label_create(right_panel);
    lv_label_set_text(servo_title, LV_SYMBOL_SETTINGS " Servo Status");
    lv_obj_set_style_text_color(servo_title, CLR_TITLE, 0);
    lv_obj_set_style_text_font(servo_title, &lv_font_montserrat_12, 0);
    lv_obj_align(servo_title, LV_ALIGN_TOP_MID, 0, 10);

    /* 6个舵机，2列3行布局 */
    for(int i = 0; i < 6; i++) {
        int col = i / 3;  /* 0或1 */
        int row = i % 3;  /* 0,1,2 */
        int x_offset = 10 + col * 130;
        int y_offset = 35 + row * 35;

        /* 舵机标签 CHx */
        lv_obj_t *lbl_ch = lv_label_create(right_panel);
        char ch_buf[8];
        snprintf(ch_buf, sizeof(ch_buf), "CH%d", i);
        lv_label_set_text(lbl_ch, ch_buf);
        lv_obj_set_style_text_color(lbl_ch, CLR_TEXT, 0);
        lv_obj_set_style_text_font(lbl_ch, &lv_font_montserrat_10, 0);
        lv_obj_align(lbl_ch, LV_ALIGN_TOP_LEFT, x_offset, y_offset);

        /* 进度条 */
        servo_bar[i] = lv_bar_create(right_panel);
        lv_obj_set_size(servo_bar[i], 60, 8);
        lv_bar_set_range(servo_bar[i], 500, 2500);
        lv_bar_set_value(servo_bar[i], 1500, LV_ANIM_OFF);
        lv_obj_set_style_bg_color(servo_bar[i], CLR_CARD_BG2, 0);
        lv_obj_set_style_bg_color(servo_bar[i], CLR_ACCENT, LV_PART_INDICATOR);
        lv_obj_set_style_radius(servo_bar[i], 4, 0);
        lv_obj_align(servo_bar[i], LV_ALIGN_TOP_LEFT, x_offset + 30, y_offset + 3);

        /* 数值标签 */
        servo_label[i] = lv_label_create(right_panel);
        lv_label_set_text(servo_label[i], "1500");
        lv_obj_set_style_text_color(servo_label[i], CLR_GOLD, 0);
        lv_obj_set_style_text_font(servo_label[i], &lv_font_montserrat_10, 0);
        lv_obj_align(servo_label[i], LV_ALIGN_TOP_LEFT, x_offset + 95, y_offset);
    }

    /* ======== 按钮行 ======== */
    lv_obj_t *btn_row = lv_obj_create(scr);
    lv_obj_set_size(btn_row, 480, 50);
    lv_obj_set_style_bg_opa(btn_row, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(btn_row, 0, 0);
    lv_obj_set_style_radius(btn_row, 0, 0);
    lv_obj_set_style_pad_all(btn_row, 0, 0);
    lv_obj_set_style_pad_column(btn_row, 10, 0);
    lv_obj_clear_flag(btn_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(btn_row, LV_ALIGN_TOP_MID, 0, 240);

    const char *btn_labels[] = { LV_SYMBOL_HOME " Home",
                                  LV_SYMBOL_PLAY " Demo1",
                                  LV_SYMBOL_REFRESH " Demo2",
                                  LV_SYMBOL_POWER " Demo3" };
    for(int i = 0; i < 4; i++) {
        lv_obj_t *btn = lv_btn_create(btn_row);
        lv_obj_set_size(btn, 105, 38);
        lv_obj_set_style_bg_color(btn, CLR_BTN_BG, 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(btn, 8, 0);
        lv_obj_set_style_border_width(btn, 1, 0);
        lv_obj_set_style_border_color(btn, CLR_BORDER, 0);
        lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_align(btn, LV_ALIGN_LEFT_MID, 10 + i * 115, 0);

        /* 按压效果 */
        lv_obj_set_style_bg_color(btn, CLR_BTN_PRESS, LV_STATE_PRESSED);
        lv_obj_set_style_shadow_width(btn, 10, LV_STATE_PRESSED);
        lv_obj_set_style_shadow_color(btn, CLR_ACCENT, LV_STATE_PRESSED);

        lv_obj_t *lbl = lv_label_create(btn);
        lv_label_set_text(lbl, btn_labels[i]);
        lv_obj_set_style_text_color(lbl, CLR_TEXT, 0);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
        lv_obj_center(lbl);

        lv_obj_set_user_data(btn, (void*)(intptr_t)i);
        lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_CLICKED, NULL);
    }

    /* ======== 脑机状态区域 ======== */
    lv_obj_t *bci_panel = lv_obj_create(scr);
    lv_obj_set_size(bci_panel, 460, 80);
    lv_obj_set_style_bg_color(bci_panel, CLR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(bci_panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(bci_panel, CLR_BORDER, 0);
    lv_obj_set_style_border_width(bci_panel, 1, 0);
    lv_obj_set_style_radius(bci_panel, 12, 0);
    /* 渐变边框效果 */
    lv_obj_set_style_border_color(bci_panel, CLR_GRADIENT_1, LV_STATE_FOCUSED);
    lv_obj_clear_flag(bci_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(bci_panel, LV_ALIGN_TOP_MID, 0, 160);

    /* 大脑图标（16x16） */
    lv_obj_t *img_brain = lv_img_create(bci_panel);
    lv_img_set_src(img_brain, &img_brain_16);
    lv_obj_align(img_brain, LV_ALIGN_TOP_LEFT, 10, 10);

    lv_obj_t *bci_title = lv_label_create(bci_panel);
    lv_label_set_text(bci_title, " BCI Status");
    lv_obj_set_style_text_color(bci_title, CLR_TITLE, 0);
    lv_obj_set_style_text_font(bci_title, &lv_font_montserrat_12, 0);
    lv_obj_align(bci_title, LV_ALIGN_TOP_LEFT, 32, 10);

    /* 信号强度 */
    lv_obj_t *lbl_signal = lv_label_create(bci_panel);
    lv_label_set_text(lbl_signal, "Signal:");
    lv_obj_set_style_text_color(lbl_signal, CLR_TEXT, 0);
    lv_obj_set_style_text_font(lbl_signal, &lv_font_montserrat_10, 0);
    lv_obj_align(lbl_signal, LV_ALIGN_TOP_LEFT, 70, 30);

    bci_signal_bar = lv_bar_create(bci_panel);
    lv_obj_set_size(bci_signal_bar, 100, 8);
    lv_bar_set_range(bci_signal_bar, 0, 100);
    lv_bar_set_value(bci_signal_bar, 75, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bci_signal_bar, CLR_CARD_BG2, 0);
    lv_obj_set_style_bg_color(bci_signal_bar, CLR_STATUS_OK, LV_PART_INDICATOR);
    lv_obj_align(bci_signal_bar, LV_ALIGN_TOP_LEFT, 120, 32);

    lv_obj_t *lbl_signal_val = lv_label_create(bci_panel);
    lv_label_set_text(lbl_signal_val, "75%");
    lv_obj_set_style_text_color(lbl_signal_val, CLR_GOLD, 0);
    lv_obj_set_style_text_font(lbl_signal_val, &lv_font_montserrat_10, 0);
    lv_obj_align(lbl_signal_val, LV_ALIGN_TOP_LEFT, 225, 30);

    /* 专注度 */
    lv_obj_t *lbl_focus = lv_label_create(bci_panel);
    lv_label_set_text(lbl_focus, "Focus: ");
    lv_obj_set_style_text_color(lbl_focus, CLR_TEXT, 0);
    lv_obj_set_style_text_font(lbl_focus, &lv_font_montserrat_10, 0);
    lv_obj_align(lbl_focus, LV_ALIGN_TOP_LEFT, 70, 50);

    bci_focus_bar = lv_bar_create(bci_panel);
    lv_obj_set_size(bci_focus_bar, 100, 8);
    lv_bar_set_range(bci_focus_bar, 0, 100);
    lv_bar_set_value(bci_focus_bar, 92, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bci_focus_bar, CLR_CARD_BG2, 0);
    lv_obj_set_style_bg_color(bci_focus_bar, CLR_ACCENT, LV_PART_INDICATOR);
    lv_obj_align(bci_focus_bar, LV_ALIGN_TOP_LEFT, 120, 52);

    lv_obj_t *lbl_focus_val = lv_label_create(bci_panel);
    lv_label_set_text(lbl_focus_val, "92%");
    lv_obj_set_style_text_color(lbl_focus_val, CLR_GOLD, 0);
    lv_obj_set_style_text_font(lbl_focus_val, &lv_font_montserrat_10, 0);
    lv_obj_align(lbl_focus_val, LV_ALIGN_TOP_LEFT, 225, 50);

    /* 指令显示 */
    lv_obj_t *lbl_cmd = lv_label_create(bci_panel);
    lv_label_set_text(lbl_cmd, "Cmd:");
    lv_obj_set_style_text_color(lbl_cmd, CLR_TEXT, 0);
    lv_obj_set_style_text_font(lbl_cmd, &lv_font_montserrat_10, 0);
    lv_obj_align(lbl_cmd, LV_ALIGN_TOP_LEFT, 280, 10);

    bci_command = lv_label_create(bci_panel);
    lv_label_set_text(bci_command, "[k,0,1]");
    lv_obj_set_style_text_color(bci_command, CLR_STATUS_BUSY, 0);
    lv_obj_set_style_text_font(bci_command, &lv_font_montserrat_10, 0);
    lv_obj_align(bci_command, LV_ALIGN_TOP_LEFT, 310, 10);

    /* ======== 底部栏 ======== */
    lv_obj_t *bottom_bar = lv_obj_create(scr);
    lv_obj_set_size(bottom_bar, 480, 28);
    lv_obj_set_style_bg_color(bottom_bar, CLR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(bottom_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bottom_bar, 0, 0);
    lv_obj_set_style_radius(bottom_bar, 0, 0);
    lv_obj_set_style_pad_hor(bottom_bar, 15, 0);
    lv_obj_clear_flag(bottom_bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(bottom_bar, LV_ALIGN_BOTTOM_MID, 0, 0);

    lv_obj_t *lbl_bci_title = lv_label_create(bottom_bar);
    lv_label_set_text(lbl_bci_title, LV_SYMBOL_WIFI " BCI:");
    lv_obj_set_style_text_color(lbl_bci_title, CLR_TEXT_DIM, 0);
    lv_obj_set_style_text_font(lbl_bci_title, &lv_font_montserrat_10, 0);
    lv_obj_align(lbl_bci_title, LV_ALIGN_LEFT_MID, 0, 0);

    label_bci = lv_label_create(bottom_bar);
    lv_label_set_text(label_bci, "Waiting...");
    lv_obj_set_style_text_color(label_bci, CLR_STATUS_ERR, 0);
    lv_obj_set_style_text_font(label_bci, &lv_font_montserrat_10, 0);
    lv_obj_align(label_bci, LV_ALIGN_LEFT_MID, 40, 0);

    /* 强制第一次渲染 */
    lv_refr_now(NULL);
}

/* ====================================================================
 * 按钮回调
 * ==================================================================== */
static void btn_event_cb(lv_event_t *e)
{
    lv_obj_t *btn = lv_event_get_target(e);
    int id = (int)(intptr_t)lv_obj_get_user_data(btn);
    LV_Action_Trigger((uint8_t)id);
}

/* ====================================================================
 * 外部接口
 * ==================================================================== */
void LV_Main_Tick(void)
{
    lv_timer_handler();
}

/* 显示接收到的数字/字符串 */
void LV_Show_Received(const char *text)
{
    lv_label_set_text(label_recv, text);
}

void LV_Update_Servo_Status(uint8_t channel, uint16_t pulse)
{
    if(channel >= 6) return;

    /* 更新进度条 */
    lv_bar_set_value(servo_bar[channel], pulse, LV_ANIM_ON);

    /* 更新数值标签 */
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", pulse);
    lv_label_set_text(servo_label[channel], buf);
}

void LV_Update_System_Status(const char *status)
{
    lv_label_set_text(label_status, status);
    if(strstr(status, "FAIL") || strstr(status, "ERR")) {
        lv_obj_set_style_text_color(label_status, CLR_STATUS_ERR, 0);
        lv_obj_set_style_bg_color(status_dot, CLR_STATUS_ERR, 0);
    } else if(strstr(status, "Homing") || strstr(status, "Running")) {
        lv_obj_set_style_text_color(label_status, CLR_STATUS_BUSY, 0);
        lv_obj_set_style_bg_color(status_dot, CLR_STATUS_BUSY, 0);
    } else {
        lv_obj_set_style_text_color(label_status, CLR_STATUS_OK, 0);
        lv_obj_set_style_bg_color(status_dot, CLR_STATUS_OK, 0);
    }
}

void LV_Update_Action(const char *action)
{
    char buf[32];
    snprintf(buf, sizeof(buf), LV_SYMBOL_RIGHT " %s", action);
    lv_label_set_text(label_action, buf);
}

void LV_Update_BCI_Status(const char *status)
{
    lv_label_set_text(label_bci, status);
    if(strstr(status, "Connected") || strstr(status, "Online"))
        lv_obj_set_style_text_color(label_bci, CLR_STATUS_OK, 0);
    else
        lv_obj_set_style_text_color(label_bci, CLR_STATUS_ERR, 0);
}

void LV_Update_BCI_Signal(uint8_t signal)
{
    lv_bar_set_value(bci_signal_bar, signal, LV_ANIM_ON);
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", signal);
    lv_obj_t *lbl = lv_obj_get_child(lv_obj_get_parent(bci_signal_bar), -1);
    lv_label_set_text(lbl, buf);
}

void LV_Update_BCI_Focus(uint8_t focus)
{
    lv_bar_set_value(bci_focus_bar, focus, LV_ANIM_ON);
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", focus);
    lv_obj_t *lbl = lv_obj_get_child(lv_obj_get_parent(bci_focus_bar), -1);
    lv_label_set_text(lbl, buf);
}

void LV_Update_BCI_Command(const char *cmd)
{
    lv_label_set_text(bci_command, cmd);
}
