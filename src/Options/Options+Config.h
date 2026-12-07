#pragma once

#include "Options+Keys.h"
#include "Options+Limits.h"

namespace NLA
{
	enum SkillUsageContext
	{
		/// The widest angle a projectile may deviate from the aim.
		kAccuracy,
		/// How tightly shots cluster towards the aim, within the accuracy radius.
		kPrecision,
		/// The step length of a concentration spell's wander.
		kRetarget,

		kChargeTime,
		kRange,
		kSkillShot
	};
}

namespace NLA::Options
{
	/// The skill that scales a kind's aiming, charge speed or range.
	enum class SkillSource : std::uint8_t
	{
		/// The skill of the magic school of the spell's costliest effect.
		kSpellSkill,
		/// The highest of the actor's magic skills, regardless of the spell.
		kHighest,
		kEnchanting,
		/// The Archery skill. The default for bows and crossbows, but any kind can use it.
		kArchery,

		/// The number of built-in sources. Values past it are the custom skills, see `CustomSkills`.
		kTotal
	};

	struct Bounds
	{
		float from{ 0.0f };
		float to{ 0.0f };

		constexpr bool operator==(const Bounds&) const = default;
	};

	struct SkillBasedValue
	{
		float skillMultiplier = 1.0f;

		constexpr bool operator==(const SkillBasedValue&) const = default;
	};

	/// A value that can be switched off.
	struct ToggleableValue
	{
		bool enabled = false;

		constexpr bool operator==(const ToggleableValue&) const = default;
	};

	struct Config
	{
		struct SkillSources
		{
			SkillSource accuracy = SkillSource::kTotal;
			SkillSource precision = SkillSource::kTotal;
			SkillSource retarget = SkillSource::kTotal;
			SkillSource skillShot = SkillSource::kTotal;
			SkillSource speed = SkillSource::kTotal;
			SkillSource range = SkillSource::kTotal;

			/// Accuracy, Precision, Retargeting and skill shots all scale with `aiming`; the rest is as given.
			static constexpr SkillSources Aiming(SkillSource aiming, SkillSource speed, SkillSource range) {
				return { aiming, aiming, aiming, aiming, speed, range };
			}

			/// The same sources, with Precision scaling with `source` instead.
			constexpr SkillSources WithPrecision(SkillSource source) const {
				SkillSources result = *this;
				result.precision = source;
				return result;
			}

			/// The same sources, with Retargeting scaling with `source` instead.
			constexpr SkillSources WithRetarget(SkillSource source) const {
				SkillSources result = *this;
				result.retarget = source;
				return result;
			}

			/// `retarget` and `skillShot` say whether the kind has them, and `custom` whether it may scale with custom skills.
			static SkillSources FromIni(CSimpleIniA& ini, const char* section, const Keys::SkillSources& keys, const SkillSources& defaults, bool retarget, bool skillShot, bool custom);
		};

		/// A multiplier that shapes the shot and grows better with skill: the widest spread (Accuracy), the focus of the spread (Precision) or the
		/// longest step of a beam (Retargeting).
		struct Aim : SkillBasedValue
		{
			/// Whether skill scales it. Off, Precision is an even spread and Retargeting has no limit. Accuracy ignores it: turning Accuracy off is
			/// what `Attack::aiming` does, and it takes all the others with it.
			bool enabled = true;

			/// The multiplier at 0 skill and at 100 skill.
			Bounds bounds{};

			constexpr Aim() = default;

			constexpr Aim(float skillMultiplier, Bounds bounds) :
				SkillBasedValue{ skillMultiplier }, bounds(bounds) {}

			/// `withToggle` is false for Accuracy, which has no switch of its own.
			static Aim FromIni(CSimpleIniA& ini, const char* section, const Keys::Aim& keys, const Aim& defaults, Limit limit, bool withToggle = true);

			constexpr bool operator==(const Aim&) const = default;
		};

		struct Spread : ToggleableValue
		{
			/// Max multiplier for the spread approached as hold time increases.
			float maxSpreadMultiplier = 0.0f;

			/// Time needed to gain half of the max spread multiplier.
			/// Note, the multiplier is not linear, so 2 * halfDuration does not give the full multiplier.
			float halfDuration = 0.0f;

