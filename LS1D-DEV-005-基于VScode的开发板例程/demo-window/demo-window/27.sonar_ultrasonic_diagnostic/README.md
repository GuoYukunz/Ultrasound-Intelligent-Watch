# 26.sonar_lcd_measure —— 超声水表固件（V2.0 整合版）

> 芯片：龙芯 1D（LA32）
> 功能：测顺/逆流飞行时间 Tf/Tr → 算流速/流量 → UART 上报 + 段码屏显示
> 详细说明见 [代码说明.md](代码说明.md)

---

## 1. 目录结构

```
26.sonar_lcd_measure/
├── UserInc/
│   ├── AppConfig.h      ★ 唯一配置入口（阈值/门控/几何/零点/上报开关）
│   ├── UserMeasure.h       传感层接口（Tf/Tr）
│   ├── UserFlow.h          算法层接口（流速/流量）
│   ├── UserApp.h           应用层接口（零点/上报/显示）
│   ├── UserLcd.h  UserUart.h  UserGpio.h  Main.h  GlobalDef.h
├── UserSrc/
│   ├── UserMeasure.c       ① 配置芯片、取 12 hit、挑 6 个、周跳修正、中值
│   ├── UserFlow.c          ② Tf/Tr → 流速 → 流量 → 累积体积
│   ├── UserApp.c           ③ 零点标定、组帧上报、刷屏
│   ├── UserLcd.c           段码屏画面（本工程用 Screen_BothTofPage）
│   ├── UserUart.c  UserGpio.c  UserClock.c …
├── target/
│   ├── main.c              只有初始化 + 主循环
│   ├── start.S  sonar.S  ls1d_std_Interrupt.c
├── driver/  include/       龙芯 1D 底层驱动（不用改）
└── build/Debug/            sonar_lcd_measure.bin / .hex / .elf
```

---

## 2. 主流程

```
SystemClock() → GPIOInit() → UartInit(115200,2400) → LCD_Init(5)
    → App_Init()      上电日志 + 流量模块初始化
    → Measure_Init()  芯片进入 0.25 s TOF 巡航
    → EXTI_EnableInt()
    → while(1) { App_Task(); 50 ms; WDG_DogFeed(); }
```

`App_Task()` 每次轮询：
`Measure_Poll()` → 有新数据就「上报 SONAR_DATA → 算流量 SONAR_FLOW → 刷屏」，没有就立刻返回。

---

## 3. 串口输出（UART0，115200 8N1）

```text
SONAR_READY,baud=115200,format=SONAR,v2
SONAR_FLOWCFG,L_mm10=620,D_mm10=120,d_us100=2665,K_milli=1000
SONAR_DATA,<seq>,<dtof_ps>,<tf_ps>,<tr_ps>
SONAR_FLOW,<seq>,<status>,<dtof_ps>,<v_mm/s>,<q_mL/s>,<total_mL>
SONAR_ZERO,applied=1,zero_ps=6002137
```

- `status`：`1` 有效 / `0` 被剔除 / `2` 零点标定中（开机前 20 帧）。
- `L/h = q_mL/s × 3.6`。
- 量级参考：500 L/h ≈ `q=139`，1 m³/h ≈ `q=277`，Q3（4 m³/h）≈ `q=1095`。
- 上电请**关水**（零点靠前 5 s 的静水）。

---

## 4. 编译与烧录

EIDE：打开 `sonar_lcd_measure.code-workspace`，Build / Download 即可。

命令行（不依赖 EIDE）：

```powershell
pwsh -File ..\_tools\build26.ps1 -ProjDir . -OutDir .\build\Debug -BinName sonar_lcd_measure
```

烧录：

```powershell
.\openocd_flash_tool.bat program_and_verify build\Debug\sonar_lcd_measure.bin 0x1f000000
```

资源占用：Flash 29.8 KB / 128 KB，RAM 608 B / 3 568 B。

---

## 5. 改参数先看 AppConfig.h

| 想改什么 | 宏 |
|---|---|
| 回波弱 / 丢波 | `MEAS_THRESHOLD`、`MEAS_GATE1_WIDTH_US` |
| 整组提前触发 | `MEAS_THRESHOLD` 升到 900~950、收窄门控 |
| 刷新率 | `MEAS_CRUISE_CODE`（0 = 0.25 s） |
| 平滑度 | `MEAS_MEDIAN_N` |
| 流量口径 | `FLOW_PIPE_ID_MM`（必须 12）、`FLOW_TOF_OFFSET_PS`、`FLOW_PROFILE_K` |
| 装反了 | `FLOW_SIGN = -1` |

---

## 6. 已知限制

- 温度测量未包含（管体 PT1000 接哪个通道还没确认）。
- 逆流周跳只做了兜底修正（`MEAS_CYCLE_REPAIR`），根因仍需从阈值/门控/通道延时上查。
- LSE（32K）不起振时巡航不启动，表现为 `SONAR_PTR_ERR`，目前只打印警告，没有降级方案。


