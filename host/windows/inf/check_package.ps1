param([switch]$CheckConnectedDevice)
$ErrorActionPreference='Stop'
$inf=Join-Path $PSScriptRoot 'package\pocket_names.inf'
$text=[IO.File]::ReadAllText($inf)
if (($text.ToCharArray() | Where-Object { [int]$_ -gt 127 }).Count -gt 0) {
    throw 'INF must be ASCII (or explicitly authored as UTF-16); UTF-8 non-ASCII is not supported.'
}

# Read-only SetupAPI parsing; this does not install or stage a driver package.
if (-not ('PocketInfParser' -as [type])) {
    Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class PocketInfParser {
  [DllImport("setupapi.dll", CharSet=CharSet.Unicode, SetLastError=true, EntryPoint="SetupOpenInfFileW")]
  public static extern IntPtr Open(string file, IntPtr infClass, uint style, out uint errorLine);
  [DllImport("setupapi.dll", CharSet=CharSet.Unicode, SetLastError=true, EntryPoint="SetupGetLineCountW")]
  public static extern int Lines(IntPtr handle, string section);
  [DllImport("setupapi.dll", EntryPoint="SetupCloseInfFile")]
  public static extern void Close(IntPtr handle);
}
'@
}
[uint32]$errorLine=0
$handle=[PocketInfParser]::Open($inf,[IntPtr]::Zero,2,[ref]$errorLine)
if ($handle -eq [IntPtr]::new(-1)) {
    throw "SetupAPI parse failed: error=$([Runtime.InteropServices.Marshal]::GetLastWin32Error()), line=$errorLine"
}
try {
    foreach ($section in @('Version','Manufacturer','PocketModels.NTamd64.10.0',
        'PocketUsbName.NT.HW','PocketUsbName.AddReg','PocketMouseName.NT.HW',
        'PocketMouseName.AddReg','Strings')) {
        if ([PocketInfParser]::Lines($handle,$section) -lt 1) { throw "Missing/empty INF section: $section" }
    }
} finally { [PocketInfParser]::Close($handle) }
if ($text -notmatch '(?m)^Class\s*=\s*Extension\s*$') { throw 'Expected Extension class.' }
if ($text -match '(?im)^\s*(AddService|CopyFiles|DelReg|DelFiles|ClassInstall32|Include|Needs)\s*=') {
    throw 'Naming prototype must not replace drivers, install services, copy files or remove settings.'
}
$modelSection=($text -split '\[PocketModels.NTamd64.10.0\]')[1] -split '\[' | Select-Object -First 1
$ids=@([regex]::Matches($modelSection,'(?im)(?:USB|HID)\\VID_[0-9A-F]{4}&PID_[0-9A-F]{4}&REV_[0-9A-F]{4}') |
    ForEach-Object Value)
if ($ids.Count -ne 2) { throw 'Expected exactly two revision-qualified hardware IDs.' }
if ($ids[0] -ne 'USB\VID_1209&PID_0001&REV_0100' -or $ids[1] -ne 'HID\VID_1209&PID_0001&REV_0100') {
    throw 'Unexpected model matching scope.'
}
if ($CheckConnectedDevice) {
    $devices=@(Get-PnpDevice -PresentOnly | Where-Object InstanceId -Match '^(USB|HID)\\VID_1209&PID_0001\\')
    foreach ($id in $ids) {
        $matching=@($devices | Where-Object {
            $property=Get-PnpDeviceProperty -InstanceId $_.InstanceId -KeyName DEVPKEY_Device_HardwareIds
            @($property.Data) -contains $id
        })
        if ($matching.Count -ne 1) { throw "Expected one connected matching node for $id; found $($matching.Count)." }
        $matching | Select-Object Status,Class,FriendlyName,InstanceId | Format-List
    }
    $parent=@($devices | Where-Object Class -eq 'HIDClass')
    if ($parent.Count -ne 1 -or $parent[0].InstanceId -notmatch '\\POCKET-0001$') {
        throw 'Expected Pocket bench serial POCKET-0001. Shared test IDs are not sufficient identity.'
    }
}
Write-Output 'PASS: SetupAPI parser, naming-only structure and narrow hardware IDs.'
if (-not (Test-Path (Join-Path $PSScriptRoot 'package\pocket_names.cat'))) {
    Write-Output 'SOURCE ONLY: catalog/signature absent; this is not an installable signed package.'
}
Write-Output 'This read-only check is not WDK InfVerif, catalog generation or an installation test.'
