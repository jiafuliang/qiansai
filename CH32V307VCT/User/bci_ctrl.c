/**
 * @file bci_ctrl.c
 * 脑机接口控制模块 — 六轴手动控制
 */
#include "bci_ctrl.h"
#include "servo.h"
#include "motion.h"
#include <stdio.h>

static bci_state_t bci_state = {
    .mode = BCI_MODE_MANUAL,
    .signal = 0, .focus = 0, .meditation = 0,
    .action = BCI_ACTION_NONE, .last_action = BCI_ACTION_NONE
};

static uint16_t cur_pwm[6] = {1500, 1500, 1500, 1500, 1500, 1500};
#define PWM_STEP 30

void BCI_Init(void)
{
    bci_state.mode = BCI_MODE_MANUAL;
    bci_state.action = BCI_ACTION_NONE;
    bci_state.last_action = BCI_ACTION_NONE;
    for(int i = 0; i < 6; i++) cur_pwm[i] = 1500;
}

static void execute_action(uint8_t action)
{
    static const uint16_t pmin[6] = {800, 1000, 800, 900, 500, 1000};
    static const uint16_t pmax[6] = {2200,2100,2300,2100,2500,2000};
    int axis = -1, dir = 0;
    switch(action) {
        case 1:  axis=0; dir=+1; break;
        case 2:  axis=0; dir=-1; break;
        case 3:  axis=1; dir=+1; break;
        case 4:  axis=1; dir=-1; break;
        case 5:  axis=2; dir=+1; break;
        case 6:  axis=2; dir=-1; break;
        case 7:  axis=3; dir=+1; break;
        case 8:  axis=3; dir=-1; break;
        case 9:  axis=4; dir=+1; break;
        case 10: axis=4; dir=-1; break;
        case 11: axis=5; dir=-1; break;
        case 12: axis=5; dir=+1; break;
        default: return;
    }
    int32_t v = (int32_t)cur_pwm[axis] + dir * PWM_STEP;
    if(v < pmin[axis]) v = pmin[axis];
    if(v > pmax[axis]) v = pmax[axis];
    cur_pwm[axis] = (uint16_t)v;
    Servo_SetPWM(axis, cur_pwm[axis], 50);
}

void BCI_MoveAll(int8_t steps[6])
{
    static const uint16_t pmin[6] = {800, 1000, 800, 900, 500, 1000};
    static const uint16_t pmax[6] = {2200,2100,2300,2100,2500,2000};
    for(int i = 0; i < 6; i++) {
        if(steps[i] == 0) continue;
        int32_t v = (int32_t)cur_pwm[i] + steps[i] * PWM_STEP;
        if(v < pmin[i]) v = pmin[i];
        if(v > pmax[i]) v = pmax[i];
        cur_pwm[i] = (uint16_t)v;
        Servo_SetPWM(i, cur_pwm[i], 50);
    }
}

void BCI_Process(void)
{
    if(bci_state.mode != BCI_MODE_BCI) return;
    if(bci_state.action != BCI_ACTION_NONE) {
        execute_action(bci_state.action);
        bci_state.action = BCI_ACTION_NONE;
    }
}

void BCI_SetSignal(uint8_t s)    { bci_state.signal = s; }
void BCI_SetFocus(uint8_t f)     { bci_state.focus = f; }
void BCI_SetMeditation(uint8_t m){ bci_state.meditation = m; }
void BCI_SetMode(uint8_t m)      { bci_state.mode = m; }

void BCI_TriggerAction(uint8_t action)
{
    if(action == 0) bci_state.action = BCI_ACTION_NONE;
    else bci_state.action = action;
}

uint8_t BCI_GetMode(void)       { return bci_state.mode; }
uint8_t BCI_GetSignal(void)     { return bci_state.signal; }
uint8_t BCI_GetFocus(void)      { return bci_state.focus; }
uint8_t BCI_GetMeditation(void) { return bci_state.meditation; }
