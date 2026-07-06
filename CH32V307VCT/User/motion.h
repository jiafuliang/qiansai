#ifndef __MOTION_H
#define __MOTION_H

#include "config.h"

/* ========== 动作编码类型 ========== */

/* 单帧：6通道目标PWM + 过渡时间(ms) */
typedef struct {
    uint16_t pwm[6];        /* CH_BASE..CH_GRIPPER */
    uint16_t time_ms;       /* 过渡时间 */
} motion_pose_t;

/* 序列 */
typedef struct {
    const motion_pose_t *poses;
    uint8_t count;
    uint8_t loop;           /* 0=播一次  1=循环 */
} motion_seq_t;

/* 快捷宏：定义一帧（直接写 PWM） */
#define POSE(ms, a,b,c,d,e,f) \
    { .pwm = {a,b,c,d,e,f}, .time_ms = (ms) }

/* 角度版：传角度 0-270，自动转 PWM（500-2500） */
#define PULSE_FROM_ANGLE(deg) \
    (uint16_t)(500 + (uint32_t)(deg) * 2000 / 270)
#define APOSE(ms, a,b,c,d,e,f) \
    { .pwm = { \
        PULSE_FROM_ANGLE(a), PULSE_FROM_ANGLE(b), \
        PULSE_FROM_ANGLE(c), PULSE_FROM_ANGLE(d), \
        PULSE_FROM_ANGLE(e), PULSE_FROM_ANGLE(f)  \
    }, .time_ms = (ms) }

/* ========== 预设序列编号 ========== */
typedef enum {
    SEQ_HOME = 0,
    SEQ_DEMO1,              /* 基础展示：各轴逐个动 */
    SEQ_DEMO2,              /* 抓放 */
    SEQ_DEMO3,              /* 连续轨迹 */
    SEQ_MAX
} motion_seq_id_t;

/* ========== API ========== */
void Motion_Init(void);

/* 播放预设序列 */
void Motion_Play(motion_seq_id_t id);
/* 播放自定义序列 */
void Motion_PlaySeq(const motion_seq_t *seq);
void Motion_Stop(void);
uint8_t Motion_IsPlaying(void);

/* 每主循环调用一次（跟 Servo_Tick 放一起） */
void Motion_Tick(void);

/* ========== 示教模式 ========== */
void Motion_TeachStart(void);
void Motion_TeachCapture(void);     /* 快照当前舵机位置 */
uint8_t Motion_TeachCount(void);    /* 已录帧数 */
void Motion_TeachPlay(void);        /* 回放 */
void Motion_TeachClear(void);

#endif
