# Crash diagnostics

**Category:** diagnostics · **Affects:** server owners investigating crashes

## Change

When the ASE server runs its native crash reporter, the API appends a short report to `ShooterGame/Binaries/Win64/logs/AseApiCrashContext.log`:

- the exception details;
- the plugin callbacks that were running (commands, timers, hooks);
- any registered plugin detours found on the exception stack.

A matching callback or detour is a lead for investigation, not proof that the plugin caused the crash.

`"CrashDiagnostics": false` under `settings` in `config.json` turns the extra report off.

## Compatibility

No change for plugins.

## Testing

A standalone regression test covers the report: run `./tests/Run-CrashDiagnostics.ps1` from an x64 Developer PowerShell. See [TESTING.md](../../TESTING.md).
