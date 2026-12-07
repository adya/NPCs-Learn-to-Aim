#include "CLIBUtil/distribution.hpp"
#include "CLIBUtil/string.hpp"
#include "CustomSkills.h"
#include "Helpers.h"
#include "Options.h"
#include <fmt/ranges.h>

namespace NLA::Options
{
	namespace
	{
		template <typename T>
		void SetOrDeleteValue(CSimpleIniA&, const char*, const char*, const T&, const T&, bool writeDefaults = false) = delete;

		template <>
		void SetOrDeleteValue<bool>(CSimpleIniA& ini, const char* section, const char* key, const bool& value, const bool& defaultValue, bool writeDefaults) {
			if (writeDefaults || value != defaultValue) {
				ini.SetBoolValue(section, key, value);
			} else {
				ini.Delete(section, key, true);
			}
		}

		template <>
		void SetOrDeleteValue<float>(CSimpleIniA& ini, const char* section, const char* key, const float& value, const float& defaultValue, bool writeDefaults) {
			constexpr float kEpsilon = 0.001f;
			if (writeDefaults || std::abs(value - defaultValue) > kEpsilon) {
				ini.SetDoubleValue(section, key, value);
			} else {
				ini.Delete(section, key, true);
			}
		}

		float ReadClamped(CSimpleIniA& ini, const char* section, const Key& key, float fallback, Limit limit) {
			const auto  raw = static_cast<float>(ini.GetDoubleValue(section, key.c_str(), fallback));
			const float clamped = std::clamp(raw, limit.min, limit.max);
			if (clamped != raw) {
				logger::warn("[{}] {} = {} is outside the allowed range {}..{}, using {}", section, key.c_str(), raw, limit.min, limit.max, clamped);
			}
			return clamped;
		}

		void SetOrDeleteKeywords(CSimpleIniA& ini, const char* section, const char* key, const std::vector<std::string>& value, const std::vector<std::string>& defaultValue, bool writeDefaults = false) {
			if (writeDefaults || value != defaultValue) {
				ini.SetValue(section, key, fmt::format("{}", fmt::join(value, ",")).c_str());
			} else {
				ini.Delete(section, key, true);
			}
		}

		constexpr std::string_view kUnsupported = "it is not supported here";
		constexpr std::string_view kNoRange = "only concentration spells and staves support range";

		/// Warns about every key that is present in the INI although the option is not supported.
		void WarnUnsupported(CSimpleIniA& ini, const char* section, std::span<const Key> keys, std::string_view reason) {
			for (const auto& key : keys) {
				if (ini.GetValue(section, key.c_str(), nullptr)) {
					logger::warn("[{}] {} is ignored: {}", section, key.c_str(), reason);
				}
			}
		}

		/// `withToggle` is false for Accuracy, which has no switch of its own: `Attack::aiming` turns it off.
		void SaveAim(CSimpleIniA& ini, const char* a_section, const Keys::Aim& keys, const Config::Aim& value, const Config::Aim& defaultValue, bool writeDefaults = false, bool withToggle = true) {
			if (withToggle) {
				SetOrDeleteValue(ini, a_section, keys.enabled.c_str(), value.enabled, defaultValue.enabled, writeDefaults);
			}
			SetOrDeleteValue(ini, a_section, keys.skillMultiplier.c_str(), value.skillMultiplier, defaultValue.skillMultiplier, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.from.c_str(), value.bounds.from, defaultValue.bounds.from, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.to.c_str(), value.bounds.to, defaultValue.bounds.to, writeDefaults);
		}

		void SaveSteadying(CSimpleIniA& ini, const char* a_section, const Keys::Steadying& keys, const Config::Steadying& value, const Config::Steadying& defaultValue, bool writeDefaults = false) {
			SetOrDeleteValue(ini, a_section, keys.enabled.c_str(), value.enabled, defaultValue.enabled, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.maxSpreadMultiplier.c_str(), value.maxSpreadMultiplier, defaultValue.maxSpreadMultiplier, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.halfDuration.c_str(), value.halfDuration, defaultValue.halfDuration, writeDefaults);
		}

		void SaveScaling(CSimpleIniA& ini, const char* a_section, const Keys::Scaling& keys, const Config::Scaling& value, const Config::Scaling& defaultValue, bool writeDefaults = false) {
			SetOrDeleteValue(ini, a_section, keys.enabled.c_str(), value.enabled, defaultValue.enabled, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.from.c_str(), value.bounds.from, defaultValue.bounds.from, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.to.c_str(), value.bounds.to, defaultValue.bounds.to, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.skillMultiplier.c_str(), value.skillMultiplier, defaultValue.skillMultiplier, writeDefaults);
		}

