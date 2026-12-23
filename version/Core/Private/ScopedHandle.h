#pragma once

#include <memory>
#include <type_traits>
#include <windows.h>

namespace API
{
	struct HandleCloser
	{
		using pointer = HANDLE;
		void operator()(HANDLE handle) const noexcept { CloseHandle(handle); }
	};

	struct ModuleFreer
	{
		using pointer = HMODULE;
		void operator()(HMODULE module) const noexcept { FreeLibrary(module); }
	};

	// Hold a valid handle or nothing (nullptr)
	using UniqueHandle = std::unique_ptr<void, HandleCloser>;
	using UniqueModule = std::unique_ptr<std::remove_pointer_t<HMODULE>, ModuleFreer>;

	// For functions that return INVALID_HANDLE_VALUE on failure (CreateFile, CreateToolhelp32Snapshot)
	inline UniqueHandle OwnHandle(HANDLE handle) noexcept
	{
		return UniqueHandle(handle == INVALID_HANDLE_VALUE ? nullptr : handle);
	}
} // namespace API
