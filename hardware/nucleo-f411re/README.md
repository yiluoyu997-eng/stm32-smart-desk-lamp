# NUCLEO F411RE 模块化实验

`archived-wiring/` 保留早期接线图与网络核对，不覆盖后来实际模块变更。当前实验引脚以 `firmware/config/nucleo_f411re_pins.h`、工程源文件与 [接线记录](../../docs/wiring-v1.md) 共同核对。

`system-diagrams-2026-09-19/` 另保留五页历史系统图的原生页面、网表与 SVG/PNG 预览，设计依据归入 `docs/history/specs/`；它们仍是当时的实验设计，不作当前 PCB2_55 接线依据。

已有实测及用户报告见 [到货验收](../../docs/arrival-checklist.md) 和 [调试记录](../../docs/开题与调试问题记录.md)。外置 LR7843 模块的控制侧/功率侧关系要看实际模块；光耦存在不表示整机电源完全隔离。

NUCLEO 的 PA8/PB6 PWM、PA9/PA10 雷达与 PA6/PA7 编码器配置不能直接替换 PCB2_55 的 PC8/PC9、PA2/PA3 和 PA0/PA1。
