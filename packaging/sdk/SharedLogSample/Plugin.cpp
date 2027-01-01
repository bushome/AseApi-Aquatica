#include <API/ARK/Ark.h>
#include <Logger/SharedLog.h>

#include <fmt/format.h>

extern "C" __declspec(dllexport) void Plugin_Init()
{
    using namespace AseApi::Logging;
    WriteSharedLog(SharedLogLevel::Info, "SharedLogSample",
        fmt::format("Initialized with fmt {}.{}.{}", FMT_VERSION / 10000,
            FMT_VERSION / 100 % 100, FMT_VERSION % 100));
}

extern "C" __declspec(dllexport) void Plugin_Unload()
{
}
