# Dependencies and build

**Category:** dependencies and build

## Dependencies

- OpenSSL 4.1.1 (the 3.6 line went out of support on 1 November 2026), built from an overlay port in `version/vcpkg_overlay_ports/openssl`.
- POCO 1.15.4 and Detours from vcpkg in manifest mode, instead of the prebuilt OpenSSL 1.1.1k / 1.0.2q, POCO and NuGet Detours 4.0.1 libraries that were bundled before.
- PCRE2 10.50, pinned in the vcpkg manifest for POCO's regular expression support.
- nlohmann/json 3.12.0.

## Build

- Visual Studio 2026 (v145 toolset), configuration `Ark|x64`, vcpkg manifest mode with the `x64-windows-static-md` triplet.
- `out_lib/ArkApi.lib` is built from this repository; its exports match the official 3.56 `ArkApi.lib` plus the few functions this API adds (see [Plugins built against this API also load on the official AseApi](official-api-compat.md)).
- Releases are built by GitHub Actions when a tag is pushed. The zip unpacks into `ShooterGame\Binaries\Win64` and includes `version.dll` and `ArkApi\AseApi.dll` with their `.pdb` files, `config.json` and the Permissions plugin. `msdia140.dll` is required but not included.
- The startup log shows the fork build on the line after `ARK: Server Api V3.56`.
- `version.dll` and `AseApi.dll` carry version information (Properties > Details in Explorer), generated at build time from the fork build label. Build `3.56-bb.2` has product version `3.56-bb.2` and file version `3.56.0.2`.

## Compatibility

The API version stays 3.56, so plugins' `MinApiVersion` checks work as before.

## How to verify it yourself

Run on a test server, never live. Our runs used the ASE dedicated server (Aquatica, v361.7; the pre-Aquatica checks on Steam build 13834083) with AseApi 3.56; the steps hold on any build where the functions involved are unchanged.

1. OpenSSL: `Select-String -Path ArkApi\AseApi.dll -Pattern 'OpenSSL 4' -SimpleMatch` finds the version string; `OpenSSL 1.1.1` doesn't.
2. HTTPS: with `"VerifyHttpsCertificates": true`, the startup log reports the root certificates it loaded, and plugin webhooks post without certificate errors.
3. Startup log: the line after `ARK: Server Api V3.56` shows the fork build.
4. File version: `(Get-Item ArkApi\AseApi.dll).VersionInfo.ProductVersion` in PowerShell shows the same build label.

## Testing

The built `version.dll` was checked for its OpenSSL version string (no 1.1.1k strings left), every plugin was rebuilt, and the test server booted with `VerifyHttpsCertificates: true`: all plugins loaded, including the third-party ones, 41 root certificates loaded, and a Discord webhook, a cross-server relay and a web store order all went through over HTTPS. See [TESTING.md](../../TESTING.md#what-was-tested).
