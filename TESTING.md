# Testing and environment

How the changes in this fork were tested, on what, and what was not covered. Updated 2 December 2026.

## How changes are tested

1. **Reproduce first.** A fix for a crash or wrong behaviour is reproduced on the stock build first where possible, then the same steps are run on the fixed build.
2. **Test server.** Every build runs on a separate ASE test server before it goes live. The test server runs the same mods and plugins as the live maps, plus a few test-only plugins (listed below).
3. **Live.** After the test server, the build runs on every live map.
4. **Measurements.** Speed claims come from the in-game benchmark plugin described below, with the method and number of runs stated.

## Environment

### Game and API

| | Test server | Live maps |
|---|---|---|
| Game | ARK: Survival Evolved dedicated server, **Aquatica** build (v361.7) | Same |
| API | This fork's build with the async console log, released as `v3.56-bb.2` | Built from this fork on 30 November 2026. Same code as `v3.56-bb.1` apart from the startup label: the runtime and declaration fixes, the Aquatica header fixes, OpenSSL 4.1.0, POCO 1.15.4, Detours from vcpkg, nlohmann/json 3.12.0 |
| Databases | MariaDB 12.3 for Permissions, ArkShop and other plugins' data, shared across the cluster; Permissions is also tested on SQLite | MariaDB 12.3 |
| VC Redist | v14.52.37029.0 | Same |
| OS ENV | Windows 11 PRO Build 10.0.26300 | Same Host |
| CPU | AMD Ryzen Threadripper 3970X 32-Core Processor | Same Host |
| RAM | DDR4 3200 Samsung M391A4G43AB1-CWE | Same Host |
| MB | MSI Creator TRX40 (MS-7C59) | Same Host |

The API reads the running server's PDB at every start, so `msdia140.dll` must be present next to `version.dll` (in `Win64`, not in `ArkApi`). It is kept current from Visual Studio's DIA SDK or https://github.com/bushome/ASEBinaries.

### Plugins on the live maps (2 December 2026)

Versions are the plugins' own `PluginInfo.json` versions. "Ours" means the source is in a public repo under github.com/bushome. The others are third-party plugins, run as released by their authors and built against older API headers, which is part of what the tests check.

All 8 live maps run this set (versions from the Aquatica map; the key plugins were checked to be the same version on every map):

| Plugin | Version | Source |
|---|---|---|
| ArkShop | 3.06 | ours (ASE-Plugins fork) |
| Permissions | 2.1 | ours (ASE-Plugins fork) |
| ArkShopUI | 1.0 | ours |
| CreatureColors | 1.0 | ours |
| Creature Combat Rewards | 1.0 | ours |
| PlayerLogin | 1.1 | ours |
| PlayerStatPerks | 1.0 | ours |
| Restrictive Building | 1.0 | ours |
| ServerComms | 1.0 | ours |
| ServerPerformance | 1.0 | ours |
| Spawn Control | 1.1 | ours |
| an in-house diagnostic plugin | 1.0 | ours, read-only, not published |
| DinoFinder | 1.22 | |
| DinoLimit | 1.9 | |
| Dino Utilities | 1.31 | |
| ItemsPlus | 3.08 | |
| Lethal Decay | 2.08 | |
| Lethal Quests | 2.09 | |
| Remove Personal Ownership | 1.1 | |
| Player Utilities | 1.15 | |
| Rcon Scheduler | 1.38 | |
| StructureControl | (no version file) | |
| Structures Limit | 2.5 | |
| Tip4Serv | 2.02 | web store |
| Token Bank API | 1.3 | |

Extras on some maps: SupplyNotifier 1.0 (4 maps), WildDinoSpawnControl 1.2 (4 maps), Mission Disabler 1.21 (1 map), Kal's Corpse Finder 0.1 (1 map).

The test server runs the shared set plus four test-only plugins: Anti Flyer Carry 1.1, Creatures+ 1.33, LogBench (the logging benchmark below), and one in-house plugin of ours that is still in development.

## What was tested

| Change | How it was tested | Result |
|---|---|---|
| [Declarations, symbol lookups, plugin lifetime and runtime fixes](docs/changes/plugin-runtime-fixes.md) (DGStudiosProduction) | Runs on the live maps; ASE test-server smoke test on 18 Nov: boot, player login, RCON `DoExit` | Boot and login passed, clean exit. ServerPerformance reported two engine functions missing on this build; its own guards switch those features off |
| [Aquatica header fixes](docs/changes/aquatica-headers.md) | Declarations compared with the Aquatica server's PDB (linked 18 Dec 2025); the full plugin set rebuilt against the headers | All plugins load and run |
| [OpenSSL 4.1.0, POCO 1.15.4, Detours from vcpkg](docs/changes/dependencies-and-build.md) | Built `version.dll` checked for its OpenSSL version string; every plugin rebuilt; test-server boot with `VerifyHttpsCertificates: true` | `OpenSSL 4.1.0 23 Oct 2026` embedded, no 1.1.1k strings left. All 35 plugins of the test server at the time loaded, including the third-party ones. 41 root certificates loaded; PlayerLogin's Discord join post, the ServerComms relay and a Tip4serv order all went through over HTTPS |
| nlohmann/json 3.12.0 | Same runs as above | Passed |

### Async console log

Released as `v3.56-bb.2`. Details: [Console log lines written on a background thread](docs/changes/async-console-log.md).

Measured with LogBench on the test server, before and after, with the same unchanged plugin binary. Before: 12 runs; after: 16 runs. Both covered the console window visible and minimized, and `FlushLogsImmediately` true and false. Each run was 1,500 lines.

| Default plugin logger, per line | Before | After |
|---|---|---|
| Average | 60–163 µs | 9–25 µs (1.9–4.6 µs with `FlushLogsImmediately: false`) |
| 1 in 100 lines | 0.12–2.1 ms | 14–59 µs |
| Worst single line | 0.4–8.3 ms | 28 µs–2.7 ms (one run; most under 0.25 ms) |
| Console write alone, worst | up to 26.7 ms | 8–45 µs |

Also checked: console output normal and in colour, the API log complete, clean shutdown.

## LogBench (logging benchmark)

A small test plugin, not published. `LogBench.Run [lines] [rounds]` over RCON writes the same ~100-character line through six loggers on the game thread and times every call with the high-resolution counter:

- **null:** formatting only.
- **console:** the API's console sink.
- **file:** the API's log file, without flushing.
- **file+flush:** the log file, flushed after every line.
- **plugin:** exactly what `Log::GetLog()` gives every plugin.
- **async:** spdlog 0.16's async logger on the same sinks.

It reports median, p95, p99, maximum and mean per line, whether a console window is attached, and the API's `FlushLogsImmediately` setting.

## Not covered

- Server builds older than Aquatica. A function missing from an older build is logged and its hook is not installed; this repository is tested on Aquatica only. Pre-Aquatica builds are covered by [bushome/AseApi](https://github.com/bushome/AseApi).
- Plugins outside this cluster's set.
