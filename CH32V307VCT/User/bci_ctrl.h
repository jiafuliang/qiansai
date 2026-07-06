/**
 * @file bci_ctrl.h
 * 脑机接口控制模块
 *
 * 蓝牙协议扩展:
 *   [bci,signal,75]      → 信号强度 0-100
 *   [bci,focus,80]       → 注意力 0-100
 *   [bci,meditation,60]  → 冥想度 0-100
 *   [bci,action,1]       → 脑电动作触发
 *   [bci,mode,0]         → 模式切换 0=手动 1=脑控
 */
#ifndef __BCI_CTRL_H
#define __BCI_CTRL_H

#include "ch32v30x.h"

/* 脑控模式 */
#define BCI_MODE_MANUAL     0   /* 手动模式 */
#define BCI_MODE_BCI        1   /* 脑控模式 */

/* 脑电动作定义 — 六轴手动控制 */
#define BCI_ACTION_NONE     0
#define BCI_ACTION_BASE_L   1   /* 基座左旋 */
#define BCI_ACTION_BASE_R   2   /* 基座右旋 */
#define BCI_ACTION_SHOULDER_F 3 /* 肩前倾 */
#define BCI_ACTION_SHOULDER_B 4 /* 肩后仰 */
#define BCI_ACTION_ELBOW_E  5   /* 肘伸展 */
#define BCI_ACTION_ELBOW_F  6   /* 肘折叠 */
#define BCI_ACTION_WRIST_U  7   /* 腕上抬 */
#define BCI_ACTION_WRIST_D  8   /* 腕下压 */
#define BCI_ACTION_ROLL_L   9   /* 腕左旋 */
#define BCI_ACTION_ROLL_R   10  /* 腕右旋 */
#define BCI_ACTION_GRIP_O   11  /* 爪张开 */
#define BCI_ACTION_GRIP_C   12  /* 爪闭合 */

/* 脑控参数结构 */
typedef struct {
    uint8_t mode;           /* 0=手动 1=脑控 */
    uint8_t signal;         /* 信号强度 0-100 */
    uint8_t focus;          /* 注意力 0-100 */
    uint8_t meditation;     /* 冥想度 0-100 */
    uint8_t action;         /* 当前动作 */
    uint8_t last_action;    /* 上一次动作 */
} bci_state_t;

/* 函数声明 */
void BCI_Init(void);
void BCI_Process(void);

/* 设置脑电参数 */
void BCI_SetSignal(uint8_t signal);
void BCI_SetFocus(uint8_t focus);
void BCI_SetMeditation(uint8_t meditation);
void BCI_SetMode(uint8_t mode);
void BCI_TriggerAction(uint8_t action);
void BCI_MoveAll(int8_t steps[6]);

/* 获取脑电状态 */
uint8_t BCI_GetMode(void);
uint8_t BCI_GetSignal(void);
uint8_t BCI_GetFocus(void);
uint8_t BCI_GetMeditation(void);

#endif /* __BCI_CTRL_H */
