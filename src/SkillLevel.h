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

		SkillLevel(const RE::TESGlobal* global, std::string_view name) :
			skill(CustomSkill{ global, std::string(name) }) {}

		/// Returns the skill that `source` stands for.
		/// @param fallback Built-in source used instead of a custom skill whose global isn't loaded.
		/// @param spell Null for weapons and the menu preview.
		/// @param magic Without a `spell` school, picks the caster's best magic school (true) or Archery (false).
		static SkillLevel For(Options::SkillSource source, Options::SkillSource fallback, const RE::MagicItem* spell, bool magic, RE::Actor* caster);

		/// Whether there is a skill.
		operator bool() const;

		float Of(RE::Actor* actor) const;

		std::string_view Name() const;

		/// `kNone` for a custom skill.
		RE::ActorValue ActorValue() const;

	private:
		struct ActorValueSkill
		{
			RE::ActorValue actorValue{ RE::ActorValue::kNone };

			bool             Exists() const;
			float            LevelOf(RE::Actor* actor) const;
			std::string_view Name() const;
		};

		struct CustomSkill
		{
			const RE::TESGlobal* global{ nullptr };
			std::string          name;

			bool             Exists() const;
			float            PlayerLevel() const;
			std::string_view Name() const;
		};

		std::variant<ActorValueSkill, CustomSkill> skill;
	};
}
