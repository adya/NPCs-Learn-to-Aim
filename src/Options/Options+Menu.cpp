#include "CustomSkills.h"
#include "Options.h"

namespace NLA::Options
{
	void Save() {
		// Every settings edit ends up here, including the master switch and keyword filters.
		InvalidateActorCache();

		CSimpleIniA ini{};
		ini.SetUnicode();
		if (!MergeFile(ini, kMenuIniPath)) {
			logger::error("Failed to read {}, the change is not saved", kMenuIniPath.string());
			return;
		}

		const auto logLevel = spdlog::default_logger()->level();
		if (logLevel != baseLogLevel) {
			SetLogLevelValue(ini, logLevel);
		} else {
			ini.Delete("Log", "sLogLevel", true);
		}

		CustomSkills::Save(ini);

		SaveActors(ini, NPCBase, PlayerBase);

		// Nothing to write doesn't warrant creating the file.
		std::error_code error;
		if (!ini.IsEmpty() || std::filesystem::exists(kMenuIniPath, error)) {
			SaveFile(ini, kMenuIniPath);
		}
	}

	void Export() {
		CSimpleIniA ini{};
		ini.SetUnicode();
		if (!MergeFile(ini, kMainIniPath)) {
			logger::error("Failed to read {}, nothing is exported", kMainIniPath.string());
			return;
		}

		SetLogLevelValue(ini, spdlog::default_logger()->level());
		CustomSkills::Export(ini);

		SaveActors(ini, NPCConfig::defaultConfig, PlayerConfig::defaultConfig, true);

		SaveFile(ini, kMainIniPath);

		// The exported file is one of those the menu's changes are compared against.
		Load();
	}

	void ResetNPC() {
		NPC = NPCBase;
		++currentID;
		Save();
	}

	void ResetPlayer() {
		Player = PlayerBase;
		++currentID;
		Save();
	}

	void ResetAll() {
		std::error_code error;
		std::filesystem::remove(kMenuIniPath, error);
		if (error) {
			logger::error("Failed to delete {}: {}", kMenuIniPath.string(), error.message());
		}
		Load();
		ApplyLogLevel(baseLogLevel);
	}

	void RemoveCustomSkill(SkillSource source) {
		using Sources = Config::SkillSources;
		constexpr std::array fields{ &Sources::accuracy, &Sources::precision, &Sources::retarget, &Sources::skillShot, &Sources::speed, &Sources::range };

		// Only the Player can scale with custom skills.
		for (const AttackKind& kind : AttackKind::kAll) {
			auto&       sources = (Player.*kind.config).skills;
			auto&       base = (PlayerBase.*kind.config).skills;
			const auto& defaults = (PlayerConfig::defaultConfig.*kind.config).skills;
			for (const auto field : fields) {
				if (base.*field == source) {
					base.*field = defaults.*field;
				}
				if (sources.*field == source) {
					sources.*field = base.*field;
				}
			}
		}

		CustomSkills::Remove(source);
		++currentID;
		Save();
	}
}
