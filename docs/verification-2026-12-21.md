# 2026 年 12 月 21 日归档复核报告

本轮范围：复核现有文件、离线运行测试、全量重编译及整理交接。**未连接串口或 SWD 目标、未上电、未烧录、未执行硬件诊断 Python 工具。** 最新归档实板结果仍为 2026-12-02。

## 本次运行结果

| 检查 | 结果 | 能说明什么 |
| --- | --- | --- |
| Python 模拟回归 | 23 项通过 | 现有测试覆盖的确定性逻辑；不表示无已知缺陷 |
| 模拟综合演示 | 正常退出 | 时间线脚本可运行 |
| 固件文件合同 | 5 项通过 | 文件、引脚定义、工程配置等静态合同 |
| PWM 静态合同 | 7 项通过 | 源码配置及构建日志解析检查，不是 PWM 仪器测量 |
| 离线界面静态检查 | 通过 | 标记存在、脚本语法及无远程资源；未做浏览器交互验收 |
| C 控制核心 | Arm Compiler 6.24 编译通过 | 独立控制源码可生成 Cortex-M4 对象 |
| NUCLEO Keil 工程 | **全量重编译 0 错误、0 警告** | 实验工程可构建，非实物功能验收 |
| PCB2_55 三个诊断程序 | 各自编译、链接通过 | selftest、oled_diag、ram_i2c_scan 的源码/链接脚本可构建 |
| 已知闹钟缺陷 | 两处均成功复现 | 这是确认问题仍存在，不是功能测试通过 |
| PCB2_55 原始发布哈希 | 15 项全部一致 | 归档与原版发布清单相符 |
| PCB2_54 原始发布哈希 | 12 项全部一致 | 历史版与其清单相符 |
| 来源清单 | 159 件公开副本逐项匹配 | 复制资料来源与公开内容一致；必要路径省略单独记录 |

NUCLEO 全量构建的程序统计：Code 19192、RO-data 1684、RW-data 20、ZI-data 1740 字节。采用工程自身选项；额外启用 `-Wall -Wextra -Werror` 不是本工程的验收配置，未使用的 `BH1750_Report` 在该更严格配置下仍可能报告问题。

机器可读摘要：[summary.json](../evidence/verification-2026-12-21/summary.json)。完整输出在 [复核证据目录](../evidence/verification-2026-12-21/)。编译产物仅保留本地，不提交到仓库。

发布前另检查了 92 个当前文档相对链接，未发现失效项；11 个 ZIP 格式工程/制造/BOM 容器通过完整性检查。159 件复制资料的 Git 暂存对象逐项匹配公开副本哈希，避免跨平台换行转换破坏校验。当前文本格式检查通过；在检查范围内未发现常见 GitHub/OpenAI 密钥或私钥格式。记录见 [归档检查快照](../evidence/verification-2026-12-21/public-archive-check.json)，这不是对所有可能秘密的绝对保证，也不是硬件验收。

## 可复现命令

在仓库根目录，Python 模拟先进入 `simulator`：

```powershell
cd simulator
python -m unittest discover -s tests -v
python run_demo.py
cd ..
python -m unittest discover -s firmware/tests -p "test_*.py" -v
.\firmware\tests\verify_pwm_bringup.ps1
node simulator/tests/verify_ui.mjs
.\firmware\tools\build_core_armclang.ps1
.\firmware\tools\build_keil.ps1
```

本次全量重编译还通过 Keil 命令行 `-r Project.uvprojx -j0 -o handover-rebuild.log` 完成，日志包含重新编译 `main.c` 和各依赖源文件。设备包/工具链/源码快照见 [固件说明](../firmware/README.md)。脚本仍存在本机路径及移动分支依赖问题，尚未在另一台电脑验证。

三个 PCB 诊断源码使用 `armclang --target=arm-arm-none-eabi -mcpu=cortex-m4 -mthumb -std=c11 -Oz -ffreestanding -fno-builtin -c` 编译，并以 `armlink --entry=Reset_Handler --scatter=<同名.sct> <同名.o>` 分别链接。本次构建不执行下载。

## 两处缺陷的复现

在 `simulator` 目录把下方脚本通过标准输入交给 Python，可运行而不改业务文件：

```powershell
Get-Content ../evidence/verification-2026-12-21/known-defects-repro.py -Raw | python -B -
```

输出为：

```text
alarm_start_zero: 10.0 expected=60
manual_restore: manual 10.0 expected=40
```

脚本中的断言用于确认归档时的缺陷仍可复现，退出 0 不表示功能正确。问题来源分别是 `simulator/lamp_sim/controller.py` 将合法起点 0 当成空值，以及闹钟没有保存原手动亮度。详见 [SIM-001/002](issues.md)。

## 没有验证的部分

- ARM Unicorn/pyelftools harness：当前运行环境缺相应依赖/已构建 ELF，本次未运行，不计入通过数量。
- 浏览器全部交互、真实串口、下载、复位、冷启动与任何实物功能：本次未执行。
- 总照度反馈稳定性、正式 120 秒实机逻辑、灯带波形/电流/温升、RTC 保时、无线通信和长期运行：仍待实现或验收。
- 原生 EDA 工程本次作归档/压缩完整性及既有报告核查，没有以客户端重新打开后重跑所有 DRC/ERC，更没有证明装配后的电气性能。

测试、归档和交接完成的结论仅限本文件定义的范围。