			static Spread FromIni(CSimpleIniA& ini, const char* section, const Keys::Steadying& keys, const Spread& defaults);
		};

		/// Controls how much holding a bow at full draw, a crossbow loaded or a spell/staff/scroll charged reduces spread.
		using Steadying = Spread;

		/// A value that grows with skill: speed, range or the chance of a skill shot.
		struct Scaling : ToggleableValue, SkillBasedValue
		{
			/// The value at 0 skill and at 100 skill.
			Bounds bounds{};

			constexpr Scaling() = default;
			constexpr Scaling(bool enabled, Bounds bounds, float skillMultiplier = 1.0f) :
				ToggleableValue{ enabled }, SkillBasedValue{ skillMultiplier }, bounds(bounds) {}

			/// For kinds that don't support the option.
			static const Scaling kNone;

			constexpr bool operator==(const Scaling&) const = default;

			static Scaling FromIni(CSimpleIniA& ini, const char* section, const Keys::Scaling& keys, const Scaling& defaults, Limit limit);
		};

		/// Controls how fast a spell/staff/scroll charges, a bow is drawn or a crossbow is loaded.
		using Speed = Scaling;

		/// Controls how far concentration spells/staves reach.
		using RangeScaling = Scaling;

		/// Controls how likely a shooter is to take a skill shot, i.e. to aim for a specific body part instead of the chest. NPCs only.
		/// Which parts it may pick is set by `Config::headshots`, `armshots` and `legshots`.
		using SkillShot = Scaling;

		struct Fatigue : Spread
		{
			/// Duration in seconds that must pass before fatigue sets in for an actor with 0 (`from`) and 100 (`to`) max Stamina (bows) or Magicka (spells).
			Bounds threshold{};

			static Fatigue FromIni(CSimpleIniA& ini, const char* section, const Keys::Fatigue& keys, const Fatigue& defaults);
		};

		struct Attack
		{
			/// Whether the mod handles the kind at all. Off, none of the options below apply.
			bool enabled = true;

			/// Whether Accuracy applies: the shots spread by skill. Off, aim is perfect, which leaves Precision, Retargeting, Steadying and Fatigue nothing to act on.
			bool aiming = true;

			Aim accuracy;
			Aim precision;

			/// What a fully blind shooter's Accuracy (max spread), Precision (focus) and Retargeting (step size, concentration spells/staves only) are
			/// multiplied by. x1.00 means blindness doesn't matter, above it aiming gets worse, below it better. Less blindness scales the change
			/// down linearly. See `Details::BlindedFactor`.
			float accuracyBlindness = 1.0f;
			float precisionBlindness = 1.0f;
			float retargetBlindness = 1.0f;

			Aim retarget;

			SkillSources skills;

			Speed        speed;
			RangeScaling range;
			SkillShot    skillShot;

			Steadying steadying;
			Fatigue   fatigue;

			/// Whether the shots of the kind spread at all.
			inline bool Aims() const { return enabled && aiming; }

			inline const Aim& AimFor(SkillUsageContext context) const {
				assert(context == kAccuracy || context == kPrecision || context == kRetarget);
				return context == kAccuracy ? accuracy : context == kPrecision ? precision :
				                                                                 retarget;
			}

			inline float BlindnessFor(SkillUsageContext context) const {
				assert(context == kAccuracy || context == kPrecision || context == kRetarget);
				return context == kAccuracy ? accuracyBlindness : context == kPrecision ? precisionBlindness :
				                                                                          retargetBlindness;
			}
		};

		/// Controls whether the mod works for given characters.
		bool enabled = true;

		/// The body parts a skill shot may aim at. NPCs only. Hands and legs are only offered to targets that have them.
		bool headshots = true;
		bool armshots = false;
		bool legshots = false;

		Attack bow;
		Attack crossbow;
		Attack spell;
		Attack concentrationSpell;
		Attack staff;
		Attack concentrationStaff;
		Attack scroll;

		/// Keys that are missing keep the value of `defaults`. Options that are `kNone` in them are not supported: their keys are ignored with a
		/// warning.
		static Config FromIni(CSimpleIniA& ini, const char* section, const Config& defaults);

