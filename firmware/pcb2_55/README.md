# PCB2 55 独立诊断源码

这些最小程序用于 STM32F411RET6 自制 PCB2_55 的首板排障。它们不包含完整台灯业务，也不是 NUCLEO 工程。源码与历史工具按原样归档，本轮不访问设备。

## 三个诊断程序

| 文件 | 内容 |
| --- | --- |
| `diagnostics/selftest.c`、`selftest.sct` | HSI 运行、芯片身份、心跳与 HSE 就绪观察 |
| `diagnostics/oled_diag.c`、`oled_diag.sct` | HSI16、PB8/PB9 I²C/OLED；PC8/PC9 保持低；状态在 RAM 0x20000000 |
| `diagnostics/ram_i2c_scan.c`、`ram_i2c_scan.sct` | RAM 地址扫描与诊断，Flash 程序与 RAM 程序地址不能混用 |

用 Arm Compiler 6 可以先做纯语法检查，不连接硬件：

```powershell
$compiler = Join-Path $env:LOCALAPPDATA 'Keil_v5/ARM/ARMCLANG/bin/armclang.exe'
& $compiler --target=arm-arm-none-eabi -mcpu=cortex-m4 -mthumb -std=c11 -fsyntax-only firmware/pcb2_55/diagnostics/selftest.c
& $compiler --target=arm-arm-none-eabi -mcpu=cortex-m4 -mthumb -std=c11 -fsyntax-only firmware/pcb2_55/diagnostics/oled_diag.c
& $compiler --target=arm-arm-none-eabi -mcpu=cortex-m4 -mthumb -std=c11 -fsyntax-only firmware/pcb2_55/diagnostics/ram_i2c_scan.c
```

链接脚本按相应对象名引用 RESET 向量。二进制和完整 Flash/RAM 备份保留本地，不作为公开源码交付；重建或使用前必须核对地址、目标板与向量，并由操作者明确选择是否写入。

## 历史 Python 工具的执行效果

这些工具还含本机路径、探针 ID、目标 UID、既有诊断镜像文件及 pyOCD 依赖，**不是可直接批量运行的跨电脑工具集**。先审查和配置，不要导入后自动执行，也不要为了归档验证而运行它们。

| 工具组 | 效果 |
| --- | --- |
| `review_design.py` | 离线文件/BOM/网表比较；旧绝对路径需改成实际归档路径 |
| `probe_link_readonly.py`、`identify_external_target.py`、`check_nucleo_probe.py` | 访问真实 SWD 探针/目标；不属于离线测试 |
| `inspect_boot_state.py`、`inspect_raw_core.py` | 访问真实目标的启动/核心状态；运行前逐行确认连接选项 |
| `run_selftest.py`、`flash_oled_diag.py` | 会备份/编程 Flash、复位或启动目标；本次未运行 |
| `launch_oled_diagnostic.py`、`retry_oled_live.py`、`recover_debug_execution.py` | 暂停/复位或改核心寄存器后启动程序；调试器启动不证明冷启动 |
| `run_ram_i2c_scan.py`、`clear_i2c_bus.py`、`diagnose_i2c_inputs.py` | 会改 RAM、GPIO/I²C 或核心执行状态；不是只读检查 |
| `prepare_ram_scan.py` | 生成/准备 RAM 扫描源码，需先核对输出覆盖范围 |

具体事实以 [JSON 结果](../../evidence/pcb2_55-2026-12/) 和 [当前问题](../../docs/issues.md) 为准。最新裸板 SDA 仍低、冷启动未证实；不能重复运行扫描并把失败解释为传感器不存在。
