#include "CustomSkills.h"
#include "CLIBUtil/distribution.hpp"
#include "CLIBUtil/string.hpp"

namespace NLA::CustomSkills
{
	namespace  // Skill Source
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
	namespace  // Globals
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
	namespace  // Skills
	{
		std::array<Skill, kCapacity> skills;
		bool                         dataLoaded = false;

		const RE::TESGlobal* Lookup(const std::string& form) {
			try {
				return form.empty() ? nullptr : LookupByRecord(form);
			} catch (const std::exception&) {
				// Thrown for a FormID that isn't a number.
				return nullptr;
			}
		}

		void Resolve(Skill& skill) {
			auto parts = clib_util::distribution::split_entry(skill.rawForm, kFormSeparator);
			// The legendary count's global is optional.
			parts.resize(2);
			const auto level = clib_util::string::trim_copy(parts[0]);
			const auto legendary = clib_util::string::trim_copy(parts[1]);

			skill.global = Lookup(level);
			skill.legendary = Lookup(legendary);

			if (skill.global) {
				logger::info("Custom skill '{}' reads its level from '{}'", skill.name, level);
			} else {
				logger::warn("Custom skill '{}': '{}' is not a loaded global. Whatever scales with it uses the default skill instead.", skill.name, level);
			}

			if (skill.legendary) {
				logger::info("Custom skill '{}' reads its legendary count from '{}'", skill.name, legendary);
			} else if (!legendary.empty()) {
				logger::warn("Custom skill '{}': '{}' is not a loaded global. It gets no legendary bonus.", skill.name, legendary);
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
		free->legendary = nullptr;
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
			skill.legendary = nullptr;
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
	namespace  // Error Hndling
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
	namespace  // INI
	{
		constexpr const char* kSection = "CustomSkills";

		struct Declaration
		{
			std::string name;
			std::string form;
		};

		/// The skills of the INIs other than the menu's, which the menu's changes are compared against.
		std::vector<Declaration> baseSkills;

		std::vector<Declaration> Read(CSimpleIniA& ini) {
			CSimpleIniA::TNamesDepend keys;
			ini.GetAllKeys(kSection, keys);
			keys.sort(CSimpleIniA::Entry::LoadOrder());

			std::vector<Declaration> result;
			for (const auto& key : keys) {
				result.push_back({ key.pItem, ini.GetValue(kSection, key.pItem, "") });
			}
			return result;
		}

		auto FindDeclaration(std::vector<Declaration>& declarations, std::string_view name) {
			return std::ranges::find_if(declarations, [&](const Declaration& entry) { return clib_util::string::iequals(entry.name, name); });
		}
	}

	void Load(CSimpleIniA& base, CSimpleIniA& menu) {
		for (auto& skill : skills) {
			skill = {};
		}

		baseSkills = Read(base);
		auto declared = baseSkills;
		for (auto& entry : Read(menu)) {
			if (const auto it = FindDeclaration(declared, entry.name); it != declared.end()) {
				it->form = std::move(entry.form);
			} else {
				declared.push_back(std::move(entry));
			}
		}

		// Checked while no skill is declared, so only the name itself can be wrong. Those are never loaded, so the menu has nothing to say about them.
		std::erase_if(baseSkills, [](const Declaration& entry) { return entry.form.empty() || ValidateName(entry.name) != NameError::kNone; });

		for (const auto& [name, form] : declared) {
			// An empty value is a removed skill.
			if (form.empty()) {
				continue;
			}
			if (const auto error = ValidateName(name); error != NameError::kNone) {
				logger::warn("[{}] {} is ignored: {}", kSection, name, LogReason(error));
				continue;
			}
			Add(name, form);
		}
	}

	void Save(CSimpleIniA& menu) {
		menu.Delete(kSection, nullptr);

		for (const auto& skill : skills) {
			if (!skill.used) {
				continue;
			}
			const auto base = FindDeclaration(baseSkills, skill.name);
			if (base == baseSkills.end() || base->form != skill.rawForm) {
				menu.SetValue(kSection, skill.name.c_str(), skill.rawForm.c_str());
			}
		}
		for (const auto& entry : baseSkills) {
			if (!FindByName(entry.name)) {
				menu.SetValue(kSection, entry.name.c_str(), "");
			}
		}
	}

	void Export(CSimpleIniA& ini) {
		ini.Delete(kSection, nullptr);
		for (const auto& skill : skills) {
			if (skill.used) {
				ini.SetValue(kSection, skill.name.c_str(), skill.rawForm.c_str());
			}
		}
	}
}
