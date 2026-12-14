# Header safety fixes

**Category:** bug fixes · **Affects:** plugins that use these types

- **`TIndirectArray`:** the copy constructor frees the memory of elements already copied when an element's copy constructor throws, instead of leaking it.
- **`FCrc::MemCrc32`:** takes an optional starting CRC, as the engine's own function does, so code written for that call shape compiles.
- **`FString::Format`:** keeps the raw text when formatting throws any exception, not only `fmt::FormatError`, so a bad format string in a plugin message can't escape into the caller.

Carried in both maintained AseApi lines (Aquatica and pre-Aquatica).

## Compatibility

Header-only. Plugins get the fixes when they are rebuilt.

## Testing

Part of every build of both lines; the plugin set is rebuilt and run against them. See [TESTING.md](../../TESTING.md).
