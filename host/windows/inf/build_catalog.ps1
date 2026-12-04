param([string]$InfVerif='', [string]$Inf2Cat='')
$ErrorActionPreference='Stop'
function Resolve-WdkTool([string]$Explicit,[string]$Name) {
    if ($Explicit) { return (Resolve-Path -LiteralPath $Explicit).Path }
    $localRoot=Join-Path $PSScriptRoot '..\..\..\Debug\windows-tools\wdk-10.0.28000.3231'
    $folder=if ($Name -eq 'InfVerif.exe') { 'infverif' } else { 'inf2cat' }
    $localTool=Join-Path $localRoot "$folder\$Name"
    if (Test-Path -LiteralPath $localTool) { return (Resolve-Path -LiteralPath $localTool).Path }
    $command=Get-Command $Name -ErrorAction SilentlyContinue
    if ($null -eq $command) { throw "WDK tool $Name not found. Supply its explicit path; no installation was performed." }
    return $command.Source
}
$verify=Resolve-WdkTool $InfVerif 'InfVerif.exe'
$catalog=Resolve-WdkTool $Inf2Cat 'Inf2Cat.exe'
& (Join-Path $PSScriptRoot 'check_package.ps1')
$root=(Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$stamp=[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss')+'-'+[guid]::NewGuid().ToString('N').Substring(0,8)
$output=Join-Path $root "Debug\windows-driver\names-$stamp"
New-Item -ItemType Directory -Force -Path $output | Out-Null
$inf=Join-Path $output 'pocket_names.inf'
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'package\pocket_names.inf') -Destination $inf
& $verify /u $inf
if ($LASTEXITCODE -ne 0) { throw "InfVerif failed: $LASTEXITCODE" }
& $catalog "/driver:$output" /os:10_X64 /uselocaltime
if ($LASTEXITCODE -ne 0) { throw "Inf2Cat failed: $LASTEXITCODE" }
Write-Output "Unsigned catalog prepared at $output"
Write-Output 'Next: sign the catalog and arrange trust on the test PC. No certificate/driver was installed.'
