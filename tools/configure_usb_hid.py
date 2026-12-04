"""Synchronize Pocket's FSP 6.6.0 USB-FS HID settings and generated snapshot.

The normal IDE Generate Project Content workflow remains supported. This
targeted synchronizer lets the checked-in snapshot build before IDE generation.
It preserves the existing main PLL, QSPI, key and SPI configuration.
"""
from pathlib import Path
import re
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parent.parent
PHID = 'module.driver.phid_on_usb.261203001'
BASIC = 'module.driver.basic_on_usb_hhid.261203002'


def write(path, content):
    (ROOT / path).write_text(content, encoding='utf-8', newline='\n')


def main():
    path = ROOT / 'configuration.xml'
    text = path.read_text(encoding='utf-8')
    for old, new in [('board.clock.pll2.source.disabled', 'board.clock.pll2.source.xtal'),
                     ('board.clock.uclk.source.disabled', 'board.clock.uclk.source.pll2')]:
        text = text.replace(old, new)
    for subgroup, description in [('r_usb_basic', 'USB Basic'), ('r_usb_phid', 'USB Peripheral Human Interface Device Class')]:
        if f'subgroup="{subgroup}"' not in text:
            block = f'''    <component apiversion="" class="HAL Drivers" condition="" group="all" subgroup="{subgroup}" variant="" vendor="Renesas" version="6.6.0">
      <description>{description}</description>
      <originalPack>Renesas.RA.6.6.0.pack</originalPack>
    </component>
'''
            text = text.replace('  </raComponentSelection>', block + '  </raComponentSelection>')
    values = {'module.driver.basic.name': 'g_usb_device',
              'module.driver.usb_basic.usb_mode': 'module.driver.usb_basic.usb_mode.peri',
              'module.driver.usb_basic.usb_speed': 'module.driver.usb_basic.usb_speed.fs',
              'module.driver.usb_basic.usb_modulenumber': 'module.driver.usb_basic.usb_modulenumber.0',
              'module.driver.usb_basic.usb_classtype': 'module.driver.usb_basic.usb_classtype.phid',
              'module.driver.usb_basic.p_usb_reg': 'g_usb_hid_descriptor',
              'module.driver.usb_basic.complience_cb': 'NULL',
              'module.driver.usb_basic.rtos_callback': 'NULL',
              'module.driver.usb_basic.other_context': 'NULL'}
    for name in ('ipl', 'ipl_r'):
        values['module.driver.usb_basic.' + name] = 'board.icu.common.irq.priority12'
    for name in ('ipl_d0', 'ipl_d1', 'hsipl', 'hsipl_d0', 'hsipl_d1'):
        values['module.driver.usb_basic.' + name] = '_disabled'
    if PHID not in text:
        module = f'''    <module id="{PHID}">
      <property id="module.driver.phid.name" value="g_usb_mouse"/>
    </module>
    <module id="{BASIC}">
'''
        module += ''.join(f'      <property id="{k}" value="{v}"/>\n' for k, v in values.items())
        module += '    </module>\n'
        text = text.replace('    <context id="_hal.0">', module + '    <context id="_hal.0">')
        stack = f'''      <stack module="{PHID}">
        <stack module="{BASIC}" requires="module.driver.basic_on_usb.requires.basic"/>
      </stack>
'''
        text = text.replace('    </context>', stack + '    </context>', 1)
    cfg = {'param_checking_enable': 'enabled', 'pll_clock_frequency': '24mhz', 'buswait': '7',
           'bc_function': 'enable', 'power_source': 'high', 'dcp_function': 'disable',
           'request': 'enable', 'dblb': 'enable', 'cntmd': 'disable', 'ldo_regulator': 'disable',
           'dma': 'disable', 'usb_multiport': 'disable', 'compliance_mode': 'disable'}
    if '<config id="config.driver.usb_basic">' not in text:
        block = '    <config id="config.driver.usb_basic">\n'
        block += ''.join(f'      <property id="config.driver.usb_basic.{k}" value="config.driver.usb_basic.{k}.{v}"/>\n' for k, v in cfg.items())
        block += '      <property id="config.driver.usb_basic.tpl_table" value="NULL"/>\n    </config>\n'
        block += '    <config id="config.driver.usb_phid"/>\n    <config id="config.driver.usb_phid_class"/>\n'
        text = text.replace('  </raModuleConfiguration>', block + '  </raModuleConfiguration>')
    # Reconcile existing modules as well as a fresh project. Earlier revisions
    # only inserted missing blocks, leaving IDE-generated values unsynchronized.
    def sync_properties(tag, identifier, properties):
        nonlocal text
        pattern = rf'(<{tag} id="{re.escape(identifier)}"\s*>)(.*?)(</{tag}>)'
        def update(match):
            body = match[2]
            for key, value in properties.items():
                prop = rf'(<property\s+id="{re.escape(key)}"\s+value=")[^"]*("\s*/>)'
                if re.search(prop, body):
                    body = re.sub(prop, lambda m: m[1] + value + m[2], body)
                else:
                    body += f'      <property id="{key}" value="{value}"/>\n'
            return match[1] + body + match[3]
        text, count = re.subn(pattern, update, text, flags=re.S)
        assert count == 1, identifier
    sync_properties('module', BASIC, values)
    sync_properties('config', 'config.driver.usb_basic', {
        'config.driver.usb_basic.' + key: 'config.driver.usb_basic.' + key + '.' + value
        for key, value in cfg.items()})
    if 'configurationId="p407.gpio_drivecapacity"' not in text:
        text = text.replace('<configSetting altId="p407.usbfs0.vbus" configurationId="p407"/>',
            '<configSetting altId="p407.usbfs0.vbus" configurationId="p407"/>\n'
            '      <configSetting altId="p407.gpio_speed.gpio_speed_high" configurationId="p407.gpio_drivecapacity"/>')
    ET.fromstring(text)
    write('configuration.xml', text)

    clock = (ROOT / 'ra_gen/bsp_clock_cfg.h').read_text()
    clock = clock.replace('#define BSP_CFG_PLL2_SOURCE (BSP_CLOCKS_CLOCK_DISABLED) /* PLL2 Disabled */',
                          '#define BSP_CFG_PLL2_SOURCE (BSP_CLOCKS_SOURCE_CLOCK_MAIN_OSC) /* XTAL 24 MHz /2 *20 = 240 MHz */')
    clock = clock.replace('#define BSP_CFG_UCLK_SOURCE (BSP_CLOCKS_CLOCK_DISABLED) /* USBCLK Disabled */',
                          '#define BSP_CFG_UCLK_SOURCE (BSP_CLOCKS_SOURCE_CLOCK_PLL2) /* 240 MHz /5 = USB 48 MHz */')
    write('ra_gen/bsp_clock_cfg.h', clock)
    header = (ROOT / 'ra_gen/hal_data.h').read_text()
    if 'extern usb_instance_ctrl_t g_usb_device_ctrl;' not in header:
        header = header.replace('FSP_HEADER', '''#include "r_usb_basic.h"
#include "r_usb_phid_api.h"
FSP_HEADER
extern const usb_instance_t g_usb_device;
extern usb_instance_ctrl_t g_usb_device_ctrl;
extern const usb_cfg_t g_usb_device_cfg;''', 1)
    write('ra_gen/hal_data.h', header)
    source = (ROOT / 'ra_gen/hal_data.c').read_text()
    if 'const usb_cfg_t g_usb_device_cfg' not in source:
        block = '''usb_instance_ctrl_t g_usb_device_ctrl;
extern usb_descriptor_t g_usb_hid_descriptor;
const usb_cfg_t g_usb_device_cfg =
{
    .usb_mode = USB_MODE_PERI, .usb_speed = USB_SPEED_FS, .module_number = 0U,
    .type = USB_CLASS_PHID, .p_usb_reg = &g_usb_hid_descriptor,
    .usb_complience_cb = NULL,
    .irq = VECTOR_NUMBER_USBFS_INT, .irq_r = VECTOR_NUMBER_USBFS_RESUME,
    .irq_d0 = FSP_INVALID_VECTOR, .irq_d1 = FSP_INVALID_VECTOR,
    .hsirq = FSP_INVALID_VECTOR, .hsirq_d0 = FSP_INVALID_VECTOR, .hsirq_d1 = FSP_INVALID_VECTOR,
    .ipl = 12U, .ipl_r = 12U, .ipl_d0 = BSP_IRQ_DISABLED, .ipl_d1 = BSP_IRQ_DISABLED,
    .hsipl = BSP_IRQ_DISABLED, .hsipl_d0 = BSP_IRQ_DISABLED, .hsipl_d1 = BSP_IRQ_DISABLED,
    .p_usb_apl_callback = NULL, .p_context = NULL, .p_transfer_tx = NULL, .p_transfer_rx = NULL,
};
const usb_instance_t g_usb_device =
{ .p_ctrl = &g_usb_device_ctrl, .p_cfg = &g_usb_device_cfg, .p_api = &g_usb_on_usb };
'''
        source = source.replace('void g_hal_init(void)', block + '\nvoid g_hal_init(void)')
    source = re.sub(r'(const usb_cfg_t g_usb_device_cfg\s*=.*?\n\s*};)',
        lambda m: re.sub(r'(\.ipl(?:_r)?\s*=\s*)\(?10U?\)?', r'\g<1>12U', m[0]), source, flags=re.S)
    write('ra_gen/hal_data.c', source)
    pins = (ROOT / 'ra_gen/pin_data.c').read_text()
    pins = re.sub(r'(\.pin = BSP_IO_PORT_04_PIN_07, .pin_cfg = \()(?!\(uint32_t\) IOPORT_CFG_DRIVE_HIGH)',
        r'\1(uint32_t) IOPORT_CFG_DRIVE_HIGH | ', pins)
    write('ra_gen/pin_data.c', pins)
    vh = (ROOT / 'ra_gen/vector_data.h').read_text()
    if 'VECTOR_NUMBER_USBFS_INT' not in vh:
        vh = vh.replace('VECTOR_DATA_IRQ_COUNT    (9)', 'VECTOR_DATA_IRQ_COUNT    (11)')
        vh = vh.replace('BSP_ICU_VECTOR_NUM_ENTRIES (9)', 'BSP_ICU_VECTOR_NUM_ENTRIES (11)')
        vh = vh.replace('/* Vector table allocations */', '''void usbfs_interrupt_handler(void);
void usbfs_resume_handler(void);
#define VECTOR_NUMBER_USBFS_INT ((IRQn_Type) 9)
#define USBFS_INT_IRQn ((IRQn_Type) 9)
#define VECTOR_NUMBER_USBFS_RESUME ((IRQn_Type) 10)
#define USBFS_RESUME_IRQn ((IRQn_Type) 10)
/* Vector table allocations */''')
    write('ra_gen/vector_data.h', vh)
    vc = (ROOT / 'ra_gen/vector_data.c').read_text()
    if '[9] = usbfs_interrupt_handler' not in vc:
        vc = re.sub(r'(\[8\] = r_icu_isr,[^\n]*\n)', r'\1            [9] = usbfs_interrupt_handler,\n            [10] = usbfs_resume_handler,\n', vc)
        vc = re.sub(r'(\[8\] = BSP_PRV_VECT_ENUM[^\n]*\n)', r'\1            [9] = BSP_PRV_VECT_ENUM(EVENT_USBFS_INT,GROUP1),\n            [10] = BSP_PRV_VECT_ENUM(EVENT_USBFS_RESUME,GROUP2),\n', vc)
    write('ra_gen/vector_data.c', vc)
    write('ra_cfg/fsp_cfg/r_usb_basic_cfg.h', '''/* FSP 6.6.0 snapshot, synchronized with configuration.xml. */
#ifndef R_USB_BASIC_CFG_H_
#define R_USB_BASIC_CFG_H_
#define USB_CFG_PHID_USE
#define USB_CFG_HOST_MODE (0)
#define USB_CFG_PERI_MODE (2)
#define USB_CFG_MODE (USB_CFG_PERI_MODE | USB_CFG_HOST_MODE)
#define USB_CFG_MULTIPORT (USB_CFG_DISABLE)
#define USB_CFG_PARAM_CHECKING_ENABLE (1)
#define USB_CFG_CLKSEL (USB_CFG_24MHZ)
#define USB_CFG_BUSWAIT (7)
#define USB_CFG_BC (USB_CFG_ENABLE)
#define USB_CFG_VBUS (USB_CFG_HIGH)
#define USB_CFG_DCP (USB_CFG_DISABLE)
#define USB_CFG_CLASS_REQUEST (USB_CFG_ENABLE)
#define USB_CFG_DBLB (USB_CFG_DBLBON)
#define USB_CFG_CNTMD (USB_CFG_DISABLE)
#define USB_CFG_LDO_REGULATOR (USB_CFG_DISABLE)
#define USB_CFG_TYPEC_FEATURE (USB_CFG_DISABLE)
#define USB_CFG_DMA (USB_CFG_DISABLE)
#define USB_CFG_DTC (USB_CFG_DISABLE)
#define USB_CFG_TPLCNT (1)
#define USB_CFG_TPL USB_NOVENDOR, USB_NOPRODUCT
#define USB_CFG_TPL_TABLE NULL
#define USB_CFG_COMPLIANCE (USB_CFG_DISABLE)
#endif
''')
    write('ra_cfg/fsp_cfg/r_usb_phid_cfg.h', '#ifndef R_USB_PHID_CFG_H_\n#define R_USB_PHID_CFG_H_\n#endif\n')
    write('ra_cfg/fsp_cfg/r_usb_class_cfg.h', '#ifndef R_USB_CLASS_CFG_H_\n#define R_USB_CLASS_CFG_H_\n#endif\n')
    print('USB-FS PHID configured: peripheral IP0, 48 MHz USBCLK, P407 VBUS, IRQs 9/10.')


if __name__ == '__main__':
    main()
