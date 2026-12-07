#pragma once

/// Access to the options for scripts, who address one as "<INI key>:<INI section>", e.g. "bBowEnabled:NPC". Their changes are written to
/// `NPCsLearnToAim_Papyrus.ini`, so the menu's still win over them.
namespace NLA::Options
{
	/// The current value of an option, as written in the INI. Empty if there is no such option.
	std::optional<std::string> GetOption(std::string_view option);

	/// Writes an option to the scripts' INI and reloads. False if there is no such option or the value doesn't suit it.
	bool SetScriptOption(std::string_view option, std::string_view value);

	/// Deletes an option from the scripts' INI and reloads. False if there is no such option.
	bool ResetScriptOption(std::string_view option);

	/// Deletes the scripts' INI and reloads.
	void ResetScriptOptions();

	/// Reads all INIs again. `report` logs what was read and the resulting options.
	/// `knownScripts` is the scripts' INI if it is already read, and `menuOut` receives the menu's.
	void Reload(bool report, CSimpleIniA* knownScripts = nullptr, CSimpleIniA* menuOut = nullptr);
}
