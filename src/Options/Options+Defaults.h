#pragma once

#include "Options+Config.h"

namespace NLA::Options
{
	namespace Defaults
	{
		inline Config::Scaling Scale(float from, float to, float skillMultiplier = 1.0f) {
			return { true, { from, to }, skillMultiplier };
		}

		/// How tightly shots cluster towards the aim, at 0 and at 100 skill. See `RandomSpreadOffset`.
		inline Config::Aim Focus(float from = 0.75f, float to = 1.25f) {
			return { 1.0f, { from, to } };
		}

		inline Config::Steadying Steadying(float halfDuration) {
			return { { true }, 0.3f, halfDuration };
		}

		inline Config::Fatigue Fatigue(bool enabled, float halfDuration, float minThreshold, float maxThreshold, float maxPenalty = 1.0f) {
			return { { { enabled }, maxPenalty, halfDuration }, { minThreshold, maxThreshold } };
		}

		/// What a fully blind shooter's Accuracy, Precision and (concentration kinds) Retargeting are multiplied by, per kind. Placeholders still to be tuned.
		/// Sight finds the aim point, so Accuracy suffers most where hands and touch can't make up for it: staves worst, crossbows (mostly a trigger
		/// pull) and spells (hands) less. Precision is how consistently the shot is made, which touch can even improve. Scrolls auto-aim, and
		/// concentration kinds lose the sight of how unstable the stream is instead.
		inline void ApplyBlindnessDefaults(Config& config) {
			const auto set = [](Config::Attack& attack, float accuracy, float precision, float retarget = 1.0f) {
				attack.accuracyBlindness = accuracy;
				attack.precisionBlindness = precision;
				attack.retargetBlindness = retarget;
			};
			set(config.bow, 1.8f, 0.8f);
			set(config.crossbow, 1.5f, 1.0f);
			set(config.spell, 1.5f, 0.8f);
			set(config.staff, 1.8f, 1.3f);
			set(config.scroll, 1.0f, 1.0f);
			set(config.concentrationSpell, 1.0f, 1.0f, 1.5f);
			set(config.concentrationStaff, 1.0f, 1.0f, 1.5f);
		}

		inline Config Player() {
			using Skills = Config::SkillSources;
			using enum SkillSource;

			Config config;
			config.bow = { .accuracy = { 1.1f, { 1.0272f, 0.0784f } }, .precision = { 1.0f, { 0.75f, 1.75f } }, .skills = Skills::Aiming(kArchery, kArchery, kTotal), .speed = Scale(0.57f, 2.0f), .skillShot = Config::Scaling::kNone, .steadying = Steadying(2.0f), .fatigue = Fatigue(true, 1.5f, 0.5f, 2.5f, 0.5f) };
			config.crossbow = { .accuracy = { 1.5f, { 0.32f, 0.3f } }, .precision = { 1.0f, { 0.6f, 0.8f } }, .skills = Skills::Aiming(kArchery, kArchery, kTotal), .speed = Scale(0.87f, 1.2f), .skillShot = Config::Scaling::kNone, .steadying = Steadying(3.0f), .fatigue = Fatigue(false, 1.5f, 0.5f, 2.5f, 0.5f) };
			config.spell = { .accuracy = { 1.0f, { 0.72f, 0.205f } }, .precision = { 1.0f, { 0.5f, 1.0f } }, .skills = Skills::Aiming(kHighest, kSpellSkill, kTotal), .speed = Scale(0.35f, 1.75f), .skillShot = Config::Scaling::kNone, .steadying = Steadying(2.0f), .fatigue = Fatigue(false, 1.5f, 1.0f, 4.0f, 0.5f) };
			config.concentrationSpell = { .accuracy = { 1.0f, { 1.6f, 0.5f } }, .precision = { 1.0f, { 0.3f, 0.7f } }, .retarget = { 1.0f, { 1.4f, 0.4f } }, .skills = Skills::Aiming(kHighest, kSpellSkill, kSpellSkill), .speed = Scale(0.35f, 1.75f), .range = Scale(0.8f, 2.2f), .skillShot = Config::Scaling::kNone, .steadying = Steadying(2.0f), .fatigue = Fatigue(true, 4.0f, 1.0f, 3.0f) };
			config.staff = { .accuracy = { 1.0f, { 0.88f, 0.3f } }, .precision = { 1.2f, { 0.8f, 1.5f } }, .skills = Skills::Aiming(kHighest, kEnchanting, kTotal).WithPrecision(kEnchanting), .speed = Scale(0.74f, 2.0f, 1.2f), .skillShot = Config::Scaling::kNone, .steadying = Steadying(3.0f), .fatigue = Fatigue(false, 1.5f, 1.0f, 4.0f, 0.5f) };
			config.concentrationStaff = { .accuracy = { 1.0f, { 1.8f, 1.0f } }, .precision = { 1.2f, { 0.5f, 0.9f } }, .retarget = { 1.2f, { 0.8f, 0.2f } }, .skills = Skills::Aiming(kHighest, kEnchanting, kEnchanting).WithPrecision(kEnchanting).WithRetarget(kEnchanting), .speed = Scale(0.74f, 2.0f, 1.2f), .range = Scale(1.45f, 3.0f, 1.2f), .skillShot = Config::Scaling::kNone, .steadying = Steadying(3.0f), .fatigue = Fatigue(false, 4.0f, 1.0f, 3.0f) };
			config.scroll = { .accuracy = { 0.01f, { 0.35f, 0.35f } }, .precision = { 0.01f, { 0.8f, 0.8f } }, .skills = Skills::Aiming(kHighest, kSpellSkill, kTotal), .speed = Scale(1.4f, 1.65f), .skillShot = Config::Scaling::kNone, .steadying = { { false }, 0.3f, 2.0f }, .fatigue = Fatigue(true, 5.0f, 1.0f, 1.0f, 3.0f) };
			ApplyBlindnessDefaults(config);
			return config;
		}

