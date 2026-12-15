# Atlas removed

**Category:** build and headers · **Affects:** plugin authors

## Problem

This API carried a second game: an `Atlas|x64` build configuration, an Atlas loader, the Atlas game headers and `AtlasApi.lib`. None of it was used for ARK: Survival Evolved, and part of it got in the way. `ICommands.h` and `IApiUtils.h` chose between the Ark and Atlas headers by `ARK_GAME`, which `API/ARK/Ark.h` defines, and fell back to Atlas when it wasn't defined yet. A plugin that included `ICommands.h` or `IHooks.h` before `API/ARK/Ark.h` got the Atlas headers and then the Ark ones, and failed to build with hundreds of redefinition errors.

## Change

- The Atlas configuration, loader, headers and library are removed, along with the Atlas game detection, the Atlas enums in `API/Enums.h` and forward declarations only the Atlas headers used.
- `ICommands.h` and `IApiUtils.h` include the Ark headers unconditionally, so include order no longer matters.
- Ark game types that only have "Atlas" in their name, such as `AtlasVoiceChannelType`, are part of ASE and stay.

Support for Atlas, if it is ever wanted, belongs in a separate API built for that game.

## Compatibility

ASE plugins are unaffected and need no changes. `ArkApi.lib` is built from the same Ark sources as before.

## How to verify it yourself

Build a plugin whose first include is `ICommands.h` or `IHooks.h`, before `API/ARK/Ark.h`. Against this API it builds; against the original headers it fails with redefinition errors from `API/Atlas`.

## Testing

Found while building ASE-Plugins Permissions on 15 December 2026, which failed this way. See [TESTING.md](../../TESTING.md).
