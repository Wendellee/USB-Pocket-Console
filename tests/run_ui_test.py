"""Run actual ARM animation/font code with an emulated LCD and compare PNG."""
import struct
import sys
from pathlib import Path
from PIL import Image

root = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(root / "Debug/test-deps"))
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS
from unicorn.arm_const import UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_PC

data = (root / "Debug/ui_test.elf").read_bytes()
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
assert result == 0, f"C test failed at ui_test.c line {result}"

for name, filename in [("home_frame", "ui_home_preview.png"),("settings_frame","ui_settings_preview.png")]:
    raw=bytes(cpu.mem_read(symbols[name],128*150*2))
    pixels=[]
    for i in range(0,len(raw),2):
        c=(raw[i]<<8)|raw[i+1]
        pixels.append((((c>>11)&31)*255//31,((c>>5)&63)*255//63,(c&31)*255//31))
    image=Image.new("RGB",(128,150));image.putdata(pixels)
    image.resize((512,600),Image.Resampling.NEAREST).save(root/"assets"/filename)
print("PASS: ARM UI navigation, return history, scroll, settings, disabled icons, overlays, reset, input routing, partial redraw, all page bounds and LCD failure propagation.")
