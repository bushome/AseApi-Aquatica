// version.dll: loads ArkApi\AseApi.dll into the server and passes the API's exports on to it (see version.def and
// api_exports.asm).
//
// The server imports version.dll at process start, so everything here runs inside DllMain, under the Windows loader
// lock. Keep it small: no network, no threads, no waiting.

#include <Windows.h>
#include <cstring>

// The API's functions. ApiExport<n> in api_exports.asm jumps to entry n
constexpr size_t api_export_count = 88;
extern "C" UINT_PTR apiProcs[api_export_count]{};

namespace
{
	HMODULE system_version_dll = nullptr;

	constexpr const char* import_names[] = {
		"GetFileVersionInfoA", "GetFileVersionInfoByHandle", "GetFileVersionInfoExA", "GetFileVersionInfoExW",
		"GetFileVersionInfoSizeA", "GetFileVersionInfoSizeExA", "GetFileVersionInfoSizeExW", "GetFileVersionInfoSizeW",
		"GetFileVersionInfoW", "VerFindFileA", "VerFindFileW", "VerInstallFileA", "VerInstallFileW", "VerLanguageNameA",
		"VerLanguageNameW", "VerQueryValueA", "VerQueryValueW"
	};
	constexpr size_t import_count = sizeof(import_names) / sizeof(import_names[0]);

	constexpr size_t max_path = 2048;

	struct Path
	{
		wchar_t text[max_path]{};

		bool Append(const wchar_t* part)
		{
			const size_t length = lstrlenW(text);
			const size_t part_length = lstrlenW(part);
			if (length + part_length >= max_path)
				return false;

			memcpy(text + length, part, (part_length + 1) * sizeof(wchar_t));
			return true;
		}
	};

	// The folder the module is in, with a trailing backslash
	bool GetModuleDir(HMODULE module, Path& dir)
	{
		const DWORD length = GetModuleFileNameW(module, dir.text, max_path);
		if (length == 0 || length >= max_path)
			return false;

		for (size_t i = length; i > 0; --i)
		{
			if (dir.text[i - 1] == L'\\' || dir.text[i - 1] == L'/')
			{
				dir.text[i] = L'\0';
				return true;
			}
		}

		return false;
	}

	// The API's own log doesn't exist yet when it can't be loaded, so the reason goes into a file of its own
	void ReportFailure(const Path& dir, const char* reason, DWORD error)
	{
		SYSTEMTIME time{};
		GetLocalTime(&time);

		char message[1024];
		const int length = wsprintfA(message, "%04u-%02u-%02u %02u:%02u:%02u  %s (error %lu)\r\n", time.wYear, time.wMonth,
		                             time.wDay, time.wHour, time.wMinute, time.wSecond, reason, error);

		OutputDebugStringA(message);

		Path path = dir;
		if (!path.Append(L"logs"))
			return;
		CreateDirectoryW(path.text, nullptr);
		if (!path.Append(L"\\AseApiLoader.log"))
			return;

		const HANDLE file = CreateFileW(path.text, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS,
		                                FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file == INVALID_HANDLE_VALUE)
			return;

		DWORD written = 0;
		WriteFile(file, message, length, &written, nullptr);
		CloseHandle(file);
	}

	// The apiProcs entry an exported jump (48 FF 25 <offset>) reads its target from, null if it isn't one of those
	UINT_PTR* JumpSlot(const BYTE* code)
	{
		if (code[0] != 0x48 || code[1] != 0xFF || code[2] != 0x25)
			return nullptr;

		int offset = 0;
		memcpy(&offset, code + 3, sizeof(offset));
		auto* slot = reinterpret_cast<UINT_PTR*>(const_cast<BYTE*>(code + 7 + offset));
		return slot >= apiProcs && slot < apiProcs + api_export_count ? slot : nullptr;
	}