		void SaveFatigue(CSimpleIniA& ini, const char* a_section, const Keys::Fatigue& keys, const Config::Fatigue& value, const Config::Fatigue& defaultValue, bool writeDefaults = false) {
			SetOrDeleteValue(ini, a_section, keys.enabled.c_str(), value.enabled, defaultValue.enabled, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.from.c_str(), value.threshold.from, defaultValue.threshold.from, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.to.c_str(), value.threshold.to, defaultValue.threshold.to, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.maxSpreadMultiplier.c_str(), value.maxSpreadMultiplier, defaultValue.maxSpreadMultiplier, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.halfDuration.c_str(), value.halfDuration, defaultValue.halfDuration, writeDefaults);
		}

		constexpr std::array kSkillSourceNames{ "SpellSkill", "Highest", "Enchanting", "Archery" };
		static_assert(kSkillSourceNames.size() == static_cast<std::size_t>(SkillSource::kTotal));

		const char* SkillSourceName(SkillSource source) {
			if (const auto* custom = CustomSkills::Find(source)) {
				return custom->name.c_str();
			}
			return kSkillSourceNames[std::min<std::size_t>(static_cast<std::size_t>(source), kSkillSourceNames.size() - 1)];
		}

		constexpr const char* kLegendarySkillBonusKey = "fLegendarySkillBonus";

		void SaveSkillSource(CSimpleIniA& ini, const char* a_section, const Key& key, SkillSource value, SkillSource defaultValue, bool writeDefaults) {
			if (writeDefaults || value != defaultValue) {
				ini.SetValue(a_section, key.c_str(), SkillSourceName(value));
			} else {
				ini.Delete(a_section, key.c_str(), true);
			}
		}

		/// `retarget` and `skillShot` say whether the kind has them: concentration spells and staves retarget, and only NPCs take skill shots.
		void SaveSkillSources(CSimpleIniA& ini, const char* a_section, const Keys::SkillSources& keys, const Config::SkillSources& value, const Config::SkillSources& defaultValue, bool retarget, bool skillShot, bool writeDefaults = false) {
			SaveSkillSource(ini, a_section, keys.accuracy, value.accuracy, defaultValue.accuracy, writeDefaults);
			SaveSkillSource(ini, a_section, keys.precision, value.precision, defaultValue.precision, writeDefaults);
			if (retarget) {
				SaveSkillSource(ini, a_section, keys.retarget, value.retarget, defaultValue.retarget, writeDefaults);
			}
			if (skillShot) {
				SaveSkillSource(ini, a_section, keys.skillShot, value.skillShot, defaultValue.skillShot, writeDefaults);
			}
			SaveSkillSource(ini, a_section, keys.speed, value.speed, defaultValue.speed, writeDefaults);
			if (defaultValue.range != SkillSource::kTotal) {
				SaveSkillSource(ini, a_section, keys.range, value.range, defaultValue.range, writeDefaults);
			}
		}

		/// Whether the config has skill shots at all: the Player aims by hand, so it doesn't.
		bool SupportsSkillShots(const Config& config) {
			return std::ranges::any_of(AttackKind::kAll, [&](const AttackKind& kind) { return (config.*kind.config).skillShot != Config::Scaling::kNone; });
		}
	}

