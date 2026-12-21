# NUCLEO F411RE 实验固件

此目录保存模块化 NUCLEO-F411RE 的实验代码、Keil 工程、独立 C 控制核心及测试合同。**它不是 PCB2_55 的成品固件，也没有完成全部产品行为验收。** 自制板诊断见 [pcb2_55](pcb2_55/README.md)。

## V1 范围与实际进展

- 主控：NUCLEO-F411RE；裸机协作式调度。
- BH1750、LD2410C、双路 PWM 的基础实测记录已经存在，见 [验收记录](../docs/arrival-checklist.md)。
- EC11、OLED、SHT30、DS3231、提示音与外部供电有阶段性用户记录，客观验收仍需补齐。
- 蓝牙：暂缓，保留接口设计目标，最终模块与电气条件待核。
- 语音：暂缓，保留后续接入目标，不能视为已有实测。

`Core/` 不依赖 HAL，可单独编译；`config/nucleo_f411re_pins.h` 是 NUCLEO 引脚合同。工程入口为 `STM32F411RE/MDK-ARM/Project.uvprojx`。

## 当前代码的重要限制

- `LampInputs` 尚未更新为有效采样，`LampController_Update` 的返回输出未用于驱动 PWM；实际运行的是另一套 `AutoLight_Update` 实验路径。
- 快速测试将 `PRESENCE_STANDBY` 改成 OFF，绕过正式的 120 秒无人延时。编译通过不表示完整状态机已经落地。
- 当前 `main.c` 配置的 PWM 是 **1kHz**。旧说明中的 20kHz 是历史计划；正式频率、波形和灯带表现需实测确认。
- `main.c` 集中许多诊断与业务逻辑，后续需要分层，统一采样、命令、控制核心和输出。

## 构建与依赖

Windows 本机需要 Keil/Arm Compiler 6；现有脚本按 `%LOCALAPPDATA%\Keil_v5` 查找工具。在仓库根目录执行：

```powershell
.\firmware\tools\setup_stm32cube.ps1
.\firmware\tools\build_core_armclang.ps1
.\firmware\tools\build_keil.ps1
```

安装脚本使用 ST 官方 STM32CubeF4 和 Keil 设备包。**脚本目前没有固定 Cube 的分支版本**；若要复现本轮构建，安装后按以下快照固定主仓库并初始化其记录的子模块：

```powershell
git -C .tools/STM32CubeF4 fetch --depth 1 origin 60c8abe0ae88a23bbd1c925358330031e36dd20f
git -C .tools/STM32CubeF4 checkout 60c8abe0ae88a23bbd1c925358330031e36dd20f
git -C .tools/STM32CubeF4 submodule update --init --depth 1 Drivers/CMSIS/Device/ST/STM32F4xx Drivers/STM32F4xx_HAL_Driver Drivers/BSP/STM32F4xx-Nucleo
```

| 依赖 | 本机复核快照 |
| --- | --- |
| STM32CubeF4 | `60c8abe0ae88a23bbd1c925358330031e36dd20f` |
| CMSIS Device STM32F4 | `9192c7b9df75a142f2027ab266601fe061fc00b3` |
| STM32F4 HAL Driver | `1f6451c3e07728b4c830744de380e56bf5bc0026` |
| STM32F4xx Nucleo BSP | `84b99c762908ef56f711acf970ab13d4ec278df6` |
| Keil 设备包 | `STM32F4xx_DFP 3.1.1` |
| 工具链 | `Arm Compiler 6.24`，`MDK-ARM Lite 5.43` |

生成物位于 `STM32F411RE/build/` 与 `firmware/build/`，不提交。ST 模板的许可和来源说明保留在工程目录。

## NUCLEO 接口

| 功能 | 外设/引脚 | 说明 |
| --- | --- | --- |
| 日志 | USART2 PA2/PA3 | 115200 8N1，经 ST-LINK VCP；语音接入需另核冲突 |
| LD2410C | USART1 PA9/PA10 | 既有实验为 256000 baud，TX/RX 按 MCU 参照 |
| I²C | I2C1 PB8/PB9 | 实际模块地址、上拉、针序需核 |
| 暖光/冷光 PWM | PA8/PB6 | 当前实验 1kHz，输出接模块控制侧 |
| EC11 | PA6/PA7/PB0 | A/B/SW |
| RTC 中断/蜂鸣器 | PB1/PC0 | 具体模块及电平按实际接线复核 |

PCB2_55 的暖/冷输出是 PC9/PC8，雷达 PA2/PA3，编码器 PA0/PA1；不可直接互用。

## 测试与证据

```powershell
python -m unittest discover -s firmware/tests -p "test_*.py" -v
.\firmware\tests\verify_pwm_bringup.ps1
```

这些是文件/静态合同，不是实板测试。`run_presence_gate.py` 依赖 Unicorn、pyelftools 与 ARM ELF，本轮未运行。`verify_bringup.ps1` 等串口工具会访问真实设备，不能当成普通离线检查。结果与缺陷见 [本轮报告](../docs/verification-2026-12-21.md)。
