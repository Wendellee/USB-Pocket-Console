"""Run actual ARM animation/font code with an emulated LCD and compare PNG."""
import struct
import sys
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(root / "Debug/test-deps"))
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_PC

data = (root / "Debug/splash_test.elf").read_bytes()
entry, phoff, shoff = struct.unpack_from("<III", data, 24)
phsize, phcount, shsize, shcount = struct.unpack_from("<HHHH", data, 42)
cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
cpu.mem_map(0x10000, 0x100000)
cpu.mem_map(0x20000000, 0x20000)
for i in range(phcount):
    kind, offset, address, _, size, _, _, _ = struct.unpack_from("<8I", data, phoff + i * phsize)
    if kind == 1 and size:
        cpu.mem_write(address, data[offset:offset + size])
symbols = {}
sections = [struct.unpack_from("<10I", data, shoff + i * shsize) for i in range(shcount)]
for section in sections:
    if section[1] != 2:
        continue
    strings_section = sections[section[6]]
    strings = data[strings_section[4]:strings_section[4] + strings_section[5]]
    for pos in range(section[4], section[4] + section[5], section[9]):
        name, address, *_ = struct.unpack_from("<IIIBBH", data, pos)
        if name:
            text = strings[name:strings.index(b"\0", name)].decode()
            symbols[text] = address
stop = 0x100000
cpu.reg_write(UC_ARM_REG_SP, 0x2001FFF0)
cpu.reg_write(UC_ARM_REG_LR, stop | 1)
cpu.emu_start(entry | 1, stop, count=100000000)
assert cpu.reg_read(UC_ARM_REG_PC) == stop, "Test did not finish"
result = cpu.reg_read(UC_ARM_REG_R0)
assert result == 0, f"C test failed at splash_test.c line {result}"
actual = bytes(cpu.mem_read(symbols["test_frame"], 128 * 150 * 2))
expected = Image.open(root / "assets/wendell_intro_final.png").convert("RGB")
pixels = expected.load()
reference = bytearray()
for y in range(150):
    for x in range(128):
        r, g, b = pixels[x, y]
        color = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
        reference.extend((color >> 8, color & 255))
assert actual == reference, "C rendering differs from the generated font preview"
finished = struct.unpack("<I", cpu.mem_read(symbols["test_finished_ms"], 4))[0]
print(f"PASS: actual ARM intro completed at {finished} ms; clipping, error propagation and dirty-region final frame match the pixel preview exactly.")
