#pragma once

#include "Options+Config.h"

/// The mod's INI files.
namespace NLA::Options
{
	struct NPCConfig;
	struct PlayerConfig;

	inline const std::filesystem::path kMainIniPath = R"(Data\SKSE\Plugins\NPCsLearnToAim.ini)";
	inline const std::filesystem::path kConfigsPath = R"(Data\SKSE\Plugins\NPCsLearnToAim)";
	inline constexpr std::string_view  kMenuIniName = "NPCsLearnToAim_Menu.ini";
	inline const std::filesystem::path kMenuIniPath = kConfigsPath / kMenuIniName;

	/// Every INI but the menu's, in the order they are merged: the one next to the DLL, then those in the folder alphabetically.
	std::vector<std::filesystem::path> ConfigPaths();

	/// Adds the file's keys to `ini`, replacing those it already has. A missing file is not an error.
	bool MergeFile(CSimpleIniA& ini, const std::filesystem::path& path);
	void SaveFile(CSimpleIniA& ini, const std::filesystem::path& path);

	/// Writes how the current options of both actors differ from the given ones, or all of them with `writeDefaults`.
	void SaveActors(CSimpleIniA& ini, const NPCConfig& npc, const PlayerConfig& player, bool writeDefaults = false);
}
