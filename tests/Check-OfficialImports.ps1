<#
.SYNOPSIS
  Checks that a plugin DLL imports only functions the official AseApi 3.56 exports.

.DESCRIPTION
  Lists what the plugin imports from version.dll (the AseApi DLL) with dumpbin, and compares it with
  docs/reference/official-aseapi-3.56-exports.txt. A plugin that passes loads on the official AseApi as well as on
  this repository's builds. Run from an x64 Developer PowerShell (dumpbin comes with Visual Studio's C++ tools).

.EXAMPLE
  ./tests/Check-OfficialImports.ps1 -Plugin path\to\ArkShop.dll
#>
param(
    [Parameter(Mandatory = $true)][string]$Plugin,
    [string]$ExportList = (Join-Path $PSScriptRoot '..\docs\reference\official-aseapi-3.56-exports.txt')
)

$ErrorActionPreference = 'Stop'
if (-not (Get-Command dumpbin -ErrorAction SilentlyContinue)) { throw 'dumpbin not found. Run this from an x64 Developer PowerShell.' }

$official = Get-Content $ExportList | Where-Object { $_.Trim() } | ForEach-Object { $_.Trim() }
$lines = & dumpbin /nologo /imports $Plugin

$imports = @()
$inApi = $false
foreach ($line in $lines) {
    if ($line -match '^\s{4}(\S+\.dll)\s*$') { $inApi = ($Matches[1] -ieq 'version.dll'); continue }
    if ($inApi -and $line -match '^\s+[0-9A-Fa-f]+\s+(\S+)\s*$') { $imports += $Matches[1] }
}

if ($imports.Count -eq 0) { Write-Host "No imports from version.dll found in $Plugin."; exit 0 }

$missing = $imports | Where-Object { $official -notcontains $_ }
Write-Host "$($imports.Count) imports from version.dll; $($imports.Count - @($missing).Count) are in the official 3.56 export list."
if ($missing) {
    Write-Host 'Not exported by the official AseApi 3.56:'
    $missing | ForEach-Object { Write-Host "  $_" }
    exit 1
}
Write-Host 'All imports are in the official export list.'
