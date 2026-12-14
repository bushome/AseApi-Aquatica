# Console log lines written on a background thread

**Category:** performance · **Affects:** every plugin that logs

## Problem

Every plugin logger writes through the API's console sink on the thread that logs, usually the game thread. A Windows console write cost about 55–125 µs per line on the ASE test server, with single lines taking up to 26.7 ms.

## Change

The console sink copies the formatted line into a queue, and a worker thread writes it to the console with the same colours.

- The log file sink is unchanged and still synchronous, so the file is complete.
- Console lines still queued when the process exits are not shown; the file has them.
- Above 50,000 queued lines, further console lines are dropped and counted.
- `"AsyncConsoleLog": false` under `settings` in `config.json` restores the old behaviour.

## Compatibility

Plugins keep using the spdlog 0.16 sink interface they compile against, so no plugin needs rebuilding.

## How to verify it yourself

Run on a test server, never live. Our runs used the ASE dedicated server (Aquatica, `version.txt` 358.24; the pre-Aquatica checks on Steam build 13834083) with AseApi 3.56; the steps hold on any build where the functions involved are unchanged.

Use the benchmark plugin in [tests/LogBench](../../tests/LogBench/README.md): run it on the stock 3.56 build and on this fork with the same plugin binary and the same console setup, then compare the `plugin` and `console` rows. `"AsyncConsoleLog": false` under `settings` gives the old behaviour on the fork, so you can also compare on one build. Try `FlushLogsImmediately` true and false too.

## Testing

Measured with a logging benchmark plugin on the test server, before and after, with the same unchanged plugin binary. Before: 12 runs; after: 16 runs; both with the console window visible and minimised and `FlushLogsImmediately` true and false, 1,500 lines per run.

| Default plugin logger, per line | Before | After |
|---|---|---|
| Average | 60–163 µs | 9–25 µs (1.9–4.6 µs with `FlushLogsImmediately: false`) |
| 1 in 100 lines | 0.12–2.1 ms | 14–59 µs |
| Worst single line | 0.4–8.3 ms | 28 µs–2.7 ms (one run; most under 0.25 ms) |
| Console write alone, worst | up to 26.7 ms | 8–45 µs |

Also checked: console output normal and in colour, the API log complete, clean shutdown. See [TESTING.md](../../TESTING.md#async-console-log).
