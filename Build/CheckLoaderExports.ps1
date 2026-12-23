# Checks that every export the loader (version.dll) passes on exists in AseApi.dll. A missing one would only show up
# when a plugin that uses it fails to load.
param(
    [Parameter(Mandatory = $true)][string]$Loader,
    [Parameter(Mandatory = $true)][string]$Api
)
$ErrorActionPreference = 'Stop'

function Read-Exports([string]$Path) {
    $bytes = [IO.File]::ReadAllBytes($Path)
    $pe = [BitConverter]::ToInt32($bytes, 0x3C)
    if ([BitConverter]::ToUInt16($bytes, $pe + 24) -ne 0x20B) { throw "$Path is not a 64-bit DLL." }
    $sections = [BitConverter]::ToUInt16($bytes, $pe + 6)
    $table = $pe + 24 + [BitConverter]::ToUInt16($bytes, $pe + 20)
    $offset = {
        param([uint32]$rva)
        for ($i = 0; $i -lt $sections; $i++) {
            $s = $table + 40 * $i
            $start = [BitConverter]::ToUInt32($bytes, $s + 12)
            if ($rva -ge $start -and $rva -lt $start + [BitConverter]::ToUInt32($bytes, $s + 16)) {
                return [int]($rva - $start + [BitConverter]::ToUInt32($bytes, $s + 20))
            }
        }
        throw "Bad address in $Path."
    }
    $text = {
        param([int]$at)
        $end = [Array]::IndexOf($bytes, [byte]0, $at)
        [Text.Encoding]::ASCII.GetString($bytes, $at, $end - $at)
    }
    $directory = [BitConverter]::ToUInt32($bytes, $pe + 136)
    $size = [BitConverter]::ToUInt32($bytes, $pe + 140)
    if ($directory -eq 0) { throw "$Path has no exports." }
    $d = & $offset $directory
    $count = [BitConverter]::ToUInt32($bytes, $d + 24)
    $functions = & $offset ([BitConverter]::ToUInt32($bytes, $d + 28))
    $names = & $offset ([BitConverter]::ToUInt32($bytes, $d + 32))
    $ordinals = & $offset ([BitConverter]::ToUInt32($bytes, $d + 36))
    for ($i = 0; $i -lt $count; $i++) {
        $name = & $text (& $offset ([BitConverter]::ToUInt32($bytes, $names + 4 * $i)))
        $address = [BitConverter]::ToUInt32($bytes, $functions + 4 * [BitConverter]::ToUInt16($bytes, $ordinals + 2 * $i))
        $target = $null
        if ($address -ge $directory -and $address -lt $directory + $size) { $target = & $text (& $offset $address) }
        [pscustomobject]@{ Name = $name; Target = $target }
    }
}

$apiNames = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
foreach ($export in Read-Exports $Api) { [void]$apiNames.Add($export.Name) }
if (!$apiNames.Contains('AseApiStart')) { throw 'AseApi.dll does not export AseApiStart.' }

$passedOn = @(Read-Exports $Loader | Where-Object { $_.Target })
if ($passedOn.Count -eq 0) { throw 'version.dll passes no exports on to AseApi.dll.' }
$bad = @($passedOn | Where-Object { $_.Target -cne "AseApi.$($_.Name)" -or !$apiNames.Contains($_.Name) })
if ($bad.Count -gt 0) { throw "version.dll passes on exports that AseApi.dll doesn't have: $(($bad | ForEach-Object { $_.Name }) -join ', ')" }
Write-Output "version.dll passes $($passedOn.Count) exports on to AseApi.dll; all of them exist."
