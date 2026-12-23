# Resources released on every path

**Category:** bug fix (both lines)

## Problem

Some files, handles and Windows objects were released by hand, so an error or exception could skip the release.

- **PDB reader:** objects from Microsoft's PDB library leaked on some errors, and `msdia140.dll` stayed loaded after the server's symbols had been read.
- **COM:** the reader called `CoUninitialize` without a matching `CoInitialize`, which could undo COM set up by the game on that thread.
- **Smaller cases:** file and snapshot handles in the plugin manager, the crash diagnostics and the startup code.

## Change

- Each of these resources has an owner that releases it on every path. `msdia140.dll` is unloaded after the last object that came from it.
- The unmatched `CoUninitialize` call is gone.
- A plugin's place in the plugin list is reserved before its DLL is loaded, so running out of memory can't leave a plugin running but unknown to the API.

The crash log stays open until the process ends on purpose, because a crash can happen at any point, shutdown included.

## Compatibility

No changes to exports, headers or settings. Plugins don't need a rebuild, and an existing `ShooterGameServer.pdb.cache` stays valid.

## Testing

The old and new reader were compiled on Linux with stand-ins for the Windows and PDB library calls and run on the same symbols. Both produced the same 3,077 entries. With failures and exceptions injected, the new reader released everything each time; the old one didn't.

On 23 December 2026 both lines were built with Visual Studio 2026 and each started twice on its ASE test server: once without a PDB cache, once with the cache from the first start.

| | Aquatica (v361.7) | Pre-Aquatica (v358.24) |
|---|---|---|
| New PDB cache compared with the released build's | identical, 23,554,568 bytes | identical, 22,567,762 bytes |
| Plugins loaded, both starts | 25 | 24 |
| Warnings compared with the released build | same | same |
| Full startup, without and with the cache | 299 s, 295 s | 275 s, 275 s |
| Plugin hot reload | worked | worked |
| Shutdown | clean, no crash log | clean, no crash log |
