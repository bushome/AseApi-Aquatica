#include "Hooks.h"

#include <intrin.h>
#include <TlHelp32.h>

#include <string>

#include <Logger/Logger.h>

#include "CrashDiagnostics.h"
#include "Offsets.h"
#include "IBaseApi.h"
#include "Helpers.h"
#include <detours/detours.h>

namespace API
{
	Hooks::Hooks()
	{
		//No Longer Required.
	}

	bool Hooks::IsMissingSymbol(LPVOID address)
	{
		if (address == nullptr || Offsets::Get().IsMissingFunctionStub(address))
		{
			return true;
		}

		// unknown names resolve to the start of the code section
		const auto* image = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
		const auto* dos_header = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
		const auto* nt_headers = reinterpret_cast<const IMAGE_NT_HEADERS*>(image + dos_header->e_lfanew);

		return address == image + nt_headers->OptionalHeader.BaseOfCode;
	}

	Hooks::Thunk* Hooks::AllocateThunk(LPVOID destination)
	{
		constexpr size_t page_size = 4096;

		if (thunk_page_ == nullptr || thunk_page_used_ + sizeof(Thunk) > page_size)
		{
			thunk_page_ = static_cast<BYTE*>(VirtualAlloc(nullptr, page_size, MEM_COMMIT | MEM_RESERVE,
			                                              PAGE_EXECUTE_READWRITE));
			thunk_page_used_ = 0;

			if (thunk_page_ == nullptr)
			{
				return nullptr;
			}
		}

		auto* thunk = reinterpret_cast<Thunk*>(thunk_page_ + thunk_page_used_);
		thunk_page_used_ += sizeof(Thunk);

		constexpr BYTE code[8] = {0xFF, 0x25, 0x02, 0x00, 0x00, 0x00, 0xCC, 0xCC};
		memcpy(thunk->code, code, sizeof(code));
		thunk->destination = destination;

		FlushInstructionCache(GetCurrentProcess(), thunk, sizeof(Thunk));

		return thunk;
	}

	void Hooks::SetThunkDestination(Thunk* thunk, LPVOID destination)
	{
		InterlockedExchangePointer(&thunk->destination, destination);
	}

	void Hooks::Relink(Target& target)
	{
		LPVOID next = target.trampoline;
		for (const auto& hook : target.hooks)
		{
			SetThunkDestination(hook->thunk, next);
			if (!paused_modules_.contains(hook->owner))
				next = hook->detour;
		}

		SetThunkDestination(target.entry, next);
	}

	namespace
	{
		// Holds the process heap lock (HeapLock) for the thread-suspension window in AttachTarget. The C++
		// runtime and Detours allocate from the process heap.
		class HeapWindow
		{
		public:
			HeapWindow() = default;
			HeapWindow(const HeapWindow&) = delete;
			HeapWindow& operator=(const HeapWindow&) = delete;
			~HeapWindow() { Unlock(); }

			void Lock()
			{
				heap_ = GetProcessHeap();
				if (heap_ && !HeapLock(heap_))
					heap_ = nullptr;
			}

			void Unlock()
			{
				if (heap_)
				{
					HeapUnlock(heap_);
					heap_ = nullptr;
				}
			}

		private:
			HANDLE heap_ = nullptr;
		};
	}

	bool Hooks::AttachTarget(Target& target, const std::shared_ptr<Hook>& hook)
	{
		target.entry = AllocateThunk(hook->detour);
		if (target.entry == nullptr)
		{
			Log::GetLog()->error("Failed to allocate hook memory for {}", hook->name);
			return false;
		}

		// Open the handles before suspending any thread. The current thread is excluded
		// because Detours already runs the transaction on it.
		using ThreadHandle = std::unique_ptr<void, decltype(&CloseHandle)>;
		std::vector<ThreadHandle> threads;
		// Core hooks are installed at process startup before the engine can call them.
		// Later registrations have no such guarantee.
		if (!bootstrap_)
		{
			const HANDLE raw_snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
			if (raw_snapshot == INVALID_HANDLE_VALUE)
				return false;
			const ThreadHandle snapshot(raw_snapshot, CloseHandle);
			THREADENTRY32 item{ sizeof(item) };
			if (!Thread32First(snapshot.get(), &item))
				return false;
			do
			{
				if (item.th32OwnerProcessID != GetCurrentProcessId() || item.th32ThreadID == GetCurrentThreadId())
					continue;

				const HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT
				                                | SYNCHRONIZE, FALSE, item.th32ThreadID);
				if (!thread)
				{
					if (GetLastError() == ERROR_INVALID_PARAMETER)
						continue; // the thread exited since the snapshot
					Log::GetLog()->error("Could not open a server thread while installing {}", hook->name);
					return false;
				}
				ThreadHandle handle(thread, CloseHandle);
				threads.push_back(std::move(handle));
			}
			while (Thread32Next(snapshot.get(), &item));
			if (GetLastError() != ERROR_NO_MORE_FILES)
				return false;
		}

