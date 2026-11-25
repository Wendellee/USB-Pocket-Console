"""Rasterize local Arial Bold Italic into reusable 4-bit ASCII glyphs.

Run on the PC: python tools/generate_arial_fonts.py
The MCU stores only glyph bitmaps/metrics, not a font file or font engine.
"""

from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
FONT_PATH = Path(r"C:\Windows\Fonts\arialbi.ttf")


def generate_font(size):
    font = ImageFont.truetype(str(FONT_PATH), size)
    assert font.getname() == ("Arial", "Bold Italic")
    glyphs, data = [], bytearray()
    for code in range(32, 127):
        char = chr(code)
        left, top, right, bottom = font.getbbox(char, anchor="ls")
        width, height = right - left, bottom - top
        if height == 0:
            width = 0
        offset = len(data)
        values = []
        if width and height:
            mask = Image.new("L", (width, height))
            ImageDraw.Draw(mask).text((-left, -top), char, font=font, fill=255, anchor="ls")
            pixels = mask.load()
            values = [(pixels[x, y] + 8) // 17 for y in range(height) for x in range(width)]
            for i in range(0, len(values), 2):
                data.append((values[i] << 4) | (values[i + 1] if i + 1 < len(values) else 0))
        glyphs.append(dict(offset=offset, advance=round(font.getlength(char) * 256),
                           width=width, height=height, left=left, top=top, alpha=values))
    ascent, descent = font.getmetrics()
    return dict(size=size, glyphs=glyphs, data=data, ascent=ascent, descent=descent)


def measure(font, text):
    pen = 0
    boxes = []
    for char in text:
        g = font["glyphs"][ord(char) - 32]
        x = ((pen + 128) >> 8) + g["left"]
        if g["width"] and g["height"]:
            boxes.append((x, g["top"], x + g["width"], g["top"] + g["height"]))
        pen += g["advance"]
    return min(b[0] for b in boxes), min(b[1] for b in boxes), max(b[2] for b in boxes), max(b[3] for b in boxes)


def render(font, text, baseline):
    image = Image.new("RGB", (128, 150))
    pixels = image.load()
    left, _, right, _ = measure(font, text)
    origin = (128 - (right - left)) // 2 - left
    pen = 0
    for char in text:
        g = font["glyphs"][ord(char) - 32]
        gx = origin + ((pen + 128) >> 8) + g["left"]
        for y in range(g["height"]):
            for x in range(g["width"]):
                px, py = gx + x, baseline + g["top"] + y
                if not (0 <= px < 128 and 0 <= py < 150):
                    continue
                alpha = g["alpha"][y * g["width"] + x]
                old = pixels[px, py]
                # Exact RGB565 source-over blending used by the C renderer.
                old565 = ((old[0] >> 3) << 11) | ((old[1] >> 2) << 5) | (old[2] >> 3)
                r = (31 * alpha + (old565 >> 11) * (15 - alpha) + 7) // 15
                green = (63 * alpha + ((old565 >> 5) & 63) * (15 - alpha) + 7) // 15
                b = (31 * alpha + (old565 & 31) * (15 - alpha) + 7) // 15
                pixels[px, py] = ((r << 3) | (r >> 2), (green << 2) | (green >> 4), (b << 3) | (b >> 2))
        pen += g["advance"]
    return image


def main():
    # Keep the original 11px font, add 12px for the slightly larger subtitle.
    fonts = {size: generate_font(size) for size in (28, 12, 11)}
    lines = ["/* Generated from local Arial Bold Italic (arialbi.ttf).",
             " * ASCII 32..126; 4-bit alpha; high nibble first. */",
             "#ifndef ARIAL_BOLD_ITALIC_H_", "#define ARIAL_BOLD_ITALIC_H_", "",
             '#include "ui/gfx/font.h"', ""]
    for size, font in fonts.items():
        name = f"arial_bi_{size}"
        data = font["data"]
        lines.extend([f"static const uint8_t s_{name}_bitmap[{len(data)}] =", "{"])
        lines.extend("    " + ", ".join(f"0x{x:02X}U" for x in data[i:i + 16]) + "," for i in range(0, len(data), 16))
        lines.extend(["};", f"static const ui_glyph_t s_{name}_glyphs[95] =", "{"])
        for g in font["glyphs"]:
            lines.append("    {%dU, %dU, %dU, %dU, %d, %d}," %
                         (g["offset"], g["advance"], g["width"], g["height"], g["left"], g["top"]))
        lines.extend(["};", f"static const ui_font_t s_font_{name} =",
                      "{s_%s_bitmap, s_%s_glyphs, 32U, 126U, %dU, %dU};" %
                      (name, name, font["ascent"], font["descent"]), ""])
        print(f"Arial Bold Italic {size}px: 95 glyphs, {len(data)} bitmap bytes")
    lines.extend(["#endif /* ARIAL_BOLD_ITALIC_H_ */", ""])
    target = ROOT / "src/ui/gfx/fonts/arial_bold_italic.h"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text("\n".join(lines), encoding="utf-8")

    title = render(fonts[28], "Wendell", 68)
    left, top, right, bottom = measure(fonts[28], "Wendell")
    origin = (128 - (right - left)) // 2
    _, sub_top, _, _ = measure(fonts[12], "USB Pocket Console")
    assert right - left <= 128
    assert measure(fonts[12], "USB Pocket Console")[2] - measure(fonts[12], "USB Pocket Console")[0] <= 128
    assert 87 + sub_top > 68 + bottom, "Bounce must not erase the title"
    frames = [Image.new("RGB", (128, 150))]
    durations = [300]
    for visible in range(2, right - left + 2, 2):
        frame = Image.new("RGB", (128, 150))
        frame.paste(title.crop((origin, 0, min(origin + visible, origin + right - left), 150)), (origin, 0))
        frames.append(frame)
        durations.append(35)
    durations[-1] += 250
    for baseline in (152, 142, 130, 118, 108, 100, 94, 90, 87, 88, 90, 92, 93):
        frame = title.copy()
        subtitle = render(fonts[12], "USB Pocket Console", baseline)
        frame.paste(subtitle.crop((0, 74, 128, 150)), (0, 74))
        frames.append(frame)
        durations.append(45)
    durations[-1] = 1800
    assets = ROOT / "assets"
    assets.mkdir(exist_ok=True)
    frames[-1].save(assets / "wendell_intro_final.png")
    scaled = [f.resize((384, 450), Image.Resampling.NEAREST) for f in frames]
    scaled[0].save(assets / "wendell_intro_preview.gif", save_all=True, append_images=scaled[1:],
                   duration=durations, loop=0, disposal=2)
    print("Generated glyph header, final frame and animated preview.")


if __name__ == "__main__":
    main()
