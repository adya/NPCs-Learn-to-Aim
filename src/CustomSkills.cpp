#include "CustomSkills.h"
#include "CLIBUtil/distribution.hpp"
#include "CLIBUtil/string.hpp"

namespace NLA::CustomSkills
{
	namespace // Skill Source
	{
		/// `kTotal` stands for "not supported", so the slots come after it.
		constexpr auto kFirstSource = static_cast<std::size_t>(Options::SkillSource::kTotal) + 1;
		static_assert(kFirstSource + kCapacity <= std::numeric_limits<std::underlying_type_t<Options::SkillSource>>::max());

		Options::SkillSource SourceOf(std::size_t slot) {
			return static_cast<Options::SkillSource>(kFirstSource + slot);
		}
	}

	bool IsCustom(Options::SkillSource source) {
		return static_cast<std::size_t>(source) >= kFirstSource;
	}
}

namespace NLA::CustomSkills
{
	namespace // Globals
	{
		const RE::TESGlobal* LookupByRecord(const std::string& form) {
			using namespace clib_util::distribution;

			const auto separator = form.find('~');
			// A missing half would make `get_record` read past the end.
			if (separator == 0 || separator == form.size() - 1) {
				return nullptr;
			}

			const auto data = RE::TESDataHandler::GetSingleton();
			const auto type = get_record_type(form);
			if (type == kEditorID) {
				for (const auto* global : data->GetFormArray<RE::TESGlobal>()) {
					if (global && clib_util::string::iequals(global->GetFormEditorID(), form)) {
						return global;
					}
				}
				return nullptr;
			}
			if (type != kFormIDMod && type != kFormID) {
				return nullptr;
			}

			const auto entry = get_record(type, form);
			const auto& [formID, modName] = std::get<formid_pair>(entry);
			if (!formID) {
				return nullptr;
			}

			auto* found = modName ? data->LookupForm(*formID, *modName) : RE::TESForm::LookupByID(*formID);
			return found ? found->As<RE::TESGlobal>() : nullptr;
		}
	}

	std::string FormSpec(const RE::TESGlobal* global) {
		const auto* file = global ? global->GetFile(0) : nullptr;
		return file ? fmt::format("0x{:X}~{}", global->GetLocalFormID(), file->GetFilename()) : std::string{};
	}
}

namespace NLA::CustomSkills
{
	namespace // Skills
	{
		std::array<Skill, kCapacity> skills;
		bool                         dataLoaded = false;

		void Resolve(Skill& skill) {
			try {
				skill.global = LookupByRecord(skill.rawForm);
			} catch (const std::exception&) {
				// Thrown for a FormID that isn't a number.
				skill.global = nullptr;
			}

			if (skill.global) {
				logger::info("Custom skill '{}' reads its level from '{}'", skill.name, skill.rawForm);
			} else {
				logger::warn("Custom skill '{}': '{}' is not a loaded global. Whatever scales with it uses the default skill instead.", skill.name, skill.rawForm);
			}
		}
	}

	const Skill* Find(Options::SkillSource source) {
		if (!IsCustom(source)) {
			return nullptr;
		}
		const auto slot = static_cast<std::size_t>(source) - kFirstSource;
		return slot < skills.size() && skills[slot].used ? &skills[slot] : nullptr;
	}

	std::optional<Options::SkillSource> FindByName(std::string_view name) {
		for (std::size_t i = 0; i < skills.size(); ++i) {
			if (skills[i].used && clib_util::string::iequals(skills[i].name, name)) {
				return SourceOf(i);
			}
		}
		return std::nullopt;
	}

	std::vector<Options::SkillSource> All() {
		std::vector<Options::SkillSource> result;
		for (std::size_t i = 0; i < skills.size(); ++i) {
			if (skills[i].used) {
				result.push_back(SourceOf(i));
			}
		}
		return result;
	}

	void Add(std::string_view name, std::string_view form) {
		if (ValidateName(name) != NameError::kNone) {
			return;
		}
		const auto free = std::ranges::find(skills, false, &Skill::used);

		free->name = name;
		free->rawForm = form;
		free->global = nullptr;
		if (dataLoaded) {
			Resolve(*free);
		}
		free->used = true;
	}

	void Remove(Options::SkillSource source) {
		if (Find(source)) {
			auto& skill = skills[static_cast<std::size_t>(source) - kFirstSource];
			skill.used = false;
			skill.global = nullptr;
		}
	}

	void Lookup() {
		dataLoaded = true;
		for (auto& skill : skills) {
			if (skill.used) {
				Resolve(skill);
			}
		}
	}
}

namespace NLA::CustomSkills
{
	namespace // Error Hndling
	{
		/// The names the built-in sources have in the INI.
		constexpr std::array kReservedNames{ "SpellSkill", "Highest", "Enchanting", "Archery" };
		static_assert(kReservedNames.size() == static_cast<std::size_t>(Options::SkillSource::kTotal));

		/// For the log; the menu words these for itself.
		std::string_view LogReason(NameError error) {
			switch (error) {
			case NameError::kEmpty:
				return "empty name";
			case NameError::kTooLong:
				return "name is too long";
			case NameError::kInvalidCharacters:
				return "name has characters that aren't allowed";
			case NameError::kReserved:
				return "name of a built-in skill";
			case NameError::kDuplicate:
				return "declared twice";
			case NameError::kFull:
				return "too many custom skills";
			default:
				return "";
			}
		}
	}

	NameError ValidateName(std::string_view name) {
		if (name.empty()) {
			return NameError::kEmpty;
		}
		if (name.size() > kMaxNameLength) {
			return NameError::kTooLong;
		}
		// The first characters would break the INI line, and '%' the menu's slider format.
		if (name.find_first_of("=[];#%") != std::string_view::npos || name.front() == ' ' || name.back() == ' ') {
			return NameError::kInvalidCharacters;
		}
		if (std::ranges::any_of(kReservedNames, [&](const char* reserved) { return clib_util::string::iequals(name, reserved); })) {
			return NameError::kReserved;
		}
		if (FindByName(name)) {
			return NameError::kDuplicate;
		}
		if (std::ranges::all_of(skills, &Skill::used)) {
			return NameError::kFull;
		}
		return NameError::kNone;
	}
}

namespace NLA::CustomSkills
{
	namespace // INI
	{
		constexpr const char* kSection = "CustomSkills";

		void Load(CSimpleIniA& ini) {
			for (auto& skill : skills) {
				skill = {};
			}

			CSimpleIniA::TNamesDepend keys;
			ini.GetAllKeys(kSection, keys);
			keys.sort(CSimpleIniA::Entry::LoadOrder());

			for (const auto& key : keys) {
				if (const auto error = ValidateName(key.pItem); error != NameError::kNone) {
					logger::warn("[{}] {} is ignored: {}", kSection, key.pItem, LogReason(error));
					continue;
				}
				Add(key.pItem, ini.GetValue(kSection, key.pItem, ""));
			}
		}

		void Save(CSimpleIniA& ini) {
			// Deletions first: a skill may have been added again under the name of a removed one, in another slot.
			for (const auto& skill : skills) {
				if (!skill.used && !skill.name.empty()) {
					ini.Delete(kSection, skill.name.c_str(), true);
				}
			}
			for (const auto& skill : skills) {
				if (skill.used) {
					ini.SetValue(kSection, skill.name.c_str(), skill.rawForm.c_str());
				}
			}
		}
	}
}
