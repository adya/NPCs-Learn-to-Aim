#include "CLIBUtil/string.hpp"
#include "CustomSkills.h"
#include "Menu+Internal.h"
#include <SKSEMCP/SKSEMenuFramework.hpp>

using namespace ImGuiMCP;

namespace NLA::Menu
{
	namespace
	{
		constexpr float kNameWidth = 180.0f;
		constexpr float kGlobalWidth = 540.0f;
		/// How many globals the drop-down shows at once.
		constexpr int kVisibleGlobals = 12;

		struct GlobalEntry
		{
			const RE::TESGlobal* global;
			std::string          label;
		};

		/// Every global that can be written in the INI, sorted by label.
		std::vector<GlobalEntry> CollectGlobals() {
			std::vector<GlobalEntry> entries;
			for (const auto* global : RE::TESDataHandler::GetSingleton()->GetFormArray<RE::TESGlobal>()) {
				const auto* file = global ? global->GetFile(0) : nullptr;
				if (!file) {
					continue;
				}
				const std::string_view editorID = global->GetFormEditorID();
				entries.push_back({ global, fmt::format("{}  ({})", editorID.empty() ? CustomSkills::FormSpec(global) : std::string(editorID), file->GetFilename()) });
			}
			std::ranges::sort(entries, {}, &GlobalEntry::label);
			return entries;
		}

		/// What a drop-down of globals keeps between frames.
		struct GlobalComboState
		{
			std::vector<GlobalEntry> entries;
			std::vector<std::size_t> matches;
			char                     filter[128] = "";
			std::string              preview;
			bool                     wasOpen = false;
		};

		/// A drop-down of the loaded globals, with a text filter at the top of it. Only the rows in view are submitted, as there are thousands.
		/// `none` is shown while nothing is picked, and `clearable` offers to go back to that.
		void GlobalCombo(GlobalComboState& state, const RE::TESGlobal*& selected, float width, const char* none, bool clearable) {
			auto& [entries, matches, filter, preview, wasOpen] = state;

			if (!selected) {
				preview = none;
			}

			SetNextItemWidth(width);
			if (!BeginCombo("##Global", preview.c_str(), ImGuiComboFlags_HeightLargest)) {
				wasOpen = false;
				return;
			}

			const auto refilter = [&] {
				matches.clear();
				for (std::size_t i = 0; i < entries.size(); ++i) {
					if (clib_util::string::icontains(entries[i].label, filter)) {
						matches.push_back(i);
					}
				}
			};

			if (!wasOpen) {
				wasOpen = true;
				entries = CollectGlobals();
				filter[0] = '\0';
				refilter();
				SetKeyboardFocusHere();
			}

			SetNextItemWidth(-1.0f);
			const bool filtered = InputTextWithHint("##Filter", "Filter by name or plugin", filter, sizeof(state.filter));
			if (filtered) {
				refilter();
			}

			if (clearable && Selectable("None", !selected)) {
				selected = nullptr;
			}

			const float rowHeight = GetTextLineHeightWithSpacing();
			if (BeginChild("##Globals", ImVec2(width, rowHeight * kVisibleGlobals), ImGuiChildFlags_None, ImGuiWindowFlags_None)) {
				if (filtered) {
					SetScrollY(0.0f);
				}
				const int count = static_cast<int>(matches.size());
				const int first = std::clamp(static_cast<int>(GetScrollY() / rowHeight), 0, std::max(0, count - 1));
				const int last = std::min(count, first + kVisibleGlobals + 1);

				// The rows above and below the view are blank space, so that the scrollbar spans the whole list.
				const float top = GetCursorPosY();
				SetCursorPosY(top + first * rowHeight);
				for (int i = first; i < last; ++i) {
					const auto& entry = entries[matches[i]];
					PushID(static_cast<int>(matches[i]));
					if (Selectable(entry.label.c_str(), entry.global == selected)) {
						selected = entry.global;
						preview = entry.label;
						// The click was in the child window, so this has to be asked of the popup that holds it.
						EndChild();
						CloseCurrentPopup();
						PopID();
						EndCombo();
						return;
					}
					PopID();
				}
				SetCursorPosY(top + count * rowHeight);
				Dummy(ImVec2(0.0f, 0.0f));
				if (count == 0) {
					TextDisabled("Nothing matches.");
				}
			}
			EndChild();
			EndCombo();
		}

		/// Null for `kNone`.
		const char* NameErrorText(CustomSkills::NameError error) {
			using enum CustomSkills::NameError;

			switch (error) {
			case kEmpty:
				return "Enter a name.";
			case kTooLong:
				return "The name is too long.";
			case kInvalidCharacters:
				return "The name can't contain = [ ] ; # % or start or end with a space.";
			case kReserved:
				return "This name belongs to a built-in skill.";
			case kDuplicate:
				return "A skill with this name already exists.";
			case kFull:
				return "There is no room for more skills.";
			default:
				return nullptr;
			}
		}

