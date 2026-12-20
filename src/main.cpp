#include "PCH.h"

#include "Plugin.h"

#include "Cirero.h"
#include "Hooks/InputManager.h"
#include "Hooks/RendererManager.h"
#include "Hooks/ScaleformManager.h"

#include <SKSE/Logger.h>

namespace
{
	void InitializeLog()
	{
		try {
			auto logDirectory = SKSE::log::log_directory();
			auto logPath = logDirectory ? (*logDirectory / "SimpleChineseInput.log").string()
										: std::string("Data\\SKSE\\Plugins\\SimpleChineseInput.log");
			auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(
				logPath, true);
			auto log = std::make_shared<spdlog::logger>("SimpleChineseInput", std::move(sink));
			log->set_level(spdlog::level::info);
			log->flush_on(spdlog::level::info);
			spdlog::set_default_logger(std::move(log));
			spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
		} catch (const std::exception&) {
			// Logging is optional; input must still work if the log file cannot be opened.
		}
	}

	void MessageHandler(SKSE::MessagingInterface::Message* a_msg)
	{
		switch (a_msg->type) {
		case SKSE::MessagingInterface::kPostLoad:
			if (GetModuleHandleW(L"SkyrimInputMethod.dll")) {
				g_active.store(false);
				WARN("SkyrimInputMethod.dll was loaded after Simple Chinese Input; disabling this minimal plugin to avoid duplicate hooks.");
			}
			break;

		case SKSE::MessagingInterface::kInputLoaded:
			if (g_active.load()) {
				Hooks::ScaleformManager::GetSingleton()->Install();
			}
			break;

		default:
			break;
		}
	}
}

DLLEXPORT bool SKSEAPI SKSEPlugin_Load(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	InitializeLog();

	if (GetModuleHandleW(L"SkyrimInputMethod.dll")) {
		WARN("SkyrimInputMethod.dll is loaded; Simple Chinese Input will not install duplicate IME hooks.");
		return true;
	}

	auto* messaging = SKSE::GetMessagingInterface();
	if (!messaging || !messaging->RegisterListener(MessageHandler)) {
		ERROR("Failed to register SKSE message listener.");
		return false;
	}

	Hooks::RendererManager::GetSingleton()->Install();
	Hooks::InputManager::GetSingleton()->Install();

	INFO("{} v{} loaded.", Plugin::NAME, Plugin::Version.string());
	return true;
}
