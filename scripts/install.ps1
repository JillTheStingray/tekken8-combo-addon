# Tekken 8 Combo Addon — Install Script
# Copies the built addon and assets into the game's ReShade addons folder.
#
# Usage:
#   .\scripts\install.ps1
#   .\scripts\install.ps1 -TekkenDir "D:\Games\TEKKEN 8"

param(
    [string]$TekkenDir = "C:\Program Files (x86)\Steam\steamapps\common\TEKKEN 8",
    [string]$Config    = "RelWithDebInfo"
)

$buildOut = "$PSScriptRoot\..\build\release-x64\$Config"
$addonDir = Join-Path $TekkenDir "reshade-addons"

if (-not (Test-Path $TekkenDir)) {
    Write-Error "Tekken 8 directory not found: $TekkenDir`nUse -TekkenDir to specify the correct path."
    exit 1
}

if (-not (Test-Path $buildOut)) {
    Write-Error "Build output not found at: $buildOut`nRun 'cmake --build build/release-x64 --config RelWithDebInfo' first."
    exit 1
}

$addonFile = Join-Path $buildOut "tekken8-combo-addon.addon64"
if (-not (Test-Path $addonFile)) {
    Write-Error "addon64 not found: $addonFile"
    exit 1
}

New-Item -ItemType Directory -Force -Path $addonDir | Out-Null

Write-Host "Installing to: $addonDir"

# Copy the addon DLL
Copy-Item $addonFile -Destination $addonDir -Force
Write-Host "  Copied tekken8-combo-addon.addon64"

# Copy assets
$assetsOut = Join-Path $buildOut "tekken8-combo-addon-assets"
if (Test-Path $assetsOut) {
    Copy-Item $assetsOut -Destination $addonDir -Recurse -Force
    Write-Host "  Copied tekken8-combo-addon-assets\"
} else {
    Write-Warning "Assets folder not found at $assetsOut — put your PNG files in assets\input\ and rebuild."
}

Write-Host ""
Write-Host "Done! Launch Tekken 8 with ReShade, then press F10 to toggle the overlay."
