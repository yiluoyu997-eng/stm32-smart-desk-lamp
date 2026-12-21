# PCB2 55 工程与制造资料

这是 STM32F411RET6 自制台灯控制板的过程归档。**当前首板仍在排障，不能将制造文件检查通过解释为整板功能验收通过。**

## 原版完整发布

目录 `release-2026-11-27/` 保留原始字节，工程和制造文件不能与其他版本混用。

- [原生工程](release-2026-11-27/KT-DeskLamp-PCB2_55.epro2)：在嘉立创EDA中打开，选择 `DeskLamp_R55_DFU` / `PCB2_55` / `SCH55_DFU`。
- [原理图 PDF](release-2026-11-27/PCB2_55-Schematic.pdf)、[网表](release-2026-11-27/Schematic-Netlist-R55.json)、[引脚核对](release-2026-11-27/Pin-audit.csv)。
- [Gerber](release-2026-11-27/PCB2_55-Gerber.zip)、[BOM](release-2026-11-27/PCB2_55-BOM.csv)、[CPL](release-2026-11-27/PCB2_55-CPL.csv)。
- [DRC](release-2026-11-27/PCB2_55-DRC.json)、[ERC](release-2026-11-27/Schematic-ERC.json)、[原始校验清单](release-2026-11-27/SHA256.txt)。
- [原始发布交接](release-2026-11-27/PCB2_55-Handoff.md)：描述当时设计与首板计划，必须结合后来的失败记录阅读。

原始清单 15 项文件的 SHA-256 在本次归档复核一致；另有 11 月 28 日用户实际 BOM 的公开技术副本放在 `supplied-bom/`。名义降压值、几何回流估计、DRC 和 ERC 不能代替带载测量、示波器及实板验收。

## 丝印修订副本

`revisions/2026-12-02-silkscreen/` 单独保留 SilkFix 原生工程和 Gerber。与原版比较时，Gerber 只有顶层丝印 `.GTO` 不同，修订依据是 OLED/SHT30/RTC 标签位置调整。没有找到该副本重新导入、DRC 或实板测试的完整闭环，不能直接升级为已验收的新电气版本。

## 首板当前状态

有装配局部照片、SWD 身份读取和 HSI 诊断程序执行证据。最新记录是 2026-12-02：外设断开后 SDA 仍低；调试器启动程序可运行，但 OLED 传输不通过，冷启动、实际振荡器与 HSE 未确认。

接手入口：[硬件版本](../../docs/version-map.md)、[当前问题](../../docs/issues.md)、[诊断固件](../../firmware/pcb2_55/README.md)、[JSON 结果目录](../../evidence/pcb2_55-2026-12/)。本次没有新增打板、焊接、上电或功能实测。