	void SaveConfig(CSimpleIniA& ini, const char* a_section, const Config& custom, const Config& defaults, bool writeDefaults) {
		SetOrDeleteValue(ini, a_section, "bEnabled", custom.enabled, defaults.enabled, writeDefaults);

		if (SupportsSkillShots(defaults)) {
			SetOrDeleteValue(ini, a_section, "bHeadshots", custom.headshots, defaults.headshots, writeDefaults);
			SetOrDeleteValue(ini, a_section, "bArmshots", custom.armshots, defaults.armshots, writeDefaults);
			SetOrDeleteValue(ini, a_section, "bLegshots", custom.legshots, defaults.legshots, writeDefaults);
		}

		for (const AttackKind& kind : AttackKind::kAll) {
			const Keys& keys = Keys::For(kind);
			const auto& attack = custom.*kind.config;
			const auto& defaultAttack = defaults.*kind.config;

			SetOrDeleteValue(ini, a_section, keys.enabled.c_str(), attack.enabled, defaultAttack.enabled, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.aiming.c_str(), attack.aiming, defaultAttack.aiming, writeDefaults);

			SaveAim(ini, a_section, keys.accuracy, attack.accuracy, defaultAttack.accuracy, writeDefaults, false);
			SaveAim(ini, a_section, keys.precision, attack.precision, defaultAttack.precision, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.accuracyBlindness.c_str(), attack.accuracyBlindness, defaultAttack.accuracyBlindness, writeDefaults);
			SetOrDeleteValue(ini, a_section, keys.precisionBlindness.c_str(), attack.precisionBlindness, defaultAttack.precisionBlindness, writeDefaults);
			if (kind.concentration) {
				SaveAim(ini, a_section, keys.retarget, attack.retarget, defaultAttack.retarget, writeDefaults);
				SetOrDeleteValue(ini, a_section, keys.retargetBlindness.c_str(), attack.retargetBlindness, defaultAttack.retargetBlindness, writeDefaults);
			}

			SaveSkillSources(ini, a_section, keys.skills, attack.skills, defaultAttack.skills, kind.concentration, defaultAttack.skillShot != Config::Scaling::kNone, writeDefaults);
			if (kind.range) {
				SaveScaling(ini, a_section, keys.range, attack.range, defaultAttack.range, writeDefaults);
			}
			SaveScaling(ini, a_section, keys.speed, attack.speed, defaultAttack.speed, writeDefaults);
			if (defaultAttack.skillShot != Config::Scaling::kNone) {
				SaveScaling(ini, a_section, keys.skillShot, attack.skillShot, defaultAttack.skillShot, writeDefaults);
			}
			SaveSteadying(ini, a_section, keys.steadying, attack.steadying, defaultAttack.steadying, writeDefaults);
			SaveFatigue(ini, a_section, keys.fatigue, attack.fatigue, defaultAttack.fatigue, writeDefaults);
		}
	}

	std::vector<std::filesystem::path> ConfigPaths() {
		std::vector<std::filesystem::path> paths;
		std::error_code                    error;
		if (std::filesystem::is_directory(kConfigsPath, error)) {
			paths = clib_util::distribution::get_configs_paths(kConfigsPath);
			std::erase_if(paths, [](const auto& path) {
				const auto name = path.filename().string();
				return clib_util::string::iequals(name, kMenuIniName) || clib_util::string::iequals(name, kScriptIniName);
			});
		}
		if (std::filesystem::exists(kMainIniPath, error)) {
			paths.insert(paths.begin(), kMainIniPath);
		}
		return paths;
	}

	bool MergeFile(CSimpleIniA& ini, const std::filesystem::path& path) {
		std::error_code error;
		return !std::filesystem::exists(path, error) || ini.LoadFile(path.c_str()) >= 0;
	}

	bool SaveFile(CSimpleIniA& ini, const std::filesystem::path& path) {
		std::error_code error;
		std::filesystem::create_directories(path.parent_path(), error);
		if (ini.SaveFile(path.c_str()) < 0) {
			logger::error("Failed to save settings to {}", path.string());
			return false;
		}
		return true;
	}

	void SaveActors(CSimpleIniA& ini, const NPCConfig& npc, const PlayerConfig& player, bool writeDefaults) {
		SaveConfig(ini, "NPC", NPC, npc, writeDefaults);
		SaveConfig(ini, "Player", Player, player, writeDefaults);
		SetOrDeleteValue(ini, "Player", kLegendarySkillBonusKey, Player.legendarySkillBonus, player.legendarySkillBonus, writeDefaults);

		SetOrDeleteKeywords(ini, "NPC", "sExcludeKeywords", NPC.excludeKeywords, npc.excludeKeywords, writeDefaults);
		SetOrDeleteKeywords(ini, "NPC", "sIncludeKeywords", NPC.includeKeywords, npc.includeKeywords, writeDefaults);
	}

	void WriteAll(CSimpleIniA& ini) {
		SetLogLevelValue(ini, spdlog::default_logger()->level());
		CustomSkills::Export(ini);

		SaveActors(ini, NPCConfig::defaultConfig, PlayerConfig::defaultConfig, true);
	}

