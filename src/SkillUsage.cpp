#include "SkillUsage.h"
#include "Helpers.h"

namespace NLA
{
	namespace
	{
		SkillLevel SkillFor(const Options::AttackKind& kind, const RE::MagicItem* spell, RE::Actor* caster, SkillUsageContext context);

		float BlindnessOf(RE::Actor* actor) {
			return std::clamp(actor->AsActorValueOwner()->GetActorValue(RE::ActorValue::kBlindness), 0.0f, 1.0f);
		}
	}

	SkillUsage::SkillUsage(const RE::TESObjectWEAP* weapon, RE::Actor* attacker, SkillUsageContext context) {
		if (!weapon || !attacker || !Options::ShouldLearn(attacker))
			return;

		const auto* weaponKind = Weapon::KindOf(weapon);
		if (!weaponKind)
			return;

		const auto& options = Options::For(attacker);

		kind = weaponKind;
		this->context = context;

		const auto& attack = options.For(*kind);
		if (!attack.enabled)
			return;

		const auto use = [&](const Options::Bounds& scale, const Options::SkillBasedValue& value) {
			skill = SkillFor(*kind, nullptr, attacker, context);
			bounds = scale;
			static_cast<Options::SkillBasedValue&>(*this) = value;
		};

		switch (context) {
		case kChargeTime:
			if (attack.speed.enabled) {
				use(attack.speed.bounds, attack.speed);
			}
			break;

		case kSkillShot:
			// Skill shots are an NPC-only feature.
			if (!attacker->IsPlayerRef() && attack.skillShot.enabled) {
				use(attack.skillShot.bounds, attack.skillShot);
			}
			break;

		case kAccuracy:
		case kPrecision:
			if (attack.aiming && attack.AimFor(context).enabled) {
				const auto& aim = attack.AimFor(context);
				use(aim.bounds, aim);
				blindnessMultiplier = attack.BlindnessFor(context);
			}
			break;

		default:
			break;
		}
	}

	namespace
	{
		/// `spell` is null for weapons.
		SkillLevel SkillFor(const Options::AttackKind& kind, const RE::MagicItem* spell, RE::Actor* caster, SkillUsageContext context) {
			using Sources = Options::Config::SkillSources;

			Options::SkillSource Sources::* field;
			switch (context) {
			case kChargeTime:
				field = &Sources::speed;
				break;
			case kRange:
				field = &Sources::range;
				break;
			case kAccuracy:
				field = &Sources::accuracy;
				break;
			case kPrecision:
				field = &Sources::precision;
				break;
			case kRetarget:
				field = &Sources::retarget;
				break;
			default:
				field = &Sources::skillShot;
				break;
			}

			const auto source = (Options::For(caster).*kind.config).skills.*field;
			// Only the Player's config can name custom skills, so the Player's default is the one to fall back to.
			const auto fallback = (Options::PlayerConfig::defaultConfig.*kind.config).skills.*field;

			return SkillLevel::For(source, fallback, spell, kind.magic, caster);
		}
	}

	SkillUsage::SkillUsage(const RE::MagicItem* spell, RE::Actor* attacker, SkillUsageContext context) {
		if (!spell || !attacker || !Options::ShouldLearn(attacker))
			return;

		const auto* spellKind = Options::AttackKind::For(spell);
		if (!spellKind)
			return;

		const auto castingType = spell->GetCastingType();
		if (spellKind != &Options::AttackKind::kScroll && castingType != RE::MagicSystem::CastingType::kFireAndForget && castingType != RE::MagicSystem::CastingType::kConcentration)
			return;

		const auto& options = Options::For(attacker);
		const bool  isAimed = spell->GetDelivery() == RE::MagicSystem::Delivery::kAimed;

		kind = spellKind;
		this->context = context;

		const auto& attack = options.For(*kind);
		if (!attack.enabled)
			return;

		const auto use = [&](const Options::Bounds& scale, const Options::SkillBasedValue& value) {
			skill = SkillFor(*kind, spell, attacker, context);
			bounds = scale;
			static_cast<Options::SkillBasedValue&>(*this) = value;
		};

		switch (context) {
		case kChargeTime:
			if (attack.speed.enabled) {
				use(attack.speed.bounds, attack.speed);
			}
			break;

		case kRange:
			if (isAimed && kind->range && attack.range.enabled) {
				use(attack.range.bounds, attack.range);
			}
			break;

		case kSkillShot:
			// Skill shots are an NPC-only feature.
			if (isAimed && !attacker->IsPlayerRef() && attack.skillShot.enabled) {
				use(attack.skillShot.bounds, attack.skillShot);
			}
			break;

		case kRetarget:
			if (isAimed && attack.aiming && attack.retarget.enabled && kind->concentration) {
				use(attack.retarget.bounds, attack.retarget);
				blindnessMultiplier = attack.BlindnessFor(context);
			}
			break;

		case kAccuracy:
		case kPrecision:
			if (isAimed && attack.aiming && attack.AimFor(context).enabled) {
				const auto& aim = attack.AimFor(context);
				use(aim.bounds, aim);
				blindnessMultiplier = attack.BlindnessFor(context);
			}
			break;

		default:
			break;
		}
	}

