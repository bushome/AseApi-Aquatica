# Hook installation: suspended threads and the heap lock

**Category:** bug fixes · **Affects:** plugins that install hooks after startup, especially ones that start threads in `Plugin_Init` (both lines)

## Problem

Since 3 December 2026, a hook installed after startup (any plugin's `SetHook`) enlists every other server thread in the Detours transaction. Detours suspends each of them until the hook is committed, and moves any thread that was partway through the bytes being replaced. Detours also allocates while those threads are suspended: each `DetourUpdateThread` allocates, and the commit frees its records before resuming the threads. If a thread was suspended while it held the process heap lock, the installing thread's next allocation waited for it forever and the server hung. Plugins that start worker threads in `Plugin_Init` and then install hooks were the most likely to hit it. Reported by DGLeon on 15 December 2026.

## Change

The installing thread takes the process heap lock (`HeapLock`) before it suspends any thread and releases it right after the commit or abort. No thread can then be suspended while holding the heap lock: one that tries to allocate in that window waits outside the lock until the hook is in place. The installing thread can re-enter the lock, so Detours' own allocations still work. Errors are logged only after the lock is released.

Hooks installed at startup, before plugins load, were never affected: they don't enlist other threads.

## Compatibility

No plugin changes or rebuilds. Hook behaviour is unchanged.

## How to verify it yourself

Load a plugin that starts a thread allocating in a loop in `Plugin_Init` and then calls `SetHook` several times. Before this change the server could hang during plugin load; with it, the plugin loads.

## Testing

Pending: a build of both lines on the ASE test server, and a retest by the reporter. See [TESTING.md](../../TESTING.md).
