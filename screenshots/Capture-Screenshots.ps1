param(
    [string]$BuildDirectory = (Join-Path $PSScriptRoot '..\build')
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$qtRoot = if ($env:FOLIMERE_QT_ROOT) { $env:FOLIMERE_QT_ROOT } else { 'F:\Apps\Qt\6.9.3\mingw_64' }
$mingwBin = if ($env:FOLIMERE_MINGW_BIN) { $env:FOLIMERE_MINGW_BIN } else { 'F:\Apps\Qt\Tools\mingw1310_64\bin' }
$env:PATH = "$mingwBin;$qtRoot\bin;$env:PATH"
$env:QT_QPA_PLATFORM_PLUGIN_PATH = "$qtRoot\plugins\platforms"
$env:QT_QPA_PLATFORM = 'windows'

$capture = Join-Path $BuildDirectory 'folimere_screenshots.exe'
if (-not (Test-Path -LiteralPath $capture)) {
    throw "Missing $capture. Configure and build the project first."
}

& $capture $PSScriptRoot
if ($LASTEXITCODE -ne 0) {
    throw "Screenshot capture failed with exit code $LASTEXITCODE."
}

Get-ChildItem -LiteralPath $PSScriptRoot -Filter 'folimere-*.png' |
    Sort-Object Name |
    Select-Object Name, @{ Name = 'Pixels'; Expression = { "$($_.Length) bytes" } }
