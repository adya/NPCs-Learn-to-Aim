#include "CustomSkills.h"
#include "Options.h"
#include <fmt/ranges.h>

namespace NLA::Options
{
	spdlog::level::level_enum baseLogLevel = spdlog::level::info;

	spdlog::level::level_enum ReadLogLevel(const CSimpleIniA& ini) {
		const auto level = spdlog::level::from_str(ini.GetValue("Log", "sLogLevel", "info"));
		return level == spdlog::level::off ? spdlog::level::info : level;
	}

	void SetLogLevelValue(CSimpleIniA& ini, spdlog::level::level_enum level) {
		const auto name = spdlog::level::to_string_view(level);
		ini.SetValue("Log", "sLogLevel", std::string(name.data(), name.size()).c_str());
	}

	void ApplyLogLevel(spdlog::level::level_enum level) {
		const auto log = spdlog::default_logger();
		log->set_level(level);
		log->flush_on(level);
	}

	spdlog::level::level_enum LogLevel() {
		// Called before the log exists, so nothing is reported here: `Load` does that.
		CSimpleIniA ini{};
		ini.SetUnicode();
		for (const auto& path : ConfigPaths()) {
			MergeFile(ini, path);
		}
		MergeFile(ini, kMenuIniPath);
		return ReadLogLevel(ini);
	}

	namespace
	{
		constexpr std::array kColumnNames{ "Bow", "Crossbow", "Spell", "Conc. Spell", "Staff", "Conc. Staff", "Scroll" };
		static_assert(kColumnNames.size() == AttackKind::kAll.size());

		constexpr int kLabelWidth = 16;
		constexpr int kColumnWidth = 13;
		/// Each column is padded by a space on both sides and preceded by a border.
		constexpr int kTableWidth = kLabelWidth + static_cast<int>(kColumnNames.size()) * (kColumnWidth + 3);

		/// A cell of an option that the kind doesn't have, or that has no effect with its other options.
		constexpr const char* kNotApplicable = "-";

		/// A line of the options table: what it shows for each attack kind.
		struct Row
		{
			const char* label;
			std::string (*cell)(const AttackKind&, const Config::Attack&);
		};

		std::string OnOff(bool value) {
			return value ? "On" : "Off";
		}

		std::string Multiplier(float value) {
			return fmt::format("x{:.2f}", value);
		}

		std::string Percent(float value) {
			return fmt::format("{:.0f}%", value * 100);
		}

		std::string Seconds(float value) {
			return fmt::format("{:.2f}s", value);
		}

		/// The values at 0 and at 100 skill.
		std::string FromTo(const Bounds& bounds) {
			return fmt::format("{:.2f} -> {:.2f}", bounds.from, bounds.to);
		}

		std::string SourceName(const AttackKind& kind, SkillSource source) {
			if (const auto* custom = CustomSkills::Find(source)) {
				return custom->name;
			}

			switch (source) {
			case SkillSource::kSpellSkill:
				// Weapons have no magic school, see `SkillLevel::For`.
				return kind.magic ? "School" : "Archery";
			case SkillSource::kHighest:
				return "Highest";
			case SkillSource::kEnchanting:
				return "Enchanting";
			case SkillSource::kArchery:
				return "Archery";
			default:
				return kNotApplicable;
			}
		}

		bool Precise(const Config::Attack& attack) {
			return attack.Aims() && attack.precision.enabled;
		}

		/// Retargeting only exists for concentration kinds.
		bool Retargets(const AttackKind& kind, const Config::Attack& attack) {
			return kind.concentration && attack.Aims() && attack.retarget.enabled;
		}

		bool Ranged(const AttackKind& kind, const Config::Attack& attack) {
			return kind.range && attack.enabled && attack.range.enabled;
		}

		constexpr std::array kGeneralRows{
			Row{ "Enabled", [](const AttackKind&, const Config::Attack& a) -> std::string { return OnOff(a.enabled); } },
			Row{ "Aiming", [](const AttackKind&, const Config::Attack& a) -> std::string { return a.enabled ? OnOff(a.aiming) : kNotApplicable; } },
		};

		constexpr std::array kAccuracyRows{
			Row{ "Accuracy", [](const AttackKind&, const Config::Attack& a) -> std::string { return a.Aims() ? FromTo(a.accuracy.bounds) : kNotApplicable; } },
			Row{ "  Skill", [](const AttackKind& k, const Config::Attack& a) -> std::string { return a.Aims() ? SourceName(k, a.skills.accuracy) : kNotApplicable; } },
			Row{ "  Skill Mult", [](const AttackKind&, const Config::Attack& a) -> std::string { return a.Aims() ? Multiplier(a.accuracy.skillMultiplier) : kNotApplicable; } },
			Row{ "  Blindness", [](const AttackKind&, const Config::Attack& a) -> std::string { return a.Aims() ? Multiplier(a.accuracyBlindness) : kNotApplicable; } },
		};

