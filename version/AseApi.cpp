#include <Windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <json.hpp>
#include "Core/Private/Ark/ArkBaseApi.h"
#include "Core/Public/Logger/Logger.h"
#include "Core/Public/Tools.h"
#include "Core/Private/Helpers.h"
#include "Core/Private/ScopedHandle.h"

#pragma comment(lib, "Crypt32.lib")
#pragma comment(lib, "Iphlpapi.lib")

DWORD GetParentProcessId()
{
	const API::UniqueHandle snapshot = API::OwnHandle(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
	if (!snapshot)
		return 0;

	const DWORD process_id = GetCurrentProcessId();
	PROCESSENTRY32 entry{};
	entry.dwSize = sizeof(entry);

	for (BOOL found = Process32First(snapshot.get(), &entry); found; found = Process32Next(snapshot.get(), &entry))
	{
		if (entry.th32ProcessID == process_id)
			return entry.th32ParentProcessID;
	}

	return 0;
}

bool AttachToParent()
{
	return API::GetSettingBool(API::ReadSettings(), "AttachToParent", false);
}

void OpenConsole()
{
	DWORD parentProcessId = GetParentProcessId();
	bool attachToParent = AttachToParent();
	if (GetConsoleWindow())
		return;
	if (attachToParent && parentProcessId && AttachConsole(parentProcessId))
		return;
	AllocConsole();
	FILE* p_cout;
	freopen_s(&p_cout, "conout$", "w", stdout);
	SetConsoleOutputCP(CP_UTF8);
}

std::time_t GetFileWriteTime(const std::filesystem::path& filename)
{
	struct _stat64 fileInfo {};
	if (_wstati64(filename.wstring().c_str(), &fileInfo) != 0)
	{
		throw std::runtime_error("Failed to get last write time.");
	}
	return fileInfo.st_mtime;
}

void PruneOldLogs()
{
	namespace fs = std::filesystem;

	const auto now = std::chrono::system_clock::now();

	const std::string current_dir = API::Tools::GetCurrentDir();

	for (const auto& file : fs::directory_iterator(current_dir + "/logs"))
	{
		const std::time_t ftime = GetFileWriteTime(file);

		if (file.path().filename() == "ArkApi.log")
		{
			tm tm{};
			localtime_s(&tm, &ftime);

			char time_str[64];
			strftime(time_str, 64, "%Y-%m-%d-%H-%M", &tm);

			const std::string new_name = "ArkApi_" + std::string(time_str) + ".log";
			std::rename(file.path().generic_string().data(), (current_dir + "/logs/" + new_name).data());
		}

		const auto time_point = std::chrono::system_clock::from_time_t(ftime);

		auto diff = std::chrono::duration_cast<std::chrono::hours>(now - time_point);
		if (diff.count() >= 24 * 14) // 14 days
		{
			fs::remove(file);
		}
	}
}

std::string DetectGame()
{
	namespace fs = std::filesystem;

	const std::string current_dir = API::Tools::GetCurrentDir();

	for (const auto& directory_entry : fs::directory_iterator(current_dir))
	{
		const auto& path = directory_entry.path();
		if (is_directory(path))
		{
			const auto name = path.filename().stem().generic_string();
			if (name == "ArkApi")
			{
				return "Ark";
			}
		}
	}

	return "";
}

void Init()
{
	namespace fs = std::filesystem;

	OpenConsole();

	const std::string current_dir = API::Tools::GetCurrentDir();

	if (!fs::exists(current_dir + "/logs"))
	{
		fs::create_directory(current_dir + "/logs");
	}

	std::string prune_error;
	try
	{
		PruneOldLogs();
	}
	catch (const std::exception& error)
	{
		prune_error = error.what();
	}

	Log::Get().Init("API");

	if (!prune_error.empty())
	{
		Log::GetLog()->warn("Failed to prune old logs - {}", prune_error);
	}

	std::string settings_error;
	API::ReadSettings(&settings_error);
	if (!settings_error.empty())
	{
		Log::GetLog()->error(settings_error);
	}

	const std::string game_name = DetectGame();
	if (game_name == "Ark")
		API::game_api = std::make_unique<API::ArkBaseApi>();
	else
	{
		Log::GetLog()->critical("Failed to detect game");
		return;
	}

	if (!API::game_api->Init())
	{
		Log::GetLog()->critical("The API failed to initialize, no plugins will be loaded");
	}
}

// Called by the loader (version.dll) right after it has loaded this DLL. Still inside the loader's DllMain.
extern "C" __declspec(dllexport) void AseApiStart()
{
	static bool started = false;
	if (started)
		return;
	started = true;

	try
	{
		Init();
	}
	catch (const std::exception& error)
	{
		OutputDebugStringA("ArkApi: initialization failed - ");
		OutputDebugStringA(error.what());

		if (Log::GetLog())
		{
			Log::GetLog()->critical("Initialization failed - {}", error.what());
		}
	}
}

BOOL WINAPI DllMain(HINSTANCE hinst_dll, DWORD fdw_reason, LPVOID /*unused*/)
{
	if (fdw_reason == DLL_PROCESS_ATTACH)
	{
		DisableThreadLibraryCalls(hinst_dll);
	}

	return TRUE;
}
