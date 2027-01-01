# AseApi 3.56-bb.5

This Windows x64 build targets Aquatica. API compatibility remains **3.56**.

## Changes

- The shared logger uses fmt 12.2.1 and spdlog 1.17.0. Existing plugin DLLs can keep their current logger and import library.
- Plugins can opt into modern fmt or spdlog and send formatted messages to the server log through `Logger/SharedLog.h`. The SDK includes the public headers, both import libraries and a sample pinned to fmt 12.2.1. [Plugin logging guide](https://github.com/bushome/AseApi-Aquatica/blob/v3.56-bb.5/docs/changes/logging-library.md)
- PCRE2 is pinned to 10.50.
- The default `FlushLogsImmediately: true` flushes info and higher. With the setting off, warnings and higher flush immediately and the game timer flushes pending info. Legacy and modern logging use the same policy.

The migration passed the startup, deferred-flush and automatic plugin reload checks on the matching ASE test server. The release build was rebuilt with the new fork label and checked against the existing export and loader contracts.

## Install

1. Stop the server and extract `AseApi-3.56-bb.5.zip` into `ShooterGame/Binaries/Win64`. Keep your existing API and Permissions configuration files.
2. Keep a current Visual C++ x64 runtime and `msdia140.dll` in `Win64`. The logging runtime uses `msvcp140_atomic_wait.dll` from the Visual C++ runtime.
3. Start the server and look for `ARK: Server Api V3.56` and fork build `3.56-bb.5` in the API log.

Download `AseApi-SDK-3.56-bb.5.zip` for plugin development. Use `SHA256SUMS.txt` to verify the downloads.
