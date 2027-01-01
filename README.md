# AseApi (Aquatica)

Server API for **ARK: Survival Evolved** dedicated servers: loads C++ plugins and gives them access to the game's functions and data. This repository targets the **current Aquatica build** of the ASE dedicated server.

This is an independently maintained fork of [ArkServerApi/AseApi](https://github.com/ArkServerApi/AseApi), based on 3.56. It is not affiliated with the ArkServerApi team, and the changes in it are maintained here, separately from the upstream project.

## Which repository to use

| ASE dedicated server build | Repository |
|---|---|
| Aquatica (current Steam build, v361.7) | this one |
| Pre-Aquatica (Steam `preaquatica` branch) | [bushome/AseApi](https://github.com/bushome/AseApi) |

The two lines share the runtime and non-game headers; game declarations are checked against each build's own PDB. On a build it doesn't target, a function missing from the server is logged and its hook is not installed, so features that rely on it will not work there.

## Requirement: a current Visual C++ runtime

The API is built with Visual Studio 2026 and needs the x64 Visual C++ runtime, version 14.44 or later, in `ShooterGame\Binaries\Win64`: `msvcp140*.dll` (including `msvcp140_atomic_wait.dll`), `vcruntime140*.dll` and `concrt140.dll`, from the latest Visual C++ Redistributable or a Visual Studio 2026 install. The server loads the runtime files in its own folder instead of the system's, and an ASE install can still carry old ones (the `preaquatica` branch ships the 2018 runtime, 14.16).

With a runtime that is too old the server fails to start with `0xc0000142`, and the Windows Application log shows an access violation (`0xc0000005`) in `MSVCP140.dll`. ASE no longer gets game updates, so only a fresh install or a SteamCMD `validate` puts old runtime files in `Win64`; copy the current ones in after either.

## Releases

Releases are on this repository's [Releases](https://github.com/bushome/AseApi-Aquatica/releases) page and are labelled `3.56-bb.<n>`. The API version stays 3.56, so plugins' `MinApiVersion` checks work as before, and the startup log shows the fork build on the line after `ARK: Server Api V3.56`.

## Changes from AseApi 3.56

Each change has its own page in [docs/changes](docs/changes/README.md) with the problem, the change, compatibility notes and test results.

### Bug fixes and headers

- Declarations checked against the server's PDB, unknown names no longer resolve to an address, cached lookups, plugin registrations removed on unload, plugin callback exceptions caught, pooled request threads (by DGStudiosProduction). [Details](docs/changes/plugin-runtime-fixes.md)
- Header fixes from a check against the Aquatica server's PDB. [Details](docs/changes/aquatica-headers.md)
- `TIndirectArray`, `FCrc::MemCrc32` and `FString::Format` header fixes. [Details](docs/changes/header-safety-fixes.md)
- Installing a hook no longer suspends other server threads, which could freeze the server alongside a plugin that suspends threads itself (a profiler, for example). [Details](docs/changes/hook-installation.md)
- An HTTP response that is cut off counts as failed. Before, the plugin was told it succeeded, with missing data. [Details](docs/changes/http-cut-off-responses.md)
- Files, handles and Windows objects are released on every path, and `msdia140.dll` is unloaded once the server's symbols have been read. [Details](docs/changes/resource-ownership.md)
- A plugin update that has to wait, such as ArkShop while ArkShopUI is loaded, no longer saves the world every ten seconds. [Details](docs/changes/reload-retries.md)

### Plugin compatibility

- `version.dll` is now a small loader, and the API is `ArkApi\AseApi.dll`. Existing plugins need no rebuild; both files are needed. [Details](docs/changes/loader-split.md)
- Plugins built with the legacy logging interface can also load on the official AseApi if they use only its exports. [Details](docs/changes/official-api-compat.md)

### Performance

- Console log lines are written on a background thread (average per plugin log line 60–163 µs to 9–25 µs). No plugin rebuild needed; `"AsyncConsoleLog": false` under `settings` restores the old behaviour. [Details](docs/changes/async-console-log.md)

### Diagnostics

- When the server's crash reporter runs, the API adds exception details, the running plugin callbacks and plugin detours on the stack to `ShooterGame/Binaries/Win64/logs/AseApiCrashContext.log`. `"CrashDiagnostics": false` under `settings` turns it off. [Details](docs/changes/crash-diagnostics.md)

### Updates

- Optional: the API tells you when a newer release is out, in its log and, if you like, in Discord. It never downloads or replaces anything. Off by default; `"UpdateCheck": true` under `settings` turns it on. [Details](docs/changes/update-check.md)

### Dependencies and build

- OpenSSL 4.1.1, POCO 1.15.4 and Detours from vcpkg instead of the old prebuilt libraries; nlohmann/json 3.12.0. [Details](docs/changes/dependencies-and-build.md)
- Atlas support removed: this API is for ASE only, and the Ark headers no longer depend on include order. [Details](docs/changes/atlas-removed.md)

### Plugin logging

Existing 3.56 plugins can keep their logger and import library. Plugin developers
can use fmt 12.2.1 and spdlog 1.17.0 and send messages to the shared server log
through `<Logger/SharedLog.h>`. [SDK setup and examples](docs/changes/logging-library.md)

The [release SDK ZIP](https://github.com/bushome/AseApi-Aquatica/releases/latest) includes
the public headers, both import libraries and a sample pinned to fmt 12.2.1.

## Install

Releases unzip into `ShooterGame\Binaries\Win64`: `version.dll`, `ArkApi\AseApi.dll` (each with its `.pdb`), `config.json`, and `ArkApi\Plugins\Permissions`. Both DLLs are needed: `version.dll` is the loader, `AseApi.dll` the API. Keep your own config files. `msdia140.dll` is required (the API reads the server's PDB at every start) but not included: keep the one in `Win64` current yourself, from Visual Studio's DIA SDK or [bushome/ASEBinaries](https://github.com/bushome/ASEBinaries). The Visual C++ runtime in `Win64` must be current too; see [the requirement above](#requirement-a-current-visual-c-runtime).

## Testing

How this fork is tested: the test procedure, the game and API builds, every plugin on the test and live servers with its version, the results for each change, and what is not covered. See [TESTING.md](TESTING.md). The standalone crash diagnostics regression test runs from an x64 Developer PowerShell with `./tests/Run-CrashDiagnostics.ps1`.

## Building

Visual Studio 2026 (v145 toolset), configuration `Ark|x64`, with vcpkg in manifest mode. OpenSSL 4.1.1 comes from the overlay port in `version/vcpkg_overlay_ports/openssl`. `version.sln` builds the API (`version/AseApi.vcxproj`) and then the loader (`loader/AseApiLoader.vcxproj`).

## AI assistance

The code reviews and the changes in this fork were done with the help of AI models: Claude Opus 5.5 and GPT 6.2 Sol. Work from 2026-12-21 onward uses Claude Opus 5.6 in place of Opus 5.5. Every change is tested privately on a separate test server first, then runs on the maintainer's live production cluster, where it gets further review under real player load before and after release. The results and the steps to check them yourself are in [docs/changes](docs/changes/README.md) and [TESTING.md](TESTING.md).

The coding conventions and the review and testing process are documented in [bushome/standards](https://github.com/bushome/standards).

## History and credits

AseApi is published upstream by the `ArkServerApi` organization and descends from the original ASE Server API by Michidu ([Michidu/ARK-Server-API](https://github.com/Michidu/ARK-Server-API)). This fork builds on their work; changes by other contributors are credited on their pages in [docs/changes](docs/changes/README.md).

## License

MIT. See [LICENSE](LICENSE).
