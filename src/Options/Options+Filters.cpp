#include "CLIBUtil/string.hpp"
#include "Options.h"

namespace NLA::Options
{
	namespace
	{
		/// Whether each NPC passed the keyword filters, so that hooks running every frame don't look up keywords each time.
		RE::BSSpinLock                       learnersLock;
		std::unordered_map<RE::FormID, bool> learners;
	}

	std::vector<std::string> ParseKeywords(std::string_view list) {
		std::vector<std::string> keywords;
		for (auto& entry : clib_util::string::split(std::string(list), ",")) {
			const auto first = entry.find_first_not_of(" \t");
			if (first == std::string::npos) {
				continue;
			}
			const auto last = entry.find_last_not_of(" \t");
			keywords.push_back(entry.substr(first, last - first + 1));
		}
		return keywords;
	}

	void InvalidateActorCache() {
		RE::BSSpinLockGuard lock{ learnersLock };
		learners.clear();
	}

	bool ShouldLearn(RE::Actor* a_actor) {
		if (!a_actor) {
			return false;
		}
		if (a_actor->IsPlayerRef()) {
			return Player.enabled;
		}

		if (!NPC.enabled) {
			return false;
		}

		const auto formID = a_actor->GetFormID();
		{
			RE::BSSpinLockGuard lock{ learnersLock };
			if (auto it = learners.find(formID); it != learners.end()) {
				return it->second;
			}
		}

		const auto* race = a_actor->GetRace();
		const auto  hasAny = [&](const std::vector<std::string>& keywords) {
            return a_actor->HasAnyKeywordByEditorID(keywords) || (race && race->HasAnyKeywordByEditorID(keywords));
		};

		// An empty include list means no filtering: HasAnyKeywordByEditorID would never match it.
		const auto& include = NPC.includeKeywords;
		const auto& exclude = NPC.excludeKeywords;
		const bool  learns = (include.empty() || hasAny(include)) && (exclude.empty() || !hasAny(exclude));

		RE::BSSpinLockGuard lock{ learnersLock };
		learners[formID] = learns;
		return learns;
	}
}