		LPVOID pointer = target.address;
		PDETOUR_TRAMPOLINE trampoline = nullptr;

		LONG error = DetourTransactionBegin();
		if (error != NO_ERROR)
		{
			Log::GetLog()->error("Failed to create Detour Transaction for {} ({})", hook->name, error);
			return false;
		}

		error = DetourAttachEx(&pointer, target.entry, &trampoline, nullptr, nullptr);
		if (error != NO_ERROR || trampoline == nullptr)
		{
			Log::GetLog()->error("Failed to attach hook for {} ({})", hook->name, error);
			DetourTransactionAbort();
			return false;
		}

		// From the first DetourUpdateThread to the commit, enlisted threads are suspended while Detours still
		// allocates and frees: each DetourUpdateThread allocates, and the commit frees its records before
		// resuming the threads. A thread suspended while it held the process heap lock would then block this
		// thread forever. Holding the heap lock across the window means no thread can be suspended while
		// holding it (one that tries to allocate waits outside the lock), and this thread can re-enter it.
		// Nothing else in the window may take a lock: log only after the lock is released.
		HeapWindow heap;
		if (!threads.empty())
			heap.Lock();

		for (const auto& thread : threads)
		{
			if (WaitForSingleObject(thread.get(), 0) == WAIT_OBJECT_0)
				continue;
			error = DetourUpdateThread(thread.get());
			if (error != NO_ERROR)
			{
				DetourTransactionAbort(); // resumes the enlisted threads
				heap.Unlock();
				Log::GetLog()->error("Failed to update a server thread for {} ({})", hook->name, error);
				return false;
			}
		}

		// the trampoline code is at the start of the detours trampoline and is ready before commit
		target.trampoline = trampoline;
		SetThunkDestination(hook->thunk, target.trampoline);

		LPVOID const previous_original = *hook->original;
		*hook->original = hook->thunk;

		error = DetourTransactionCommit();
		heap.Unlock();
		if (error != NO_ERROR)
		{
			Log::GetLog()->error("Failed to commit Detour Transaction for {} ({})", hook->name, error);
			*hook->original = previous_original;
			target.trampoline = nullptr;
			return false;
		}

