param(
    [Parameter(Mandatory = $true)][string]$Source,
    [Parameter(Mandatory = $true)][string]$Output,
    [Parameter(Mandatory = $true)][string]$Description,
    [Parameter(Mandatory = $true)][string]$FileName
)
$ErrorActionPreference = 'Stop'
$raw = [IO.File]::ReadAllText($Source)
$match = [regex]::Match($raw, 'fork_build\s*=\s*"(?<label>(?<major>\d+)\.(?<minor>\d+)-(?<line>bb|pa)\.(?<build>\d+))"')
if (!$match.Success) { throw "Missing fork_build label (3.56-bb.<n> or 3.56-pa.<n>) in $Source." }
$label = $match.Groups['label'].Value
# The file version is numbers only: 3.56-bb.2 becomes 3.56.0.2. The product version keeps the label.
$parts = @($match.Groups['major'].Value, $match.Groups['minor'].Value, '0', $match.Groups['build'].Value)
foreach ($part in $parts) {
    if ([long]$part -gt 65535) { throw "Version component exceeds 65535 in $Source." }
}
$fixedVersion = ($parts | ForEach-Object { [int]$_ }) -join ','
$fileVersion = $parts -join '.'
$game = if ($match.Groups['line'].Value -ceq 'bb') { 'Aquatica' } else { 'pre-Aquatica' }
$resource = @"
#include <winver.h>

1 VERSIONINFO
 FILEVERSION $fixedVersion
 PRODUCTVERSION $fixedVersion
 FILEFLAGSMASK VS_FFI_FILEFLAGSMASK
 FILEFLAGS 0
 FILEOS VOS_NT_WINDOWS32
 FILETYPE VFT_DLL
 FILESUBTYPE 0
BEGIN
    BLOCK "StringFileInfo"
    BEGIN
        BLOCK "040904b0"
        BEGIN
            VALUE "FileDescription", "$Description (ARK: Survival Evolved, $game build)"
            VALUE "FileVersion", "$fileVersion"
            VALUE "InternalName", "$Description"
            VALUE "OriginalFilename", "$FileName"
            VALUE "ProductName", "AseApi - independently maintained fork"
            VALUE "ProductVersion", "$label"
        END
    END
    BLOCK "VarFileInfo"
    BEGIN
        VALUE "Translation", 0x0409, 1200
    END
END
"@
[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Output)) | Out-Null
if (!(Test-Path -LiteralPath $Output) -or [IO.File]::ReadAllText($Output) -cne $resource) {
    [IO.File]::WriteAllText($Output, $resource, [Text.Encoding]::Unicode)
}