		void RenderAddRow() {
			static char                 name[CustomSkills::kMaxNameLength + 1] = "";
			static const RE::TESGlobal* global = nullptr;
			static const RE::TESGlobal* legendary = nullptr;
			static GlobalComboState     levelCombo;
			static GlobalComboState     legendaryCombo;

			AlignTextToFramePadding();
			TextUnformatted("Name");
			SameLine();
			SetNextItemWidth(kNameWidth);
			InputText("##Name", name, sizeof(name));

			SameLine();
			TextUnformatted("Level");
			SameLine();
			// Narrower than usual when the window is, so that the Add button stays in it.
			const float addWidth = CalcTextSize("Add").x + GetStyle()->FramePadding.x * 2 + GetStyle()->ItemSpacing.x;
			GlobalCombo(levelCombo, global, std::clamp(GetContentRegionAvail().x - addWidth, kNameWidth, kGlobalWidth), "Pick a global...", false);
			ShowTooltip("The global variable that holds the skill's level.");

			AlignTextToFramePadding();
			TextUnformatted("Legendary");
			SameLine();
			GlobalCombo(legendaryCombo, legendary, std::clamp(GetContentRegionAvail().x - addWidth, kNameWidth, kGlobalWidth), "None", true);
			ShowTooltip("Optional: the global variable that counts how many times the skill was made legendary.");

			const char* problem = NameErrorText(CustomSkills::ValidateName(name));
			if (!problem && !global) {
				problem = "Pick the global that holds the level.";
			}

			SameLine();
			{
				DisabledIf off{ problem != nullptr };
				if (Button("Add")) {
					auto form = CustomSkills::FormSpec(global);
					if (legendary) {
						form.append(CustomSkills::kFormSeparator).append(CustomSkills::FormSpec(legendary));
					}
					CustomSkills::Add(name, form);
					Options::Save();
					name[0] = '\0';
					global = nullptr;
					legendary = nullptr;
				}
			}
			// Nothing to complain about before anything is typed or picked.
			if (problem && (name[0] || global)) {
				TextDisabled("%s", problem);
			}
		}

		void RenderSkillTable() {
			const auto sources = CustomSkills::All();
			if (sources.empty()) {
				TextDisabled("No custom skills yet.");
				return;
			}

			if (!BeginTable("##CustomSkills", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
				return;
			}
			TableSetupColumn("Name", ImGuiTableColumnFlags_WidthFixed, kNameWidth);
			// The global takes whatever the others leave, and the last two are as wide as what is in them, so that the table always fits the window.
			TableSetupColumn("Global", ImGuiTableColumnFlags_WidthStretch);
			TableSetupColumn("Level", ImGuiTableColumnFlags_WidthFixed);
			TableSetupColumn("Legendary", ImGuiTableColumnFlags_WidthFixed);
			TableSetupColumn("##Remove", ImGuiTableColumnFlags_WidthFixed);
			TableHeadersRow();

			std::optional<Options::SkillSource> removed;
			for (const auto source : sources) {
				const auto& skill = *CustomSkills::Find(source);
				PushID(static_cast<int>(source));
				TableNextRow();
				TableNextColumn();
				AlignTextToFramePadding();
				TextUnformatted(skill.name.c_str());
				TableNextColumn();
				const char* editorID = skill.global ? skill.global->GetFormEditorID() : "";
				TextUnformatted(*editorID ? editorID : skill.rawForm.c_str());
				ShowTooltip(skill.rawForm.c_str());
				TableNextColumn();
				if (skill.global) {
					Text("%.0f", skill.global->value);
				} else {
					TextDisabled("missing");
					ShowTooltip("No loaded global matches. Is the plugin installed? Settings that use this skill fall back to their default.");
				}
				TableNextColumn();
				if (skill.legendary) {
					Text("%.0f", skill.legendary->value);
				} else if (skill.rawForm.find(CustomSkills::kFormSeparator) != std::string::npos) {
					TextDisabled("missing");
					ShowTooltip("No loaded global matches, so the skill gets no legendary bonus.");
				} else {
					TextDisabled("-");
				}
				TableNextColumn();
				if (Button("Remove")) {
					removed = source;
				}
				ShowTooltip("Forget this skill. Settings that use it go back to their default skill.");
				PopID();
			}
			EndTable();

			if (removed) {
				Options::RemoveCustomSkill(*removed);
			}
		}
	}

	void RenderCustomSkillsPage() {
		PushID("CustomSkills");
		TextWrapped("Register custom Skill Sources from Custom Skill Framework. Player can use custom skills to learn aim or other mechanics.");
		Spacing();
		RenderAddRow();
		Spacing();
		RenderSkillTable();
		PopID();
	}
}
