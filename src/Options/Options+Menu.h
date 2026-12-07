#pragma once

/// What the menu does with the options.
namespace NLA::Options
{
	enum class SkillSource : std::uint8_t;

	/// Writes what differs from the base options to the menu's INI, and deletes from it what doesn't. No other INI is changed.
	void Save();

	/// Writes all options at their current values to `NPCsLearnToAim.ini`, and reloads.
	void Export();

	void ResetNPC();
	void ResetPlayer();

	/// Deletes the menu's INI and reloads.
	void ResetAll();

	/// Forgets a custom skill, putting everything that scales with it back to its default skill, and saves.
	void RemoveCustomSkill(SkillSource source);
}
