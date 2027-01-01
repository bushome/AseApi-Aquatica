# Logging with the ASE SDK

Both ASE forks use fmt 12.2.1 and spdlog 1.17.0 in the API runtime. API
compatibility stays at 3.56. The SDK retains spdlog 0.16.2, fmt 4.1.0 and
`<Logger/Logger.h>` for plugins built against the original logging interface.
Their sinks write to the same server log as the API.

## Keep the existing logging calls

Existing plugin binaries keep using their current logger. To rebuild a legacy
plugin, keep `<Logger/Logger.h>`, `Log::Get().Init("MyPlugin")`, and
`Log::GetLog()` with the same import library. That path also supports official
AseApi 3.56 when the plugin uses only its exports.

## Use modern fmt and spdlog

1. Define `ASEAPI_SHARED_LOG_ONLY` for the whole plugin project. This makes
   `FString::Format` use modern fmt and prevents the game headers from importing
   the bundled logger. Replace explicit includes of `<Logger/Logger.h>` with
   `<Logger/SharedLog.h>`.
2. Add `fmt` to the plugin's vcpkg manifest. Use fmt 12.2.1 from the
   [API manifest's baseline](../../version/vcpkg.json). Add spdlog 1.17.0 if the
   plugin uses spdlog directly. With compiled spdlog and MSBuild, define
   `SPDLOG_COMPILED_LIB` and `SPDLOG_FMT_EXTERNAL`. Use `x64-windows-static-md`
   to link the libraries statically while sharing the MSVC runtime.
3. Link the updated `AseApi.lib` from the SDK for the server branch you target.
   `WriteSharedLog` requires a runtime build that exports `AseApiLogMessage`.

```cpp
#include <fmt/format.h>
#include <Logger/SharedLog.h>

void LogLoadedEntries(int count)
{
    AseApi::Logging::WriteSharedLog(AseApi::Logging::SharedLogLevel::Info,
        "MyPlugin", fmt::format("Loaded {} entries", count));
}
```

`WriteSharedLog` accepts formatted UTF-8 text and returns whether the file
write succeeded. If a plugin already uses modern spdlog, it can pass the
logger name, level and formatted text to this call from its own sink. The API
adds the timestamp and severity and handles the file and console output.

## Flush and console settings

Both logging paths follow the settings under `settings` in `config.json`.
`FlushLogsImmediately` defaults to `true` and flushes the file for info and
higher. At `false`, warnings and higher flush immediately and the server timer
flushes pending records. `AsyncConsoleLog` controls whether console writes
run on the background thread. Details on how console logging behaves are in
[Console log lines written on a background thread](async-console-log.md).
