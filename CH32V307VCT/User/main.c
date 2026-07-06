/**
 * @file main.c
 * Jibot1 机械臂控制器 — CH32V307VCT
 *
 * 蓝牙协议: [tag,params]
 *   [disp,12345]  → 屏幕大字显示 12345
 *   [slider,0,1800] → 舵机 CH0=1800us
 *   [kms,x,y,z,wrist,time] → 逆运动学
 *   [grp,pulse,time] → 爪手
 *   [key,id,up] → 动作按钮
 */
#include "debug.h"
#include "config.h"
#include "servo.h"
#include "motion.h"
#include "kinematics.h"
#include "comm.h"
#include "lcd.h"
#include "lv_main.h"
#include "w25qxx.h"
#include "w25qxx_img.h"
#include "bci_ctrl.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* W25QXX 写入状态 - 使用分块写入，减少RAM占用 */
static uint32_t w25q_write_addr = 0;
static uint32_t w25q_write_len = 0;
static uint8_t w25q_write_buf[64];  /* 分块缓冲区 */
static uint32_t w25q_write_idx = 0;
static uint32_t w25q_write_chunk = 0;

static void do_cmd(uint8_t mode, const uint8_t *cmd)
{
    char buf[128];
    strncpy(buf, (const char *)cmd, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    if(mode == 3)
    {
        int _len = strlen(buf);
        if(_len > 0 && buf[0] == '[') memmove(buf, buf+1, _len);
        _len = strlen(buf);
        if(_len > 0 && buf[_len-1] == ']') buf[_len-1] = '\0';

        char *tag = strtok(buf, ",");
        if(tag == NULL) { Comm_Send("[err,parse]\r\n"); return; }

        /* ===== 六轴联动 [m,0+1,1-2,...] ===== */
        if(strcmp(tag, "m") == 0)
        {
            int8_t steps[6] = {0,0,0,0,0,0};
            char *rest = buf + strlen(tag);
            char *p = rest;
            while(*p) {
                while(*p == ',' || *p == ' ') p++;
                if(*p == '\0' || *p == ']') break;
                if(*p >= '0' && *p <= '5') {
                    int axis = *p - '0'; p++;
                    int sign = 1;
                    if(*p == '+') { sign = 1; p++; }
                    else if(*p == '-') { sign = -1; p++; }
                    int val = 0;
                    while(*p >= '0' && *p <= '9') { val = val*10+(*p-'0'); p++; }
                    if(val == 0) val = 1;
                    steps[axis] = (int8_t)(sign * val);
                } else { break; }
            }
            BCI_MoveAll(steps);
            Comm_Send("[ok]\r\n");
            return;
        }

        /* ===== 显示数字/字符串 ===== */
        if(strcmp(tag, "disp") == 0)
        {
            char *val = strtok(NULL, ",");
            if(val) {
                LV_Show_Received(val);
                LV_Update_System_Status("RX");
                Comm_Send("[ok,disp]\r\n");
            }
            return;
        }

        if(strcmp(tag, "slider") == 0)
        {
            char *ch_str = strtok(NULL, ",");
            char *val_str = strtok(NULL, ",");
            if(ch_str && val_str) {
                int ch = atoi(ch_str);
                int val = atoi(val_str);
                if(ch >= 0 && ch < 6) {
                    Servo_SetPWM((uint8_t)ch, (uint16_t)val, 1000);
                    LV_Update_Servo_Status((uint8_t)ch, (uint16_t)val);
                    Comm_Send("[ok,slider]\r\n");
                } else { Comm_Send("[err,ch]\r\n"); }
            }
            return;
        }

        if(strcmp(tag, "kms") == 0)
        {
            char *xp = strtok(NULL, ",");
            char *yp = strtok(NULL, ",");
            char *zp = strtok(NULL, ",");
            char *wp = strtok(NULL, ",");
            char *tp = strtok(NULL, ",");
            if(xp && yp && zp && wp && tp) {
                if(Kinematics_Move((float)atoi(xp), (float)atoi(yp),
                                   (float)atoi(zp), (float)atoi(wp),
                                   (uint16_t)atoi(tp))) {
                    Comm_Send("[ok,kms]\r\n");
                    LV_Update_System_Status("IK OK");
                } else {
                    Comm_Send("[err,kms]\r\n");
                    LV_Update_System_Status("IK FAIL");
                }
            }
            return;
        }

        if(strcmp(tag, "grp") == 0)
        {
            char *pulse_str = strtok(NULL, ",");
            char *time_str  = strtok(NULL, ",");
            if(pulse_str && time_str) {
                Gripper_Set((uint16_t)atoi(pulse_str),
                            (uint16_t)atoi(time_str));
                Comm_Send("[ok,grp]\r\n");
            }
            return;
        }

        if(strcmp(tag, "key") == 0)
        {
            char *id_str = strtok(NULL, ",");
            char *act_str = strtok(NULL, ",");
            if(id_str && act_str && strcmp(act_str, "up") == 0) {
                switch(atoi(id_str)) {
                    case 0:  Motion_Play(SEQ_HOME);  LV_Update_System_Status("Running"); LV_Update_Action("Home");  break;
                    case 1:  Motion_Play(SEQ_DEMO1); LV_Update_System_Status("Running"); LV_Update_Action("Demo1"); break;
                    case 2:  Motion_Play(SEQ_DEMO2); LV_Update_System_Status("Running"); LV_Update_Action("Demo2"); break;
                    case 3:  Motion_Play(SEQ_DEMO3); LV_Update_System_Status("Running"); LV_Update_Action("Demo3"); break;
                }
                Comm_Send("[ok,key]\r\n");
            }
            return;
        }

        /* ===== 脑机控制命令 ===== */
        if(strcmp(tag, "bci") == 0)
        {
            char *sub_cmd = strtok(NULL, ",");
            if(sub_cmd == NULL) { Comm_Send("[err,bci]\r\n"); return; }

            /* [bci,signal,75] - 信号强度 */
            if(strcmp(sub_cmd, "signal") == 0)
            {
                char *val_str = strtok(NULL, ",");
                if(val_str) {
                    uint8_t val = (uint8_t)atoi(val_str);
                    if(val > 100) val = 100;
                    BCI_SetSignal(val);
                    Comm_Send("[ok,bci,signal]\r\n");
                }
                return;
            }

            /* [bci,focus,80] - 注意力 */
            if(strcmp(sub_cmd, "focus") == 0)
            {
                char *val_str = strtok(NULL, ",");
                if(val_str) {
                    uint8_t val = (uint8_t)atoi(val_str);
                    if(val > 100) val = 100;
                    BCI_SetFocus(val);
                    Comm_Send("[ok,bci,focus]\r\n");
                }
                return;
            }

            /* [bci,meditation,60] - 冥想度 */
            if(strcmp(sub_cmd, "meditation") == 0)
            {
                char *val_str = strtok(NULL, ",");
                if(val_str) {
                    uint8_t val = (uint8_t)atoi(val_str);
                    if(val > 100) val = 100;
                    BCI_SetMeditation(val);
                    Comm_Send("[ok,bci,meditation]\r\n");
                }
                return;
            }

            /* [bci,mode,1] - 模式切换 */
            if(strcmp(sub_cmd, "mode") == 0)
            {
                char *val_str = strtok(NULL, ",");
                if(val_str) {
                    uint8_t mode = (uint8_t)atoi(val_str);
                    BCI_SetMode(mode);
                    Comm_Send("[ok,bci,mode]\r\n");
                }
                return;
            }

            /* [bci,action,1] - 动作触发 */
            if(strcmp(sub_cmd, "action") == 0)
            {
                char *val_str = strtok(NULL, ",");
                if(val_str) {
                    uint8_t action = (uint8_t)atoi(val_str);
                    if(action > 0 && action <= 6) {
                        BCI_TriggerAction(action);
                        Comm_Send("[ok,bci,action]\r\n");
                    } else {
                        Comm_Send("[err,bci,action]\r\n");
                    }
                }
                return;
            }

            Comm_Send("[err,bci,sub]\r\n");
            return;
        }

        /* ===== W25QXX 写入命令 ===== */
        if(strcmp(tag, "w25q_write") == 0)
        {
            char *addr_str = strtok(NULL, ",");
            char *len_str = strtok(NULL, ",");
            if(addr_str && len_str) {
                w25q_write_addr = (uint32_t)strtoul(addr_str, NULL, 16);
                w25q_write_len = (uint32_t)strtoul(len_str, NULL, 10);
                w25q_write_idx = 0;
                w25q_write_chunk = 0;
                /* 擦除目标扇区 */
                W25QXX_EraseSector(w25q_write_addr / W25QXX_SECTOR_SIZE);
                Comm_Send("[ok,w25q_write]\r\n");
            }
            return;
        }

        if(strcmp(tag, "w25q_data") == 0)
        {
            /* 接收十六进制数据（每次最多64字节） */
            uint32_t chunk_idx = 0;
            char *hex = strtok(NULL, " ");
            while(hex && chunk_idx < sizeof(w25q_write_buf)) {
                w25q_write_buf[chunk_idx++] = (uint8_t)strtoul(hex, NULL, 16);
                hex = strtok(NULL, " ");
            }
            /* 写入这一块 */
            if(chunk_idx > 0) {
                W25QXX_WriteData(w25q_write_addr + w25q_write_chunk, w25q_write_buf, chunk_idx);
                w25q_write_chunk += chunk_idx;
            }
            if(w25q_write_chunk >= w25q_write_len) {
                /* 全部写入完成 */
                Comm_Send("[ok,w25q_write_done]\r\n");
                LV_Update_System_Status("W25Q OK");
            } else {
                Comm_Send("[ok,w25q_data]\r\n");
            }
            return;
        }

        if(strcmp(tag, "w25q_verify") == 0)
        {
            char *addr_str = strtok(NULL, ",");
            if(addr_str) {
                uint32_t addr = (uint32_t)strtoul(addr_str, NULL, 16);
                uint8_t verify_buf[16];
                W25QXX_ReadData(addr, verify_buf, 16);
                char buf[64];
                snprintf(buf, sizeof(buf), "[w25q_verify,%02X%02X%02X%02X]\r\n",
                         verify_buf[0], verify_buf[1], verify_buf[2], verify_buf[3]);
                Comm_Send(buf);
            }
            return;
        }

        Comm_Send("[err,tag]\r\n");
    }
    else
    {
        Comm_Send("[err,mode]\r\n");
    }
}

void LV_Action_Trigger(uint8_t id)
{
    LV_Update_System_Status("Running");
    switch(id) {
        case 0:  Motion_Play(SEQ_HOME);  LV_Update_Action("Home");  break;
        case 1:  Motion_Play(SEQ_DEMO1); LV_Update_Action("Demo1"); break;
        case 2:  Motion_Play(SEQ_DEMO2); LV_Update_Action("Demo2"); break;
        case 3:  Motion_Play(SEQ_DEMO3); LV_Update_Action("Demo3"); break;
    }
}

int main(void)
{
    SystemCoreClockUpdate();
    Delay_Init();

    Comm_Init();
    LCD_Init();
    LCD_Backlight(1);

    LV_Main_Init();

    /* 初始化 W25QXX SPI Flash */
    W25QXX_Init();
    uint32_t w25q_id = W25QXX_ReadID();

    /* 串口输出W25Q ID，方便调试 */
    char debug_buf[64];
    snprintf(debug_buf, sizeof(debug_buf), "[w25q,0x%06X]\r\n", (unsigned int)w25q_id);
    Comm_Send(debug_buf);

    /* 显示在屏幕上 */
    char id_buf[32];
    if(w25q_id == 0 || w25q_id == 0xFFFFFF) {
        snprintf(id_buf, sizeof(id_buf), "NO W25Q");
        LV_Show_Received("NO W25Q");
    } else {
        snprintf(id_buf, sizeof(id_buf), "0x%06X", (unsigned int)w25q_id);
        LV_Show_Received(id_buf);
    }

    Servo_Init();
    Motion_Init();
    BCI_Init();
    Delay_Ms(500);

    LV_Update_System_Status("Ready");
    Comm_Send("[ready]\r\n");

    while(1)
    {
        Delay_Ms(5);
        lv_tick_inc(5);
        LV_Main_Tick();

        Servo_Tick();
        Motion_Tick();
        BCI_Process();

        Comm_Poll();
        if(Comm_Available())
        {
            uint8_t mode = Comm_GetMode();
            uint8_t *cmd = Comm_GetCmd();
            do_cmd(mode, cmd);
        }
    }
}