		const Attack& For(const struct AttackKind& kind) const;
	};

	/// What differs between kinds of ranged attacks, so that options can be walked generically instead of listed one by one.
	struct AttackKind
	{
		const char* name;

		Config::Attack Config::* config;

		/// Whether the kind is a concentration spell/staff, as opposed to its fire-and-forget counterpart.
		bool concentration;

		/// Whether the kind is magic (spells, staves, scrolls) rather than a bow or crossbow. The menu only offers magic skills for those.
		bool magic;

		/// Whether the kind supports range. Only concentration spells/staves do.
		bool range;

		/// Null if the mod doesn't handle this kind of spell.
		static const AttackKind* For(const RE::MagicItem* spell);

		static const AttackKind kBow;
		static const AttackKind kCrossbow;
		static const AttackKind kSpell;
		static const AttackKind kConcentrationSpell;
		static const AttackKind kStaff;
		static const AttackKind kConcentrationStaff;
		static const AttackKind kScroll;

		static const std::array<std::reference_wrapper<const AttackKind>, 7> kAll;
	};

	inline constexpr AttackKind AttackKind::kBow{ .name = "Bow", .config = &Config::bow, .concentration = false, .magic = false, .range = false };
	inline constexpr AttackKind AttackKind::kCrossbow{ .name = "Crossbow", .config = &Config::crossbow, .concentration = false, .magic = false, .range = false };
	inline constexpr AttackKind AttackKind::kSpell{ .name = "Spell", .config = &Config::spell, .concentration = false, .magic = true, .range = false };
	inline constexpr AttackKind AttackKind::kConcentrationSpell{ .name = "ConcentrationSpell", .config = &Config::concentrationSpell, .concentration = true, .magic = true, .range = true };
	inline constexpr AttackKind AttackKind::kStaff{ .name = "Staff", .config = &Config::staff, .concentration = false, .magic = true, .range = false };
	inline constexpr AttackKind AttackKind::kConcentrationStaff{ .name = "ConcentrationStaff", .config = &Config::concentrationStaff, .concentration = true, .magic = true, .range = true };
	inline constexpr AttackKind AttackKind::kScroll{ .name = "Scroll", .config = &Config::scroll, .concentration = false, .magic = true, .range = false };

	inline constexpr std::array<std::reference_wrapper<const AttackKind>, 7> AttackKind::kAll{ AttackKind::kBow, AttackKind::kCrossbow, AttackKind::kSpell, AttackKind::kConcentrationSpell, AttackKind::kStaff, AttackKind::kConcentrationStaff, AttackKind::kScroll };

	inline constexpr Keys Keys::kBow = Keys::Build(AttackKind::kBow.name);
	inline constexpr Keys Keys::kCrossbow = Keys::Build(AttackKind::kCrossbow.name);
	inline constexpr Keys Keys::kSpell = Keys::Build(AttackKind::kSpell.name);
	inline constexpr Keys Keys::kConcentrationSpell = Keys::Build(AttackKind::kConcentrationSpell.name);
	inline constexpr Keys Keys::kStaff = Keys::Build(AttackKind::kStaff.name);
	inline constexpr Keys Keys::kConcentrationStaff = Keys::Build(AttackKind::kConcentrationStaff.name);
	inline constexpr Keys Keys::kScroll = Keys::Build(AttackKind::kScroll.name);

	constexpr const Keys& Keys::For(const AttackKind& kind) {
		if (&kind == &AttackKind::kBow)
			return kBow;
		if (&kind == &AttackKind::kCrossbow)
			return kCrossbow;
		if (&kind == &AttackKind::kSpell)
			return kSpell;
		if (&kind == &AttackKind::kConcentrationSpell)
			return kConcentrationSpell;
		if (&kind == &AttackKind::kStaff)
			return kStaff;
		if (&kind == &AttackKind::kConcentrationStaff)
			return kConcentrationStaff;
		return kScroll;
	}

	inline constexpr Config::Scaling Config::Scaling::kNone{ false, Bounds{}, 0.0f };

	inline const Config::Attack& Config::For(const AttackKind& kind) const {
		return this->*kind.config;
	}
}
