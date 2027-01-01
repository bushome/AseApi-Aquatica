# Plugins built against this API also load on the official AseApi

**Category:** plugin compatibility · **Affects:** plugin authors

## Problem

This API exports a few functions the official AseApi 3.56 doesn't have: `const char*` versions of the address, data address and bitfield lookups, `FindNativeOffset`, `FindNativeBitField`, `LogDeprecatedUse` and `GetLogFlushLevel`. Header code called them directly, so a plugin built against these headers imported them and failed to load on the official API. `RunHiddenCommand` called a virtual function that only this API has; on the official API that vtable slot doesn't exist and the call would crash.

## Change

- Header code no longer imports the functions this API adds. They are found at run time (`API::Compat` in `Base.h`); on the official AseApi, the `std::string` functions it already exports are used instead. Cached lookups still resolve once per call site.
- `RunHiddenCommand` only calls the extra virtual when the API has it; on the official AseApi the command runs directly.

On the official API an unknown function name resolves to the module base and an unknown field to offset 0, as it always has there; plugins that check for missing functions should keep doing so.

## Compatibility

Plugins using the legacy SDK calls can continue targeting the official `ArkApi.lib`. A plugin that opts into [the shared logging entry point](logging-library.md) needs the updated AseApi runtime.

## How to verify it yourself

1. Build a plugin against these headers.
2. From an x64 Developer PowerShell, run [`tests/Check-OfficialImports.ps1`](../../tests/Check-OfficialImports.ps1) `-Plugin <path to the plugin DLL>`. It lists what the plugin imports from `version.dll` and checks each against the official 3.56 export list in [`docs/reference`](../reference/official-aseapi-3.56-exports.txt). A pass means the plugin loads on the official AseApi too.
3. To see it in game, put the plugin on a server running the official AseApi 3.56 and start it: the plugin loads.

## Testing

The imports of rebuilt plugins were checked against the official 3.56 export list: ArkShop needs 12 imports and Permissions 8, all present in the official API. A pre-Aquatica server running the official API loaded the full plugin set built against these headers. See [TESTING.md](../../TESTING.md).
