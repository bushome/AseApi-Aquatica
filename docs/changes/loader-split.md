# The API is a separate DLL, started by a small loader

**Category:** plugin compatibility · **Affects:** server owners (one more file) and plugin authors

## Problem

The whole API was `version.dll`, because that is the file the ASE server loads by itself. A running server keeps that file open, so the API couldn't be replaced or rolled back without swapping the file the server needs to start.

## Change

- `version.dll` is now a small loader. It starts the API from `ArkApi\AseApi.dll` and passes the API's exports on to it. Each function is a one-instruction jump, the way Windows' own `kernel32.dll` passes functions on.
- The API itself is unchanged and now lives in `ArkApi\AseApi.dll`.
- If `AseApi.dll` is missing, can't be loaded or doesn't belong to this `version.dll`, the server starts without the API and its plugins, and `logs\AseApiLoader.log` says why. That file is only written when something is wrong.
- After the plugins have loaded, the API log lists the ones that use the API through `version.dll`. That is for information only: they work as before.

Nothing is downloaded or updated by itself. This is the groundwork for it.

## Install

Both files are needed: `version.dll` in `ShooterGame\Binaries\Win64` and `AseApi.dll` in its `ArkApi` folder. Unzipping the release into `Win64` puts them in place.

To go back to an earlier release, put its `version.dll` back. It doesn't use `AseApi.dll`.

## Compatibility

- Existing plugins need no rebuild. They import the API from `version.dll` by name, and all 105 names and ordinals are the same as before.
- The addresses are looked up once, at startup. After that a call through `version.dll` costs one extra jump.
- Export forwarders, the usual way to do this, don't work here: a plugin protected with Themida looks up its imports itself and takes the forwarder's text for the function. A first version of this change crashed the test server that way.
- **Plugin authors:** keep linking to `ArkApi.lib`. Such a plugin loads on this API, on earlier releases of it and on the official AseApi. `AseApi.lib` links to `AseApi.dll` directly; a plugin built with it loads only on this API, from the first release with the loader.

## How to verify it yourself

1. Start the server. The API log shows the fork build and all plugins as before, and there is no `logs\AseApiLoader.log`.
2. On a test server, never live: rename `ArkApi\AseApi.dll` and start the server. It starts without plugins, and `logs\AseApiLoader.log` names the missing file.

## Testing

The loader was compiled on Linux and run under Wine with a stand-in server, API and plugins:

- Its export table has the same 105 names and ordinals as the previous `version.dll`.
- A plugin that imports all 88 API exports from `version.dll` reached the right function or table with every one. So did one linked to `AseApi.dll`.
- The server's own calls to the real `version.dll` functions still worked.
- A program that reads the export table itself, like Themida does, reached the right function with all 85. With export forwarders it crashed, as the real plugin did.
- With `AseApi.dll` missing, damaged, without its start function or without one of the API functions, the process started and the log gave the reason.

Every build also checks that `AseApi.dll` has all the exports `version.dll` passes on, and that the functions are real code.

Not run yet: a Visual Studio build of the current version and an ASE server start with it. The first version, with export forwarders, was run on the ASE test server on 23 December 2026: the API and the unprotected plugins loaded, and CreaturesPlus, which is protected with Themida, crashed the server.
