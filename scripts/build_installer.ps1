param(
    [string]$BuildDir = "build",
    [string]$Configuration = "Release",
    [string]$OpenCvDir = "C:\opencv\build",
    [string]$OpenCvBinDir = "",
    [string]$PortableDir = "dist\WebcamQRKeyboard-portable",
    [string]$InnoCompilerPath = "",
    [switch]$SkipPortableBuild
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

function Find-InnoCompiler {
    param([string]$RequestedPath)

    if (-not [string]::IsNullOrWhiteSpace($RequestedPath)) {
        if (Test-Path -LiteralPath $RequestedPath) {
            return $RequestedPath
        }

        throw "Inno Setup compiler was not found: $RequestedPath"
    }

    $command = Get-Command "ISCC.exe" -ErrorAction SilentlyContinue
    if ($null -ne $command) {
        return $command.Source
    }

    $programFilesX86 = [Environment]::GetEnvironmentVariable("ProgramFiles(x86)")
    $programFiles = [Environment]::GetEnvironmentVariable("ProgramFiles")
    $candidates = @()

    if (-not [string]::IsNullOrWhiteSpace($programFilesX86)) {
        $candidates += Join-Path $programFilesX86 "Inno Setup 6\ISCC.exe"
    }

    if (-not [string]::IsNullOrWhiteSpace($programFiles)) {
        $candidates += Join-Path $programFiles "Inno Setup 6\ISCC.exe"
    }

    foreach ($candidate in $candidates) {
        if (Test-Path -LiteralPath $candidate) {
            return $candidate
        }
    }

    throw @"
Inno Setup compiler was not found.

Install Inno Setup 6, then run:
  powershell -ExecutionPolicy Bypass -File .\scripts\build_installer.ps1 -SkipPortableBuild

You can also pass the compiler path explicitly:
  powershell -ExecutionPolicy Bypass -File .\scripts\build_installer.ps1 -InnoCompilerPath "C:\Program Files (x86)\Inno Setup 6\ISCC.exe"
"@
}

$BuildPath = Get-AbsolutePath $BuildDir
$PortablePath = Get-AbsolutePath $PortableDir
$InstallerScript = Join-Path $ProjectRoot "installer\WebcamQRKeyboard.iss"

Assert-InProject $BuildPath
Assert-InProject $PortablePath

if (-not $SkipPortableBuild) {
    $packageScript = Join-Path $ProjectRoot "scripts\package_portable.ps1"
    if (-not [string]::IsNullOrWhiteSpace($OpenCvBinDir)) {
        & $packageScript `
            -BuildDir $BuildDir `
            -Configuration $Configuration `
            -OpenCvDir $OpenCvDir `
            -OpenCvBinDir $OpenCvBinDir `
            -OutputDir $PortableDir
    } else {
        & $packageScript `
            -BuildDir $BuildDir `
            -Configuration $Configuration `
            -OpenCvDir $OpenCvDir `
            -OutputDir $PortableDir
    }
    if ($LASTEXITCODE -ne 0) {
        throw "Portable package script failed with exit code $LASTEXITCODE."
    }
}

if (-not (Test-Path -LiteralPath $PortablePath)) {
    throw "Portable package was not found: $PortablePath"
}

if (-not (Test-Path -LiteralPath $InstallerScript)) {
    throw "Installer script was not found: $InstallerScript"
}

$compiler = Find-InnoCompiler $InnoCompilerPath

& $compiler $InstallerScript
if ($LASTEXITCODE -ne 0) {
    throw "Installer build failed with exit code $LASTEXITCODE."
}

Write-Host "Installer created:"
Write-Host (Join-Path $ProjectRoot "dist\installer\WebcamQRKeyboardSetup-1.1.0.exe")
