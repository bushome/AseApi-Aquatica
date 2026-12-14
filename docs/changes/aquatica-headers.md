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

## Testing

Declarations compared with the Aquatica server's PDB; the full plugin set rebuilt against the headers; all plugins load and run. See [TESTING.md](../../TESTING.md#what-was-tested).
