param(
    [Parameter(Mandatory)][string]$Dumpbin,
    [Parameter(Mandatory)][string]$Dll
)

$ErrorActionPreference = 'Stop'
$baseline = Join-Path $PSScriptRoot 'AseApi-3.56-exports.txt'
$expected = @(Get-Content -LiteralPath $baseline) + '90 AseApiLogMessage'
$dump = & $Dumpbin /nologo /exports $Dll
if ($LASTEXITCODE -ne 0) {
    throw "dumpbin /exports failed for $Dll with exit code $LASTEXITCODE."
}

# Compare each exact PE name and its ordinal. dumpbin may append undecorated names.
$nameCount = $null
$functionCount = $null
$actual = @(foreach ($line in $dump) {
    if ($line -cmatch '^\s*(\d+) number of names\s*$') {
        $nameCount = [int]$Matches[1]
    }
    if ($line -cmatch '^\s*(\d+) number of functions\s*$') {
        $functionCount = [int]$Matches[1]
    }
    if ($line -cmatch '^\s*(\d+)\s+[0-9A-F]+\s+[0-9A-F]{8}\s+(\S+)') {
        "$($Matches[1]) $($Matches[2])"
    }
})
if ($actual.Count -ne $nameCount -or $functionCount -ne $expected.Count) {
    throw "Unexpected export counts in ${Dll}: parsed $($actual.Count), $nameCount named, $functionCount total."
}

$difference = Compare-Object -ReferenceObject $expected -DifferenceObject $actual -CaseSensitive
if ($difference) {
    $entries = $difference | ForEach-Object {
        if ($_.SideIndicator -eq '<=') { "Missing: $($_.InputObject)" }
        else { "Unexpected: $($_.InputObject)" }
    }
    throw ($entries -join [Environment]::NewLine)
}
Write-Host 'AseApi preserves all 89 v3.56 export names and ordinals and adds AseApiLogMessage at ordinal 90.'
