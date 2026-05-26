#include "sys.h"
#include "software_i2c.h"
#include "bh1750.h"
#include "oled.h"
#include "ds1302.h"
#include "key.h"
#include "pir.h"
#include "led_ctrl.h"
#include "i2c_oled.h"
#include "ir.h"
#include "bt.h"

/* ---- 模式 ---- */
#define MODE_AUTO    0
#define MODE_MANUAL  1
#define MODE_IR      2
#define MODE_BT      3

/* ---- 亮度等级 ---- */
#define LV_OFF   0
#define LV_LOW   1
#define LV_MID   2
#define LV_HIGH  3

/* ---- 阈值配置 ---- */
#define DARK_THRESHOLD  50u
#define PIR_BOOST_MS    2000u    /* 红外/人体感应高亮维持 2 秒 */

/* ──── 根据月份获取季节开关灯时间 ──── */
typedef struct { uint8_t on_h, on_m; uint8_t off_h, off_m; } season_t;

static season_t GetSeasonTime(uint8_t month)
{
    season_t s;
    if (month >= 11 || month <= 2) {
        s.on_h = 17; s.on_m = 30;  s.off_h = 7; s.off_m = 0;
    } else if (month >= 6 && month <= 8) {
        s.on_h = 19; s.on_m = 30;  s.off_h = 5; s.off_m = 30;
    } else if (month >= 9 && month <= 10) {
        s.on_h = 18; s.on_m = 0;   s.off_h = 6; s.off_m = 30;
    } else {
        s.on_h = 18; s.on_m = 30;  s.off_h = 6; s.off_m = 0;
    }
    return s;
}

static uint8_t InSchedule(ds1302_time_t *t, season_t *s)
{
    uint16_t now = t->hour * 60u + t->min;
    uint16_t on  = s->on_h * 60u + s->on_m;
    uint16_t off = s->off_h * 60u + s->off_m;
    if (on > off)
        return (now >= on || now < off);
    else
        return (now >= on && now < off);
}