	float SkillProgress(float min, float max, float skill) {
		constexpr float shape = 1.6f;
		constexpr float saturation = 2.8f;

		const float t = std::max(0.0f, skill) / 100.0f;
		const float progress = (1.0f - std::exp(-saturation * std::pow(t, shape))) / (1.0f - std::exp(-saturation));

		return min + (max - min) * progress;
	}

	float Details::SkillFactorFor(const Options::Bounds& bounds, float effectiveSkill) {
		if (bounds.from == bounds.to)
			return bounds.from;

		return SkillProgress(bounds.from, bounds.to, effectiveSkill);
	}

	float SkillUsage::SkillFactor(RE::Actor* actor) const {
		if (!actor || !skill)
			return 1.0f;

		return Details::BlindedFactor(context, Details::SkillFactorFor(bounds, EffectiveSkill(actor)), blindnessMultiplier, BlindnessOf(actor));
	}

	float Details::BlindedFactor(SkillUsageContext context, float factor, float multiplier, float blindness) {
		// How much of the multiplier applies: none when sighted, all of it when fully blind.
		const float effect = 1.0f + (multiplier - 1.0f) * blindness;

		switch (context) {
		case kAccuracy:
		case kRetarget:
			// Both are sizes (the miss area and the stream's step), so more blindness makes them bigger.
			return std::max(0.0f, factor * effect);
		case kPrecision:
			// A lower focus is worse, so the same x1.50 that widens the spread takes half of the focus away.
			return std::max(0.0f, factor * (2.0f - effect));
		default:
			return factor;
		}
	}

	float Details::MaxSpreadFor(float accuracyFactor) {
		constexpr float toRadians = std::numbers::pi_v<float> / 180.0f;
		return accuracyFactor * Settings::fBowNPCSpreadAngle() * toRadians;
	}

	float SkillUsage::MaxSpread(RE::Actor* actor) const {
		return Details::MaxSpreadFor(SkillFactor(actor));
	}

	RE::NiPoint2 Details::SpreadOffset(float maxSpread, float focus, float radiusRoll, float angle) {
		// The floor keeps `pow` finite and the distribution a valid one when the skill curve overshoots a decreasing focus.
		constexpr float minFocus = 0.05f;

		// `focus` 0.5 spreads shots evenly over the disc, higher pulls them towards the center and lower pushes them to the edge.
		const float spread = maxSpread * std::pow(radiusRoll, std::max(focus, minFocus));

		return { std::sin(angle) * spread, std::cos(angle) * spread };
	}

	RE::NiPoint2 RandomSpreadOffset(float maxSpread, float focus) {
		std::uniform_real_distribution<float> angleRND(0, 2 * std::numbers::pi_v<float>);
		std::uniform_real_distribution<float> radiusRND(0, 1);

		const float radiusRoll = radiusRND(rnd);
		const float angle = angleRND(rnd);  // pick a random direction on a circle.

		return Details::SpreadOffset(maxSpread, focus, radiusRoll, angle);
	}

	float SpreadFocus(const SkillUsage& precision, RE::Actor* actor) {
		constexpr float evenFocus = 0.5f;
		return precision ? precision.SkillFactor(actor) : evenFocus;
	}

	RE::NiPoint2 RandomSpreadOffset(const SkillUsage& accuracy, const SkillUsage& precision, RE::Actor* actor) {
		return RandomSpreadOffset(accuracy.MaxSpread(actor), SpreadFocus(precision, actor));
	}
}