		return true;
	}

	__declspec(noinline) bool Hooks::SetHookInternal(const std::string& func_name, LPVOID detour, LPVOID* original)
	{
		const LPVOID address = Offsets::Get().GetAddress(std::string_view(func_name), _ReturnAddress());
		if (IsMissingSymbol(address))
		{
			ReportDeprecatedUse(func_name, GetModuleFromAddress(_ReturnAddress()));
			Log::GetLog()->error("{} does not exist, the hook was not installed", func_name);
			return false;
		}

		if (detour == nullptr || original == nullptr)
		{
			Log::GetLog()->error("Invalid detour for {}", func_name);
			return false;
		}

		std::lock_guard<std::mutex> lock(mutex_);

		const HMODULE owner = GetModuleFromAddress(detour);
		if (paused_modules_.contains(owner))
			return false;

		// An original slot belongs to one registration, including aliases of the same target.
		for (const auto& [registered_address, registered_target] : targets_)
		{
			for (const auto& existing : registered_target.hooks)
			{
				if (registered_address == address && existing->detour == detour && existing->original == original)
					return true;

				if (existing->original == original || (registered_address == address && existing->detour == detour))
				{
					Log::GetLog()->error("Conflicting hook registration for {} (already registered for {})",
					                    func_name, existing->name);
					return false;
				}
			}
		}

		auto hook = std::make_shared<Hook>(Hook{func_name, detour, original, owner, nullptr});
		auto& target = targets_[address];

		for (const auto& existing : target.hooks)
		{
			if (existing->name != func_name)
			{
				Log::GetLog()->warn("{} has the same address as {}, the hooks share one chain", func_name,
				                    existing->name);
				break;
			}
		}

		target.hooks.reserve(target.hooks.size() + 1);
		hook->thunk = AllocateThunk(target.hooks.empty() ? target.trampoline : target.hooks.back()->detour);
		if (hook->thunk == nullptr)
		{
			Log::GetLog()->error("Failed to allocate hook memory for {}", func_name);
			return false;
		}

		if (target.trampoline == nullptr)
		{
			target.address = address;
			if (!AttachTarget(target, hook))
			{
				targets_.erase(address);
				return false;
			}

			target.hooks.push_back(hook);
			hook->diagnostic_slot = CrashDiagnostics::TrackDetour(detour, owner, func_name);
			return true;
		}

		// the new hook runs first; publish it only once its original is set
		*original = hook->thunk;
		target.hooks.push_back(hook);
		hook->diagnostic_slot = CrashDiagnostics::TrackDetour(detour, owner, func_name);
		Relink(target);

		return true;
	}

	__declspec(noinline) bool Hooks::DisableHook(const std::string& func_name, LPVOID detour)
	{
		std::lock_guard<std::mutex> lock(mutex_);

		const LPVOID address = Offsets::Get().GetAddress(std::string_view(func_name), _ReturnAddress());

		Target* target = nullptr;
		std::vector<std::shared_ptr<Hook>>::iterator iter;

		const auto find_in = [&](Target& candidate, bool match_name)
		{
			iter = std::find_if(candidate.hooks.begin(), candidate.hooks.end(),
			                    [&](const std::shared_ptr<Hook>& hook)
			                    {
				                    return hook->detour == detour && (!match_name || hook->name == func_name);
			                    });

			if (iter != candidate.hooks.end())
			{
				target = &candidate;
			}
		};

		if (!IsMissingSymbol(address))
		{
			const auto target_iter = targets_.find(address);
			if (target_iter != targets_.end())
			{
				find_in(target_iter->second, false);
			}
		}

		if (target == nullptr)
		{
			for (auto& [key, candidate] : targets_)
			{
				find_in(candidate, true);
				if (target != nullptr)
				{
					break;
				}
			}
		}

		if (target == nullptr)
		{
			Log::GetLog()->warn("Failed to find hook ({})", func_name);
			return false;
		}

		// nothing is detached, so no trampoline that a running call may still use is freed
		CrashDiagnostics::UntrackDetour((*iter)->diagnostic_slot);
		target->hooks.erase(iter);
		Relink(*target);

		return true;
	}

	void Hooks::FinishBootstrap()
	{
		std::lock_guard<std::mutex> lock(mutex_);
		bootstrap_ = false;
	}

	void Hooks::PauseModuleHooks(HMODULE module)
	{
		std::lock_guard<std::mutex> lock(mutex_);
		paused_modules_.insert(module);
		for (auto& [address, target] : targets_)
			Relink(target);
	}

	void Hooks::ResumeModuleHooks(HMODULE module)
	{
		std::lock_guard<std::mutex> lock(mutex_);
		paused_modules_.erase(module);
		for (auto& [address, target] : targets_)
			Relink(target);
	}

	void Hooks::RemoveModuleHooks(HMODULE module)
	{
		if (module == nullptr)
		{
			return;
		}

		std::lock_guard<std::mutex> lock(mutex_);

		for (auto& [key, target] : targets_)
		{
			bool changed = false;

			for (auto iter = target.hooks.begin(); iter != target.hooks.end();)
			{
				if ((*iter)->owner == module)
				{
					Log::GetLog()->warn("Plugin {} did not remove its hook on {}, removing it", GetModuleName(module),
					                    (*iter)->name);

					CrashDiagnostics::UntrackDetour((*iter)->diagnostic_slot);
					iter = target.hooks.erase(iter);
					changed = true;
				}
				else
				{
					++iter;
				}
			}

			if (changed)
			{
				Relink(target);
			}
		}
	}
} // namespace API

// Free function
ArkApi::IHooks& ArkApi::GetHooks()
{
	return reinterpret_cast<IHooks&>(*API::game_api->GetHooks());
}
