"""Execute the compiled C state-machine tests in Unicorn (no MCU connected).

Build: arm-none-eabi-gcc -mcpu=cortex-m33 -mthumb -mfloat-abi=soft -Os
 -ffreestanding -fno-builtin -nostdlib -Isrc -T tests/flash_test.ld
 tests/flash_rw_test.c src/board/flash/flash_port.c src/components/flash/w25q64.c -o Debug/flash_rw_test.elf
Run: python tests/run_flash_test.py
Requires Unicorn; an isolated Debug/test-deps installation is supported.
"""

import struct
import sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(root / "Debug" / "test-deps"))
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_PC

data = (root / "Debug" / "flash_rw_test.elf").read_bytes()
assert data[:6] == b"\x7fELF\x01\x01", "Expected 32-bit little-endian ELF"
entry, phoff = struct.unpack_from("<II", data, 24)
phsize, phcount = struct.unpack_from("<HH", data, 42)
cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
cpu.mem_map(0x10000, 0x100000)
cpu.mem_map(0x20000000, 0x20000)
cpu.mem_map(0x64000000, 0x1000)  # Mock QSPI port register, including active-low WP control.
for i in range(phcount):
    kind, offset, address, _, size, _, _, _ = struct.unpack_from("<8I", data, phoff + i * phsize)
    if kind == 1 and size:
        cpu.mem_write(address, data[offset:offset + size])
stop = 0x100000
cpu.reg_write(UC_ARM_REG_SP, 0x2001FFF0)
cpu.reg_write(UC_ARM_REG_LR, stop | 1)
cpu.reg_write(UC_ARM_REG_R0, 0xFFFFFFFF)
cpu.emu_start(entry | 1, stop, count=2000000000)
assert cpu.reg_read(UC_ARM_REG_PC) == stop, "Test did not return before the instruction limit"
result = cpu.reg_read(UC_ARM_REG_R0)
if result != 0:
    raise SystemExit(f"FAIL: flash_rw_test.c line {result}")
print("PASS: real ARM full erase/program/verify flow with mock flash: page splitting, QE preservation, protection refusal, failed unlock, blank mismatch and timeout.")
