# 智能门锁（STM32F103C8T6）

## 当前进度

已完成：

- 矩阵按键密码开锁
- 0.96 寸 SSD1306 OLED 状态显示
- 舵机开锁、蜂鸣器提示
- RC522 RFID 刷卡开锁

当前密码：

- `456789`
- 输入 6 位数字后按 `#` 确认
- 按 `*` 清空输入
- 密码正确：OLED 显示 `UNLOCKED`，舵机转 90°，蜂鸣器响 200ms，2 秒后回 0°
- 开锁前蜂鸣器静默，开锁后只响一次

RFID：

- 上电后第一张刷到的卡会自动绑定为授权卡，OLED 显示 `CARD BOUND` 并开锁
- 同一张卡再次刷卡显示 `ACCESS OK` 并开锁
- 其他卡显示 `DENIED`，不开锁
- 授权卡号目前保存在 RAM，掉电后重新上电会重新绑定第一张卡

## 硬件引脚（根据 PCB 原理图）

| 功能 | 引脚 |
| --- | --- |
| 舵机信号 | PA0 / TIM2_CH1 |
| 蜂鸣器 | PA11，高电平触发 |
| OLED SCL | PB8（软件 I2C） |
| OLED SDA | PB9（软件 I2C） |
| 矩阵按键第 8 脚 R1 | PB11（已弃用） |
| 矩阵按键第 7 脚 R2 | PB10 |
| 矩阵按键第 6 脚 R3 | PB1 |
| 矩阵按键第 5 脚 R4 | PB0 |
| 矩阵按键第 4 脚 C1 | PA7 |
| 矩阵按键第 3 脚 C2 | PA6 |
| 矩阵按键第 2 脚 C3 | PA5 |
| 矩阵按键第 1 脚 C4 | PA4 |
| RC522 SDA/CS | PB15 |
| RC522 SCK | PB14 |
| RC522 MOSI | PB12 |
| RC522 MISO | PB13 |
| RC522 RST | PA8 |

由于 R1/PB11 已弃用，顶行 `1 2 3 A` 不可用，当前可用按键为：

```text
4 5 6 B
7 8 9 C
* 0 # D
```

## 代码结构

- `Core/Src/keypad.c`：4×4 矩阵按键扫描
- `Core/Src/password.c`：密码输入与校验
- `Core/Src/buzzer.c`：蜂鸣器驱动
- `Core/Src/door_lock.c`：开锁动作（舵机 + 蜂鸣器）
- `Core/Src/servo.c`：舵机 PWM 驱动
- `Core/Src/oled.c`：0.96 寸 SSD1306 驱动（示例代码移植，软件 I2C）
- `Core/Inc/oledfont.h`：6×8 / 8×16 ASCII 字库
- `Core/Src/ui.c`：OLED 界面（开机、密码、错误、开锁、RFID）
- `Core/Src/rc522.c`：RC522 软件 SPI 驱动与卡片 UID 读取
- `Core/Src/main.c`：初始化与主循环

## VSCode 编译与烧录

1. VSCode 打开 `D:\STM32_workspace\freertos\Course`
2. `Ctrl+Shift+B` 编译
3. `Ctrl+Shift+P` → `Tasks: Run Task` → `STM32: Flash` 烧录

如果 ST-Link 连不上，使用 `STM32: Flash (Connect under reset)`。

## 后续计划

- 双 6 位密码 + 虚位密码
- AS608 指纹管理
- HC-08 蓝牙开锁
- RTC 时钟与文件系统存储
- RFID 卡号持久化保存
