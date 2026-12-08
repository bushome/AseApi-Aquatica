#pragma once

#include "../API/Base.h"
#include "Logger/spdlog/spdlog.h"

ARK_API std::vector<spdlog::sink_ptr>& APIENTRY GetLogSinks();
ARK_API spdlog::level::level_enum APIENTRY GetLogFlushLevel();

class Log
{
public:
	Log(const Log&) = delete;
	Log(Log&&) = delete;
	Log& operator=(const Log&) = delete;
	Log& operator=(Log&&) = delete;

	static Log& Get()
	{
		static Log instance;
		return instance;
	}

	static std::shared_ptr<spdlog::logger>& GetLog()
	{
		return Get().logger_;
	}

	void Init(const std::string& plugin_name)
	{
		auto& sinks = GetLogSinks();

		logger_ = std::make_shared<spdlog::logger>(plugin_name, begin(sinks), end(sinks));

		logger_->set_pattern("%D %R [%n][%l] %v");
		// GetLogFlushLevel is only exported by this API build: looked up at run time, info elsewhere
		using FlushLevelFn = spdlog::level::level_enum (*)();
		static const FlushLevelFn flush_level = API::Compat::Find<FlushLevelFn>("?GetLogFlushLevel@@YA?AW4level_enum@level@spdlog@@XZ");
		logger_->flush_on(flush_level != nullptr ? flush_level() : spdlog::level::info);
	}

private:
	Log() = default;
	~Log() = default;

	std::shared_ptr<spdlog::logger> logger_;
};