	// Looks up every API function version.dll exports in AseApi.dll. Returns the name of the first one it doesn't have.
	const char* FindApiFunctions(HMODULE loader, HMODULE api)
	{
		const auto* base = reinterpret_cast<const BYTE*>(loader);
		const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
		const auto& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
		const auto* exports = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(base + directory.VirtualAddress);
		const auto* names = reinterpret_cast<const DWORD*>(base + exports->AddressOfNames);
		const auto* indexes = reinterpret_cast<const WORD*>(base + exports->AddressOfNameOrdinals);
		const auto* functions = reinterpret_cast<const DWORD*>(base + exports->AddressOfFunctions);

		const char* missing = nullptr;
		for (DWORD i = 0; i < exports->NumberOfNames; ++i)
		{
			// Only the API's names are decorated C++ names
			const auto* name = reinterpret_cast<const char*>(base + names[i]);
			if (name[0] != '?')
				continue;

			const FARPROC function = GetProcAddress(api, name);
			const DWORD address = functions[indexes[i]];
			// An address inside the export directory is a forwarder's text: Windows passes that one on itself
			const bool forwarded = address - directory.VirtualAddress < directory.Size;
			UINT_PTR* slot = forwarded ? nullptr : JumpSlot(base + address);
			if (slot != nullptr)
				*slot = reinterpret_cast<UINT_PTR>(function);
			if ((function == nullptr || (slot == nullptr && !forwarded)) && missing == nullptr)
				missing = name;
		}

		return missing;
	}

	void LoadApi(HMODULE loader)
	{
		Path dir;
		if (!GetModuleDir(loader, dir))
			return;

		Path path = dir;
		if (!path.Append(L"ArkApi\\AseApi.dll"))
			return;

		// Stays loaded until the process ends: plugins and hooks point into it
		const HMODULE api = LoadLibraryW(path.text);
		if (api == nullptr)
		{
			const DWORD error = GetLastError();
			const bool missing = GetFileAttributesW(path.text) == INVALID_FILE_ATTRIBUTES;
			ReportFailure(dir, missing
				                   ? "ArkApi\\AseApi.dll is missing. The server runs without the API and its plugins"
				                   : "ArkApi\\AseApi.dll could not be loaded. The server runs without the API and its plugins. "
				                     "Error 126 or 127 usually means that the Visual C++ runtime is missing or too old", error);
			return;
		}

		using StartFn = void (*)();
		const auto start = reinterpret_cast<StartFn>(reinterpret_cast<void*>(GetProcAddress(api, "AseApiStart")));
		if (start == nullptr)
		{
			ReportFailure(dir, "ArkApi\\AseApi.dll has no AseApiStart, so it isn't a version this loader can start. "
			                   "The server runs without the API and its plugins", GetLastError());
			return;
		}

		// A plugin that calls a missing function would crash the server, so don't start with half an API
		if (const char* missing = FindApiFunctions(loader, api))
		{
			OutputDebugStringA(missing);
			ReportFailure(dir, "ArkApi\\AseApi.dll doesn't have all functions version.dll passes on, so the two don't belong together. "
			                   "The server runs without the API and its plugins", GetLastError());
			return;
		}

		start();
	}

}

// Read by version_asm.asm, which passes the calls for the real version.dll on
extern "C" UINT_PTR mProcs[import_count]{};

namespace
{
	bool LoadSystemVersionDll()
	{
		Path path;
		const UINT length = GetSystemDirectoryW(path.text, max_path);
		if (length == 0 || length >= max_path || !path.Append(L"\\version.dll"))
			return false;

		system_version_dll = LoadLibraryW(path.text);
		if (system_version_dll == nullptr)
			return false;

		for (size_t i = 0; i < import_count; ++i)
			mProcs[i] = reinterpret_cast<UINT_PTR>(GetProcAddress(system_version_dll, import_names[i]));

		return true;
	}
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID /*reserved*/)
{
	if (reason == DLL_PROCESS_ATTACH)
	{
		DisableThreadLibraryCalls(instance);

		if (!LoadSystemVersionDll())
			return FALSE;

		LoadApi(instance);
	}

	return TRUE;
}
