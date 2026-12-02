# STM32 PWM 呼吸灯实验（PWM_Breath_Lab）

基于 STM32F407ZET6（星火开发板）的 PWM 综合实验：用 TIM10 输出 1 kHz PWM 驱动呼吸灯，
TIM7 提供 1 ms 非阻塞节拍，TIM14 输入捕获回测频率与占空比，三颗按键完成模式切换、档位调节与暂停。

全部应用逻辑写在 CubeMX 的 `USER CODE` 区内，重新生成代码不会丢失。

## 功能一览

| 模式 | 触发 | 行为 | `level` 的作用 |
|---|---|---|---|
| 呼吸 `mode=0` | 上电默认 / K1 循环 | 三角波调光，暗→亮→暗 | 呼吸周期 2.0 / 1.0 / 0.5 / 0.25 s |
| 常亮 `mode=1` | K1 | 固定亮度 | 25 / 50 / 75 / 100 % |
| 闪烁 `mode=2` | K1 | 50 % 占空比闪烁 | 频率 1 / 2 / 4 / 8 Hz |

| 按键 | 引脚 | 作用 |
|---|---|---|
| K1 | PE0 | 循环切换 呼吸 → 常亮 → 闪烁（切换时自动退出暂停） |
| K2 | PE1 | 调节 `level` 0–3（呼吸调速度 / 常亮调亮度 / 闪烁调频率） |
| K3 | PE2 | 暂停 / 继续输出 |

另有 PF0（LED1）以 500 ms 翻转作为心跳，`loop_cnt` 持续自增，用于证明主循环全程未被阻塞。

## 硬件连接

| 项目 | 接法 | 说明 |
|---|---|---|
| 调试/供电 | CMSIS-DAP 接 SWD（PA13/PA14） | 调试器选 CMSIS-DAP，Port = SW |
| 呼吸灯 | **PF6（板上 LED7）** | TIM10_CH1，1 kHz PWM，低电平点亮 |
| 心跳灯 | PF0（板上 LED1） | 主循环 500 ms 翻转 |
| 按键 | K1=PE0，K2=PE1，K3=PE2 | 板上已有，按下接地 |
| 捕获跳线（选做） | 杜邦线 **PF6 → PA7** | PA7 = TIM14_CH1 输入捕获 |

> 不接 PF6→PA7 时程序照常运行，仅 `cap_freq_hz` / `cap_duty_permille` 保持 0。

## 关键参数

### 时钟树

HSE 25 MHz → PLLM=25（1 MHz）→ PLLN=336（VCO 336 MHz）→ PLLP=2 → **SYSCLK 168 MHz**
AHB /1 → HCLK 168 MHz；APB1 /4 → 定时器时钟 84 MHz；APB2 /2 → 定时器时钟 168 MHz。

### 定时器

| 定时器 | 用途 | 配置 | 结果 |
|---|---|---|---|
| TIM10_CH1 | PWM 载波（PF6） | PSC=167，ARR=999 | 168 MHz / 168 / 1000 = **1 kHz**，分辨率 0.1 % |
| TIM7 | 应用节拍 | PSC=83，ARR=999 | 84 MHz / 84 / 1000 = **1 kHz**，即 1 ms 中断 |
| TIM14_CH1 | 输入捕获（PA7） | PSC=83，ARR=65535，双沿 | 计数频率 1 MHz，1 count = 1 µs |

**极性为 `TIM_OCPOLARITY_LOW`**：LED 低电平点亮，因此 CCR 代表点亮时间，
示波器测到的高电平占空比 = `1000 − CCR`（常亮 25 % 时高电平为 75 %）。这是本实验最易错的地方。

推导细节见 [`docs/01-周期计算.md`](docs/01-周期计算.md)。

## 目录结构

