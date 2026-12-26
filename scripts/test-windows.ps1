param(
    [switch]$Native
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

if ($Native -and $env:VCToolsInstallDir -and $env:LIB) {
    blood test
    exit $LASTEXITCODE
} else {
    python scripts/windows_toolchain.py test
    exit $LASTEXITCODE
}
