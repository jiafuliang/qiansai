/**
 * @file lv_main.h
 * LVGL 主入口
 */
#ifndef LV_MAIN_H
#define LV_MAIN_H

#include "lvgl.h"

void LV_Main_Init(void);
void LV_Main_Tick(void);

/* 显示接收数据 */
void LV_Show_Received(const char *text);

/* 状态更新 */
void LV_Update_Servo_Status(uint8_t channel, uint16_t pulse);
void LV_Update_System_Status(const char *status);
void LV_Update_Action(const char *action);
void LV_Update_BCI_Status(const char *status);

/* 脑机状态更新 */
void LV_Update_BCI_Signal(uint8_t signal);
void LV_Update_BCI_Focus(uint8_t focus);
void LV_Update_BCI_Command(const char *cmd);

/* UI → 回调 */
void LV_Action_Trigger(uint8_t id);

#endif
