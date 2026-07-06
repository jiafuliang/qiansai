#include "motion.h"
#include "servo.h"

/* ========== 内部播放状态 ========== */
typedef struct {
    const motion_seq_t *seq;    /* 当前播放序列 */
    uint8_t  playing;           /* 1=播放中 */
    uint8_t  idx;               /* 当前帧号 */
    uint16_t tick;              /* 当前帧已过 tick 数 */
} player_t;

static player_t pl;

/* ========== 示教缓冲区 ========== */
#define TEACH_MAX  32
static motion_pose_t teach_buf[TEACH_MAX];
static uint8_t teach_cnt;

/* 每个 tick ≈ 20ms（跟 main loop 一致） */
#define TICK_MS  20

/* ── 发射当前帧 ── */
static void fire_pose(const motion_pose_t *p)
{
    for(int i = 0; i < 6; i++)
        Servo_SetPWM(i, p->pwm[i], p->time_ms);
}

/* ========== 预设序列 ========== */

/* 回中 */
static const motion_pose_t home_seq[] = {
    POSE(2000, 1500,1500,1500,1500,1500,1500),
};

/* Demo1：各轴逐个动，展示6自由度 */
static const motion_pose_t demo1_seq[] = {
    POSE(2000, 1500,1500,1500,1500,1500,1500),  /* 回中 */

    /* 基座左右（极限 800~2200） */
    POSE(1500, 2200,1500,1500,1500,1500,1500),
    POSE(1500,  800,1500,1500,1500,1500,1500),
    POSE(1500, 1500,1500,1500,1500,1500,1500),

    /* 肩（缩到 1000~2100） */
    POSE(1500, 1500,2100,1500,1500,1500,1500),
    POSE(1500, 1500,1000,1500,1500,1500,1500),
    POSE(1500, 1500,1500,1500,1500,1500,1500),

    /* 肘（极限 800~2300） */
    POSE(1500, 1500,1500,2300,1500,1500,1500),
    POSE(1500, 1500,1500, 800,1500,1500,1500),
    POSE(1500, 1500,1500,1500,1500,1500,1500),

    /* 腕俯仰（极限 900~2100） */
    POSE(1500, 1500,1500,1500,2100,1500,1500),
    POSE(1500, 1500,1500,1500, 900,1500,1500),
    POSE(1500, 1500,1500,1500,1500,1500,1500),

    /* 腕旋转（极限 500~2500） */
    POSE(1500, 1500,1500,1500,1500,2500,1500),
    POSE(1500, 1500,1500,1500,1500, 500,1500),

    /* 爪手开合（极限 1000~2000） */
    POSE(1500, 1500,1500,1500,1500,1500,2000),
    POSE(1500, 1500,1500,1500,1500,1500,1000),
    POSE(2000, 1500,1500,1500,1500,1500,1500),  /* 回中 */
};

/* Demo2：抓放动作（基于校准数据） */
/*   0=基座(800右~2200左)  1=肩(1000后仰~2100前倾)
     2=肘(800伸~2200折)    3=腕俯仰(900下~2100上)
     4=腕旋转(500右~2500左)  5=爪手(1000开~2000闭)  */
static const motion_pose_t demo2_seq[] = {
    POSE(2000, 1500,1500,1500,1500,1500,1000),  /* 中位，爪手张开 */
    POSE(2000, 1500,1850,1000,1900,1500,1000),  /* 肩前倾+肘伸直=伸向目标 */
    POSE(1200, 1500,1850,1000,1900,1500,2000),  /* 闭合爪手 */
    POSE(2000, 1500,1200,1900,1500,1500,2000),  /* 肩后仰+肘折回=抬起 */
    POSE(2000, 2000,1200,1900,1500,1500,2000),  /* 基座左转 */
    POSE(2000, 2000,1850,1000,1900,1500,2000),  /* 放下（肩前倾+肘伸） */
    POSE(1200, 2000,1850,1000,1900,1500,1000),  /* 张开爪手 */
    POSE(2000, 1500,1500,1500,1500,1500,1000),  /* 回中 */
};

