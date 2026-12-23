#include "Helpers.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <locale>
#include <cstdint>
#include <memory>
#include <TlHelp32.h>

#include <Logger/Logger.h>
#include <Tools.h>

namespace API
{
	void MergePdbConfig(nlohmann::json& left, const nlohmann::json& right)
	{
		nlohmann::json pdb_config_result({});

		pdb_config_result["structures"] = MergeStringArrays(left.value("structures", std::vector<std::string>{}),
		                                                    right.value("structures", std::vector<std::string>{}));
		pdb_config_result["functions"] = MergeStringArrays(left.value("functions", std::vector<std::string>{}),
		                                                   right.value("functions", std::vector<std::string>{}));
		pdb_config_result["globals"] = MergeStringArrays(left.value("globals", std::vector<std::string>{}),
		                                                 right.value("globals", std::vector<std::string>{}));

		left = pdb_config_result;
	}

	std::vector<std::string> MergeStringArrays(std::vector<std::string> first, std::vector<std::string> second)
	{
		const auto less = [](const std::string& s1, const std::string& s2)
		{
			return std::lexicographical_compare(
				s1.begin(),
				s1.end(),
				s2.begin(),
				s2.end(),
				[](char c1, char c2)
				{
					return std::tolower(static_cast<unsigned char>(c1)) < std::tolower(static_cast<unsigned char>(c2));
				}
			);
		};

		const auto equal = [](const std::string& s1, const std::string& s2)
		{
			return std::equal(
				s1.begin(),
				s1.end(),
				s2.begin(),
				s2.end(),
				[](char c1, char c2)
				{
					return std::tolower(static_cast<unsigned char>(c1)) == std::tolower(static_cast<unsigned char>(c2));
				}
			);
		};

		std::vector<std::string> merged, unique;
		std::sort(first.begin(), first.end(), less);
		std::sort(second.begin(), second.end(), less);
		std::set_union(first.begin(), first.end(), second.begin(), second.end(), std::back_inserter(merged), less);
		std::unique_copy(merged.begin(), merged.end(), std::back_inserter(unique), equal);

		return unique;
	}

	std::string ReplaceString(std::string subject, const std::string& search, const std::string& replace)
	{
		if (search.empty())
		{
			return subject;
		}

		size_t pos = 0;
		while ((pos = subject.find(search, pos)) != std::string::npos)
		{
			subject.replace(pos, search.length(), replace);
			pos += replace.length();
		}

		return subject;
	}

	nlohmann::json ReadSettings(std::string* error)
	{
		const std::string config_path = ArkApi::Tools::GetCurrentDir() + "/config.json";

		std::ifstream file{config_path};
		if (!file.is_open())
		{
			return nlohmann::json::object();
		}

		const nlohmann::json config = nlohmann::json::parse(file, nullptr, false);
		if (config.is_discarded() || !config.is_object())
		{
			if (error)
			{
				*error = "config.json is not valid JSON, using default settings";
			}

			return nlohmann::json::object();
		}

		const auto iter = config.find("settings");
		if (iter == config.end() || !iter->is_object())
		{
			if (error)
			{
				*error = "config.json has no \"settings\" object, using default settings";
			}

			return nlohmann::json::object();
		}

		return *iter;
	}

	namespace
	{
		void LogWrongType(const char* key)
		{
			if (Log::GetLog())
			{
				Log::GetLog()->error("config.json setting {} has the wrong type, using the default", key);
			}
		}
	}

	bool GetSettingBool(const nlohmann::json& settings, const char* key, bool default_value)
	{
		const auto iter = settings.find(key);
		if (iter == settings.end())
		{
			return default_value;
		}

		if (!iter->is_boolean())
		{
			LogWrongType(key);
			return default_value;
		}

		return iter->get<bool>();
	}

	int GetSettingInt(const nlohmann::json& settings, const char* key, int default_value)
	{
		const auto iter = settings.find(key);
		if (iter == settings.end())
		{
			return default_value;
		}

		if (!iter->is_number_integer())
		{
			LogWrongType(key);
			return default_value;
		}

		return iter->get<int>();
	}

	std::string GetSettingString(const nlohmann::json& settings, const char* key, const std::string& default_value)
	{
		const auto iter = settings.find(key);
		if (iter == settings.end())
		{
			return default_value;
		}

		if (!iter->is_string())
		{
			LogWrongType(key);
			return default_value;
		}

		return iter->get<std::string>();
	}

