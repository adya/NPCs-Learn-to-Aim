#pragma once

#include "Options.h"

namespace NLA::CustomSkills
{
	inline constexpr std::size_t      kCapacity = 32;
	inline constexpr std::size_t      kMaxNameLength = 32;
	inline constexpr std::string_view kFormSeparator = "|";

	struct Skill
	{
		std::string name;

		std::string rawForm;

		const RE::TESGlobal* global = nullptr;
		/// Counts how many times the skill was made legendary. Null if none is declared or it isn't loaded.
		const RE::TESGlobal* legendary = nullptr;
		/// Whether the slot holds a skill.
		bool used = false;
	};

	bool IsCustom(Options::SkillSource source);

	/// Null if `source` isn't a custom skill that is declared.
	const Skill* Find(Options::SkillSource source);

	std::optional<Options::SkillSource> FindByName(std::string_view name);

	/// The declared skills, in the order of their slots.
	std::vector<Options::SkillSource> All();

	/// Why a skill can't be added under a name.
	enum class NameError : std::uint8_t
	{
		kNone,
		kEmpty,
		/// Longer than `kMaxNameLength`.
		kTooLong,
		/// Has one of `= [ ] ; # %`, or starts or ends with a space.
		kInvalidCharacters,
		/// The name of a built-in skill source.
		kReserved,
		kDuplicate,
		/// All `kCapacity` slots are taken.
		kFull
	};

	NameError ValidateName(std::string_view name);

	/// Declares a skill. Does nothing unless `ValidateName(name)` is `kNone`.
	void Add(std::string_view name, std::string_view form);

	/// Only forgets the skill: whatever scales with it must be changed first, see `Options::RemoveCustomSkill`.
	void Remove(Options::SkillSource source);

	/// How `global` is written in the INI. Empty if it can't be, which is the case for one that comes from no plugin.
	std::string FormSpec(const RE::TESGlobal* global);

	/// Replaces the declared skills with those of the INIs: `menu` adds to `base` and replaces its skills. An empty value removes one.
	void Load(CSimpleIniA& base, CSimpleIniA& menu);

	/// Writes to the menu's INI how the declared skills differ from those of `base`.
	void Save(CSimpleIniA& menu);

	/// Writes all declared skills.
	void Export(CSimpleIniA& ini);

	/// Looks up the globals. Forms exist only from `kDataLoaded` on, and skills loaded before that are resolved here.
	void Lookup();
}
