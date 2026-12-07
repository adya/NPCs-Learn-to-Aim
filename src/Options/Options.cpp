#include "Options.h"
#include "CustomSkills.h"

namespace NLA::Options
{
	void Reload(bool report, CSimpleIniA* knownScripts, CSimpleIniA* menuOut) {
		++currentID;

		// The menu's changes are read apart from the rest, so that the menu knows what it changes and what to reset to.
		CSimpleIniA base{};
		base.SetUnicode();
		CSimpleIniA  readMenu{};
		CSimpleIniA& menu = menuOut ? *menuOut : readMenu;
		menu.SetUnicode();

		const auto read = [report](CSimpleIniA& ini, const std::filesystem::path& path) {
			if (report) {
				logger::info("\tINI : {}", path.string());
			}
			if (!MergeFile(ini, path)) {
				logger::error("Failed to read {}", path.string());
			}
		};

		if (report) {
			LogOptionsHeader();
		}

		const auto      paths = ConfigPaths();
		std::error_code error;
		const bool      hasMenuIni = std::filesystem::exists(kMenuIniPath, error);
		if (report && paths.empty() && !hasMenuIni) {
			logger::info("No INIs found. Default options will be used.");
		}
		for (const auto& path : paths) {
			read(base, path);
		}
		CSimpleIniA readScripts{};
		readScripts.SetUnicode();
		if (!knownScripts && std::filesystem::exists(kScriptIniPath, error)) {
			read(readScripts, kScriptIniPath);
		}
		CSimpleIniA& scripts = knownScripts ? *knownScripts : readScripts;
		if (hasMenuIni) {
			read(menu, kMenuIniPath);
		}

		baseLogLevel = ReadLogLevel(base);

		// First, as the skill sources refer to them by name.
		CustomSkills::Load(base, menu);
		NPCBase = NPCConfig::FromIni(scripts, NPCConfig::FromIni(base, NPCConfig::defaultConfig));
		PlayerBase = PlayerConfig::FromIni(scripts, PlayerConfig::FromIni(base, PlayerConfig::defaultConfig));
		NPC = NPCConfig::FromIni(menu, NPCBase);
		Player = PlayerConfig::FromIni(menu, PlayerBase);
		// After the options changed, so that nothing gets cached from the old ones.
		InvalidateActorCache();

		if (report) {
			LogOptions();
		}
	}

	const AttackKind* AttackKind::For(const RE::MagicItem* spell) {
		const bool isConcentration = spell->GetCastingType() == RE::MagicSystem::CastingType::kConcentration;

		switch (spell->GetSpellType()) {
		case RE::MagicSystem::SpellType::kSpell:
		case RE::MagicSystem::SpellType::kLeveledSpell:
			return isConcentration ? &kConcentrationSpell : &kSpell;
		case RE::MagicSystem::SpellType::kStaffEnchantment:
			return isConcentration ? &kConcentrationStaff : &kStaff;
		case RE::MagicSystem::SpellType::kScroll:
			return &kScroll;
		default:
			return nullptr;
		}
	}

	void Load() {
		Reload(true);
	}
}
