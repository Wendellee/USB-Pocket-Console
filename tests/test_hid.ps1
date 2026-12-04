param([string]$Compiler='arm-none-eabi-gcc',[string]$Python='python')
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    $flags=@('-mcpu=cortex-m33','-mthumb','-mfloat-abi=soft','-O2','-ffreestanding','-fno-builtin',
        '-nostdlib','-D_RENESAS_RA_','-D_RA_CORE=CM33','-D_RA_ORDINAL=1','-IDebug','-Ira_gen',
        '-Ira_cfg/driver','-Ira_cfg/fsp_cfg/bsp','-Ira_cfg/fsp_cfg','-Ira/fsp/inc','-Ira/fsp/inc/api',
        '-Ira/fsp/inc/instances','-Ira/arm/CMSIS_6/CMSIS/Core/Include','-Isrc','-Wall','-Wextra','-Werror')
    $sources=@('tests/hid_test.c','src/board/usb/usb_port.c','src/components/usb_hid/hid_descriptors.c',
        'src/components/usb_hid/hid_mouse.c','src/app/app_hid.c','src/board/service/background.c',
        'src/board/usb/usb_trace.c')
    & $Compiler @flags -T tests/hid_test.ld @sources -lc -lgcc -o Debug/hid_test.elf
    if ($LASTEXITCODE -ne 0) { throw 'HID test build failed' }
    & $Python tests/run_hid_test.py
    if ($LASTEXITCODE -ne 0) { throw 'HID tests failed' }
} finally { Pop-Location }
