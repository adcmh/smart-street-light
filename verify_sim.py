"""
智能路灯控制逻辑验证脚本
将 main.c 中的核心逻辑 1:1 翻译为 Python，模拟各种场景验证。
运行: python verify_sim.py
"""

# ====== 从 main.c 搬过来的常量 ======
DARK_THRESHOLD = 50       # lux 阈值
PIR_BOOST_MS   = 30000    # 人体感应高亮持续 30 秒

MODE_AUTO   = 1
MODE_MANUAL = 0

LV_OFF  = 0
LV_LOW  = 1
LV_MID  = 2
LV_HIGH = 3

LV_NAMES = ["OFF ", "LOW ", "MID ", "HIGH"]

# ====== GetSeasonTime (1:1 from main.c) ======
def get_season_time(month):
    if month >= 11 or month <= 2:
        return (17, 30), (7, 0)     # 冬季
    elif month >= 6 and month <= 8:
        return (19, 30), (5, 30)    # 夏季
    else:
        return (18, 30), (6, 0)     # 春秋

# ====== InSchedule (1:1 from main.c) ======
def in_schedule(hour, minu, on_h, on_m, off_h, off_m):
    now = hour * 60 + minu
    on  = on_h  * 60 + on_m
    off = off_h * 60 + off_m
    if on > off:
        return (now >= on or now < off)
    else:
        return (now >= on and now < off)

# ====== GetTimeBrightness (1:1 from main.c) ======
def get_time_brightness(hour):
    if hour >= 18 and hour < 21:
        return LV_HIGH      # 傍晚全亮
    if hour >= 21 or hour < 1:
        return LV_MID       # 深夜半亮
    if hour >= 1 and hour < 5:
        return LV_LOW       # 凌晨微亮
    return LV_HIGH          # 其余全亮

# ====== 完整控制逻辑 (1:1 from main.c) ======
def control_decision(mode, lux, hour, minu, month, pir_triggered, ms_since_pir):
    """
    mode:       MODE_AUTO 或 MODE_MANUAL
    lux:        BH1750 光照值
    hour, minu: DS1302 当前时间
    month:      当前月份
    pir_triggered: 人体传感器刚刚触发
    ms_since_pir:  距离上次 PIR 触发的时间(ms)
    man_on:     手动模式下是否手动开灯
    """
    # 手动模式
    if mode == MODE_MANUAL:
        return LV_HIGH  # man_on=True 时

    # 自动模式
    (on_h, on_m), (off_h, off_m) = get_season_time(month)
    dark  = (lux < DARK_THRESHOLD)
    sched = in_schedule(hour, minu, on_h, on_m, off_h, off_m)

    if dark and sched:
        led_lv = get_time_brightness(hour)
        if pir_triggered or ms_since_pir < PIR_BOOST_MS:
            led_lv = LV_HIGH
        return led_lv
    else:
        return LV_OFF