	Config Config::FromIni(CSimpleIniA& ini, const char* a_section, const Config& defaults) {
		Config result = defaults;

		result.enabled = ini.GetBoolValue(a_section, "bEnabled", result.enabled);

		if (SupportsSkillShots(defaults)) {
			result.headshots = ini.GetBoolValue(a_section, "bHeadshots", result.headshots);
			result.armshots = ini.GetBoolValue(a_section, "bArmshots", result.armshots);
			result.legshots = ini.GetBoolValue(a_section, "bLegshots", result.legshots);
		} else {
			WarnUnsupported(ini, a_section, std::array{ Key{ "bHeadshots" }, Key{ "bArmshots" }, Key{ "bLegshots" } }, kUnsupported);
		}

		for (const AttackKind& kind : AttackKind::kAll) {
			const Keys& keys = Keys::For(kind);
			auto&       attack = result.*kind.config;
			const auto& defaultAttack = defaults.*kind.config;

			attack.enabled = ini.GetBoolValue(a_section, keys.enabled.c_str(), attack.enabled);
			attack.aiming = ini.GetBoolValue(a_section, keys.aiming.c_str(), attack.aiming);

			attack.accuracy = Aim::FromIni(ini, a_section, keys.accuracy, attack.accuracy, Limits::kAccuracyFactor, false);
			attack.precision = Aim::FromIni(ini, a_section, keys.precision, attack.precision, Limits::kFocus);
			attack.accuracyBlindness = ReadClamped(ini, a_section, keys.accuracyBlindness, attack.accuracyBlindness, Limits::kAccuracyBlindness);
			attack.precisionBlindness = ReadClamped(ini, a_section, keys.precisionBlindness, attack.precisionBlindness, Limits::kPrecisionBlindness);
			if (kind.concentration) {
				attack.retarget = Aim::FromIni(ini, a_section, keys.retarget, attack.retarget, Limits::kRetarget);
				attack.retargetBlindness = ReadClamped(ini, a_section, keys.retargetBlindness, attack.retargetBlindness, Limits::kRetargetBlindness);
			} else {
				WarnUnsupported(ini, a_section, keys.retarget.All(), "only concentration spells and staves support retargeting");
				WarnUnsupported(ini, a_section, std::array{ keys.retargetBlindness }, "only concentration spells and staves support retargeting");
			}

			// A custom skill has one level, the Player's, and bows and crossbows are fixed to Archery. Skill shots mean the section is the NPCs'.
			const bool custom = kind.magic && !SupportsSkillShots(defaults);
			attack.skills = SkillSources::FromIni(ini, a_section, keys.skills, attack.skills, kind.concentration, defaultAttack.skillShot != Config::Scaling::kNone, custom);

			if (kind.range) {
				attack.range = Scaling::FromIni(ini, a_section, keys.range, attack.range, Limits::kRangeMultiplier);
			} else {
				WarnUnsupported(ini, a_section, keys.range.All(), kNoRange);
			}
			attack.speed = Scaling::FromIni(ini, a_section, keys.speed, attack.speed, Limits::kSpeedMultiplier);

			if (defaultAttack.skillShot != Config::Scaling::kNone) {
				attack.skillShot = Scaling::FromIni(ini, a_section, keys.skillShot, attack.skillShot, Limits::kSkillShotChance);
			} else {
				WarnUnsupported(ini, a_section, keys.skillShot.All(), kUnsupported);
			}

			attack.steadying = Spread::FromIni(ini, a_section, keys.steadying, attack.steadying);
			attack.fatigue = Fatigue::FromIni(ini, a_section, keys.fatigue, attack.fatigue);
		}

		return result;
	}

	PlayerConfig PlayerConfig::FromIni(CSimpleIniA& ini, const PlayerConfig& fallback) {
		PlayerConfig result{ Config::FromIni(ini, "Player", fallback) };
		result.legendarySkillBonus = ReadClamped(ini, "Player", kLegendarySkillBonusKey, fallback.legendarySkillBonus, Limits::kLegendarySkillBonus);
		return result;
	}

	NPCConfig NPCConfig::FromIni(CSimpleIniA& ini, const NPCConfig& fallback) {
		NPCConfig result{ Config::FromIni(ini, "NPC", fallback) };
		WarnUnsupported(ini, "NPC", std::array{ Key{ kLegendarySkillBonusKey } }, kUnsupported);

		// A key that is present but empty means "no keywords", whereas a missing one keeps the fallback.
		const auto readKeywords = [&](const char* key, const std::vector<std::string>& keywords) {
			const char* value = ini.GetValue("NPC", key, nullptr);
			return value ? ParseKeywords(value) : keywords;
		};
		result.excludeKeywords = readKeywords("sExcludeKeywords", fallback.excludeKeywords);
		result.includeKeywords = readKeywords("sIncludeKeywords", fallback.includeKeywords);
		return result;
	}

