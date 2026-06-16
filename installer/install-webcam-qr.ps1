Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$AppName = "WebcamQRKeyboard"
$Version = "1.1.1"
$SourceDir = Split-Path -Parent $PSCommandPath
$PayloadZip = Join-Path $SourceDir "WebcamQRKeyboard-payload.zip"
$ProgramsDir = Join-Path $env:LOCALAPPDATA "Programs"
$InstallDir = Join-Path $ProgramsDir $AppName
$StartMenuDir = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs\$AppName"
$DesktopShortcut = Join-Path ([Environment]::GetFolderPath("Desktop")) "$AppName.lnk"
$UninstallerPath = Join-Path $ProgramsDir "$AppName-uninstall.ps1"
$ExePath = Join-Path $InstallDir "$AppName.exe"
$IconPath = Join-Path $InstallDir "assets\app.ico"

if (-not (Test-Path -LiteralPath $PayloadZip)) {
    throw "Installer payload was not found: $PayloadZip"
}

Stop-Process -Name $AppName -Force -ErrorAction SilentlyContinue
Start-Sleep -Milliseconds 400

$tempExtract = Join-Path ([System.IO.Path]::GetTempPath()) ("$AppName-install-" + [System.Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Path $tempExtract -Force | Out-Null

try {
    Expand-Archive -LiteralPath $PayloadZip -DestinationPath $tempExtract -Force

    if (Test-Path -LiteralPath $InstallDir) {
        Remove-Item -LiteralPath $InstallDir -Recurse -Force
    }

    New-Item -ItemType Directory -Path $InstallDir -Force | Out-Null
    Copy-Item -Path (Join-Path $tempExtract "*") -Destination $InstallDir -Recurse -Force
} finally {
    Remove-Item -LiteralPath $tempExtract -Recurse -Force -ErrorAction SilentlyContinue
}

$uninstaller = @'
Set-StrictMode -Version Latest
$ErrorActionPreference = "SilentlyContinue"

$AppName = "WebcamQRKeyboard"
$ProgramsDir = Join-Path $env:LOCALAPPDATA "Programs"
$InstallDir = Join-Path $ProgramsDir $AppName
$StartMenuDir = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs\$AppName"
$DesktopShortcut = Join-Path ([Environment]::GetFolderPath("Desktop")) "$AppName.lnk"

Stop-Process -Name $AppName -Force
Start-Sleep -Milliseconds 400

Remove-ItemProperty -Path "HKCU:\Software\Microsoft\Windows\CurrentVersion\Run" -Name $AppName
Remove-Item -LiteralPath $StartMenuDir -Recurse -Force
Remove-Item -LiteralPath $DesktopShortcut -Force
Remove-Item -Path "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\$AppName" -Recurse -Force
Remove-Item -LiteralPath $InstallDir -Recurse -Force
Remove-Item -LiteralPath $PSCommandPath -Force
'@

New-Item -ItemType Directory -Path $ProgramsDir -Force | Out-Null
Set-Content -LiteralPath $UninstallerPath -Value $uninstaller -Encoding ASCII

$shell = New-Object -ComObject WScript.Shell
$ShortcutIcon = if (Test-Path -LiteralPath $IconPath) { $IconPath } else { "$ExePath,0" }

New-Item -ItemType Directory -Path $StartMenuDir -Force | Out-Null

$startShortcut = $shell.CreateShortcut((Join-Path $StartMenuDir "$AppName.lnk"))
$startShortcut.TargetPath = $ExePath
$startShortcut.WorkingDirectory = $InstallDir
$startShortcut.IconLocation = $ShortcutIcon
$startShortcut.Save()

$desktop = $shell.CreateShortcut($DesktopShortcut)
$desktop.TargetPath = $ExePath
$desktop.WorkingDirectory = $InstallDir
$desktop.IconLocation = $ShortcutIcon
$desktop.Save()

$uninstallShortcut = $shell.CreateShortcut((Join-Path $StartMenuDir "Uninstall $AppName.lnk"))
$uninstallShortcut.TargetPath = "powershell.exe"
$uninstallShortcut.Arguments = "-NoProfile -ExecutionPolicy Bypass -File `"$UninstallerPath`""
$uninstallShortcut.WorkingDirectory = $ProgramsDir
$uninstallShortcut.Save()

$uninstallKey = "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\$AppName"
New-Item -Path $uninstallKey -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name "DisplayName" -Value $AppName -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name "DisplayVersion" -Value $Version -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name "Publisher" -Value $AppName -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name "InstallLocation" -Value $InstallDir -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name "DisplayIcon" -Value "$ExePath,0" -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name "UninstallString" -Value "powershell.exe -NoProfile -ExecutionPolicy Bypass -File `"$UninstallerPath`"" -PropertyType String -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name "NoModify" -Value 1 -PropertyType DWord -Force | Out-Null
New-ItemProperty -Path $uninstallKey -Name "NoRepair" -Value 1 -PropertyType DWord -Force | Out-Null

Start-Process -FilePath $ExePath -WorkingDirectory $InstallDir
$shell.Popup("$AppName installed successfully.", 5, $AppName, 64) | Out-Null
