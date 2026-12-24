# A refused plugin update no longer saves the world every few seconds

**Category:** bug fixes · **Affects:** server owners who update plugins with `<name>.dll.ArkApi`

## Problem

When a new `<name>.dll.ArkApi` appears, the API saves the world, unloads the plugin and loads the new DLL. If the plugin couldn't be unloaded, the API forgot the attempt and started again about ten seconds later, for as long as the file was there:

- **Another plugin depends on it**, such as ArkShopUI on ArkShop: a world save and a warning every ten seconds.
- **Its `Plugin_Unload` threw an exception:** the same, and the plugin's cleanup ran again each time, on a plugin that was already partly cleaned up.
- **The new DLL couldn't be copied into place:** the same, and the old version was unloaded and loaded again each time.

## Change

- **A dependent plugin is loaded:** checked before the world save. One warning names it. The update is applied when that plugin is unloaded, or at the next server start.
- **`Plugin_Unload` threw:** the plugin isn't unloaded again. The update is applied at the next server start, and `plugins.unload` says that a restart is needed.
- **Anything else**, such as a plugin that is busy at that moment: tried again after 1 minute, then 2, 4 and so on, up to an hour. The log says when.
- A newer file is always tried at once.

A reload that works the first time behaves as before.

## How to verify it yourself

On a test server, never live, with ArkShop and ArkShopUI loaded: copy `ArkShop.dll` to `ArkShop.dll.ArkApi` in its folder. The log has one warning and no `Saving world before reloading plugins`. Delete the file, or restart to apply it.

## Testing

The reload code before and after this change was compiled on Linux with stand-ins for the game, Windows and the plugins, and run through the same cases:

| Case | Before | After |
|---|---|---|
| Update that works | 1 world save, reloaded | the same |
| Dependent plugin loaded, 10 minutes | 60 world saves, 180 log lines | none, 1 log line |
| The dependent plugin is then unloaded | update applied | update applied |
| `Plugin_Unload` throws, 10 minutes | 60 world saves, cleanup run 60 times | 1 world save, cleanup run once |
| New DLL can't be copied, 10 minutes | 60 world saves, plugin loaded again 60 times | 4 and 4 |

The waiting times are covered by [`tests/ReloadRetryTests.cpp`](../../tests/ReloadRetryTests.cpp).

On the Aquatica test server (24 December 2026), with the Visual Studio build and the usual plugins:

- An update of CreatureColors, which nothing depends on, was applied with 1 world save.
- An update of ArkShop with ArkShopUI loaded gave one warning and no world save, and the file was left in place, for the 2 minutes it was watched.

The other cases haven't been run on a server.
