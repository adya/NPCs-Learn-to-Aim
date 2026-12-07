#include "CLIBUtil/string.hpp"
#include "Options.h"

namespace NLA::Options
{
	namespace
	{
		/// An option's section and key, spelled as the mod writes them.
		struct Option
		{
			std::string section;
			std::string key;
		};

		/// Finds the option a script names as "<key>:<section>" among those of `all`, see `WriteAll`.
		std::optional<Option> FindOption(const CSimpleIniA& all, std::string_view name) {
			const auto separator = name.find(':');
			if (separator == std::string_view::npos) {
				logger::warn("[Papyrus] '{}' names no section, expected \"<key>:<section>\", e.g. \"bBowEnabled:NPC\"", name);
				return std::nullopt;
			}
			const auto key = name.substr(0, separator);
			const auto section = name.substr(separator + 1);

			// Custom skills are declarations rather than options.
			for (const auto* known : { "NPC", "Player" }) {
				if (!clib_util::string::iequals(section, known)) {
					continue;
				}
				CSimpleIniA::TNamesDepend keys;
				all.GetAllKeys(known, keys);
				for (const auto& entry : keys) {
					if (clib_util::string::iequals(key, entry.pItem)) {
						return Option{ known, entry.pItem };
					}
				}
			}

			logger::warn("[Papyrus] There is no option '{}'", name);
			return std::nullopt;
		}

		std::optional<Option> FindOption(std::string_view name) {
			CSimpleIniA all{};
			all.SetUnicode();
			WriteAll(all);
			return FindOption(all, name);
		}

		std::optional<float> ParseFloat(std::string_view value) {
			float      result = 0.0f;
			const auto end = value.data() + value.size();
			const auto [last, error] = std::from_chars(value.data(), end, result);
			if (error != std::errc{} || last != end || !std::isfinite(result)) {
				return std::nullopt;
			}
			return result;
		}

		/// Papyrus turns Bools into "True"/"False", and an Int or a Float may stand for one too.
		std::optional<bool> ParseBool(std::string_view value) {
			if (clib_util::string::iequals(value, "true")) {
				return true;
			}
			if (clib_util::string::iequals(value, "false")) {
				return false;
			}
			const auto number = ParseFloat(value);
			if (number == 0.0f) {
				return false;
			}
			if (number == 1.0f) {
				return true;
			}
			return std::nullopt;
		}

		/// How a string option's value is written in the INI. Empty if the option doesn't accept it.
		std::optional<std::string> ParseString(const Option& option, const std::string& value) {
			if (option.key.ends_with("Keywords")) {
				return value;
			}

			// The rest are skill sources. Which ones an option takes is up to the loader, so it is asked.
			CSimpleIniA probe{};
			probe.SetUnicode();
			probe.SetValue(option.section.c_str(), option.key.c_str(), value.c_str());

			CSimpleIniA result{};
			result.SetUnicode();
			if (option.section == "NPC") {
				SaveConfig(result, "NPC", NPCConfig::FromIni(probe, NPCBase), NPCConfig::defaultConfig, true);
			} else {
				SaveConfig(result, "Player", PlayerConfig::FromIni(probe, PlayerBase), PlayerConfig::defaultConfig, true);
			}

			const char* accepted = result.GetValue(option.section.c_str(), option.key.c_str(), nullptr);
			if (!accepted || !clib_util::string::iequals(accepted, value)) {
				return std::nullopt;
			}
			return accepted;
		}

		bool ReadScriptIni(CSimpleIniA& ini) {
			ini.SetUnicode();
			if (!MergeFile(ini, kScriptIniPath)) {
				logger::error("[Papyrus] Failed to read {}, nothing is changed", kScriptIniPath.string());
				return false;
			}
			return true;
		}

		/// Makes a change of the scripts' INI take effect, without printing the options tables. `menu` receives the menu's INI.
		void ApplyScriptIni(CSimpleIniA& scripts, CSimpleIniA* menu = nullptr) {
			Reload(false, &scripts, menu);
		}
	}

	std::optional<std::string> GetOption(std::string_view name) {
		CSimpleIniA all{};
		all.SetUnicode();
		WriteAll(all);
		const auto option = FindOption(all, name);
		if (!option) {
			return std::nullopt;
		}
		return all.GetValue(option->section.c_str(), option->key.c_str(), "");
	}

	bool SetScriptOption(std::string_view name, std::string_view value) {
		const auto option = FindOption(name);
		if (!option) {
			return false;
		}
		const auto* section = option->section.c_str();
		const auto* key = option->key.c_str();

		CSimpleIniA ini{};
		if (!ReadScriptIni(ini)) {
			return false;
		}
		const std::optional<std::string> previous = ini.KeyExists(section, key) ? std::optional<std::string>{ ini.GetValue(section, key) } : std::nullopt;

		// The key's first letter is its type.
		bool valid = false;
		switch (option->key.front()) {
		case 'b':
			if (const auto parsed = ParseBool(value)) {
				ini.SetBoolValue(section, key, *parsed);
				valid = true;
			}
			break;
		case 'f':
			if (const auto parsed = ParseFloat(value)) {
				ini.SetDoubleValue(section, key, *parsed);
				valid = true;
			}
			break;
		default:
			if (const auto parsed = ParseString(*option, std::string(value))) {
				ini.SetValue(section, key, parsed->c_str());
				valid = true;
			}
			break;
		}
		if (!valid) {
			logger::warn("[Papyrus] '{}' is not a valid value for [{}] {}", value, section, key);
			return false;
		}

		// Already in effect, e.g. a script setting its options on every game load.
		if (previous == ini.GetValue(section, key)) {
			return true;
		}

		if (!SaveFile(ini, kScriptIniPath)) {
			return false;
		}
		CSimpleIniA menu{};
		ApplyScriptIni(ini, &menu);

		logger::info("[Papyrus] Set [{}] {} = {}", section, key, value);
		if (menu.KeyExists(section, key)) {
			logger::warn("[Papyrus] [{}] {} was changed in the menu, which takes priority over scripts", section, key);
		}
		return true;
	}

	bool ResetScriptOption(std::string_view name) {
		const auto option = FindOption(name);
		if (!option) {
			return false;
		}

		CSimpleIniA ini{};
		if (!ReadScriptIni(ini)) {
			return false;
		}
		if (!ini.Delete(option->section.c_str(), option->key.c_str(), true)) {
			// Scripts haven't set it.
			return true;
		}

		if (ini.IsEmpty()) {
			std::error_code error;
			std::filesystem::remove(kScriptIniPath, error);
			if (error) {
				logger::error("[Papyrus] Failed to delete {}: {}", kScriptIniPath.string(), error.message());
				return false;
			}
		} else if (!SaveFile(ini, kScriptIniPath)) {
			return false;
		}

		ApplyScriptIni(ini);
		logger::info("[Papyrus] Reset [{}] {}", option->section, option->key);
		return true;
	}

	void ResetScriptOptions() {
		std::error_code error;
		const bool      removed = std::filesystem::remove(kScriptIniPath, error);
		if (error) {
			logger::error("[Papyrus] Failed to delete {}: {}", kScriptIniPath.string(), error.message());
		}
		if (!removed) {
			return;
		}

		CSimpleIniA empty{};
		ApplyScriptIni(empty);
		logger::info("[Papyrus] Reset all options");
	}
}
