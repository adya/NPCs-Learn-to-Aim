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
	inline constexpr std::string_view  kScriptIniName = "NPCsLearnToAim_Papyrus.ini";
	inline const std::filesystem::path kScriptIniPath = kConfigsPath / kScriptIniName;

	/// Every INI but the menu's and the scripts', in the order they are merged: the one next to the DLL, then those in the folder alphabetically.
	std::vector<std::filesystem::path> ConfigPaths();

	/// Adds the file's keys to `ini`, replacing those it already has. A missing file is not an error.
	bool MergeFile(CSimpleIniA& ini, const std::filesystem::path& path);
	bool SaveFile(CSimpleIniA& ini, const std::filesystem::path& path);

	/// Writes to `section` how `custom` differs from `defaults`, or all of it with `writeDefaults`. Options that are `kNone` in the defaults are
	/// not supported and are skipped.
	void SaveConfig(CSimpleIniA& ini, const char* section, const Config& custom, const Config& defaults, bool writeDefaults = false);

	/// Writes how the current options of both actors differ from the given ones, or all of them with `writeDefaults`.
	void SaveActors(CSimpleIniA& ini, const NPCConfig& npc, const PlayerConfig& player, bool writeDefaults = false);

	/// Writes every option at its current value, whether or not it differs from the default.
	void WriteAll(CSimpleIniA& ini);
}
