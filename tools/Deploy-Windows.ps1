param(
    [string]$QtPrefix,
    [string]$CompilerBin,
    [string]$BuildDir = "build",
    [string]$OutputDir = "dist\Folimere",
    [switch]$Clean
)

$ErrorActionPreference = 'Stop'

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$cmakeCachePath = Join-Path $repoRoot "$BuildDir\CMakeCache.txt"

# 1. Resolve QtPrefix
if (-not $QtPrefix) {
    if ($env:FOLIMERE_QT_ROOT -and (Test-Path $env:FOLIMERE_QT_ROOT)) {
        $QtPrefix = $env:FOLIMERE_QT_ROOT
    } elseif ($env:QT_DIR -and (Test-Path $env:QT_DIR)) {
        $QtPrefix = $env:QT_DIR
    } elseif ($env:QTDIR -and (Test-Path $env:QTDIR)) {
        $QtPrefix = $env:QTDIR
    } elseif (Test-Path $cmakeCachePath) {
        $cacheContent = Get-Content $cmakeCachePath -ErrorAction SilentlyContinue
        $prefixLine = $cacheContent | Where-Object { $_ -match '^CMAKE_PREFIX_PATH:.*?=(.+)$' } | Select-Object -First 1
        if ($prefixLine -and $matches[1]) {
            $candidate = $matches[1].Trim()
            if (Test-Path (Join-Path $candidate "bin\windeployqt.exe")) {
                $QtPrefix = $candidate
            }
        }
        if (-not $QtPrefix) {
            $qtDirLine = $cacheContent | Where-Object { $_ -match '^Qt6_DIR:.*?=(.+)$' } | Select-Object -First 1
            if ($qtDirLine -and $matches[1]) {
                $resolved = (Resolve-Path (Join-Path $matches[1].Trim() "../../..") -ErrorAction SilentlyContinue)
                if ($resolved -and (Test-Path (Join-Path $resolved.Path "bin\windeployqt.exe"))) {
                    $QtPrefix = $resolved.Path
                }
            }
        }
    }
}

# 2. Resolve CompilerBin
if (-not $CompilerBin) {
    if ($env:FOLIMERE_MINGW_BIN -and (Test-Path $env:FOLIMERE_MINGW_BIN)) {
        $CompilerBin = $env:FOLIMERE_MINGW_BIN
    } elseif (Test-Path $cmakeCachePath) {
        $cacheContent = Get-Content $cmakeCachePath -ErrorAction SilentlyContinue
        $compilerLine = $cacheContent | Where-Object { $_ -match '^CMAKE_CXX_COMPILER:.*?=(.+)$' } | Select-Object -First 1
        if ($compilerLine -and $matches[1]) {
            $compilerFile = $matches[1].Trim()
            if (Test-Path $compilerFile) {
                $CompilerBin = Split-Path -Parent $compilerFile
            }
        }
    }
}

# 3. Fallback auto-discovery from PATH or standard directories
if (-not $QtPrefix) {
    $windeployCmd = Get-Command windeployqt.exe -ErrorAction SilentlyContinue
    if ($windeployCmd) {
        $QtPrefix = Split-Path -Parent (Split-Path -Parent $windeployCmd.Source)
    }
}

if (-not $QtPrefix) {
    $searchRoots = @('C:\Qt', 'D:\Qt', 'F:\Apps\Qt')
    foreach ($root in $searchRoots) {
        if (Test-Path $root) {
            $found = Get-ChildItem -Path $root -Directory -Recurse -Depth 2 -Filter "mingw*" -ErrorAction SilentlyContinue |
                Where-Object { Test-Path (Join-Path $_.FullName "bin\windeployqt.exe") } |
                Select-Object -First 1
            if ($found) {
                $QtPrefix = $found.FullName
                break
            }
        }
    }
}

if (-not $CompilerBin -and $QtPrefix) {
    # Check sibling Tools\mingw* directory relative to Qt installation
    $qtParent = Split-Path -Parent (Split-Path -Parent $QtPrefix)
    $candidateTools = Join-Path $qtParent "Tools"
    if (Test-Path $candidateTools) {
        $candidateCompiler = Get-ChildItem -Path $candidateTools -Directory -Filter "mingw*" -ErrorAction SilentlyContinue |
            Where-Object { Test-Path (Join-Path $_.FullName "bin\g++.exe") } |
            Select-Object -First 1
        if ($candidateCompiler) {
            $CompilerBin = Join-Path $candidateCompiler.FullName "bin"
        }
    }
}

if (-not $CompilerBin) {
    $gccCmd = Get-Command g++.exe -ErrorAction SilentlyContinue
    if ($gccCmd) {
        $CompilerBin = Split-Path -Parent $gccCmd.Source
    }
}

# 4. Validate resolved paths
if (-not $QtPrefix -or -not (Test-Path $QtPrefix)) {
    throw "Qt prefix directory could not be resolved. Specify -QtPrefix <path> or set FOLIMERE_QT_ROOT."
}

