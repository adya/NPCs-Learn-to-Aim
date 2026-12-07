#include "Papyrus.h"
#include "CLIBUtil/string.hpp"
#include "Options.h"

namespace NLA::Papyrus
{
	namespace
	{
		constexpr auto kScriptName = "NLA"sv;

		bool SetOption(RE::StaticFunctionTag*, RE::BSFixedString option, RE::BSFixedString value) {
			return Options::SetScriptOption(option.c_str(), value.c_str());
		}

		bool GetBoolOption(RE::StaticFunctionTag*, RE::BSFixedString option) {
			const auto value = Options::GetOption(option.c_str());
			return value && clib_util::string::iequals(*value, "true");
		}

		float GetFloatOption(RE::StaticFunctionTag*, RE::BSFixedString option) {
			const auto value = Options::GetOption(option.c_str());
			float      result = 0.0f;
			if (value) {
				std::from_chars(value->data(), value->data() + value->size(), result);
			}
			return result;
		}

		RE::BSFixedString GetStringOption(RE::StaticFunctionTag*, RE::BSFixedString option) {
			return Options::GetOption(option.c_str()).value_or("").c_str();
		}

		bool ResetOption(RE::StaticFunctionTag*, RE::BSFixedString option) {
			return Options::ResetScriptOption(option.c_str());
		}

		void ResetAllOptions(RE::StaticFunctionTag*) {
			Options::ResetScriptOptions();
		}
	}

	bool Register(RE::BSScript::IVirtualMachine* vm) {
		// None are callable from tasklets, so that the game runs them in step with its frames. They don't all run on the same thread, though.
		vm->RegisterFunction("SetOption"sv, kScriptName, SetOption);
		vm->RegisterFunction("GetBoolOption"sv, kScriptName, GetBoolOption);
		vm->RegisterFunction("GetFloatOption"sv, kScriptName, GetFloatOption);
		vm->RegisterFunction("GetStringOption"sv, kScriptName, GetStringOption);
		vm->RegisterFunction("ResetOption"sv, kScriptName, ResetOption);
		vm->RegisterFunction("ResetAllOptions"sv, kScriptName, ResetAllOptions);

		logger::info("Registered Papyrus functions");
		return true;
	}
}