		constexpr std::array kPrecisionRows{
			Row{ "Precision", [](const AttackKind&, const Config::Attack& a) -> std::string { return !a.Aims() ? kNotApplicable : a.precision.enabled ? FromTo(a.precision.bounds) :
			                                                                                                                                            "Even"; } },
			Row{ "  Skill", [](const AttackKind& k, const Config::Attack& a) -> std::string { return Precise(a) ? SourceName(k, a.skills.precision) : kNotApplicable; } },
			Row{ "  Skill Mult", [](const AttackKind&, const Config::Attack& a) -> std::string { return Precise(a) ? Multiplier(a.precision.skillMultiplier) : kNotApplicable; } },
			Row{ "  Blindness", [](const AttackKind&, const Config::Attack& a) -> std::string { return Precise(a) ? Multiplier(a.precisionBlindness) : kNotApplicable; } },
		};

		constexpr std::array kRetargetRows{
			Row{ "Retargeting", [](const AttackKind& k, const Config::Attack& a) -> std::string { return !k.concentration || !a.Aims() ? kNotApplicable : a.retarget.enabled ? FromTo(a.retarget.bounds) :
			                                                                                                                                                                   "No limit"; } },
			Row{ "  Skill", [](const AttackKind& k, const Config::Attack& a) -> std::string { return Retargets(k, a) ? SourceName(k, a.skills.retarget) : kNotApplicable; } },
			Row{ "  Skill Mult", [](const AttackKind& k, const Config::Attack& a) -> std::string { return Retargets(k, a) ? Multiplier(a.retarget.skillMultiplier) : kNotApplicable; } },
			Row{ "  Blindness", [](const AttackKind& k, const Config::Attack& a) -> std::string { return Retargets(k, a) ? Multiplier(a.retargetBlindness) : kNotApplicable; } },
		};

		constexpr std::array kSpeedRows{
			Row{ "Charge Speed", [](const AttackKind&, const Config::Attack& a) -> std::string { return !a.enabled ? kNotApplicable : a.speed.enabled ? FromTo(a.speed.bounds) :
			                                                                                                                                            "Vanilla"; } },
			Row{ "  Skill", [](const AttackKind& k, const Config::Attack& a) -> std::string { return a.enabled && a.speed.enabled ? SourceName(k, a.skills.speed) : kNotApplicable; } },
			Row{ "  Skill Mult", [](const AttackKind&, const Config::Attack& a) -> std::string { return a.enabled && a.speed.enabled ? Multiplier(a.speed.skillMultiplier) : kNotApplicable; } },
		};

		constexpr std::array kRangeRows{
			Row{ "Range", [](const AttackKind& k, const Config::Attack& a) -> std::string { return !k.range || !a.enabled ? kNotApplicable : a.range.enabled ? FromTo(a.range.bounds) :
			                                                                                                                                                   "Vanilla"; } },
			Row{ "  Skill", [](const AttackKind& k, const Config::Attack& a) -> std::string { return Ranged(k, a) ? SourceName(k, a.skills.range) : kNotApplicable; } },
			Row{ "  Skill Mult", [](const AttackKind& k, const Config::Attack& a) -> std::string { return Ranged(k, a) ? Multiplier(a.range.skillMultiplier) : kNotApplicable; } },
		};

		constexpr std::array kSkillShotRows{
			Row{ "Skill Shots", [](const AttackKind&, const Config::Attack& a) -> std::string { return !a.enabled ? kNotApplicable : a.skillShot.enabled ? fmt::format("{} -> {}", Percent(a.skillShot.bounds.from), Percent(a.skillShot.bounds.to)) :
			                                                                                                                                               "Off"; } },
			Row{ "  Skill", [](const AttackKind& k, const Config::Attack& a) -> std::string { return a.enabled && a.skillShot.enabled ? SourceName(k, a.skills.skillShot) : kNotApplicable; } },
			Row{ "  Skill Mult", [](const AttackKind&, const Config::Attack& a) -> std::string { return a.enabled && a.skillShot.enabled ? Multiplier(a.skillShot.skillMultiplier) : kNotApplicable; } },
		};

		constexpr std::array kSteadyingRows{
			Row{ "Steadying", [](const AttackKind&, const Config::Attack& a) -> std::string { return !a.Aims() ? kNotApplicable : a.steadying.enabled ? "-" + Percent(a.steadying.maxSpreadMultiplier) :
			                                                                                                                                            "Off"; } },
			Row{ "  Half Time", [](const AttackKind&, const Config::Attack& a) -> std::string { return a.Aims() && a.steadying.enabled ? Seconds(a.steadying.halfDuration) : kNotApplicable; } },
		};

