param(
    [string]$Out = ".blood-win/blood-office.exe"
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

if ($env:VCToolsInstallDir -and $env:LIB) {
    blood build office.main -o $Out
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    Write-Host "Built $Out"
} else {
    python scripts/windows_toolchain.py build -o $Out
    exit $LASTEXITCODE
}