/* ──── 主函数 ──── */
int main(void)
{
    ds1302_time_t dtime;
    season_t season;
    uint16_t lux;
    uint8_t  mode   = MODE_AUTO;
    uint8_t  led_lv = LV_OFF;
    uint8_t  man_on = 0;
    uint32_t pir_tm = 0;
    uint32_t disp_t = 0;
    uint8_t  prev_mode = MODE_AUTO;

    /* 演示时间 */
    uint8_t  demo_h = 16, demo_m = 0;
    uint32_t demo_tick = 0;
    uint8_t  season_sel = 0;       /* 0=春 1=夏 2=秋 3=冬 */

    /* 初始化所有外设 */
    SysTick_Init();
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    I2C_Init();
    I2C_OLED_Init();
    OLED_Init();
    BH1750_Init();
    DS1302_Init();
    KEY_Init();
    PIR_Init();
    LED_Init();
    IR_Init();
    BT_Init();

    /* 开机画面 */
    OLED_Clear();
    OLED_ShowStr(20, 2, "Smart Street", 8);
    OLED_ShowStr(28, 4, "Light  Sys", 8);
    OLED_Refresh();
    Delay_ms(1500);

    while (1) {
        /* ===== 1. 演示时间 ===== */
        if (GetTicks() - demo_tick >= 50) {
            demo_tick = GetTicks();
            demo_m += 1;
            if (demo_m >= 60) { demo_m = 0; demo_h++; }
            if (demo_h >= 24) { demo_h = 0; }
        }
        dtime.hour  = demo_h;
        dtime.min   = demo_m;
        dtime.sec   = 0;
        {   const uint8_t mtab[] = {5, 7, 10, 1};
            dtime.month = mtab[season_sel];
        }

        lux    = BH1750_ReadLux();
        season = GetSeasonTime(dtime.month);

        /* ===== 2. KEY1 循环切换 4 种模式 ===== */
        {
            uint8_t k = KEY_Scan();
            if (k == KEY1_PRESS) {
                mode = (mode + 1) % 4;  /* AUTO→MANU→IR→BT→AUTO */
            } else if (mode == MODE_MANUAL && k == KEY2_PRESS) {
                man_on = 1;
            } else if (mode == MODE_MANUAL && k == KEY3_PRESS) {
                man_on = 0;
            } else if (mode == MODE_AUTO && k == KEY2_PRESS) {
                season_sel = (season_sel + 1) % 4;
            }
        }

        /* ===== 2.5 模式切换时复位对应状态 ===== */
        if (mode != prev_mode) {
            if (mode == MODE_IR) {
                pir_tm = 0;               /* 进入 IR 模式，清除感应计时 */
            } else if (mode == MODE_BT) {
                led_lv = LV_OFF;          /* 进入 BT 模式，默认关灯等命令 */
            }
            prev_mode = mode;
        }

        /* ===== 3. 红外检测（IR 模式、AUTO 模式均生效） ===== */
        if (IR_Detected()) {
            pir_tm = GetTicks();     /* 有人经过，记时 */
        }

        /* ===== 4. 灯光控制 ===== */
        if (mode == MODE_MANUAL) {
            led_lv = man_on ? LV_HIGH : LV_OFF;
        }
        else if (mode == MODE_IR) {
            /* 红外模拟人体感应：有人→高亮 30 秒 */
            if (GetTicks() - pir_tm < PIR_BOOST_MS)
                led_lv = LV_HIGH;
            else
                led_lv = LV_OFF;
        }
        else if (mode == MODE_BT) {
            /* 蓝牙遥控：解析手机命令 */
            char cmd = BT_GetCmd();
            if      (cmd == '1') { led_lv = LV_HIGH; man_on = 1; }
            else if (cmd == '2') { led_lv = LV_MID;  man_on = 1; }
            else if (cmd == '3') { led_lv = LV_LOW;  man_on = 1; }
            else if (cmd == '0') { led_lv = LV_OFF;  man_on = 0; }
            else if (cmd == 'S' || cmd == 's') {
                /* 发送状态 */
                const char *lv_name[] = {"OFF","LOW","MID","HIGH"};
                BT_SendStr("LED:"); BT_SendStr(lv_name[led_lv]);
                BT_SendStr(" Lux:"); { char b[8]; uint8_t i;
                    for (i = 0; i < 5; i++) b[i] = ' '; b[5] = 0;
                    uint32_t n = lux;
                    for (i = 4; ; i--) { b[i] = (n % 10) + '0'; n /= 10; if (!n) break; }
                    BT_SendStr(b);
                }
                BT_SendStr("\r\n");
            }
            /* 默认保持当前亮度 */
        }
        else {  /* MODE_AUTO */
            uint8_t dark  = (lux < DARK_THRESHOLD);
            uint8_t sched = InSchedule(&dtime, &season);
            if (dark && sched) {
                /* 光照强度控制灯亮度：环境越暗 → 灯光越亮 */
                if      (lux < 10) led_lv = LV_HIGH;   /* 很暗 → 高亮 */
                else if (lux < 30) led_lv = LV_MID;    /* 较暗 → 中亮 */
                else               led_lv = LV_LOW;    /* 微暗 → 低亮 */
                /* PIR 人体感应：有人经过时强制最高亮度 */
                if (PIR_READ() || (GetTicks() - pir_tm < PIR_BOOST_MS))
                    led_lv = LV_HIGH;
            } else {
                led_lv = LV_OFF;
            }
        }
        LED_SetLevel(led_lv);

        /* ===== 5. OLED 刷新 ===== */
        if (GetTicks() - disp_t >= 250) {
            disp_t = GetTicks();
            char buf[16];
            OLED_Clear();

            /* 第 0 行：时间 + 模式名称 */
            buf[0] = '0' + dtime.hour / 10;
            buf[1] = '0' + dtime.hour % 10;
            buf[2] = ':';
            buf[3] = '0' + dtime.min / 10;
            buf[4] = '0' + dtime.min % 10;
            buf[5] = '\0';
            OLED_ShowStr(0, 0, "T:", 8);
            OLED_ShowStr(12, 0, buf, 8);
            {
                const char *mn[] = {"AUTO", "MANU", "IR  ", "BT  "};
                OLED_ShowStr(72, 0, mn[mode], 8);
            }

            /* 第 1 行：光照 */
            OLED_ShowStr(0, 1, "Lux:", 8);
            OLED_ShowNum(30, 1, lux, 5, 8);
            OLED_ShowStr(66, 1, (lux < DARK_THRESHOLD) ? "Dark" : "Brt", 8);

            /* 第 2 行：灯光状态 */
            OLED_ShowStr(0, 2, "LED: ", 8);
            {   const char *lv_name[] = {"OFF ", "LOW ", "MID ", "HIGH"};
                OLED_ShowStr(28, 2, lv_name[led_lv], 8);
            }

            /* 第 3 行：模式状态 */
            if (mode == MODE_IR) {
                OLED_ShowStr(0, 3, "IR:", 8);
                OLED_ShowStr(20, 3,
                    (GetTicks() - pir_tm < PIR_BOOST_MS) ? "Person " : "Idle   ", 8);
            } else if (mode == MODE_BT) {
                OLED_ShowStr(0, 3, "BT: Phone", 8);
            } else {
                OLED_ShowStr(0, 3, "PIR: ", 8);
                OLED_ShowStr(28, 3, PIR_READ() ? "Person" : "None ", 8);
            }

            /* 第 4-5 行：季节开关灯时间 */
            OLED_ShowStr(0, 4, "On: ", 8);
            buf[0] = '0' + season.on_h / 10;
            buf[1] = '0' + season.on_h % 10;
            buf[2] = ':';
            buf[3] = '0' + season.on_m / 10;
            buf[4] = '0' + season.on_m % 10;
            buf[5] = '\0';
            OLED_ShowStr(24, 4, buf, 8);

            OLED_ShowStr(0, 5, "Off:", 8);
            buf[0] = '0' + season.off_h / 10;
            buf[1] = '0' + season.off_h % 10;
            buf[2] = ':';
            buf[3] = '0' + season.off_m / 10;
            buf[4] = '0' + season.off_m % 10;
            buf[5] = '\0';
            OLED_ShowStr(24, 5, buf, 8);

            {   const char *sn[] = {"[Spr]", "[Sum]", "[Aut]", "[Win]"};
                OLED_ShowStr(60, 5, sn[season_sel], 8);
            }

            OLED_Refresh();
        }

        Delay_ms(50);
    }
}
