param(
    [string]$QtPrefix,
    [string]$CompilerBin,
    [string]$BuildDir = "build",
    [string]$DistRoot = "dist",
    [string]$Version
)

$ErrorActionPreference = 'Stop'

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path

# 1. Resolve version from CMakeLists.txt if not provided
if (-not $Version) {
    $cmakeContent = Get-Content (Join-Path $repoRoot "CMakeLists.txt") -Raw
    if ($cmakeContent -match 'project\(Folimere\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)') {
        $Version = $matches[1]
    } else {
        $Version = "0.1.0"
    }
}

# 2. Stage portable directory using Deploy-Windows.ps1
$distPath = if ([System.IO.Path]::IsPathRooted($DistRoot)) { $DistRoot } else { Join-Path $repoRoot $DistRoot }
$stagingDir = Join-Path $distPath "Folimere"

$deployArgs = @{
    BuildDir  = $BuildDir
    OutputDir = $stagingDir
    Clean     = $true
}
if ($QtPrefix) { $deployArgs['QtPrefix'] = $QtPrefix }
if ($CompilerBin) { $deployArgs['CompilerBin'] = $CompilerBin }

& (Join-Path $PSScriptRoot "Deploy-Windows.ps1") @deployArgs

# 3. Create portable .zip archive
$zipPath = Join-Path $distPath "Folimere-$Version-win64-portable.zip"
if (Test-Path $zipPath) {
    Remove-Item $zipPath -Force
}
Write-Host "Creating portable archive: $zipPath"
Compress-Archive -Path (Join-Path $stagingDir "*") -DestinationPath $zipPath -CompressionLevel Optimal

# 4. Resolve makensis.exe and build NSIS installer
$makensis = (Get-Command makensis.exe -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty Source)
if (-not $makensis) {
    foreach ($candidate in @(
        'C:\Program Files (x86)\NSIS\makensis.exe',
        'C:\Program Files\NSIS\makensis.exe'
    )) {
        if (Test-Path $candidate) {
            $makensis = $candidate
            break
        }
    }
}
if (-not $makensis) {
    throw "makensis.exe not found. Install NSIS or add makensis.exe to PATH."
}

$installerPath = Join-Path $distPath "Folimere-$Version-win64-setup.exe"
if (Test-Path $installerPath) {
    Remove-Item $installerPath -Force
}

$nsiScript = Join-Path $repoRoot "packaging\windows\folimere.nsi"
Write-Host "Building NSIS installer: $installerPath"
& $makensis `
    "/DVERSION=$Version" `
    "/DSOURCE_DIR=$stagingDir" `
    "/DREPO_ROOT=$repoRoot" `
    "/DOUT_FILE=$installerPath" `
    $nsiScript

if ($LASTEXITCODE -ne 0) {
    throw "makensis.exe exited with code $LASTEXITCODE."
}

# 5. Generate SHA256SUMS.txt
$sumsPath = Join-Path $distPath "SHA256SUMS.txt"
$sha256 = [System.Security.Cryptography.SHA256]::Create()
try {
    $lines = foreach ($artifact in @($installerPath, $zipPath)) {
        $stream = [System.IO.File]::OpenRead($artifact)
        try {
            $hashBytes = $sha256.ComputeHash($stream)
            $hash = ([System.BitConverter]::ToString($hashBytes) -replace '-', '').ToLowerInvariant()
        } finally {
            $stream.Dispose()
        }
        "$hash  $(Split-Path -Leaf $artifact)"
    }
} finally {
    $sha256.Dispose()
}
Set-Content -Path $sumsPath -Value $lines -Encoding ascii

Write-Host "Packaging complete:"
Write-Host "  Installer: $installerPath"
Write-Host "  Portable:  $zipPath"
Write-Host "  Checksums: $sumsPath"
