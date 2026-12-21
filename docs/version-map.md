# 硬件版本与固件对应

核对日期：2026-12-21。以下接口来自归档工程及引脚核查文件，不替代对实际板卡的通断与针序确认。

## 三条路线分开使用

| 平台 | 资料入口 | 用途与限制 |
| --- | --- | --- |
| NUCLEO-F411RE | `firmware/STM32F411RE/`、[接线记录](wiring-v1.md) | 已开展模块化功能实验；用外置 LR7843 板驱动灯带 |
| PCB2_54 / STM32F411RET6 | `hardware/history/pcb2_54/` | 历史自制板设计，Type-C 只供电，下载走 H1 SWD |
| PCB2_55 / STM32F411RET6 | `hardware/pcb2_55/`、`firmware/pcb2_55/` | 当前首板排障对象，USB 数据/DFU 为设计能力，实际枚举与启动尚未验收 |
| F103 V0.1/V0.2 等 | `hardware/history/lamp-v0.1/`、`lamp-v0.2/`、`docs/history/` | 历史草稿，不作当前接线、采购或生产依据 |

## 关键引脚差异

| 功能 | NUCLEO 实验配置 | PCB2_54 设计 | PCB2_55 设计 |
| --- | --- | --- | --- |
| 暖/冷 PWM | PA8 / PB6 | PC9 / PC8 | PC9 / PC8；冷=PC8、暖=PC9，OLED/I²C 诊断源码将两者设为低 |
| I²C SCL/SDA | PB8 / PB9 | PB8 / PB9 | PB8(61) / PB9(62) |
| 雷达 UART，MCU TX/RX | PA9 / PA10，USART1 | H9 PA9 / PA10 | H9.1 PA2 / H9.2 PA3，USART2 |
| 编码器 A/B/按键 | PA6 / PA7 / PB0 | PA6 / PA7 / PB0 | H7 PA0 / PA1 / PB0 |
| 本地调试日志 | USART2 PA2/PA3，经 ST-LINK VCP | 不可直接套用 NUCLEO | PA2/PA3 已分配雷达；需另行设计日志通道 |
| USB Type-C | NUCLEO 使用板载 ST-LINK USB | 仅供电 | PA11 D− / PA12 D+ 有设计连接，实测待完成 |

PA8/PB6 与 PC8/PC9 的功能来源不同；相同 F411 型号不表示工程可不改引脚直接使用。

## PCB2_55 接线入口

| 接口或引脚 | 归档设计中的对应 |
| --- | --- |
| H1 SWD，1～5 | 3V3 参考、SWDIO、SWCLK、GND、NRST |
| MCU 调试脚 | PA13(46) SWDIO、PA14(49) SWCLK |
| I²C 接口 H2/H3/H5/H6，1～4 | 3V3、GND、SCL、SDA；具体模块按线束与图纸确认 |
| H11 灯带，1～3 | 公共正、冷白负、暖白负 |
| H12，1～2 | +12V、GND |
| H13，1～2 / 2～3 | 12V 降压供电 / USB 供电；只装一只跳帽，断电换档 |
| BOOT0 | MCU 60 脚；实际脚到电阻、按键和复位时电压尚未验证 |
| VCAP_1 | MCU 30 脚，专用电容；不能当作普通 3V3 电源引出 |

详细逐脚证据以 [Pin-audit.csv](../hardware/pcb2_55/release-2026-11-27/Pin-audit.csv) 和 [原理图网表](../hardware/pcb2_55/release-2026-11-27/Schematic-Netlist-R55.json) 为准。表格没有列出的端子不凭外观推断。

## 发布版本

- `hardware/pcb2_55/release-2026-11-27/` 是原版完整交付；保留原始 `SHA256.txt`，本次逐项复核。
- `hardware/pcb2_55/revisions/2026-12-02-silkscreen/` 是单独的丝印修改副本；Gerber 只有顶层丝印文件不同。未找到该副本重新打开、DRC 或实板验收记录，不替代原版验收。
- 原始发布交接说明中的 DFU、时钟和首上电步骤是当时的设计指导。接手时先看 [当前问题](issues.md)，不能越过 SDA、冷启动和所装振荡器问题。
