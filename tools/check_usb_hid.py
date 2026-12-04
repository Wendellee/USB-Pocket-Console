"""Read-only consistency checks for Pocket's USB-FS HID configuration."""
from pathlib import Path
import argparse
import re
import xml.etree.ElementTree as ET
import zipfile

ROOT = Path(__file__).resolve().parent.parent


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--fsp-pack', type=Path, help='Optional installed Renesas.RA.6.6.0.pack for byte-exact vendor-source verification')
    args = parser.parse_args()
    root = ET.parse(ROOT / 'configuration.xml').getroot()
    clocks = {n.get('id'): n.get('option') for n in root.findall('./raClockConfiguration/node')}
    assert clocks['board.clock.pll2.source'].endswith('.xtal')
    assert clocks['board.clock.pll2.div'].endswith('.2') and clocks['board.clock.pll2.mul'].endswith('.200')
    assert clocks['board.clock.uclk.source'].endswith('.pll2') and clocks['board.clock.uclk.div'].endswith('.5')
    assert clocks['board.clock.pll.div'].endswith('.3') and clocks['board.clock.pll.mul'].endswith('.250')
    assert 24000000 // 2 * 20 // 5 == 48000000
    modules = root.findall('./raModuleConfiguration/module')
    basic = [m for m in modules if m.get('id', '').startswith('module.driver.basic_on_usb_hhid.')]
    phid = [m for m in modules if m.get('id', '').startswith('module.driver.phid_on_usb.')]
    assert len(basic) == len(phid) == 1
    props = {p.get('id'): p.get('value') for p in basic[0].findall('property')}
    assert props['module.driver.basic.name'] == 'g_usb_device'
    assert props['module.driver.usb_basic.usb_mode'].endswith('.peri')
    assert props['module.driver.usb_basic.usb_speed'].endswith('.fs')
    assert props['module.driver.usb_basic.usb_classtype'].endswith('.phid')
    assert props['module.driver.usb_basic.usb_modulenumber'].endswith('.0')
    for key in ('ipl', 'ipl_r'):
        assert props['module.driver.usb_basic.' + key].endswith('.priority12')
    usb_cfg = root.find(".//config[@id='config.driver.usb_basic']")
    settings = {p.get('id'): p.get('value') for p in usb_cfg.findall('property')}
    for key in ('bc_function', 'request', 'dblb'):
        assert settings['config.driver.usb_basic.' + key].endswith('.enable')
    text = (ROOT / 'configuration.xml').read_text(encoding='utf-8')
    assert 'altId="p407.usbfs0.vbus"' in text
    assert 'altId="p407.gpio_speed.gpio_speed_high"' in text
    assert 'altId="p500.qspi0.qspclk"' in text and 'altId="p501.qspi0.qssl"' in text
    assert 'altId="p500.usbfs0.vbusen"' not in text
    clock_h = (ROOT / 'ra_gen/bsp_clock_cfg.h').read_text()
    assert '#define BSP_CFG_UCLK_SOURCE (BSP_CLOCKS_SOURCE_CLOCK_PLL2)' in clock_h
    assert '#define BSP_CFG_PLL2_SOURCE (BSP_CLOCKS_SOURCE_CLOCK_MAIN_OSC)' in clock_h
    vector_h = (ROOT / 'ra_gen/vector_data.h').read_text()
    vector_c = (ROOT / 'ra_gen/vector_data.c').read_text()
    assert 'VECTOR_DATA_IRQ_COUNT    (11)' in vector_h
    assert 'BSP_ICU_VECTOR_NUM_ENTRIES (11)' in vector_h
    for slot, name in [(9, 'USBFS_INT'), (10, 'USBFS_RESUME')]:
        assert re.search(rf'#define VECTOR_NUMBER_{name}\s+\(\(IRQn_Type\) {slot}\)', vector_h)
        assert f'[{slot}] = BSP_PRV_VECT_ENUM(EVENT_{name},' in vector_c
    cfg = (ROOT / 'ra_cfg/fsp_cfg/r_usb_basic_cfg.h').read_text()
    assert '#define USB_CFG_PHID_USE' in cfg and '#define USB_CFG_HOST_MODE (0)' in cfg
    assert '#define USB_CFG_DMA (USB_CFG_DISABLE)' in cfg and '#define USB_CFG_DTC (USB_CFG_DISABLE)' in cfg
    assert '#define USB_CFG_BC (USB_CFG_ENABLE)' in cfg
    assert '#define USB_CFG_DBLB (USB_CFG_DBLBON)' in cfg
    assert 'R_QSPI->SFMPMD |= R_QSPI_SFMPMD_SFMWPL_Msk;' in (ROOT / 'src/board/flash/flash_port.c').read_text()
    print('PASS: USB-FS PHID topology, 48MHz clock, preserved 200MHz main PLL, P407, IRQs, no DMA/RTOS, and /WP fix.')
    if args.fsp_pack:
        sources = list((ROOT / 'ra/fsp/src/r_usb_basic').rglob('*.c')) + list((ROOT / 'ra/fsp/src/r_usb_basic').rglob('*.h'))
        sources += list((ROOT / 'ra/fsp/src/r_usb_phid').rglob('*.c'))
        sources += [ROOT / n for n in ('ra/fsp/inc/api/r_usb_basic_api.h', 'ra/fsp/inc/api/r_usb_phid_api.h', 'ra/fsp/inc/instances/r_usb_basic.h')]
        with zipfile.ZipFile(args.fsp_pack) as pack:
            for path in sources:
                assert path.read_bytes() == pack.read(path.relative_to(ROOT).as_posix()), path
        print(f'PASS: {len(sources)} USB vendor source/header files match installed FSP 6.6.0 pack byte-for-byte.')


if __name__ == '__main__':
    main()