```
PWM_Breath_Lab/
├── Core/
│   ├── Inc/            main.h（引脚宏）、tim.h、gpio.h、HAL 配置
│   └── Src/            main.c（全部应用逻辑）、tim.c、gpio.c、中断向量、MSP
├── Drivers/
│   ├── STM32F4xx_HAL_Driver/   ST HAL 库（CubeMX 拷贝，未改动）
│   └── CMSIS/                  Cortex-M4 内核头 + STM32F407 器件头
├── MDK-ARM/
│   ├── PWM_Breath_Lab.uvprojx  Keil 工程
│   ├── startup_stm32f407xx.s   启动文件
│   └── DebugConfig/ RTE/       调试器与运行时组件配置
├── docs/
│   ├── 01-周期计算.md          时钟树、PWM/节拍/捕获的定量推导
│   ├── 02-程序职责说明.md      文件分工、函数职责、中断优先级
│   └── 03-演示与验收.md        接线、编译下载、Watch 变量、验收清单
├── PWM_Breath_Lab.ioc          CubeMX 工程
├── build.log                   编译记录
└── flash.log                   烧录记录
```

`Drivers/` 经过裁剪：Keil 工程只引用 `HAL_Driver/Inc`、`CMSIS/Include` 与
`CMSIS/Device/ST/STM32F4xx/Include`（仅 F407 器件头），CMSIS 的 DSP/NN/RTOS/DAP
及另外 23 个型号头文件均已排除，仓库因此从 94 MB 降至 14 MB，且 clone 后仍可直接编译。

## 编译与烧录

**环境**：Keil MDK-ARM（ARMCC V5.06 update 3）+ `Keil.STM32F4xx_DFP` 器件包。

1. 打开 `MDK-ARM/PWM_Breath_Lab.uvprojx`
2. `F7` 编译 —— 实测 **0 Error / 0 Warning**
3. `Options for Target → Debug` 选 **CMSIS-DAP Debugger**，`Settings` 中 Port 选 **SW**
4. `F8` 下载，复位运行

本机编译结果（`build.log`）：

```
Program Size: Code=7178  RO-data=442  RW-data=48  ZI-data=1864
"PWM_Breath_Lab\PWM_Breath_Lab.axf" - 0 Error(s), 0 Warning(s).
```

烧录结果（`flash.log`）：`Erase Done. Programming Done. Verify OK.`

## 实现要点

**1. 单点写 CCR，杜绝状态漂移**
`App_SetDuty()` 是唯一写比较值的入口，同时更新 `duty` 变量与 TIM10 的 CCR1，
保证 Watch 窗口看到的值与硬件寄存器永远一致。

**2. 1 ms 节拍驱动状态机，主循环零阻塞**
TIM7 每 1 ms 中断里推进一次呼吸三角波 / 刷新常亮 / 翻转闪烁相位。
`main()` 的 `while(1)` 只做心跳翻转与 `loop_cnt++`，全程不调用 `HAL_Delay`，
因此按键响应与波形输出互不阻塞 —— `loop_cnt` 的快速增长即为证据。

**3. 边沿触发 + 时间窗，双重防连发**
按键配置为 EXTI **下降沿**触发，按住期间电平持续为低、不产生新边沿，硬件层面天然只触发一次；
再叠加 `App_KeyAccept()` 的 200 ms 时间窗，滤掉按下瞬间的机械抖动。
实测长按 K1 三秒，`mode` 只前进一格。

**4. 双沿捕获，一个通道测两个量**
TIM14 只用一个通道，靠软件翻转 `CC1P` 位在上升沿/下降沿之间切换：
上升沿记下周期算频率，下降沿与上次上升沿之差算高电平时间，再求占空比。
16 位减法天然处理计数器回绕，无需额外判溢出。

## 实测数据

接 PF6→PA7 跳线后，捕获值应与设定值吻合：

| 目标亮度 | CCR | `cap_freq_hz` | `cap_duty_permille`（高电平） |
|---|---|---|---|
| 25 % | 250 | 1000 | 750 |
| 50 % | 500 | 1000 | 500 |
| 75 % | 750 | 1000 | 250 |
| 100 % | 1000 | — | — （恒低，无边沿，测不到周期属正常） |

闪烁 4 Hz / 8 Hz 档周期为 250 ms / 124 ms，超出 16 位计数器 65.5 ms 量程，
此时捕获值无意义；核对请在呼吸或常亮模式下进行。

## 许可与来源

`Drivers/` 下 ST HAL 与 CMSIS 代码版权归 STMicroelectronics / ARM 所有，
分别遵循各自目录内的 `LICENSE.txt`，本项目仅作学习用途引用。
`Core/`、`docs/` 与工程配置为本人实验成果。
