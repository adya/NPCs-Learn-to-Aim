#pragma once

/// Which NPCs the mod applies to: the keyword filters.
namespace NLA::Options
{
	/// Splits a comma-separated list of keyword EditorIDs, trimming whitespace around each and dropping empty entries.
	std::vector<std::string> ParseKeywords(std::string_view list);

	/// Whether the mod applies to the actor. Cached per actor, so that hooks running every frame don't look up keywords each time.
	bool ShouldLearn(RE::Actor* actor);

	/// Forgets the cached results of `ShouldLearn`. Must be called whenever anything affecting them changes.
	void InvalidateActorCache();
}
