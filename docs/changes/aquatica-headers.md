# Aquatica header fixes

**Category:** game compatibility and headers · **Affects:** plugins that use these declarations

The headers were checked against the Aquatica dedicated server's PDB (the server build linked on 18 December 2025, `version.txt` 358.24) on top of the [runtime and declaration fixes](plugin-runtime-fixes.md):

- `AWorldSettings.StructureIDMap` key; `SequenceToPlay_DEPRECATED` returns the pointer.
- `EquipmentTypeDefinitions` has 12 elements.
- 16 overload keys use `TSizedDefaultAllocator<32>`, as named in the current PDB.
- `ParentStructure` argument on `FinalStructurePlacement` and `ServerRequestPlaceStructure` (the old forms are kept as deprecated); `AllowDinoTargetingRange` takes `ForActor`; `GetValidSpawnPoint` has two trailing floats.
- Struct members: `MerpersonAttribute`, `OpenWaterMin/MaxPercent`, `DinoClassName`, `bUseBPDrawEntry`, `BPDrawEntryTargetRef`.

Server builds older than Aquatica are maintained separately in [AseApi (pre-Aquatica)](https://github.com/bushome/AseApi).

## Compatibility

Plugins that use these declarations should be rebuilt against these headers.

## How to verify it yourself

1. Start an Aquatica server (`version.txt` 358.24) with this API. The API reads the server's PDB at startup and logs any function it can't find; with these headers, none of the declarations listed above is reported missing.
2. Rebuild a plugin that uses one of them against these headers; code that uses an old form kept as deprecated still compiles and is reported once at run time.

## Testing

Declarations compared with the Aquatica server's PDB; the full plugin set rebuilt against the headers; all plugins load and run. See [TESTING.md](../../TESTING.md#what-was-tested).