/* Demo3：平滑展示（左右弧线 + 腕旋转） */
static const motion_pose_t demo3_seq[] = {
    POSE(1000, 1500,1500,1500,1500,1500,1000),  /* 中位 */
    POSE(2000, 2000,1600,1200,1500,1500,1000),  /* 左转+伸 */
    POSE(2000, 1000,1600,1200,1500,1500,1500),  /* 右转+伸 */
    POSE(2000, 2000,1200,1800,1500,1500,1500),  /* 左转+折 */
    POSE(2000, 1000,1200,1800,1500,1500,1000),  /* 右转+折 */
    POSE(2000, 1500,1500,1500,1500,2500,1000),  /* 腕左转 */
    POSE(2000, 1500,1500,1500,1500, 500,1000),  /* 腕右转 */
    POSE(1000, 1500,1500,1500,1500,1500,1000),  /* 回中 */
};

/* 索引表 */
#define ARRAY_SIZE(a)  (sizeof(a) / sizeof((a)[0]))
static const motion_seq_t seq_tab[SEQ_MAX] = {
    [SEQ_HOME]  = { home_seq,  ARRAY_SIZE(home_seq),  0 },
    [SEQ_DEMO1] = { demo1_seq, ARRAY_SIZE(demo1_seq), 0 },
    [SEQ_DEMO2] = { demo2_seq, ARRAY_SIZE(demo2_seq), 0 },
    [SEQ_DEMO3] = { demo3_seq, ARRAY_SIZE(demo3_seq), 1 },
};

/* ========== API 实现 ========== */

void Motion_Init(void)
{
    pl.playing = 0;
    pl.seq = 0;
    teach_cnt = 0;
}

void Motion_Play(motion_seq_id_t id)
{
    if(id >= SEQ_MAX) return;
    Motion_PlaySeq(&seq_tab[id]);
}

void Motion_PlaySeq(const motion_seq_t *seq)
{
    if(!seq || !seq->poses || seq->count == 0) return;

    pl.seq    = seq;
    pl.idx    = 0;
    pl.tick   = 0;
    pl.playing = 1;

    fire_pose(&seq->poses[0]);
}

void Motion_Stop(void)
{
    pl.playing = 0;
}

uint8_t Motion_IsPlaying(void)
{
    return pl.playing;
}

void Motion_Tick(void)
{
    if(!pl.playing || !pl.seq) return;

    pl.tick++;

    /* 检查当前帧时间是否走完 */
    if(pl.tick * TICK_MS >= pl.seq->poses[pl.idx].time_ms) {
        pl.tick = 0;
        pl.idx++;

        if(pl.idx >= pl.seq->count) {
            if(pl.seq->loop) {
                pl.idx = 0;     /* 从头循环 */
            } else {
                pl.playing = 0; /* 播放完毕 */
                return;
            }
        }

        fire_pose(&pl.seq->poses[pl.idx]);
    }
}

/* ========== 示教模式 ========== */

void Motion_TeachStart(void)
{
    teach_cnt = 0;
}

void Motion_TeachCapture(void)
{
    if(teach_cnt >= TEACH_MAX) return;

    motion_pose_t *p = &teach_buf[teach_cnt];
    for(int i = 0; i < 6; i++) {
        p->pwm[i] = Servo_GetPWM(i);
    }
    p->time_ms = 2000;          /* 默认过渡2秒，可后续修改 */
    teach_cnt++;
}

uint8_t Motion_TeachCount(void)
{
    return teach_cnt;
}

void Motion_TeachPlay(void)
{
    if(teach_cnt == 0) return;

    /* 把 teach_buf 包装成 sequence 播放 */
    static motion_seq_t s;
    s.poses = teach_buf;
    s.count = teach_cnt;
    s.loop  = 0;
    Motion_PlaySeq(&s);
}

void Motion_TeachClear(void)
{
    teach_cnt = 0;
}
