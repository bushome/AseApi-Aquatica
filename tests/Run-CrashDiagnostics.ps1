$ErrorActionPreference = 'Stop'

Get-Command cl.exe -ErrorAction Stop | Out-Null
$private = Join-Path $PSScriptRoot '..\version\Core\Private'
$public = Join-Path $PSScriptRoot '..\version\Core\Public'
$harness = Join-Path $PSScriptRoot 'CrashDiagnosticsTests.cpp'
$output = Join-Path ([System.IO.Path]::GetTempPath()) ("AseApi-CrashDiagnostics-" + [Guid]::NewGuid())
New-Item -ItemType Directory -Path $output | Out-Null

Push-Location $output
try {
    $compilerArgs = @(
        '/nologo', '/EHsc', '/MD', '/O2', '/std:c++20', '/utf-8', '/DARK_GAME', '/DARK_EXPORTS', '/DWIN32'
        '/DUNICODE', '/D_UNICODE', '/D_DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR', "/I$public", "/I$private"
        $harness, (Join-Path $private 'CrashDiagnostics.cpp'), '/FeCrashDiagnosticsTests.exe'
    )
    & cl.exe @compilerArgs
    if ($LASTEXITCODE -ne 0) {
        throw "Compiling the crash diagnostics tests exited with code $LASTEXITCODE."
    }

    foreach ($mode in 'enabled', 'disabled', 'missing', 'attach-failed') {
        & .\CrashDiagnosticsTests.exe (Join-Path $output $mode) $mode
        if ($LASTEXITCODE -ne 0) {
            throw "The $mode crash diagnostics test exited with code $LASTEXITCODE."
        }
    }
    "Crash diagnostics test output is in $output"
}
finally {
    Pop-Location
}