	Config::SkillSources Config::SkillSources::FromIni(CSimpleIniA& ini, const char* a_section, const Keys::SkillSources& keys, const SkillSources& defaults, bool retarget, bool skillShot, bool custom) {
		const auto read = [&](const Key& key, SkillSource fallback) {
			const char* value = ini.GetValue(a_section, key.c_str(), nullptr);
			if (!value) {
				return fallback;
			}
			for (std::size_t i = 0; i < kSkillSourceNames.size(); ++i) {
				if (clib_util::string::iequals(value, kSkillSourceNames[i])) {
					return static_cast<SkillSource>(i);
				}
			}
			if (const auto source = CustomSkills::FindByName(value)) {
				if (custom) {
					return *source;
				}
				logger::warn("[{}] {} can't use the custom skill '{}', only the Player's magic can. Using the default", a_section, key.c_str(), value);
				return fallback;
			}
			logger::warn("Unknown skill source '{}' for {}, using the default", value, key.c_str());
			return fallback;
		};

		SkillSources result = defaults;
		result.accuracy = read(keys.accuracy, result.accuracy);
		result.precision = read(keys.precision, result.precision);
		if (retarget) {
			result.retarget = read(keys.retarget, result.retarget);
		} else {
			WarnUnsupported(ini, a_section, std::array{ keys.retarget }, "only concentration spells and staves support retargeting");
		}
		if (skillShot) {
			result.skillShot = read(keys.skillShot, result.skillShot);
		} else {
			WarnUnsupported(ini, a_section, std::array{ keys.skillShot }, kUnsupported);
		}
		result.speed = read(keys.speed, result.speed);
		if (defaults.range != SkillSource::kTotal) {
			result.range = read(keys.range, result.range);
		} else {
			WarnUnsupported(ini, a_section, std::array{ keys.range }, kNoRange);
		}
		return result;
	}

	Config::Aim Config::Aim::FromIni(CSimpleIniA& ini, const char* a_section, const Keys::Aim& keys, const Aim& defaults, Limit limit, bool withToggle) {
		Aim result = defaults;
		if (withToggle) {
			result.enabled = ini.GetBoolValue(a_section, keys.enabled.c_str(), result.enabled);
		}
		result.skillMultiplier = ReadClamped(ini, a_section, keys.skillMultiplier, result.skillMultiplier, Limits::kSkillMultiplier);
		result.bounds.from = ReadClamped(ini, a_section, keys.from, result.bounds.from, limit);
		result.bounds.to = ReadClamped(ini, a_section, keys.to, result.bounds.to, Limits::ToLimit(limit, result.bounds.from));
		return result;
	}

	Config::Scaling Config::Scaling::FromIni(CSimpleIniA& ini, const char* a_section, const Keys::Scaling& keys, const Scaling& defaults, Limit limit) {
		Scaling result = defaults;
		result.enabled = ini.GetBoolValue(a_section, keys.enabled.c_str(), result.enabled);
		result.bounds.from = ReadClamped(ini, a_section, keys.from, result.bounds.from, limit);
		result.bounds.to = ReadClamped(ini, a_section, keys.to, result.bounds.to, limit);
		result.skillMultiplier = ReadClamped(ini, a_section, keys.skillMultiplier, result.skillMultiplier, Limits::kSkillMultiplier);
		return result;
	}

	Config::Spread Config::Spread::FromIni(CSimpleIniA& ini, const char* a_section, const Keys::Steadying& keys, const Spread& defaults) {
		Spread result = defaults;
		result.enabled = ini.GetBoolValue(a_section, keys.enabled.c_str(), result.enabled);
		result.maxSpreadMultiplier = ReadClamped(ini, a_section, keys.maxSpreadMultiplier, result.maxSpreadMultiplier, Limits::kSteadyingReduction);
		result.halfDuration = ReadClamped(ini, a_section, keys.halfDuration, result.halfDuration, Limits::kHalfDuration);
		return result;
	}

	Config::Fatigue Config::Fatigue::FromIni(CSimpleIniA& ini, const char* a_section, const Keys::Fatigue& keys, const Fatigue& defaults) {
		Fatigue result = defaults;
		result.enabled = ini.GetBoolValue(a_section, keys.enabled.c_str(), result.enabled);
		result.threshold.from = ReadClamped(ini, a_section, keys.from, result.threshold.from, Limits::kFatigueThreshold);
		result.threshold.to = ReadClamped(ini, a_section, keys.to, result.threshold.to, Limits::kFatigueThreshold);
		result.maxSpreadMultiplier = ReadClamped(ini, a_section, keys.maxSpreadMultiplier, result.maxSpreadMultiplier, Limits::kFatiguePenalty);
		result.halfDuration = ReadClamped(ini, a_section, keys.halfDuration, result.halfDuration, Limits::kHalfDuration);
		return result;
	}
}