$windeployqt = Join-Path $QtPrefix "bin\windeployqt.exe"
if (-not (Test-Path $windeployqt)) {
    throw "windeployqt.exe not found at '$windeployqt'. Verify the Qt installation path."
}

$sourceExe = Join-Path $repoRoot "$BuildDir\folimere.exe"
if (-not (Test-Path $sourceExe)) {
    throw "Built binary not found at '$sourceExe'. Build folimere first (e.g. cmake --build $BuildDir)."
}

$targetDir = if ([System.IO.Path]::IsPathRooted($OutputDir)) { $OutputDir } else { Join-Path $repoRoot $OutputDir }

Write-Host "Deploying Folimere..."
Write-Host "  Source binary: $sourceExe"
Write-Host "  Output target: $targetDir"
Write-Host "  Qt prefix:     $QtPrefix"
if ($CompilerBin) {
    Write-Host "  Compiler bin:  $CompilerBin"
}

# 5. Prepare staging directory
if ($Clean -and (Test-Path $targetDir)) {
    Write-Host "  Cleaning existing destination..."
    Remove-Item -Recurse -Force $targetDir
}

if (-not (Test-Path $targetDir)) {
    New-Item -ItemType Directory -Force -Path $targetDir | Out-Null
}

Copy-Item $sourceExe (Join-Path $targetDir "folimere.exe") -Force

# 6. Run windeployqt with optimized exclusions
$previousPath = $env:PATH
try {
    $deployPath = "$QtPrefix\bin"
    if ($CompilerBin) {
        $deployPath = "$CompilerBin;$deployPath"
    }
    $env:PATH = "$deployPath;$env:PATH"

    & $windeployqt `
        --release `
        --no-translations `
        --compiler-runtime `
        --no-opengl-sw `
        --no-system-d3d-compiler `
        --no-system-dxc-compiler `
        --skip-plugin-types generic `
        --exclude-plugins qwebp,qgif `
        --add-plugin-types imageformats,iconengines,styles `
        (Join-Path $targetDir "folimere.exe")

    if ($LASTEXITCODE -ne 0) {
        throw "windeployqt exited with code $LASTEXITCODE."
    }
} finally {
    $env:PATH = $previousPath
}

# 7. Ensure compiler runtime DLLs are present
if ($CompilerBin -and (Test-Path $CompilerBin)) {
    $requiredRuntimes = @('libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll', 'libssp-0.dll')
    foreach ($dll in $requiredRuntimes) {
        $destFile = Join-Path $targetDir $dll
        $srcFile = Join-Path $CompilerBin $dll
        if (-not (Test-Path $destFile) -and (Test-Path $srcFile)) {
            Copy-Item $srcFile $destFile -Force
        }
    }
}

# 8. Include license and third-party notices for FOSS binary distribution
foreach ($rootDoc in @('COPYING', 'COPYING.LESSER', 'LICENSE', 'THIRD_PARTY_NOTICES.md')) {
    $srcDoc = Join-Path $repoRoot $rootDoc
    if (Test-Path $srcDoc) {
        Copy-Item $srcDoc (Join-Path $targetDir $rootDoc) -Force
    }
}
$noticesDir = Join-Path $targetDir "notices"
New-Item -ItemType Directory -Force -Path (Join-Path $noticesDir "hunspell"), (Join-Path $noticesDir "dictionaries"), (Join-Path $noticesDir "fluent-icons") | Out-Null
foreach ($f in @('COPYING', 'COPYING.LESSER', 'COPYING.MPL', 'license.hunspell', 'README.folimere.md')) {
    $src = Join-Path $repoRoot "third_party\hunspell\$f"
    if (Test-Path $src) { Copy-Item $src (Join-Path $noticesDir "hunspell\$f") -Force }
}
foreach ($f in @('README_en_US.txt', 'README_en_GB.txt', 'license.txt', 'README.folimere.md')) {
    $src = Join-Path $repoRoot "assets\dictionaries\$f"
    if (Test-Path $src) { Copy-Item $src (Join-Path $noticesDir "dictionaries\$f") -Force }
}
foreach ($f in @('LICENSE', 'README.md')) {
    $src = Join-Path $repoRoot "assets\icons\fluent\$f"
    if (Test-Path $src) { Copy-Item $src (Join-Path $noticesDir "fluent-icons\$f") -Force }
}

# 9. Report final size and file count
$files = Get-ChildItem -Path $targetDir -Recurse -File
$totalBytes = ($files | Measure-Object -Property Length -Sum).Sum
$totalMiB = [math]::Round($totalBytes / 1MB, 2)

Write-Host "Deployment complete:"
Write-Host "  Files deployed: $($files.Count)"
Write-Host "  Total size:     $totalMiB MB"
Write-Host "  Directory:      $targetDir"
