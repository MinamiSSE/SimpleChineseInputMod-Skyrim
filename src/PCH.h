#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <filesystem>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

#include <RE/Skyrim.h>
#include <REL/Relocation.h>
#include <SKSE/SKSE.h>

#include <Windows.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <imm.h>
#include <msctf.h>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <detours/detours.h>

using namespace std::literals;

#define DLLEXPORT extern "C" [[maybe_unused]] __declspec(dllexport)
#define RELOCATION_ID(a_se, a_ae) REL::RelocationID(a_se, a_ae)

#define INFO(...) ::spdlog::info(__VA_ARGS__)
#define WARN(...) ::spdlog::warn(__VA_ARGS__)
#define ERROR(...) ::spdlog::error(__VA_ARGS__)
#define DEBUG(...) ::spdlog::debug(__VA_ARGS__)

#define WIME_STATE_DISABLE 0
#define WIME_STATE_ENABLE 1

template <class T>
class Singleton
{
protected:
	Singleton() = default;
	~Singleton() = default;

public:
	Singleton(const Singleton&) = delete;
	Singleton& operator=(const Singleton&) = delete;

	static T* GetSingleton()
	{
		static T instance;
		return std::addressof(instance);
	}
};

// Marks character events injected by this plugin so our own input hooks let them through.
inline thread_local bool g_injectingChars = false;
// Set false after all plugins load if the full SkyrimInputMethod mod is also active.
inline std::atomic_bool g_active = true;

#define CALL_DEF(seId, aeId, seOffset, aeOffset, hookName, retName, ...)             \
	struct Hook_##hookName                                                           \
	{                                                                                \
		static retName __fastcall hooked(__VA_ARGS__);                               \
		static constexpr auto id = REL::RelocationID(seId, aeId);                    \
		static constexpr auto offset = REL::VariantOffset(seOffset, aeOffset, 0x00); \
		static inline REL::Relocation<decltype(hooked)> oldFunc;                     \
		static void Install()                                                        \
		{                                                                            \
			SKSE::AllocTrampoline(14);                                               \
			auto& trampoline = SKSE::GetTrampoline();                                \
			REL::Relocation<std::uint32_t> hook{ id, offset };                       \
			oldFunc = trampoline.write_call<5>(hook.address(), hooked);              \
		}                                                                            \
	}

#define CALL_DEF6(seId, aeId, seOffset, aeOffset, hookName, retName, ...)            \
	struct Hook_##hookName                                                           \
	{                                                                                \
		static retName __fastcall hooked(__VA_ARGS__);                               \
		static constexpr auto id = REL::RelocationID(seId, aeId);                    \
		static constexpr auto offset = REL::VariantOffset(seOffset, aeOffset, 0x00); \
		static inline REL::Relocation<decltype(&hooked)> oldFunc;                    \
		static void Install()                                                        \
		{                                                                            \
			SKSE::AllocTrampoline(14);                                               \
			auto& trampoline = SKSE::GetTrampoline();                                \
			REL::Relocation<std::uintptr_t> hook{ id, offset };                      \
			auto ptr = trampoline.write_call<6>(hook.address(), &hooked);            \
			oldFunc = *reinterpret_cast<std::uintptr_t*>(ptr);                       \
		}                                                                            \
	}

#define DETOUR_DEF(seID, aeID, hookName, retName, ...)                                           \
	struct Hook_##hookName                                                                       \
	{                                                                                            \
		static retName __fastcall hooked(__VA_ARGS__);                                           \
		static constexpr auto id = REL::RelocationID(seID, aeID);                                 \
		static inline REL::Relocation<decltype(hooked)> oldFunc;                                  \
		static void Install()                                                                    \
		{                                                                                        \
			oldFunc = id.address();                                                              \
			::DetourAttach(reinterpret_cast<void**>(&oldFunc), reinterpret_cast<void*>(hooked));  \
		}                                                                                        \
	}
