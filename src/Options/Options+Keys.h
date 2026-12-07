#pragma once

namespace NLA::Options
{
	/// An INI key name. Fixed-capacity so that keys can be built at compile time.
	struct Key
	{
		static constexpr std::size_t kCapacity = 64;

		std::array<char, kCapacity> chars{};

		constexpr Key() = default;

		constexpr Key(const char* text) :
			Key({ std::string_view{ text } }) {}

		/// Concatenates the parts. Fails to compile when evaluated at compile time if they don't fit.
		constexpr Key(std::initializer_list<std::string_view> parts) {
			std::size_t size = 0;
			for (const auto part : parts) {
				for (const char c : part) {
					if (size + 1 >= kCapacity) {
						throw "INI key is too long";
					}
					chars[size++] = c;
				}
			}
		}

		constexpr const char* c_str() const { return chars.data(); }
	};

	/// Names of the INI keys that hold an attack kind's options, laid out like `Config::Attack`. Each kind has its own set, e.g. `Keys::kBow`.
	struct Keys
	{
		struct SkillSources
		{
			Key accuracy;
			Key precision;
			Key retarget;
			Key skillShot;
			Key speed;
			Key range;
		};

		struct Aim
		{
			Key enabled;
			Key skillMultiplier;
			Key from;
			Key to;

			constexpr std::array<Key, 4> All() const { return { enabled, skillMultiplier, from, to }; }
		};

		struct Scaling
		{
			Key enabled;
			Key from;
			Key to;
			Key skillMultiplier;

			constexpr std::array<Key, 4> All() const { return { enabled, from, to, skillMultiplier }; }
		};

		struct Steadying
		{
			Key enabled;
			Key maxSpreadMultiplier;
			Key halfDuration;
		};

		struct Fatigue
		{
			Key enabled;
			Key from;
			Key to;
			Key maxSpreadMultiplier;
			Key halfDuration;
		};

		Key enabled;
		Key aiming;

		Aim accuracy;
		Aim precision;

		Key accuracyBlindness;
		Key precisionBlindness;
		Key retargetBlindness;

		Aim retarget;

		SkillSources skills;

		Scaling speed;
		Scaling range;
		Scaling skillShot;

		Steadying steadying;
		Fatigue   fatigue;

		/// `name` is the attack kind's name, e.g. "Bow".
		static constexpr Keys Build(std::string_view name) {
			return {
				.enabled = { "b", name, "Enabled" },
				.aiming = { "b", name, "Aiming" },
				.accuracy = AimKeys(name, "Accuracy"),
				.precision = AimKeys(name, "Precision"),
				.accuracyBlindness = { "f", name, "AccuracyBlindness" },
				.precisionBlindness = { "f", name, "PrecisionBlindness" },
				.retargetBlindness = { "f", name, "RetargetBlindness" },
				.retarget = AimKeys(name, "Retarget"),
				.skills = {
					{ "s", name, "AccuracySkill" },
					{ "s", name, "PrecisionSkill" },
					{ "s", name, "RetargetSkill" },
					{ "s", name, "SkillShotSkill" },
					{ "s", name, "SpeedSkill" },
					{ "s", name, "RangeSkill" },
				},
				.speed = ScalingKeys(name, "Speed"),
				.range = ScalingKeys(name, "Range"),
				.skillShot = {
					{ "b", name, "SkillShots" },
					{ "f", name, "MinSkillShotChance" },
					{ "f", name, "MaxSkillShotChance" },
					{ "f", name, "SkillShotSkillMultiplier" },
				},
				.steadying = {
					{ "b", name, "Steadying" },
					{ "f", name, "SteadyingMaxSpreadReduction" },
					{ "f", name, "SteadyingHalfDuration" },
				},
				.fatigue = {
					{ "b", name, "Fatigue" },
					{ "f", name, "FatigueMinThreshold" },
					{ "f", name, "FatigueMaxThreshold" },
					{ "f", name, "FatigueMaxPenalty" },
					{ "f", name, "FatigueHalfDuration" },
				},
			};
		}

		static constexpr const Keys& For(const struct AttackKind& kind);

		static const Keys kBow;
		static const Keys kCrossbow;
		static const Keys kSpell;
		static const Keys kConcentrationSpell;
		static const Keys kStaff;
		static const Keys kConcentrationStaff;
		static const Keys kScroll;

	private:
		static constexpr Aim AimKeys(std::string_view name, std::string_view what) {
			return {
				{ "bScale", name, what, "WithSkill" },
				{ "f", name, what, "SkillMultiplier" },
				{ "f", name, what, "MinMultiplier" },
				{ "f", name, what, "MaxMultiplier" },
			};
		}

		static constexpr Scaling ScalingKeys(std::string_view name, std::string_view what) {
			return {
				{ "bScale", name, what, "WithSkill" },
				{ "f", name, what, "MinMultiplier" },
				{ "f", name, what, "MaxMultiplier" },
				{ "f", name, what, "SkillMultiplier" },
			};
		}
	};
}
