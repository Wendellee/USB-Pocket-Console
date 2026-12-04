param([string]$Compiler = 'arm-none-eabi-gcc', [string]$Python = 'python', [switch]$Stress)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    $testName = if ($Stress) { 'storage_stress_test' } else { 'storage_test' }
    $flags = @('-mcpu=cortex-m33', '-mthumb', '-mfloat-abi=soft', '-O2', '-ffreestanding',
        '-fno-builtin', '-nostdlib', '-D_RENESAS_RA_', '-D_RA_CORE=CM33', '-D_RA_ORDINAL=1',
        '-DLFS_DEFINES=components/storage/pocket_lfs_defines.h', '-IDebug', '-Ira_gen',
        '-Ira_cfg/driver', '-Ira_cfg/fsp_cfg/bsp', '-Ira_cfg/fsp_cfg', '-Ira/fsp/inc',
        '-Ira/fsp/inc/api', '-Ira/fsp/inc/instances', '-Ira/arm/CMSIS_6/CMSIS/Core/Include',
        '-Isrc', '-Wall', '-Wextra', '-Werror', '-T', "tests/$testName.ld")
    $sources = @("tests/$testName.c", 'src/app/app_storage.c', 'src/app/storage_stress.c', 'src/app/demos/flash_demo.c',
        'src/components/storage/lfs_flash_bd.c', 'src/components/flash/w25q64.c',
        'src/board/flash/flash_port.c', 'src/board/service/background.c', 'src/vendor/littlefs/lfs.c', 'src/vendor/littlefs/lfs_util.c')
    & $Compiler @flags @sources -lc -lgcc -o "Debug/$testName.elf"
    if ($LASTEXITCODE -ne 0) { throw 'Storage test build failed' }
    & $Python "tests/run_$testName.py"
    if ($LASTEXITCODE -ne 0) { throw 'Storage tests failed' }
} finally { Pop-Location }
