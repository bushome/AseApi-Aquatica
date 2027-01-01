#include "LegacyLogBridge.h"

// Use the SDK's actual ABI declarations. Include the bundled fmt declarations before
// spdlog enables FMT_HEADER_ONLY so this translation unit never includes format.cc.
// The private names avoid ODR collisions with the modern libraries in Logger.cpp.
#undef SPDLOG_FMT_EXTERNAL
#undef SPDLOG_COMPILED_LIB
#define FMT_USE_WINDOWS_H 0
#define spdlog aseapi_legacy_spdlog
#define fmt aseapi_legacy_fmt
#include "../../Public/Logger/spdlog/fmt/bundled/format.h"
#include "../../Public/Logger/spdlog/sinks/sink.h"
#undef fmt
#undef spdlog

namespace
{
	using namespace AseApi::Logging;
	namespace legacy = aseapi_legacy_spdlog;

	class LegacySink final : public legacy::sinks::sink
	{
	public:
		LegacySink(Writer& writer, Destination destination) : writer_(writer), destination_(destination) {}

		void log(const legacy::details::log_msg& msg) noexcept override
		{
			try
			{
				WriteLegacyLine(writer_, destination_, msg.level, {msg.formatted.data(), msg.formatted.size()});
			}
			catch (...)
			{
				OutputDebugStringA("AseApi: log sink write failed.\n");
			}
		}

		void flush() noexcept override
		{
			if (destination_ != Destination::File)
				return;

			try
			{
				FlushLegacyFile(writer_);
			}
			catch (...)
			{
				OutputDebugStringA("AseApi: log sink flush failed.\n");
			}
		}

	private:
		Writer& writer_;
		Destination destination_;
	};
}

// AseApi.def publishes this under the exact decorated name from v3.56.
std::vector<aseapi_legacy_spdlog::sink_ptr>& APIENTRY GetLogSinks()
{
	static auto* const sinks = []
	{
		auto& writer = AseApi::Logging::GetWriter();
		auto sinks = std::make_unique<std::vector<aseapi_legacy_spdlog::sink_ptr>>();
		sinks->reserve(2);
		sinks->push_back(std::make_shared<LegacySink>(writer, AseApi::Logging::Destination::Console));
		sinks->push_back(std::make_shared<LegacySink>(writer, AseApi::Logging::Destination::File));
		// Plugins can hold these references through process shutdown.
		return sinks.release();
	}();
	return *sinks;
}

aseapi_legacy_spdlog::level::level_enum APIENTRY GetLogFlushLevel()
{
	return AseApi::Logging::FlushLogsImmediately() ? aseapi_legacy_spdlog::level::info
	                                               : aseapi_legacy_spdlog::level::warn;
}

void AseApi::Logging::FlushDeferredLogs()
{
	if (!FlushLogsImmediately())
	{
		for (const auto& sink : GetLogSinks())
			sink->flush();
	}
}
