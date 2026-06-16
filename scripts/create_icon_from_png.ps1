param(
    [string]$SourcePng = "assets\floating_scan.png",
    [string]$OutputIco = "assets\app.ico",
    [int]$Size = 256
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

$SourcePath = Get-AbsolutePath $SourcePng
$OutputPath = Get-AbsolutePath $OutputIco
$OutputDir = Split-Path -Parent $OutputPath

if (-not (Test-Path -LiteralPath $SourcePath)) {
    throw "Source PNG was not found: $SourcePath"
}

New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null

Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class NativeIcon {
    [DllImport("user32.dll", SetLastError = true)]
    public static extern bool DestroyIcon(IntPtr hIcon);
}
"@

$sourceImage = [System.Drawing.Image]::FromFile($SourcePath)
try {
    $bitmap = New-Object System.Drawing.Bitmap $Size, $Size
    try {
        $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
        try {
            $graphics.Clear([System.Drawing.Color]::Transparent)
            $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
            $graphics.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality
            $graphics.DrawImage($sourceImage, 0, 0, $Size, $Size)
        } finally {
            $graphics.Dispose()
        }

        $iconHandle = $bitmap.GetHicon()
        try {
            $icon = [System.Drawing.Icon]::FromHandle($iconHandle)
            try {
                $stream = [System.IO.File]::Open($OutputPath, [System.IO.FileMode]::Create)
                try {
                    $icon.Save($stream)
                } finally {
                    $stream.Dispose()
                }
            } finally {
                $icon.Dispose()
            }
        } finally {
            [NativeIcon]::DestroyIcon($iconHandle) | Out-Null
        }
    } finally {
        $bitmap.Dispose()
    }
} finally {
    $sourceImage.Dispose()
}

Write-Host "Icon created:"
Write-Host $OutputPath