# ====== 场景测试 ======
def test():
    errors = 0
    tests = 0

    def check(desc, expected, actual):
        nonlocal errors, tests
        tests += 1
        status = "OK" if expected == actual else f"FAIL (expected {LV_NAMES[expected]})"
        if expected != actual:
            nonlocal errors
            errors += 1
            print(f"  {status} | {desc} → got {LV_NAMES[actual]}")
        return expected == actual

    print("=" * 65)
    print("1. InSchedule 边界测试")
    print("=" * 65)

    # 冬季: on=17:30, off=7:00
    # 17:30 开, 次日 7:00 关
    for h, m, expect in [
        (17, 0,  False),   # 17:00 还没到开灯时间
        (17, 29, False),   # 17:29 还没到
        (17, 30, True),    # 17:30 刚好到 → 开
        (18, 0,  True),    # 18:00 在区间内
        (23, 59, True),    # 23:59 在区间内
        (0,  0,  True),    # 午夜
        (3,  0,  True),    # 凌晨 3 点
        (6,  59, True),    # 6:59 快关了
        (7,  0,  False),   # 7:00 关灯
        (7,  1,  False),   # 7:01 已关
        (12, 0,  False),   # 中午
    ]:
        check(f"Winter  {h:02d}:{m:02d}", expect,
              in_schedule(h, m, 17, 30, 7, 0))

    # 夏季: on=19:30, off=5:30
    for h, m, expect in [
        (19, 0,  False),   # 还没到
        (19, 30, True),    # 刚开
        (21, 0,  True),    # 晚上
        (4,  0,  True),    # 凌晨
        (5,  29, True),    # 快关
        (5,  30, False),   # 关了
        (6,  0,  False),   # 天亮
    ]:
        check(f"Summer  {h:02d}:{m:02d}", expect,
              in_schedule(h, m, 19, 30, 5, 30))

    print("\n" + "=" * 65)
    print("2. GetTimeBrightness 时段分级测试")
    print("=" * 65)

    for h, expect in [
        (0,  LV_MID),      # 午夜 → 半亮
        (1,  LV_LOW),      # 凌晨 1 点 → 微亮
        (4,  LV_LOW),      # 凌晨 4 点 → 微亮
        (5,  LV_HIGH),     # 5 点 → 其余全亮 (但实际在 sleep 区间外)
        (17, LV_HIGH),     # 下午
        (18, LV_HIGH),     # 傍晚 → 全亮
        (20, LV_HIGH),     # 20 点 → 全亮
        (21, LV_MID),      # 21 点 → 半亮
        (23, LV_MID),      # 23 点 → 半亮
    ]:
        check(f"Hour {h:02d}", expect, get_time_brightness(h))

    print("\n" + "=" * 65)
    print("3. 完整自动模式场景测试")
    print("=" * 65)

    def auto(lux, hour, minu, month, pir=False, ms_pir=99999):
        return control_decision(MODE_AUTO, lux, hour, minu, month, pir, ms_pir)

    # --- 冬季白天 (不在时段内, lux 很亮) ---
    check("Winter day, bright, 12:00", LV_OFF,
          auto(lux=1000, hour=12, minu=0, month=12))
    # 即使够黑, 白天也不开
    check("Winter day, dark, 12:00", LV_OFF,
          auto(lux=10, hour=12, minu=0, month=12))

    # --- 冬季傍晚, 天黑 ---
    check("Winter 18:00 dark → HIGH", LV_HIGH,
          auto(lux=30, hour=18, minu=0, month=12))
    # 不够黑, 即使在时段内
    check("Winter 18:00 bright → OFF", LV_OFF,
          auto(lux=200, hour=18, minu=0, month=12))

    # --- 冬季深夜, 无人 ---
    check("Winter 22:00 dark, no PIR → MID", LV_MID,
          auto(lux=10, hour=22, minu=0, month=12))

    # --- 冬季深夜, 有人经过 ---
    check("Winter 22:00 dark, PIR trig → HIGH", LV_HIGH,
          auto(lux=10, hour=22, minu=0, month=12, pir=True))
    check("Winter 22:00 dark, PIR 20s ago → HIGH", LV_HIGH,
          auto(lux=10, hour=22, minu=0, month=12, ms_pir=20000))
    check("Winter 22:00 dark, PIR 35s ago → MID", LV_MID,
          auto(lux=10, hour=22, minu=0, month=12, ms_pir=35000))

    # --- 冬季凌晨, 无人 ---
    check("Winter 03:00 dark, no PIR → LOW", LV_LOW,
          auto(lux=5, hour=3, minu=0, month=12))
    # --- 冬季凌晨, 有人 ---
    check("Winter 03:00 dark, PIR → HIGH", LV_HIGH,
          auto(lux=5, hour=3, minu=0, month=12, pir=True))

    # --- 夏季 ---
    check("Summer 20:00 dark → HIGH", LV_HIGH,
          auto(lux=20, hour=20, minu=0, month=7))
    check("Summer 22:00 dark → MID",  LV_MID,
          auto(lux=20, hour=22, minu=0, month=7))
    check("Summer 05:00 dark → LOW",  LV_LOW,
          auto(lux=30, hour=5, minu=0, month=7))

    # --- 春秋 ---
    check("Spring 19:00 dark → HIGH", LV_HIGH,
          auto(lux=25, hour=19, minu=0, month=4))

    # --- 边界: lux 刚好等于阈值 ---
    check("lux=50 (==threshold), in schedule → OFF", LV_OFF,
          auto(lux=50, hour=20, minu=0, month=12))
    check("lux=49 (< threshold), in schedule → ON", LV_HIGH,
          auto(lux=49, hour=20, minu=0, month=12))

    print("\n" + "=" * 65)
    print("4. 手动模式测试")
    print("=" * 65)

    check("Manual ON  → HIGH", LV_HIGH,
          control_decision(MODE_MANUAL, 0, 12, 0, 1, False, 99999))

    # 手动模式下, lux/时间/PIR都不影响
    check("Manual ON, bright day → still HIGH", LV_HIGH,
          control_decision(MODE_MANUAL, 5000, 12, 0, 1, False, 99999))

    print("\n" + "=" * 65)
    print("5. 季节识别测试")
    print("=" * 65)

    for m, exp in [
        (1, "Winter"), (2, "Winter"), (3, "Spring"),
        (6, "Summer"), (8, "Summer"), (9, "Autumn"),
        (11, "Winter"), (12, "Winter"),
    ]:
        (on_h, on_m), (off_h, off_m) = get_season_time(m)
        if m in [11,12,1,2]:
            s = "Win"
        elif m in [3,4,5]:
            s = "Spr"
        elif m in [6,7,8]:
            s = "Sum"
        else:
            s = "Aut"
        print(f"  Month {m:2d} → {s}  on={on_h:02d}:{on_m:02d}  off={off_h:02d}:{off_m:02d}")

    print("\n" + "=" * 65)
    print(f"结果: {tests} 项测试, {errors} 项失败")
    print("=" * 65)
    return errors == 0


if __name__ == "__main__":
    ok = test()
    print()
    if ok:
        print("所有控制逻辑测试通过, 你的智能路灯算法正确!")
    else:
        print("存在失败项, 请检查上面的 FAIL 行")
