#Requires -Version 5.0
<#
.SYNOPSIS
    Removes Svelte language support from Notepad++

.DESCRIPTION
    Removes the files that install.ps1 copied. Takes the same -NppDir and
    -ConfigDir parameters.
#>

[CmdletBinding()]
param(
    [string]$NppDir,
    [string]$ConfigDir
)

& (Join-Path $PSScriptRoot 'install.ps1') -Uninstall @PSBoundParameters