		inline Config NPC() {
			using Skills = Config::SkillSources;
			using enum SkillSource;

			Config config;
			config.bow = { .accuracy = { 1.1f, { 1.2840254f, 0.0784f } }, .precision = { 1.0f, { 0.75f, 1.75f } }, .skills = Skills::Aiming(kArchery, kArchery, kTotal), .speed = Scale(0.57f, 2.0f), .skillShot = { true, { 0.0f, 0.4f } }, .steadying = Steadying(2.0f), .fatigue = Fatigue(true, 1.5f, 0.5f, 2.5f, 0.5f) };
			config.crossbow = { .accuracy = { 1.5f, { 0.4f, 0.3f } }, .precision = { 1.0f, { 0.6f, 0.8f } }, .skills = Skills::Aiming(kArchery, kArchery, kTotal), .speed = Scale(0.87f, 1.2f), .skillShot = { true, { 0.0f, 0.2f } }, .steadying = Steadying(3.0f), .fatigue = Fatigue(false, 1.5f, 0.5f, 2.5f, 0.5f) };
			config.spell = { .accuracy = { 1.0f, { 0.9f, 0.205f } }, .precision = { 1.0f, { 0.5f, 1.0f } }, .skills = Skills::Aiming(kHighest, kSpellSkill, kTotal), .speed = Scale(0.35f, 1.75f), .skillShot = { false, { 0.0f, 0.35f } }, .steadying = Steadying(2.0f), .fatigue = Fatigue(false, 1.5f, 1.0f, 4.0f, 0.5f) };
			config.concentrationSpell = { .accuracy = { 1.0f, { 1.6f, 0.5f } }, .precision = { 1.0f, { 0.3f, 0.7f } }, .retarget = { 1.0f, { 1.4f, 0.4f } }, .skills = Skills::Aiming(kHighest, kSpellSkill, kSpellSkill), .speed = Scale(0.35f, 1.75f), .range = Scale(0.8f, 2.2f), .skillShot = { false, { 0.0f, 0.35f } }, .steadying = Steadying(2.0f), .fatigue = Fatigue(true, 4.0f, 1.0f, 3.0f) };
			config.staff = { .accuracy = { 1.0f, { 1.1f, 0.3f } }, .precision = { 1.2f, { 0.8f, 1.5f } }, .skills = Skills::Aiming(kHighest, kEnchanting, kTotal).WithPrecision(kEnchanting), .speed = Scale(0.74f, 2.0f, 1.2f), .skillShot = { false, { 0.0f, 0.35f } }, .steadying = Steadying(3.0f), .fatigue = Fatigue(false, 1.5f, 1.0f, 4.0f, 0.5f) };
			config.concentrationStaff = { .accuracy = { 1.0f, { 2.0f, 1.0f } }, .precision = { 1.2f, { 0.5f, 0.9f } }, .retarget = { 1.2f, { 0.8f, 0.2f } }, .skills = Skills::Aiming(kHighest, kEnchanting, kEnchanting).WithPrecision(kEnchanting).WithRetarget(kEnchanting), .speed = Scale(0.74f, 2.0f, 1.2f), .range = Scale(1.45f, 3.0f, 1.2f), .skillShot = { false, { 0.0f, 0.35f } }, .steadying = Steadying(3.0f), .fatigue = Fatigue(false, 4.0f, 1.0f, 3.0f) };
			config.scroll = { .accuracy = { 0.01f, { 0.35f, 0.35f } }, .precision = { 0.01f, { 0.8f, 0.8f } }, .skills = Skills::Aiming(kHighest, kSpellSkill, kTotal), .speed = Scale(1.4f, 1.65f), .skillShot = { false, { 0.0f, 0.35f } }, .steadying = { { false }, 0.3f, 2.0f }, .fatigue = Fatigue(true, 5.0f, 1.0f, 1.0f, 3.0f) };
			ApplyBlindnessDefaults(config);
			return config;
		}
	}
}
