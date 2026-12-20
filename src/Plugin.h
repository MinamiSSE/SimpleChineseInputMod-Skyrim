#pragma once

namespace Plugin
{
	inline constexpr auto NAME = "Simple Chinese Input"sv;
	inline constexpr auto AUTHOR = "ColaTea (minimal no-GUI fork)"sv;
	inline constexpr REL::Version Version{ 1, 0, 0 };
}

DLLEXPORT constinit auto SKSEPlugin_Version = []() noexcept
{
	SKSE::PluginVersionData data{};

	data.PluginVersion(Plugin::Version);
	data.PluginName(Plugin::NAME);
	data.AuthorName(Plugin::AUTHOR);
	data.UsesAddressLibrary(true);
	data.HasNoStructUse(true);

	return data;
}();

DLLEXPORT bool SKSEAPI SKSEPlugin_Query(const SKSE::QueryInterface*, SKSE::PluginInfo* pluginInfo)
{
	pluginInfo->name = SKSEPlugin_Version.pluginName;
	pluginInfo->infoVersion = SKSE::PluginInfo::kVersion;
	pluginInfo->version = SKSEPlugin_Version.pluginVersion;
	return true;
}
