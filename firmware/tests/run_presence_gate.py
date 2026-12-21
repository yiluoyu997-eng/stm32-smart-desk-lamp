"""Execute the real ARM presence-gate test harness in a Cortex-M emulator.

Requires the optional Python packages unicorn and pyelftools, plus Arm Compiler 6.
Pass the linked test ELF as the only argument.
"""
from __future__ import annotations

import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_MCLASS, UC_MODE_THUMB
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_SP


def main() -> int:
    with Path(sys.argv[1]).open("rb") as source:
        elf = ELFFile(source)
        machine = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
        machine.mem_map(0x10000, 0x30000)
        machine.mem_map(0x20000000, 0x10000)
        for segment in elf.iter_segments():
            if segment["p_type"] == "PT_LOAD" and segment["p_filesz"]:
                machine.mem_write(int(segment["p_vaddr"]), segment.data())
        symbol = elf.get_section_by_name(".symtab").get_symbol_by_name("presence_gate_test")[0]
        entry = int(symbol["st_value"])
        machine.reg_write(UC_ARM_REG_SP, 0x20010000)
        machine.reg_write(UC_ARM_REG_LR, 0x30001)
        machine.emu_start(entry | 1, 0x30000, count=1000000)
        result = machine.reg_read(UC_ARM_REG_R0)
        if result:
            print(f"FAIL: presence scenario {result}")
            return 1
        print("PASS: real ARM presence-gate scenarios")
        return 0


if __name__ == "__main__":
    raise SystemExit(main())
