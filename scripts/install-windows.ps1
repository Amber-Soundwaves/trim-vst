<#
.SYNOPSIS
    Installs the Trim VST3 plug-in on Windows (latest stable release, or nightly build).

.DESCRIPTION
    Downloads Trim-Windows.zip from the latest stable release on GitHub (or from
    the "nightly" pre-release with -Nightly, or uses a local zip given with
    -ZipPath), and copies Trim.vst3 into
    C:\Program Files\Common Files\VST3. Writing there requires administrator
    rights: Windows will show a UAC prompt.

    Close Cubase before running: Windows locks the plug-in while it is loaded.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\install-windows.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\install-windows.ps1 -Nightly

.EXAMPLE
    irm https://raw.githubusercontent.com/amber-soundwaves/trim-vst/main/scripts/install-windows.ps1 | iex

.EXAMPLE
    & ([scriptblock]::Create((irm https://raw.githubusercontent.com/amber-soundwaves/trim-vst/main/scripts/install-windows.ps1))) -Nightly
#>
param(
    [string]$Repo = "amber-soundwaves/trim-vst",
    [string]$ZipPath = "",
    [switch]$Nightly
)

$ErrorActionPreference = "Stop"
$PluginName = "Trim"

if (Get-Process -Name "Cubase*" -ErrorAction SilentlyContinue) {
    Write-Host "Cubase is running. Close it and run this script again." -ForegroundColor Yellow
    exit 1
}

$work = Join-Path $env:TEMP "trim-vst-install"
if (Test-Path $work) { Remove-Item -Recurse -Force $work }
New-Item -ItemType Directory -Path $work | Out-Null

if ($ZipPath -eq "") {
    $channel = if ($Nightly) { "download/nightly" } else { "latest/download" }
    $url = "https://github.com/$Repo/releases/$channel/$PluginName-Windows.zip"
    $ZipPath = Join-Path $work "$PluginName-Windows.zip"
    Write-Host "Downloading $url"
    Invoke-WebRequest -Uri $url -OutFile $ZipPath -UseBasicParsing
}

Unblock-File -Path $ZipPath
Expand-Archive -Path $ZipPath -DestinationPath $work -Force
$src = Join-Path $work "$PluginName.vst3"
if (-not (Test-Path $src)) { throw "$PluginName.vst3 not found in the archive." }

# 64-bit Common Files folder, also when run from a 32-bit PowerShell.
$common = if ($env:CommonProgramW6432) { $env:CommonProgramW6432 } else { $env:CommonProgramFiles }
$dest = Join-Path $common "VST3"
$target = Join-Path $dest "$PluginName.vst3"

$copy = "New-Item -ItemType Directory -Force -Path '$dest' | Out-Null; " +
        "if (Test-Path '$target') { Remove-Item -Recurse -Force '$target' }; " +
        "Copy-Item -Recurse -Force '$src' '$dest'"

$isAdmin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
           ).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)

if ($isAdmin) {
    Invoke-Expression $copy
} else {
    Write-Host "Administrator rights are needed to write to $dest (UAC prompt)."
    $p = Start-Process -FilePath "powershell.exe" -Verb RunAs -Wait -PassThru `
         -ArgumentList "-NoProfile", "-ExecutionPolicy", "Bypass", "-Command", $copy
    if ($p.ExitCode -ne 0) { throw "Copy failed (exit code $($p.ExitCode))." }
}

if (-not (Test-Path $target)) { throw "Installation failed: $target not found." }
Write-Host "Installed: $target" -ForegroundColor Green
Write-Host "Start Cubase. First time: Studio > VST Plug-in Manager, rescan if needed."