	HMODULE GetModuleFromAddress(const void* address)
	{
		HMODULE module = nullptr;
		if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		                        static_cast<LPCWSTR>(address), &module))
		{
			return nullptr;
		}

		return module;
	}

	bool ImportsApiFromVersionDll(HMODULE module) noexcept
	{
		const auto* base = reinterpret_cast<const BYTE*>(module);
		if (base == nullptr)
			return false;

		const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
		const auto& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
		if (directory.VirtualAddress == 0)
			return false;

		for (auto* import = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + directory.VirtualAddress);
		     import->Name != 0; ++import)
		{
			// Without this table the names were overwritten with addresses when the DLL was loaded
			if (_stricmp(reinterpret_cast<const char*>(base + import->Name), "version.dll") != 0
				|| import->OriginalFirstThunk == 0)
				continue;

			for (auto* thunk = reinterpret_cast<const IMAGE_THUNK_DATA*>(base + import->OriginalFirstThunk);
			     thunk->u1.AddressOfData != 0; ++thunk)
			{
				if (!IMAGE_SNAP_BY_ORDINAL(thunk->u1.Ordinal)
					&& reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + thunk->u1.AddressOfData)->Name[0] == '?')
					return true;
			}
		}

		return false;
	}

	std::string GetModuleName(HMODULE module)
	{
		if (module == nullptr)
		{
			return "unknown";
		}

		wchar_t buffer[MAX_PATH * 4];
		const DWORD length = GetModuleFileNameW(module, buffer, static_cast<DWORD>(std::size(buffer)));
		if (length == 0 || length >= std::size(buffer))
		{
			return "unknown";
		}

		std::wstring path(buffer, length);
		const auto slash = path.find_last_of(L"\\/");
		if (slash != std::wstring::npos)
		{
			path = path.substr(slash + 1);
		}

		const auto dot = path.find_last_of(L'.');
		if (dot != std::wstring::npos)
		{
			path = path.substr(0, dot);
		}

		return ArkApi::Tools::Utf8Encode(path);
	}

	bool IsModuleOnStack(HMODULE module)
	{
		if (module == nullptr)
		{
			return false;
		}

		const auto* base = reinterpret_cast<const BYTE*>(module);
		const auto* dos_header = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
		const auto* nt_headers = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos_header->e_lfanew);
		const BYTE* end = base + nt_headers->OptionalHeader.SizeOfImage;

		constexpr ULONG batch = 62;
		void* frames[batch];
		ULONG skip = 0;

		for (;;)
		{
			const USHORT captured = RtlCaptureStackBackTrace(skip, batch, frames, nullptr);
			for (USHORT i = 0; i < captured; ++i)
			{
				const auto* address = static_cast<const BYTE*>(frames[i]);
				if (address >= base && address < end)
				{
					return true;
				}
			}

			if (captured < batch || skip > 4096)
			{
				return false;
			}

			skip += captured;
		}
	}

	bool HasForeignModuleFrames(HMODULE module, bool only_engine_threads)
	{
		struct Image
		{
			std::uintptr_t start;
			const IMAGE_NT_HEADERS* headers;

			explicit Image(HMODULE handle) : start(reinterpret_cast<std::uintptr_t>(handle)),
				headers(reinterpret_cast<const IMAGE_NT_HEADERS*>(start +
					reinterpret_cast<const IMAGE_DOS_HEADER*>(start)->e_lfanew))
			{
			}

			bool ContainsCode(std::uintptr_t address) const
			{
				if (address < start || address - start >= headers->OptionalHeader.SizeOfImage)
					return false;
				const auto* sections = IMAGE_FIRST_SECTION(headers);
				for (WORD i = 0; i < headers->FileHeader.NumberOfSections; ++i)
				{
					const auto& section = sections[i];
					if ((section.Characteristics & IMAGE_SCN_MEM_EXECUTE) && address - start >= section.VirtualAddress
						&& address - start - section.VirtualAddress < section.Misc.VirtualSize)
						return true;
				}
				return false;
			}
		};

		const Image plugin(module);
		const Image game(GetModuleHandleW(nullptr));

		const HANDLE raw_snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
		if (raw_snapshot == INVALID_HANDLE_VALUE)
			return true;
		using Handle = std::unique_ptr<void, decltype(&CloseHandle)>;
		const Handle snapshot(raw_snapshot, CloseHandle);
		THREADENTRY32 item{ sizeof(item) };
		if (!Thread32First(snapshot.get(), &item))
			return true;

		do
		{
			if (item.th32OwnerProcessID != GetCurrentProcessId() || item.th32ThreadID == GetCurrentThreadId())
				continue;
			const Handle thread(OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | SYNCHRONIZE,
			                               FALSE, item.th32ThreadID), CloseHandle);
			if (!thread)
			{
				if (GetLastError() == ERROR_INVALID_PARAMETER)
					continue;
				return true;
			}
			if (SuspendThread(thread.get()) == DWORD(-1))
			{
				if (WaitForSingleObject(thread.get(), 0) == WAIT_OBJECT_0)
					continue;
				return true;
			}
			struct Resume
			{
				HANDLE thread;
				~Resume() { ResumeThread(thread); }
			} resume{thread.get()};

			// Conservatively inspect a suspended thread's live stack for executable addresses.
			// This can postpone an unload on a stale pointer and does not depend on unwind metadata.
			CONTEXT context{};
			context.ContextFlags = CONTEXT_CONTROL;
			if (!GetThreadContext(thread.get(), &context))
				return true;
			bool saw_plugin = plugin.ContainsCode(context.Rip);
			bool saw_engine = !only_engine_threads || game.ContainsCode(context.Rip);
			auto address = static_cast<std::uintptr_t>(context.Rsp);
			MEMORY_BASIC_INFORMATION stack{};
			if (!VirtualQuery(reinterpret_cast<const void*>(address), &stack, sizeof(stack)))
				return true;

			const auto end = reinterpret_cast<std::uintptr_t>(stack.BaseAddress) + stack.RegionSize;
			while (address < end && !(saw_plugin && saw_engine))
			{
				std::uintptr_t words[256];
				const SIZE_T bytes = (std::min)(end - address, sizeof(words));
				if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), words, bytes, nullptr))
					return true;
				for (SIZE_T i = 0; i < bytes / sizeof(words[0]); ++i)
				{
					saw_plugin = saw_plugin || plugin.ContainsCode(words[i]);
					saw_engine = saw_engine || game.ContainsCode(words[i]);
				}
				address += bytes;
			}
			if (saw_plugin && saw_engine)
				return true;
		}
		while (Thread32Next(snapshot.get(), &item));

		return GetLastError() != ERROR_NO_MORE_FILES;
	}

} // namespace API
