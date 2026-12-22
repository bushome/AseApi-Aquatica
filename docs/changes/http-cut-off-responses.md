# A response that is cut off counts as failed

**Category:** bug fix · **Affects:** plugins that use the API's HTTP requests (both lines)

## Problem

When the connection dropped or timed out after a 200 response had started, the callback got `success = true` with whatever part of the body had arrived, or an empty one. The HTTP library's stream ends early without an exception, and `success` came from the status code alone.

## Change

- After reading a response body, the API checks the connection for an error and compares the body with `Content-Length`. If anything is missing, the request has failed: `success` is false, the result is empty and the reason is logged.
- `success` is only true when the whole request completed.
- The Windows certificate store and its certificates, read when `VerifyHttpsCertificates` is on, are released on every path.

An exception from one plugin's callback already didn't affect the others on ASE; that is unchanged.

## Compatibility

No exports change and plugins don't need a rebuild. A plugin that accepted cut-off responses without noticing now sees a failed request. With `LegacyHttpStatusResult` on (the default), a status other than 200 still gives its code and reason, as before.

## Testing

On 22 December 2026 the API's request code was compiled on Linux with the same library version (POCO 1.15.4) and stand-ins for Windows, and run against a server that cuts connections. GET, the three POST forms and DELETE gave these results, with `LegacyHttpStatusResult` and `HttpKeepAlive` each on and off:

| Response | Before | After |
|---|---|---|
| Complete: with a length, empty, chunked, or ended by closing | success | success, same body |
| 201, 204, 500 | success, success, failure | unchanged |
| Closed before `Content-Length` bytes, or stalled and then closed | success, partial body | failed |
| Chunked, closed inside a chunk or before the last one | success, partial body | failed |
| Connection reset | success, empty body | failed |

All 243 checks passed in each combination; the previous code failed the same 50 in each, all of them cut-off responses. For the keep-alive runs the class names in the retry check were adapted to the Linux compiler.

Both lines were built with Visual Studio 2026 and booted on their ASE test servers the same day, with the usual plugins:

- Aquatica (server v361.7): all 25 plugins loaded, the API log had no lines that the previous build's log didn't, and with `VerifyHttpsCertificates` on it loaded 42 root certificates.
- Pre-Aquatica (server v358.24): 26 plugins loaded, with the same messages at plugin load as on 16 December apart from newer ArkShop and ArkShopUI versions. StructuresLimit and LogoutVaults didn't start because their config files were missing, as before.

A plugin's HTTPS requests were also checked on the Aquatica test server: PlayerLogin's "Joined" and "Left" messages for one player both arrived in Discord, and the log had no failed requests.

Not run: a plugin's HTTP request on a pre-Aquatica server with this build, and cut-off responses in game.
