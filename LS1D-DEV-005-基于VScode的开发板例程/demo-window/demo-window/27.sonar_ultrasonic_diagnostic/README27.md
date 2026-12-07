# 27. 超声波逐 hit 与时差诊断例程

27 是独立诊断固件：发 32 个脉冲，每个方向记录 12 个 hit，首尾各丢 3 个，以中间 6 个（索引 3–8）求平均。它不做静水零点扣除、周跳修复或流量计算，不替代 26 号水表固件。

## 构建与使用

用 VS Code/EIDE 打开 `sonar_ultrasonic_diagnostic.code-workspace`，选择 Debug 构建。入口是 `target/main.c`；独立固件位于 `build/Debug/sonar_ultrasonic_diagnostic.bin`。上板步骤及检查点见 [SONAR_DIAG_TEST.md](SONAR_DIAG_TEST.md)。串口波特率为 115200。

## 串口协议

每次上电先输出 `SONAR27_BOOT`、`SONAR27_STATUS` 或 `SONAR27_ERR` 的时钟检查，再输出 `SONAR27_READY` 和 `SONAR27_HEADER`。健康的每帧先输出一行 CALC，再输出 24 行 hit：

```text
SONAR27_CALC,seq,mean_tof_f_ps,mean_tof_b_ps,start_f_ps,start_b_ps,dtof_ps,phase_ps,cycle_ps,mean_end_f_ps,mean_end_b_ps,dtof_end_ps
SONAR27,seq,dir,hit,raw_reg,tdc1517,absolute_ps,start_ps,tof_ps,cal,resptr
```

- `tof_ps = absolute_ps − start_ps`；`start_ps` 是有符号的 TDC 起始偏移，不是固定物理延时。
- `dtof_ps = mean_tof_b_ps − mean_tof_f_ps`。`phase_ps` 是它折叠到 `[-cycle/2, cycle/2)` 后的值，默认周期 `964000 ps`，也由 `SONAR27_READY` 广播。绝对结束时刻和它们的差分别放在最后三列，不能混用。
- 逐 hit 的字段顺序未变；`tdc1517`、`absolute_ps`、`start_ps`、`tof_ps` 按有符号数输出。无效 hit 的 `tof_ps` 为 `-1`。边缘的无效 hit 不影响均值；中间任一 hit 无效时仍保留逐 hit 原文，但不发 CALC。
- 中断只通知主循环并清中断请求；主循环拷完本帧才确认结果已读。

`SONAR27_ERR,seq,类型,键值详情…` 的类型：

| 类型 | 含义 |
| --- | --- |
| `CLOCK` | HSE/LSE 初始化失败，或运行中检测到外部时钟状态异常；看 `stage` 和各时钟标志 |
| `NO_IRQ` | 约 1 秒未收到结果中断；每次中断缺失只报一条，恢复后重新计时。单凭这条不能认定晶振或传感器损坏 |
| `PTR` | 已进结果中断，但结果布局不符；记录超时位、F/B 命中数和状态字数，当前正常指针预期为 `0x03030c0c` |
| `CAL` / `START` / `HIT` | 分别为校准常数无效、起始时刻越界、中间 hit 无效 |

## 上位机

使用新版 `WaterFlowDemo` 的“原始数据”页。CALC 优先；没收到 CALC 时才用中间 hit 重建，每个序号只计一帧。旧版九字段 CALC 可回放，标为“旧协议：绝对结束时间”。诊断帧不会改写主流量页面或进入正式计量 CSV；需要逐 hit 数据时，保存原始串口文本。
