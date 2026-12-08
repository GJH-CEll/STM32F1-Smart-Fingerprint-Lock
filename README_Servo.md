# 舵机 0°/90° 往复转动

## 接线

| 舵机线 | 接到 |
| --- | --- |
| 信号线（橙/黄） | PA0（TIM2_CH1） |
| 电源正（红） | 5V（建议外部 5V 电源） |
| 地（棕/黑） | GND（必须与 STM32 共地） |

> 舵机不要直接从 ST-Link 的 3.3V 取电；SG90 堵转电流较大，建议使用独立 5V 电源。

## 实现

- TIM2_CH1 输出 50Hz PWM（20ms 周期）
- 0.5ms 脉宽 = 0°，1.5ms 脉宽 = 90°
- 主循环中：0° 保持 2 秒 -> 90° 保持 2 秒 -> 循环
- 定时器计数频率 1MHz，因此比较值就是脉宽微秒数

## 在 VSCode 中编译

1. 用 VSCode 打开文件夹 `D:\STM32_workspace\freertos\Course`
2. 按 `Ctrl+Shift+B`，或运行任务 `STM32: Build`
3. 生成文件：`build/Debug/Course.elf`

## 在 VSCode 中烧录

1. 连接 ST-Link（SWDIO、SWCLK、GND、3.3V）
2. `Ctrl+Shift+P` -> `Tasks: Run Task` -> `STM32: Flash`
3. 该任务会先自动编译，再用 STM32CubeProgrammer 烧录并复位

也可以在 `Run and Debug` 中选择 `STM32 Debug (OpenOCD)` 进行在线调试。

## 注意

- 工程原本使用 `No Debug`，会关闭 SWD；现已改为保留 SWD，否则烧录一次后 ST-Link 可能连不上。
- TIM2 是手动加入工程的。若以后用 STM32CubeMX 重新生成代码，需要在 CubeMX 中重新配置：
  - `SYS -> Debug: Serial Wire`
  - `TIM2 -> Channel1: PWM Generation CH1`
  - `PA0 -> TIM2_CH1`
  - 时钟仍为 HSI 8MHz，TIM2 预分频 8-1，周期 20000-1
- 如果修改了系统时钟，需要同步修改 `Core/Src/servo.c` 中的 `SERVO_TIM_PRESCALER`。
- 若使用 CubeMX 重新生成，`stm32f1xx_hal_conf.h` 中的 `HAL_TIM_MODULE_ENABLED` 以及 CMake 中的 HAL TIM 源文件也要恢复。
