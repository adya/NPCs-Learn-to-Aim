#pragma once

#include "Options+Config.h"
#include "Options+Defaults.h"
#include "Options+Filters.h"
#include "Options+Ini.h"
#include "Options+Log.h"
#include "Options+Menu.h"
#include "Options+Papyrus.h"

namespace NLA::Options
{
	struct PlayerConfig : Config
	{
		/// Added to a skill for each time the Player has made it legendary, after the option's skill multiplier. Player only.
		float legendarySkillBonus = 30.0f;

		static PlayerConfig FromIni(CSimpleIniA& ini, const PlayerConfig& fallback);

		static const PlayerConfig defaultConfig;
	};
	inline const PlayerConfig PlayerConfig::defaultConfig{ Defaults::Player() };

	struct NPCConfig : Config
	{
		std::vector<std::string> excludeKeywords{};
		std::vector<std::string> includeKeywords{};

		static NPCConfig FromIni(CSimpleIniA& ini, const NPCConfig& fallback);

		static const NPCConfig defaultConfig;
	};
	inline const NPCConfig NPCConfig::defaultConfig{ Defaults::NPC(), {}, { "ActorTypeNPC", "UpdateDuringArchery" } };

	inline NPCConfig    NPC{ NPCConfig::defaultConfig };
	inline PlayerConfig Player{ PlayerConfig::defaultConfig };

	/// The options without the menu's changes: the defaults with the other INIs applied. The menu resets to these and only saves what differs.
	inline NPCConfig    NPCBase{ NPCConfig::defaultConfig };
	inline PlayerConfig PlayerBase{ PlayerConfig::defaultConfig };

	/// Returns configuration for given actor. Note, that only common configuration is returned.
	inline const Config& For(const RE::Actor* actor) {
		if (actor && actor->IsPlayerRef()) {
			return Player;
		} else {
			return NPC;
		}
	}

	/// Merges `Data\SKSE\Plugins\NPCsLearnToAim.ini` next to the DLL, then the INIs of the `NPCsLearnToAim` folder alphabetically, then
	/// `NPCsLearnToAim_Papyrus.ini` and the menu's `NPCsLearnToAim_Menu.ini` from that folder. A key read later replaces one read earlier.
	void Load();

	/// An incremental identifier that can be used to track when Options are reloaded.
	inline unsigned int currentID = 0;
}

namespace NLA::Settings
{
	inline float fBowNPCSpreadAngle() {
		auto settings = RE::GameSettingCollection::GetSingleton();
		if (auto setting = settings->GetSetting("fBowNPCSpreadAngle")) {
			return setting->data.f;
		}
		return 4.0f;
	}
}
