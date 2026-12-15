#Requires -Version 5.0
<#
.SYNOPSIS
    Installs (or removes) Svelte language support for Notepad++

.DESCRIPTION
    Copies the UDL files into the userDefineLangs folder of the Notepad++
    settings and the autocomplete file into the autoCompletion folder next
    to notepad++.exe. Notepad++ reads both at startup, so restart it
    afterwards.

.PARAMETER Theme
    'Both' (default), 'Dark' or 'Light'. With both variants installed,
    Notepad++ uses the dark one in dark mode and the light one otherwise.
    Pick a single variant if you use a dark theme without dark mode.

.PARAMETER NppDir
    Folder that contains notepad++.exe. Found through the registry if omitted.

.PARAMETER ConfigDir
    Notepad++ settings folder. Default: %APPDATA%\Notepad++, or NppDir for a
    portable copy (doLocalConf.xml). Set it if you use cloud settings or
    start Notepad++ with -settingsDir.

.PARAMETER Uninstall
    Remove the files instead of installing them.

.EXAMPLE
    .\install.ps1
    .\install.ps1 -Theme Light
    .\install.ps1 -NppDir 'D:\Tools\Notepad++'
#>

[CmdletBinding()]
param(
    [ValidateSet('Both', 'Dark', 'Light')]
    [string]$Theme = 'Both',
    [string]$NppDir,
    [string]$ConfigDir,
    [switch]$Uninstall
)

$ErrorActionPreference = 'Stop'

$RepoRoot = Split-Path -Parent $PSScriptRoot

# One entry per variant. The autocomplete file must be named after the
# <UserLang name="..."> of the UDL, so the light variant gets its own copy.
$Variants = @(
    @{ Theme = 'Dark';  Source = 'udl\Svelte.xml';       Udl = 'Svelte.udl.xml';       AutoComplete = 'Svelte.xml' }
    @{ Theme = 'Light'; Source = 'udl\Svelte-Light.xml'; Udl = 'Svelte-Light.udl.xml'; AutoComplete = 'Svelte Light.xml' }
)
$AutoCompleteSource = Join-Path $RepoRoot 'autocomplete\Svelte.xml'

function Find-NppDir {
    $candidates = @()
    foreach ($key in 'HKLM:\SOFTWARE\Notepad++', 'HKLM:\SOFTWARE\WOW6432Node\Notepad++') {
        $item = Get-Item -Path $key -ErrorAction SilentlyContinue
        if ($item) { $candidates += $item.GetValue('') }
    }
    $candidates += "$env:ProgramFiles\Notepad++"
    if (${env:ProgramFiles(x86)}) { $candidates += "${env:ProgramFiles(x86)}\Notepad++" }

    foreach ($dir in $candidates) {
        if ($dir -and (Test-Path (Join-Path $dir 'notepad++.exe'))) { return $dir }
    }
    return $null
}

$script:Failed = 0

function Remove-IfPresent([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path)) { return }
    try {
        Remove-Item -LiteralPath $Path -Force
        Write-Host "[OK] Removed: $Path" -ForegroundColor Green
    } catch {
        $script:Failed++
        Write-Warning "Could not remove $Path (try an elevated PowerShell): $($_.Exception.Message)"
    }
}

function Copy-Checked([string]$Source, [string]$Target) {
    try {
        $targetDir = Split-Path -Parent $Target
        if (-not (Test-Path -LiteralPath $targetDir)) {
            New-Item -ItemType Directory -Path $targetDir -Force | Out-Null
        }
        Copy-Item -LiteralPath $Source -Destination $Target -Force
        Write-Host "[OK] Installed: $Target" -ForegroundColor Green
    } catch {
        $script:Failed++
        Write-Warning "Could not write $Target (try an elevated PowerShell): $($_.Exception.Message)"
    }
}

Write-Host 'Svelte support for Notepad++' -ForegroundColor Cyan

if (-not $NppDir) { $NppDir = Find-NppDir }
if ($NppDir -and -not (Test-Path (Join-Path $NppDir 'notepad++.exe'))) {
    Write-Error "notepad++.exe not found in: $NppDir"
}
if (-not $ConfigDir) {
    if ($NppDir -and (Test-Path (Join-Path $NppDir 'doLocalConf.xml'))) {
        $ConfigDir = $NppDir
    } else {
        $ConfigDir = Join-Path $env:APPDATA 'Notepad++'
    }
}

$UdlDir = Join-Path $ConfigDir 'userDefineLangs'
Write-Host "Settings folder: $ConfigDir" -ForegroundColor Gray
if ($NppDir) {
    $AutoCompleteDir = Join-Path $NppDir 'autoCompletion'
    Write-Host "Notepad++ folder: $NppDir" -ForegroundColor Gray
} else {
    $AutoCompleteDir = $null
    Write-Warning 'Notepad++ folder not found: skipping autocomplete. Pass -NppDir to set it.'
}

foreach ($variant in $Variants) {
    $udlTarget = Join-Path $UdlDir $variant.Udl
    $wanted = (-not $Uninstall) -and ($Theme -in 'Both', $variant.Theme)

    if ($wanted) {
        Copy-Checked (Join-Path $RepoRoot $variant.Source) $udlTarget
    } else {
        # also clears the other variant when a single theme is requested
        Remove-IfPresent $udlTarget
    }

    if ($AutoCompleteDir) {
        $autoCompleteTarget = Join-Path $AutoCompleteDir $variant.AutoComplete
        if ($wanted) {
            Copy-Checked $AutoCompleteSource $autoCompleteTarget
        } else {
            Remove-IfPresent $autoCompleteTarget
        }
    }
}

# Versions up to 0.1.0 put the autocomplete file here when they did not find
# the Notepad++ folder. Notepad++ never reads this location.
Remove-IfPresent (Join-Path $ConfigDir 'plugins\APIs\Svelte.xml')

Write-Host ''
if (Get-Process -Name 'notepad++' -ErrorAction SilentlyContinue) {
    Write-Host 'Notepad++ is running: restart it to apply the change.' -ForegroundColor Yellow
}
if ($script:Failed -gt 0) {
    Write-Warning "$($script:Failed) file(s) could not be changed, see above."
    exit 1
}
if ($Uninstall) {
    Write-Host 'Done.' -ForegroundColor Green
} else {
    Write-Host 'Done. Open a .svelte file in Notepad++.' -ForegroundColor Green
    Write-Host 'Autocomplete is switched on under Settings > Preferences > Auto-Completion.' -ForegroundColor Gray
}
