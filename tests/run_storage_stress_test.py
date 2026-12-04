import struct
import sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(root / "Debug" / "test-deps"))
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_PC

data = (root / "Debug" / "storage_stress_test.elf").read_bytes()
assert data[:6] == b"\x7fELF\x01\x01", "Expected 32-bit little-endian ELF"
entry, phoff = struct.unpack_from("<II", data, 24)
phsize, phcount = struct.unpack_from("<HH", data, 42)
for mode in range(1):
    cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
    cpu.mem_map(0x10000, 0x100000)
    cpu.mem_map(0x20000000, 0x20000)
    cpu.mem_map(0x64000000, 0x1000)  # RA6M5 QSPI registers used by the board adapter.
    cpu.mem_map(0x40000000, 0x1000)
    cpu.mem_write(0x40000000, struct.pack("<I", mode))
    cpu.mem_map(0x30000000, 0x800000)
    cpu.mem_write(0x30000000, bytes([0xFF]) * 0x7F0000)
    cpu.mem_write(0x307F0000, bytes([0x69]) * 0x10000)
    for i in range(phcount):
        kind, offset, address, _, size, _, _, _ = struct.unpack_from("<8I", data, phoff + i * phsize)
        if kind == 1 and size:
            cpu.mem_write(address, data[offset:offset + size])
    stop = 0x100000
    cpu.reg_write(UC_ARM_REG_SP, 0x2001FFF0)
    cpu.reg_write(UC_ARM_REG_LR, stop | 1)
    cpu.reg_write(UC_ARM_REG_R0, 0xFFFFFFFF)
    address = entry | 1
    for batch in range(12):
        cpu.emu_start(address, stop, count=2000000000)
        if cpu.reg_read(UC_ARM_REG_PC) == stop:
            break
        phase, offset, round_id = struct.unpack('<III', cpu.mem_read(0x40000004, 12))
        print(f"Stress emulator progress: phase={phase} round={round_id+1} offset={offset}", flush=True)
        address = cpu.reg_read(UC_ARM_REG_PC) | 1
    assert cpu.reg_read(UC_ARM_REG_PC) == stop, "Test did not return before the instruction limit"
    result = cpu.reg_read(UC_ARM_REG_R0)
    if result != 0:
        raise SystemExit(f"FAIL: storage_stress_test.c line {result}")
print("PASS: three real 92%-capacity littlefs rounds, >=90% physical sector coverage, retained read-only verify, mismatch offset, cancellation, command ownership, reserved region and space refusal.")
