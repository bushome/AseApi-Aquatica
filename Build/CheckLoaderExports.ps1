# Checks that every export the loader (version.dll) passes on exists in AseApi.dll. A missing one would only show up
# when a plugin that uses it fails to load.
param(
    [Parameter(Mandatory = $true)][string]$Loader,
    [Parameter(Mandatory = $true)][string]$Api,
    [Parameter(Mandatory = $true)][string]$ImportLibrary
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
        [pscustomobject]@{ Name = $name; Target = $target; Address = $address }
    }
}

$apiNames = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::Ordinal)
foreach ($export in Read-Exports $Api) { [void]$apiNames.Add($export.Name) }
if (!$apiNames.Contains('AseApiStart')) { throw 'AseApi.dll does not export AseApiStart.' }

# The API's names are decorated C++ names, the real version.dll functions have plain ones
$passedOn = @(Read-Exports $Loader | Where-Object { $_.Name.StartsWith('?') })
if ($passedOn.Count -ne 88) { throw "version.dll has $($passedOn.Count) API exports instead of 88." }
$bad = @($passedOn | Where-Object { !$apiNames.Contains($_.Name) })
if ($bad.Count -gt 0) { throw "version.dll passes on exports that AseApi.dll doesn't have: $(($bad | ForEach-Object { $_.Name }) -join ', ')" }
# Plugins with their own import lookup (Themida) can't follow forwarders, so every function has to be real code
$forwarded = @($passedOn | Where-Object { $_.Target -and !$_.Name.StartsWith('??_7') })
if ($forwarded.Count -gt 0) { throw "version.dll exports functions as forwarders: $(($forwarded | ForEach-Object { $_.Name }) -join ', ')" }
$shared = @($passedOn | Group-Object Address | Where-Object { $_.Count -gt 1 })
if ($shared.Count -gt 0) { throw "Several API exports in version.dll share one address: $(($shared[0].Group | ForEach-Object { $_.Name }) -join ', ')" }
# A plugin has to import the API by name: the ordinals are different in the official AseApi
$lib = [IO.File]::ReadAllBytes($ImportLibrary)
$byName = 0
for ($at = 8; $at + 60 -le $lib.Length; ) {
    $size = [int][Text.Encoding]::ASCII.GetString($lib, $at + 48, 10).Trim()
    $m = $at + 60
    # A short import entry: 0, FFFF, ... type at 18, then the symbol name
    if ($size -gt 20 -and [BitConverter]::ToUInt32($lib, $m) -eq 4294901760 -and $lib[$m + 20] -eq 0x3F) {
        if ((([BitConverter]::ToUInt16($lib, $m + 18) -shr 2) -band 7) -eq 0) {
            $end = [Array]::IndexOf($lib, [byte]0, $m + 20)
            throw "ArkApi.lib imports by ordinal: $([Text.Encoding]::ASCII.GetString($lib, $m + 20, $end - $m - 20)). Remove its ordinal from version.def."
        }
        $byName++
    }
    $at = $m + $size + ($size % 2)
}
if ($byName -ne 88) { throw "ArkApi.lib has $byName API imports by name instead of 88." }
Write-Output "version.dll passes $($passedOn.Count) exports on to AseApi.dll; all of them exist. ArkApi.lib imports them by name."
