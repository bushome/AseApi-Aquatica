#pragma once

#include <Windows.h>

#include <cstdint>
#include <string>
#include <string_view>

namespace API::CrashDiagnostics
{
	// The scope and referenced labels stay alive while the callback runs.
	class Activity
	{
	public:
		Activity(std::string_view kind, HMODULE owner, std::string_view plugin = {},
		         std::string_view callback = {}, uint64_t id = 0) noexcept
			: kind(kind), owner(owner), plugin(plugin), callback(callback), id(id), previous(current_)
		{
			current_ = this;
		}

		~Activity() { current_ = previous; }
		Activity(const Activity&) = delete;
		Activity& operator=(const Activity&) = delete;

		static const Activity* Current() noexcept { return current_; }

		const std::string_view kind;
		const HMODULE owner;
		const std::string_view plugin;
		const std::string_view callback;
		const uint64_t id;
		const Activity* const previous;

	private:
		inline static thread_local const Activity* current_ = nullptr;
	};

	void Initialize() noexcept;
	std::string OwnerName(HMODULE owner) noexcept;

	// Registration and removal run under the existing hook registry mutex.
	int TrackDetour(LPVOID detour, HMODULE owner, std::string_view target) noexcept;
	void UntrackDetour(int slot) noexcept;
}
