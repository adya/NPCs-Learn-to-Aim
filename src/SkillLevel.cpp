#include "SkillLevel.h"
#include "CustomSkills.h"

namespace NLA
{
	namespace
	{
		RE::ActorValue HighestMagicSkill(RE::Actor* actor) {
			std::array<RE::ActorValue, 5> properties = { RE::ActorValue::kAlteration, RE::ActorValue::kConjuration, RE::ActorValue::kDestruction, RE::ActorValue::kIllusion, RE::ActorValue::kRestoration };

			return *std::ranges::max_element(properties, [&actor](RE::ActorValue a, RE::ActorValue b) {
				return actor->AsActorValueOwner()->GetActorValue(a) < actor->AsActorValueOwner()->GetActorValue(b);
			});
		}

		RE::ActorValue ActorValueForSource(Options::SkillSource source, const RE::MagicItem* spell, bool magic, RE::Actor* caster) {
			switch (source) {
			case Options::SkillSource::kEnchanting:
				return RE::ActorValue::kEnchanting;
			case Options::SkillSource::kArchery:
				return RE::ActorValue::kArchery;
			case Options::SkillSource::kHighest:
				return HighestMagicSkill(caster);
			default:
				if (!spell) {
					// A weapon has no magic school. Without a spell to take it from, magic aims by the caster's best school.
					return magic ? HighestMagicSkill(caster) : RE::ActorValue::kArchery;
				}

				if (auto effect = spell->GetCostliestEffectItem(); effect) {
					if (auto base = effect->baseEffect; base) {
						if (auto skill = base->GetMagickSkill(); skill != RE::ActorValue::kNone) {
							return skill;
						}
					}
				}
				// Spells without a magic school still aim by the caster's best school.
				return HighestMagicSkill(caster);
			}
		}
	}

	bool SkillLevel::ActorValueSkill::Exists() const {
		return actorValue != RE::ActorValue::kNone;
	}

	float SkillLevel::ActorValueSkill::LevelOf(RE::Actor* actor) const {
		return actor && Exists() ? actor->AsActorValueOwner()->GetActorValue(actorValue) : 0.0f;
	}

	std::string_view SkillLevel::ActorValueSkill::Name() const {
		const char* name = RE::ActorValueList::GetActorValueName(actorValue);
		return name ? name : std::string_view{};
	}
}

namespace NLA
{
	bool SkillLevel::CustomSkill::Exists() const {
		return global != nullptr;
	}

	float SkillLevel::CustomSkill::PlayerLevel() const {
		return Exists() ? global->value : 0.0f;
	}

	std::string_view SkillLevel::CustomSkill::Name() const {
		return name;
	}
}

namespace NLA
{
	SkillLevel::operator bool() const {
		return std::visit([](const auto& source) { return source.Exists(); }, skill);
	}

	float SkillLevel::Of(RE::Actor* actor) const {
		if (const auto* custom = std::get_if<CustomSkill>(&skill)) {
			return custom->PlayerLevel();
		}
		return std::get<ActorValueSkill>(skill).LevelOf(actor);
	}

	std::string_view SkillLevel::Name() const {
		return std::visit([](const auto& source) { return source.Name(); }, skill);
	}

	RE::ActorValue SkillLevel::ActorValue() const {
		const auto* source = std::get_if<ActorValueSkill>(&skill);
		return source ? source->actorValue : RE::ActorValue::kNone;
	}

	SkillLevel SkillLevel::For(Options::SkillSource source, Options::SkillSource fallback, const RE::MagicItem* spell, bool magic, RE::Actor* caster) {
		if (CustomSkills::IsCustom(source)) {
			if (const auto* custom = CustomSkills::Find(source); custom && custom->global) {
				return { custom->global, custom->name };
			}
			source = fallback;
		}

		return SkillLevel{ ActorValueForSource(source, spell, magic, caster) };
	}
}
