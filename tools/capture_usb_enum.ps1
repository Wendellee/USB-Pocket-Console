param([ValidateRange(10,60)][int]$Seconds=60)
$ErrorActionPreference='Stop'
$identity=[Security.Principal.WindowsIdentity]::GetCurrent()
$principal=[Security.Principal.WindowsPrincipal]::new($identity)
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    throw 'Windows USB ETW recording requires an Administrator PowerShell. No recording was started.'
}

$projectRoot=Split-Path $PSScriptRoot -Parent
$captureFolder=Join-Path $projectRoot 'Debug\usb_reference'
New-Item -ItemType Directory -Force -Path $captureFolder | Out-Null
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss')
$etl=Join-Path $captureFolder "pocket-enum-$stamp.etl"
$report=Join-Path $captureFolder "pocket-enum-$stamp.txt"
$rawXml=Join-Path $captureFolder "pocket-enum-$stamp.xml"
$session="PocketUsbEnum_$PID"

# USBHUB3 Default/Error/IRP/PnP/StateMachine/Enumeration/Rundown only.
# No PartialDataBusTrace/FullDataBusTrace; do not collect USB payloads.
# Reference: Microsoft Learn, How to capture a USB event trace with Logman.
& logman.exe start $session -ets -p Microsoft-Windows-USB-USBHUB3 0x8617 5 -o $etl -f bincirc -max 16
if ($LASTEXITCODE -ne 0) { throw "USB recording failed to start: $LASTEXITCODE" }
try {
    Write-Host "Recording for $Seconds seconds. Unplug/replug Pocket USB-Device ONCE now."
    Write-Host 'Keep J-Link connected and the current firmware running; no flashing is needed.'
    $remaining=$Seconds
    while ($remaining -gt 0) {
        $slice=[Math]::Min(10,$remaining)
        Start-Sleep -Seconds $slice
        $remaining-=$slice
        Write-Host "Remaining: $remaining seconds"
    }
} finally {
    # Stop only the uniquely named session created by this invocation.
    & logman.exe stop $session -ets
}

# Decode with Windows' installed provider manifest. Preserve ETL and raw XML
# as evidence even if a localized message cannot be formatted on this machine.
$eventCount=0
$writer=[IO.StreamWriter]::new($report,$false,[Text.UTF8Encoding]::new($false))
$xmlWriter=[IO.StreamWriter]::new($rawXml,$false,[Text.UTF8Encoding]::new($false))
try {
    $writer.WriteLine('Pocket USBHUB3 enumeration trace. Event timestamps below are UTC.')
    $xmlWriter.WriteLine('<Events>')
    Get-WinEvent -Path $etl -Oldest | ForEach-Object {
        $eventCount++
        $writer.WriteLine(('[{0}] Provider={1} EventId={2} Task={3} Opcode={4}' -f
            $_.TimeCreated.ToUniversalTime().ToString('o'),$_.ProviderName,$_.Id,$_.Task,$_.Opcode))
        try { $writer.WriteLine($_.Message) } catch { $writer.WriteLine('(Message unavailable; see XML.)') }
        $xml=$_.ToXml()
        $writer.WriteLine($xml)
        $writer.WriteLine()
        $xmlWriter.WriteLine($xml)
    }
    $xmlWriter.WriteLine('</Events>')
} finally {
    $writer.Dispose()
    $xmlWriter.Dispose()
}
Write-Host "Completed: $eventCount events."
Write-Host "Readable report: $report"
Write-Host "Original ETL:    $etl"
