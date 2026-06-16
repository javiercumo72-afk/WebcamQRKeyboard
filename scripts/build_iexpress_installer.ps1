param(
    [string]$BuildDir = "build",
    [string]$Configuration = "Release",
    [string]$OpenCvDir = "C:\opencv\build",
    [string]$OpenCvBinDir = "",
    [string]$PortableDir = "dist\WebcamQRKeyboard-portable",
    [string]$OutputDir = "dist\installer",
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

$PortablePath = Get-AbsolutePath $PortableDir
$OutputPath = Get-AbsolutePath $OutputDir
$WorkPath = Join-Path $OutputPath "iexpress-work"
$PayloadZip = Join-Path $WorkPath "WebcamQRKeyboard-payload.zip"
$SedPath = Join-Path $WorkPath "WebcamQRKeyboard.sed"
$SetupPath = Join-Path $OutputPath "WebcamQRKeyboardSetup-iexpress-1.1.1.exe"
$IExpressPath = Join-Path $env:WINDIR "System32\iexpress.exe"

Assert-InProject $PortablePath
Assert-InProject $OutputPath

if (-not (Test-Path -LiteralPath $IExpressPath)) {
    throw "IExpress was not found: $IExpressPath"
}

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

if (Test-Path -LiteralPath $WorkPath) {
    Remove-Item -LiteralPath $WorkPath -Recurse -Force
}

New-Item -ItemType Directory -Path $WorkPath -Force | Out-Null

Copy-Item -LiteralPath (Join-Path $ProjectRoot "installer\run-installer.bat") -Destination $WorkPath
Copy-Item -LiteralPath (Join-Path $ProjectRoot "installer\install-webcam-qr.ps1") -Destination $WorkPath
Compress-Archive -Path (Join-Path $PortablePath "*") -DestinationPath $PayloadZip -Force

$sed = @"
[Version]
Class=IEXPRESS
SEDVersion=3

[Options]
PackagePurpose=InstallApp
ShowInstallProgramWindow=0
HideExtractAnimation=1
UseLongFileName=1
InsideCompressed=0
CAB_FixedSize=0
CAB_ResvCodeSigning=0
RebootMode=N
InstallPrompt=%InstallPrompt%
DisplayLicense=%DisplayLicense%
FinishMessage=%FinishMessage%
TargetName=%TargetName%
FriendlyName=%FriendlyName%
AppLaunched=%AppLaunched%
PostInstallCmd=%PostInstallCmd%
AdminQuietInstCmd=%AdminQuietInstCmd%
UserQuietInstCmd=%UserQuietInstCmd%
SourceFiles=SourceFiles

[Strings]
InstallPrompt=
DisplayLicense=
FinishMessage=WebcamQRKeyboard installed.
TargetName=$SetupPath
FriendlyName=WebcamQRKeyboard Setup
AppLaunched=cmd.exe /c run-installer.bat
PostInstallCmd=<None>
AdminQuietInstCmd=
UserQuietInstCmd=
FILE0=run-installer.bat
FILE1=install-webcam-qr.ps1
FILE2=WebcamQRKeyboard-payload.zip

[SourceFiles]
SourceFiles0=$WorkPath\

[SourceFiles0]
%FILE0%=
%FILE1%=
%FILE2%=
"@

Set-Content -LiteralPath $SedPath -Value $sed -Encoding ASCII

Remove-Item -LiteralPath $SetupPath -Force -ErrorAction SilentlyContinue

$process = Start-Process `
    -FilePath $IExpressPath `
    -ArgumentList @("/N", "/Q", $SedPath) `
    -WorkingDirectory $WorkPath `
    -WindowStyle Hidden `
    -Wait `
    -PassThru
$iexpressExitCode = $process.ExitCode

if (-not (Test-Path -LiteralPath $SetupPath)) {
    throw "Installer was not created. IExpress exit code: $iexpressExitCode. Expected: $SetupPath"
}

Get-ChildItem -Path $OutputPath -Filter "~WebcamQRKeyboardSetup-iexpress-1.1.1.*" |
    Remove-Item -Force -ErrorAction SilentlyContinue

if ($iexpressExitCode -ne 0) {
    Write-Warning "IExpress returned exit code $iexpressExitCode, but the installer file was created."
}

Remove-Item -LiteralPath $WorkPath -Recurse -Force -ErrorAction SilentlyContinue

Write-Host "Installer created:"
Write-Host $SetupPath
