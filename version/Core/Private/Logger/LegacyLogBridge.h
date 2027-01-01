#pragma once

#include <string_view>

namespace AseApi::Logging
{
	class Writer;
	enum class Destination { Console, File };

	bool FlushLogsImmediately();
	void FlushDeferredLogs();

	Writer& GetWriter();
	void WriteLegacyLine(Writer& writer, Destination destination, int level, std::string_view line);
	void FlushLegacyFile(Writer& writer);
}
