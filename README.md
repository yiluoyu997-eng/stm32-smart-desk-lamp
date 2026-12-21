# 基于 STM32 的自适应智能台灯

一体式桌面台灯毕业设计与硬件实践项目。STM32 负责人员检测、照度采集、冷暖双路调光和本地交互，后续扩展手机通信与离线语音。

**整理日期：2026-12-21。当前处于开发板功能实验已开展、自制 PCB 首板排障阶段，整机尚未验收。** 本次整理只复核文件、运行离线测试与编译，没有新增实板测试。最新归档硬件调试记录为 2026-12-02。

## 从这里接手

- [项目交接文档](docs/handoff.md)：现状、文件入口、运行方法、阻塞问题与接手顺序。
- [完成情况与证据](docs/status.md)：区分模拟、本次复验、历史实测、用户报告和设计文件核查。
- [硬件版本与引脚差异](docs/version-map.md)：NUCLEO-F411RE、PCB2_54、PCB2_55 和历史 F103 的对应关系。
- [未解决问题](docs/issues.md)：硬件排障、实验固件偏差与模拟器缺陷。
- [本次复核报告](docs/verification-2026-12-21.md)：测试、构建、哈希和归档检查结果。
- [仓库目录与资料范围](docs/repository-map.md)：完整技术资料入口及未上传材料的原因。

## 已有成果

| 部分 | 已有成果 | 当前边界 |
| --- | --- | --- |
| 需求与模型 | 自动/手动、渐变、无人延时、故障降级、闹钟模型与离线界面 | 软件参数尚未完成实物标定；已发现闹钟边界缺陷 |
| Python 模拟 | 完整源码、综合时间线、现有 23 项回归测试 | 现有测试通过不代表全部需求或真实硬件通过 |
| NUCLEO-F411RE | 实验固件与 Keil 工程；下载、BH1750、LD2410、双色灯基础联动记录 | 快速测试程序尚未统一到产品状态机，正式 120 秒无人延时被实验分支绕过 |
| 本地交互 | OLED、旋钮、提示音、温湿度与时间显示、外部供电运行的用户记录 | 精度、RTC 断电保时与长期稳定性尚待验收 |
| PCB2_55 | 原生嘉立创EDA工程、原理图、BOM/CPL/Gerber、网表、核查报告及装配局部照片 | 文件一致不代表实板通过；SDA 持续低、冷启动与时钟问题未闭环 |
| PCB2_55 诊断 | HSI 自检、OLED/I²C 与 RAM 扫描源码，历史 JSON 结果 | 独立诊断工程；不能替代台灯产品固件 |

项目经历应按实际参与程度描述；AI 辅助生成、审核或调试不自动等于独立完成全部设计与固件。

## 目标系统

```mermaid
flowchart LR
    Radar[人员存在检测] --> MCU[STM32 统一决策]
    Lux[桌面照度采集] --> MCU
    Local[旋钮 按键] --> MCU
    Link[手机通信 离线语音 待实现] --> MCU
    MCU --> PWM[冷暖双路 PWM]
    PWM --> LED[12V 双色灯带]
    MCU --> Display[OLED 状态显示]
    RTC[RTC 温湿度] --> MCU
```

保留一体式台灯形态，优先完成稳定裸机功能与自制板排障。无线分体旋钮、视觉 AI、云端对话和 FreeRTOS 不作为当前已经完成的功能。

## 快速运行模拟器

使用 Python 3.10 或更新版本，无需第三方 Python 包：

```powershell
git clone https://github.com/yiluoyu997-eng/stm32-smart-desk-lamp.git
cd stm32-smart-desk-lamp/simulator
python -m unittest discover -s tests -v
python run_demo.py
```

Windows 可双击 `simulator/open_ui.cmd` 打开离线图形界面；测试和演示分别使用 `run_tests.cmd`、`run_demo.cmd`。界面是逻辑演示，不代表实板效果。

## 固件与硬件

- [NUCLEO 固件说明](firmware/README.md)：构建、依赖版本和已知实验参数。
- [自制 PCB 诊断说明](firmware/pcb2_55/README.md)：源码用途、构建方式与脚本执行效果。
- [PCB2_55 当前归档入口](hardware/pcb2_55/README.md)：原版完整交付与单独的丝印修订副本。
- [历史硬件说明](hardware/history/README.md)：F103 草稿、PCB2_54 与早期检查报告。

**NUCLEO 与 PCB2_55 的 PWM、雷达串口和编码器引脚不同。识别板型后，必须按引脚号、引脚名和网络核对，不能直接互刷固件或照搬接线。**

## 资料与许可

仓库收录台灯相关源码、设计原件、选定制造数据、技术文档和调试证据。个人简历、学校签字文书、网络配置备份、其他项目、完整 Flash/RAM 备份和第三方完整参考工程保留在本地，不放入公开仓库。

原创代码与文档沿用 [MIT License](LICENSE)。ST 模板保留其 [许可](firmware/STM32F411RE/LICENSE-ST.md)；器件库、第三方资料及其商标由各自权利人持有，不因归档而自动改为 MIT。硬件资料是过程归档，现有故障与未验收项见交接文档。
