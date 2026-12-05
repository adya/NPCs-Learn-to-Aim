#pragma once

#include "Options.h"

namespace NLA
{
	class SkillLevel
	{
	public:
		SkillLevel() = default;

		explicit SkillLevel(RE::ActorValue actorValue) :
			skill(ActorValueSkill{ actorValue }) {}

		/// `legendary` is null for a custom skill that doesn't count how many times it was made legendary.
		SkillLevel(const RE::TESGlobal* level, const RE::TESGlobal* legendary, std::string_view name) :
			skill(CustomSkill{ level, legendary, std::string(name) }) {}

		/// Returns the skill that `source` stands for.
		/// @param fallback Built-in source used instead of a custom skill whose global isn't loaded.
		/// @param spell Null for weapons and the menu preview.
		/// @param magic Without a `spell` school, picks the caster's best magic school (true) or Archery (false).
		static SkillLevel For(Options::SkillSource source, Options::SkillSource fallback, const RE::MagicItem* spell, bool magic, RE::Actor* caster);

		/// Whether there is a skill.
		operator bool() const;

		float Of(RE::Actor* actor) const;

		/// Flat skill bonus the Player gets for having made the skill legendary.
		float LegendaryBonus(RE::Actor* actor) const;

		std::string_view Name() const;

		/// `kNone` for a custom skill.
		RE::ActorValue ActorValue() const;

	private:
		struct ActorValueSkill
		{
			RE::ActorValue actorValue{ RE::ActorValue::kNone };

			bool             Exists() const;
			float            LevelOf(RE::Actor* actor) const;
			std::uint32_t    TimesLegendary() const;
			std::string_view Name() const;
		};

		struct CustomSkill
		{
			const RE::TESGlobal* level{ nullptr };
			const RE::TESGlobal* legendary{ nullptr };
			std::string          name;

			bool             Exists() const;
			float            PlayerLevel() const;
			std::uint32_t    TimesLegendary() const;
			std::string_view Name() const;
		};

		std::variant<ActorValueSkill, CustomSkill> skill;
	};
}
