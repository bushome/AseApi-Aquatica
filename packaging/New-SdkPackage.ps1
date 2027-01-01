param(
    [Parameter(Mandatory)][string]$BinaryDirectory,
    [Parameter(Mandatory)][string]$OutputDirectory
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$source = Get-Content -LiteralPath (Join-Path $repo 'version/Core/Private/Ark/ArkBaseApi.cpp') -Raw
if ($source -notmatch 'fork_build\s*=\s*"([^"]+)"') {
    throw 'The source does not define a fork build label.'
}
$label = $Matches[1]
foreach ($dll in 'AseApi.dll', 'version.dll') {
    $version = (Get-Item -LiteralPath (Join-Path $BinaryDirectory $dll)).VersionInfo.ProductVersion
    if ($version -cne $label) { throw "$dll has product version $version, expected $label." }
}

function Add-SdkDirectory($Archive, [string]$Directory, [string]$Prefix) {
    foreach ($file in Get-ChildItem -LiteralPath $Directory -File -Recurse) {
        $relative = [IO.Path]::GetRelativePath($Directory, $file.FullName).Replace('\', '/')
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($Archive, $file.FullName, "$Prefix/$relative")
    }
}

$output = [IO.Directory]::CreateDirectory($OutputDirectory).FullName
$destination = Join-Path $output "AseApi-SDK-$label.zip"
$temporary = "$destination.$([guid]::NewGuid().ToString('N')).partial"
try {
    $archive = [IO.Compression.ZipFile]::Open($temporary, [IO.Compression.ZipArchiveMode]::Create)
    try {
        Add-SdkDirectory $archive (Join-Path $repo 'version/Core/Public') 'include'
        Add-SdkDirectory $archive (Join-Path $PSScriptRoot 'sdk/SharedLogSample') 'examples/SharedLogSample'
        foreach ($library in 'ArkApi.lib', 'AseApi.lib') {
            [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, (Join-Path $BinaryDirectory $library), "lib/$library")
        }
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, (Join-Path $PSScriptRoot 'sdk/README.md'), 'README.md')
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, (Join-Path $repo 'LICENSE'), 'LICENSE')
    }
    finally {
        $archive.Dispose()
    }
    [IO.File]::Move($temporary, $destination)
}
finally {
    if (Test-Path -LiteralPath $temporary) { Remove-Item -LiteralPath $temporary }
}
Write-Output $destination