		constexpr std::array kFatigueRows{
			Row{ "Fatigue After", [](const AttackKind&, const Config::Attack& a) -> std::string { return !a.Aims() ? kNotApplicable : a.fatigue.enabled ? fmt::format("{:.1f}s -> {:.1f}s", a.fatigue.threshold.from, a.fatigue.threshold.to) :
			                                                                                                                                              "Off"; } },
			Row{ "  Penalty", [](const AttackKind&, const Config::Attack& a) -> std::string { return a.Aims() && a.fatigue.enabled ? "+" + Percent(a.fatigue.maxSpreadMultiplier) : kNotApplicable; } },
			Row{ "  Half Time", [](const AttackKind&, const Config::Attack& a) -> std::string { return a.Aims() && a.fatigue.enabled ? Seconds(a.fatigue.halfDuration) : kNotApplicable; } },
		};

		void LogSeparator() {
			std::string line = fmt::format("{:-<{}}", "", kLabelWidth);
			for (std::size_t i = 0; i < kColumnNames.size(); ++i) {
				line += fmt::format("+{:-<{}}", "", kColumnWidth + 2);
			}
			logger::info("{}", line);
		}

		/// Logs a group of rows below a separator, with a column per attack kind.
		void LogRows(const Config& cfg, std::span<const Row> rows) {
			LogSeparator();
			for (const auto& row : rows) {
				std::string line = fmt::format("{:<{}}", row.label, kLabelWidth);
				for (const AttackKind& kind : AttackKind::kAll) {
					line += fmt::format("| {:^{}} ", row.cell(kind, cfg.*kind.config), kColumnWidth);
				}
				logger::info("{}", line);
			}
		}

		void LogSkillShotTargets(const Config& cfg) {
			std::vector<std::string_view> parts;
			if (cfg.headshots) {
				parts.emplace_back("head");
			}
			if (cfg.armshots) {
				parts.emplace_back("hands");
			}
			if (cfg.legshots) {
				parts.emplace_back("legs");
			}
			if (parts.empty()) {
				logger::info("Skill shot targets: none, NPCs always aim for the chest");
			} else {
				logger::info("Skill shot targets: {}", fmt::join(parts, ", "));
			}
		}

		/// Logs every option of every attack kind as a table. Skill shots are NPC-only: the Player aims by hand.
		void LogConfig(std::string_view actor, const Config& cfg, bool isNPC) {
			std::string header = fmt::format("{:<{}}", actor, kLabelWidth);
			for (const auto* name : kColumnNames) {
				header += fmt::format("| {:^{}} ", name, kColumnWidth);
			}
			logger::info("{}", header);

			LogRows(cfg, kGeneralRows);
			LogRows(cfg, kAccuracyRows);
			LogRows(cfg, kPrecisionRows);
			LogRows(cfg, kRetargetRows);
			LogRows(cfg, kSpeedRows);
			LogRows(cfg, kRangeRows);
			if (isNPC) {
				LogRows(cfg, kSkillShotRows);
			}
			LogRows(cfg, kSteadyingRows);
			LogRows(cfg, kFatigueRows);
			LogSeparator();

			if (isNPC) {
				LogSkillShotTargets(cfg);
			}
		}

		void LogKeywordFilters(const NPCConfig& npc) {
			const bool include = !npc.includeKeywords.empty();
			const bool exclude = !npc.excludeKeywords.empty();

			if (include && exclude) {
				logger::info("Only NPCs that have at least one of these keywords: [{}] and none of these: [{}] will learn to aim", fmt::join(npc.includeKeywords, ", "), fmt::join(npc.excludeKeywords, ", "));
			} else if (include) {
				logger::info("Only NPCs that have at least one of these keywords: [{}] will learn to aim", fmt::join(npc.includeKeywords, ", "));
			} else if (exclude) {
				logger::info("Only NPCs that have none of these keywords: [{}] will learn to aim", fmt::join(npc.excludeKeywords, ", "));
			} else {
				logger::info("All NPCs will learn to aim");
			}
		}
	}

	void LogOptionsHeader() {
		logger::info("{:*^{}}", "OPTIONS", kTableWidth);
	}

	void LogOptions() {
		logger::info("");
		if (NPC.enabled) {
			LogConfig("NPC", NPC, true);
			LogKeywordFilters(NPC);
		} else {
			logger::info("Mod is disabled for NPCs");
		}

		logger::info("");
		if (Player.enabled) {
			LogConfig("Player", Player, false);
			logger::info("Skill bonus per legendary: {:.0f}", Player.legendarySkillBonus);
		} else {
			logger::info("Mod is disabled for Player");
		}

		logger::info("{:*^{}}", "", kTableWidth);
	}
}
