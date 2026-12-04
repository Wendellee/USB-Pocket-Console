param([string]$Compiler='arm-none-eabi-gcc',[string]$Python='python')
$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    $flags=@('-mcpu=cortex-m33','-mthumb','-mfloat-abi=soft','-O2','-ffreestanding',
        '-fno-builtin','-nostdlib','-DBUFFER_SIZE_UP=8192','-Isrc',
        '-Isrc/vendor/SEGGER_RTT','-Wall','-Wextra','-T','tests/rtt_test.ld')
    $sources=@('tests/rtt_test.c','src/board/debug/debug_port.c',
        'src/vendor/SEGGER_RTT/SEGGER_RTT.c','src/vendor/SEGGER_RTT/SEGGER_RTT_printf.c')
    & $Compiler @flags @sources -lc -lgcc -o Debug/rtt_test.elf
    if ($LASTEXITCODE -ne 0) { throw 'RTT test build failed' }
    & $Python tests/run_hid_test.py rtt_test
    if ($LASTEXITCODE -ne 0) { throw 'RTT test failed' }
} finally { Pop-Location }
