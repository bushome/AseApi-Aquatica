# Changes in this fork

Each change made in this fork against AseApi 3.56 has a page here: the problem, what changed, what it means for server owners and plugin authors, and how it was tested. The repository [README](../../README.md) lists them in short; [TESTING.md](../../TESTING.md) has the test environment and the full results.

This repository targets the **Aquatica** build of the ASE dedicated server. Pages marked *both lines* describe changes carried in the pre-Aquatica line too ([bushome/AseApi](https://github.com/bushome/AseApi)).

New changes get a page here when they are added.

## Bug fixes and headers

- [Declarations, symbol lookups, plugin lifetime and runtime fixes](plugin-runtime-fixes.md) (by DGStudiosProduction; both lines)
- [Aquatica header fixes](aquatica-headers.md)
- [Header safety fixes: `TIndirectArray`, `FCrc::MemCrc32`, `FString::Format`](header-safety-fixes.md) (both lines)
- [Hook installation no longer suspends other threads](hook-installation.md) (both lines)
- [A response that is cut off counts as failed](http-cut-off-responses.md) (both lines)
- [Resources released on every path](resource-ownership.md) (both lines)
- [A refused plugin update no longer saves the world every few seconds](reload-retries.md) (both lines)

## Plugin compatibility

- [The API is a separate DLL, started by a small loader](loader-split.md) (both lines)
- [Plugins built against this API also load on the official AseApi](official-api-compat.md) (both lines)

## Performance

- [Console log lines written on a background thread](async-console-log.md) (both lines)

## Diagnostics

- [Crash diagnostics](crash-diagnostics.md) (both lines)

## Updates

- [A notice when a newer release is out](update-check.md) (both lines)

## Dependencies and build

- [Dependencies and build](dependencies-and-build.md)
- [Atlas removed](atlas-removed.md) (both lines)

## Known limitation

- [The bundled logging library (spdlog 0.16.2 / fmt 4.1.0)](logging-library.md)
