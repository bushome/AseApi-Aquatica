# Hook installation: other threads are no longer suspended

**Category:** bug fixes · **Affects:** servers that run a plugin which suspends threads itself, such as a profiler (both lines)

## Problem

From 3 to 15 December 2026, a hook installed after startup (any plugin's `SetHook`) enlisted every other server thread in the Detours transaction, which suspends each of them until the hook is committed. The aim was to move any thread caught partway through the bytes being replaced.

Two things that suspend threads can deadlock each other. A plugin that suspends threads itself, such as a sampling profiler, could suspend the installing thread while the installer suspended it, and each then waited for the other: the server froze for good. Reported by DGLeon on 15 December 2026, whose profiler plugin froze this way when another plugin installed a hook. Detours also allocates while the threads are suspended, so a thread suspended while it held the process heap lock could hang the installer the same way.

## Change

Only the installing thread is enlisted, as in upstream AseApi. No other thread is suspended when a hook is installed, so neither deadlock can happen.

What this gives up: a thread that is executing the first few bytes of a function at the exact moment they are replaced could run a partly written instruction. Upstream AseApi has always accepted this; it needs a hook to be installed on a function that another thread is entering at that instant.

The unload check that scans plugin threads' stacks still suspends threads, one at a time and only while a plugin is being unloaded or reloaded.

## Compatibility

No plugin changes or rebuilds. Hook behaviour is unchanged.

## How to verify it yourself

Run a plugin that suspends server threads itself, such as a sampling profiler or a hang watchdog that captures every thread's stack, and load plugins that install hooks: the server keeps running.

A synthetic test plugin was tried on 15 December 2026 and removed again. It installed hooks while its own threads suspended the installing thread and a heap-allocating thread, but it passed against a build that still suspended threads as well, so it couldn't show the difference.

## Testing

The reverted build boots with the full plugin set on the ASE test server (15 December 2026). The reporter's own plugin hasn't been retested, so the fix isn't confirmed by a run that froze before. It rests on the design: no other thread is suspended any more, as in upstream AseApi.
