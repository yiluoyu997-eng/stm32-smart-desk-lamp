# 仓库目录与归档范围

2026-12-21 整理。沿用既有 `yiluoyu997-eng/stm32-smart-desk-lamp` 仓库，没有把混合工作目录整体公开。原文件保留在本地，仓库中的选定副本可追溯到来源清单。

```text
README.md                         项目总入口
simulator/                        Python 模型 测试 离线界面
firmware/Core/                    不依赖 HAL 的 C 控制核心与 gate
firmware/STM32F411RE/              NUCLEO 实验工程
firmware/config/                  NUCLEO 引脚合同
firmware/tests/                   文件合同 PWM 检查及未运行的 ARM harness
firmware/tools/                   安装 编译 串口检查工具
firmware/pcb2_55/diagnostics/      自制板独立诊断 C 源码 链接脚本 历史工具
hardware/pcb2_55/                 原版工程 制造交付 丝印修订 所供 BOM
hardware/nucleo-f411re/            模块化开发板历史接线图
hardware/history/                 F103 草稿 PCB2_54 早期 PCB2 检查
docs/handoff.md                   完整交接
docs/status.md                    分项完成与证据类型
docs/version-map.md               板型 固件 引脚差异
docs/issues.md                    当前问题及关闭标准
docs/verification-2026-12-21.md    本次复核及边界
docs/history/                     历史需求 设计 排期与测试材料
data/templates/                   空白数据采集 CSV
evidence/pcb2_55-2026-12/          历史调试 JSON 与装配局部照片
evidence/archive-sources-2026-12-21.json   来源及原始/公开副本哈希
```

## 文件完整性

- [来源清单](../evidence/archive-sources-2026-12-21.json)逐项记录原始 SHA-256、公开副本 SHA-256、字节数和必要变换。原始本地绝对路径仅用匿名来源类别表示。
- 对 JSON 中独立的绝对本地路径值做省略，不改变测试读数、时间、通过与失败字段；这类文件的公开哈希与原始哈希分别记录。
- 原版 PCB2_54/55 的工程与制造文件保留原始字节及原始 `SHA256.txt`，以便逐项复核。工程中的作者/器件库元数据及调试记录中的设备标识是来源信息，不作为账号凭据。
- `.gitattributes` 对归档来源副本禁用换行转换，避免 Git 克隆或导出时改变已记录哈希。
- `evidence/verification-2026-12-21/` 保存本次离线测试、构建和复现输出。构建生成的 AXF/HEX、编译缓存与第三方依赖不提交。

## 本地保留但不公开

| 类别 | 本地保留理由 |
| --- | --- |
| 简历、头像、求职聊天与渲染图片 | 个人资料，不是台灯工程源文件 |
| 带学号/签名的任务书、开题报告及课程文书 | 学校与个人文档；公开仓库用技术交接替代 |
| 测试工作簿 `.xlsm` 及中间导出 | 历史演示/模板，含 VBA 与外部链接，尚非正式实测；公开保留原 CSV 字段模板 |
| CH32V003、BMCU、小车和其他课程项目 | 独立项目，不混入台灯成果 |
| Wi-Fi、服务/账户配置备份与缓存 | 本机配置，不上传公开仓库 |
| 第三方参考工程与论文全文 | 授权范围需分别确认，只记录来源和用途 |
| Flash/RAM 完整备份、依赖目录、临时截图与重复整包 | 本地恢复或工作数据，避免重复和不必要的公开内容 |

因此，“整理整个项目”指台灯工程与可公开技术证据的完整归档，不是把电脑上的混合资料全部上传。

## 历史文档的阅读规则

`docs/history/` 与 `hardware/history/` 保留当时内容，可能写着旧 MCU、待采购或禁止进入 PCB 等历史状态。它们说明当时决策，不覆盖现在的 [状态表](status.md)。历史文档中的本地路径与相对引用可能已失效，当前导航以本文件和主交接为准。
