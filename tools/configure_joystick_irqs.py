"""Synchronize this project's five key IRQ stacks/pins and vector artifacts.

This targeted synchronizer preserves unrelated FSP modules and vectors. The
standard FSP Generate Project Content action can regenerate these settings
afterwards. Run from the PC with Python; no device is connected.
"""
from pathlib import Path
import re
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parent.parent
KEYS = [("center", 14, "p403", "JOY_CENTER"), ("up", 15, "p404", "JOY_UP"),
        ("down", 10, "p709", "JOY_DOWN"), ("left", 11, "p708", "JOY_LEFT"),
        ("right", 4, "p402", "JOY_RIGHT")]


def main():
    path = ROOT / "configuration.xml"
    text = path.read_text(encoding="utf-8-sig")
    tree = ET.fromstring(text)
    section = tree.find("raModuleConfiguration")
    modules = {int(next(p.get("value") for p in m.findall("property")
                        if p.get("id") == "module.driver.external_irq.channel")): m
               for m in section.findall("module") if "external_irq_on_icu" in m.get("id", "")}
    added, stacks = [], []
    for index, (name, channel, pin, symbol) in enumerate(KEYS):
        module_id = modules[channel].get("id") if channel in modules else f"module.driver.external_irq_on_icu.{691707601 + index}"
        values = {"name": f"g_{name}_irq{channel}", "channel": str(channel), "trigger": "module.driver.external_irq.trigger.trig_falling",
                  "filter_enable": "module.driver.external_irq.filter_enable.true", "filter_source": "module.driver.external_irq.filter_source.pclk",
                  "clock_source_div": "module.driver.external_irq.clock_source_div.clock_source_div_by_64",
                  "p_callback": "key_port_irq_callback", "ipl": "board.icu.common.irq.priority12"}
        body = '\n'.join(f'      <property id="module.driver.external_irq.{k}" value="{v}"/>' for k, v in values.items())
        block = f'    <module id="{module_id}">\n{body}\n    </module>'
        if channel in modules:
            pattern = r'    <module id="' + re.escape(module_id) + r'">[\s\S]*?</module>'
            text = re.sub(pattern, block, text)
        else:
            added.append(block)
            stacks.append(f'      <stack module="{module_id}"/>')
        # Pin IRQ assignment must already match the approved schematic.
        assert f'altId="{pin}.irq0.irq{channel:02d}"' in text
        assert f'altId="{pin}.gpio_mode.gpio_mode_irq"' in text
        symbol_pattern = r'    <symbolicName propertyId="' + pin + r'\.symbolic_name" value="[^"]*"/>'
        symbol_line = f'    <symbolicName propertyId="{pin}.symbolic_name" value="{symbol}"/>'
        if re.search(symbol_pattern, text):
            text = re.sub(symbol_pattern, symbol_line, text)
        else:
            text = text.replace('  <raPinConfiguration>', '  <raPinConfiguration>\n' + symbol_line, 1)
    if added:
        text = text.replace('    <context id="_hal.0">', '\n'.join(added) + '\n    <context id="_hal.0">', 1)
        begin = text.index('    <context id="_hal.0">')
        end = text.index('    </context>', begin)
        text = text[:end] + '\n'.join(stacks) + '\n' + text[end:]
    ET.fromstring(text)
    path.write_text(text, encoding="utf-8")

    # Keep existing vector numbers, append only missing key channels.
    hp = ROOT / "ra_gen/vector_data.h"
    header = hp.read_text(encoding="utf-8-sig")
    vectors = {int(c): int(n) for c, n in re.findall(r'VECTOR_NUMBER_ICU_IRQ(\d+)\s+\(\(IRQn_Type\) (\d+)\)', header)}
    numbers = [int(x) for x in re.findall(r'#define VECTOR_NUMBER_\w+\s+\(\(IRQn_Type\) (\d+)\)', header)]
    next_number = max(numbers) + 1
    new = []
    for _, channel, _, _ in KEYS:
        if channel not in vectors:
            vectors[channel] = next_number
            next_number += 1
            new.append(channel)
    count = next_number
    header = re.sub(r'(#define VECTOR_DATA_IRQ_COUNT\s+)\(\d+\)', rf'\g<1>({count})', header)
    header = re.sub(r'(#define BSP_ICU_VECTOR_NUM_ENTRIES\s+)\(\d+\)', rf'\g<1>({count})', header)
    definitions = ''.join(f'#define VECTOR_NUMBER_ICU_IRQ{c} ((IRQn_Type) {vectors[c]}) /* ICU IRQ{c} */\n'
                          f'#define ICU_IRQ{c}_IRQn ((IRQn_Type) {vectors[c]})\n' for c in new)
    header = header.replace('/* The number of entries required', definitions + '/* The number of entries required', 1)
    hp.write_text(header, encoding="utf-8")
    cp = ROOT / "ra_gen/vector_data.c"
    source = cp.read_text(encoding="utf-8-sig")
    if new:
        close = source.index('};')
        rows = ''.join(f'            [{vectors[c]}] = r_icu_isr, /* ICU IRQ{c} */\n' for c in new)
        source = source[:close] + rows + source[close:]
        start = source.index('g_interrupt_event_link_select')
        close = source.index('};', start)
        rows = ''.join(f'            [{vectors[c]}] = BSP_PRV_VECT_ENUM(EVENT_ICU_IRQ{c},GROUP{vectors[c]}), /* ICU IRQ{c} */\n' for c in new)
        source = source[:close] + rows + source[close:]
    cp.write_text(source, encoding="utf-8")
    pins = ROOT / "ra_cfg/fsp_cfg/bsp/bsp_pin_cfg.h"
    source = pins.read_text(encoding="utf-8-sig")
    for _, _, pin, symbol in KEYS:
        value = f'(BSP_IO_PORT_{int(pin[1]):02d}_PIN_{int(pin[2:]):02d})'
        line = f'#define {symbol} {value}'
        if re.search(rf'^#define {symbol}\b', source, re.M):
            source = re.sub(rf'^#define {symbol}[^\r\n]*', line, source, flags=re.M)
        else:
            source = source.replace('extern const ioport_cfg_t', line + '\n\nextern const ioport_cfg_t', 1)
    pins.write_text(source, encoding="utf-8")
    print("Configured five IRQ stacks, verified five input pins, synchronized vector slots:", vectors)


if __name__ == "__main__":
    main()
