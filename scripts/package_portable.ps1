param(
    [string]$BuildDir = "build",
    [string]$Configuration = "Release",
    [string]$OpenCvDir = "C:\opencv\build",
    [string]$OpenCvBinDir = "",
    [string]$OutputDir = "dist\WebcamQRKeyboard-portable",
    [switch]$SkipBuild
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$ScriptDir = Split-Path -Parent $PSCommandPath
$ProjectRoot = Split-Path -Parent $ScriptDir

function Get-AbsolutePath {
    param([string]$Path)

    if ([System.IO.Path]::IsPathRooted($Path)) {
        return $Path
    }

    return Join-Path $ProjectRoot $Path
}

function Assert-InProject {
    param([string]$Path)

    $fullPath = [System.IO.Path]::GetFullPath($Path)
    $fullRoot = [System.IO.Path]::GetFullPath($ProjectRoot)

    if (-not $fullPath.StartsWith($fullRoot, [System.StringComparison]::OrdinalIgnoreCase)) {
        throw "Refusing to write outside project directory: $fullPath"
    }
}

$BuildPath = Get-AbsolutePath $BuildDir
$OutputPath = Get-AbsolutePath $OutputDir

Assert-InProject $BuildPath
Assert-InProject $OutputPath

if ([string]::IsNullOrWhiteSpace($OpenCvBinDir)) {
    $OpenCvBinDir = Join-Path $OpenCvDir "x64\vc16\bin"
}

if (-not (Test-Path -LiteralPath $OpenCvDir)) {
    throw "OpenCV_DIR does not exist: $OpenCvDir"
}

if (-not (Test-Path -LiteralPath $OpenCvBinDir)) {
    throw "OpenCV bin directory does not exist: $OpenCvBinDir"
}

if (-not $SkipBuild) {
    & cmake -B $BuildPath -S $ProjectRoot "-DOpenCV_DIR=$OpenCvDir"
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configure failed with exit code $LASTEXITCODE."
    }

    & cmake --build $BuildPath --config $Configuration
    if ($LASTEXITCODE -ne 0) {
        throw "CMake build failed with exit code $LASTEXITCODE."
    }
}

$ExePath = Join-Path $BuildPath "$Configuration\WebcamQRKeyboard.exe"
if (-not (Test-Path -LiteralPath $ExePath)) {
    throw "Executable was not found: $ExePath"
}

if (Test-Path -LiteralPath $OutputPath) {
    Remove-Item -LiteralPath $OutputPath -Recurse -Force
}

New-Item -ItemType Directory -Path $OutputPath | Out-Null

Copy-Item -LiteralPath $ExePath -Destination $OutputPath

$OpenCvDlls = @(
    "opencv_world4120.dll",
    "opencv_videoio_ffmpeg4120_64.dll"
)

foreach ($dll in $OpenCvDlls) {
    $source = Join-Path $OpenCvBinDir $dll
    if (-not (Test-Path -LiteralPath $source)) {
        throw "Required OpenCV DLL was not found: $source"
    }

    Copy-Item -LiteralPath $source -Destination $OutputPath
}

$VisualCppRuntimeDlls = @(
    "vcruntime140.dll",
    "vcruntime140_1.dll",
    "msvcp140.dll",
    "msvcp140_1.dll",
    "msvcp140_2.dll",
    "msvcp140_atomic_wait.dll",
    "msvcp140_codecvt_ids.dll",
    "concrt140.dll"
)

$SystemDllDir = Join-Path $env:WINDIR "System32"
foreach ($dll in $VisualCppRuntimeDlls) {
    $source = Join-Path $SystemDllDir $dll
    if (-not (Test-Path -LiteralPath $source)) {
        throw "Required Visual C++ runtime DLL was not found: $source"
    }

    Copy-Item -LiteralPath $source -Destination $OutputPath
}

$AssetsPath = Join-Path $ProjectRoot "assets"
if (Test-Path -LiteralPath $AssetsPath) {
    Copy-Item -LiteralPath $AssetsPath -Destination $OutputPath -Recurse
}

$StartBat = @"
@echo off
setlocal
set "APP_DIR=%~dp0"
set "PATH=%APP_DIR%;%PATH%"
start "" "%APP_DIR%WebcamQRKeyboard.exe"
endlocal
"@

Set-Content -Path (Join-Path $OutputPath "start-webcam-qr.bat") -Value $StartBat -Encoding ASCII

$PortableReadme = @"
WebcamQRKeyboard Portable
=========================

1. Run start-webcam-qr.bat.
2. Activate Excel, Word, Notepad, or another target field.
3. Use Ctrl+Alt+Q, the tray icon, or the floating QR button.
4. Scan a QR code. The text is typed into the target window and Enter is pressed.

Notes:
- Use the tray menu Camera option to choose Auto or Camera 0 through Camera 5.
  The selected camera is saved as the default.
- To use a custom floating button image, put it in:
  assets\floating_scan.png
- The floating button position and visibility are saved in:
  %APPDATA%\WebcamQRKeyboard\settings.ini
- This package includes the OpenCV and Visual C++ runtime DLLs needed by the app.
"@

Set-Content -Path (Join-Path $OutputPath "README.txt") -Value $PortableReadme -Encoding ASCII

Write-Host "Portable package created:"
Write-Host $OutputPath
