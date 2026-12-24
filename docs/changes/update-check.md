# A notice when a newer release is out

**Category:** updates · **Affects:** server owners

## Problem

A server didn't say when its API was out of date. Owners had to watch Discord, a website or this repository.

## Change

With the update check on, the API asks GitHub for the latest release of this repository when the map has loaded, and again every 24 hours. If that release is newer than the running one, it writes one warning with both versions and a link to the API log. It can also send the same line to a Discord channel.

It only reads the release's version. It never downloads, installs or replaces anything.

| Setting (under `settings` in `config.json`) | Default | Meaning |
|---|---|---|
| `UpdateCheck` | `false` | `true` turns the check on. While it is off, the log says so once per start and nothing is sent. |
| `UpdateWebhook` | `""` | Optional Discord webhook address. |

Both are read at startup. A `config.json` without them works as before, with the check off.

- **Log:** once per start for each new version. If the server is up to date, one line says so.
- **Discord:** once per new version, also across restarts. The version it was told about is kept in `ArkApi\UpdateCheck.json`; delete that file to be told again.
- **Clusters:** every server with the webhook sends its own message, so set `UpdateWebhook` on one server only.
- **No connection:** the log says so and the check runs again the next day. The server isn't held up: the request runs on a background thread.
- **What GitHub sees:** the server's IP address and the installed version, as with any request to its website. GitHub answers up to 60 such requests an hour for each IP address.

Set `VerifyHttpsCertificates` to `true` as well, so the answer is known to come from GitHub. The release's text and links are not used: the notice is built from the version number alone, and only if it has the form of this fork's labels.

## How to verify it yourself

1. Set `"UpdateCheck": true` and start a test server. After the map has loaded, the API log has a line starting with `Update check:`.
2. Run [`tests/UpdateCheckTests.cpp`](../../tests/UpdateCheckTests.cpp); the first lines of the file have the compiler command.

## Testing

On 23 December 2026 the check was compiled on Linux with stand-ins for the API's timer, requests and log, and run against a local server in place of GitHub and Discord:

- Up to date, newer and older releases each gave the right line or none, once per start.
- Discord was told once per version, also across restarts and with a damaged `UpdateCheck.json`. When it refused the message, the check tried again the next day.
- A refused request, no connection, a reply that isn't JSON and a version with extra text gave one warning and nothing else.

On 24 December 2026 (server time) a Visual Studio build of 3.56-bb.4 ran on the ASE test server (v361.7, 25 plugins) with the check on, against the real GitHub:

- It reported itself as the latest version. The rest of the API log matched the published 3.56-bb.3's.
- A copy of the same build with its label changed to 3.56-bb.2 logged that 3.56-bb.3 is available, with the link, right after the map had loaded.

The Discord message was tested the same day on a pre-Aquatica server, where the check's code is the same: one post for a new version, and none after a restart.
