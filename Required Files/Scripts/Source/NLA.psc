Scriptname NLA Hidden
{NPCs Learn to Aim: read and change the mod's settings.

An option is named "<INI key>:<INI section>", with the keys of NPCsLearnToAim.ini, e.g. "bBowEnabled:NPC",
"fBowAccuracyMinMultiplier:Player". The sections are NPC, Player.

Changes are written to SKSE\Plugins\NPCsLearnToAim\NPCsLearnToAim_Papyrus.ini, so they apply to every save and stay until reset.
They override the mod's other INIs, but not what the user changed in the mod's menu.}

; Sets an option. Pass a Bool, Int, Float or String: Papyrus converts it to a String.
;   NLA.SetOption("bBowEnabled:NPC", false)
;   NLA.SetOption("fBowAccuracyMinMultiplier:NPC", 1.5)
;   NLA.SetOption("sSpellAccuracySkill:Player", "Enchanting")
; Returns False if there is no such option or the value doesn't suit it. Numbers outside the allowed range are clamped.
; Returns True even if the user's menu setting keeps the option at another value.
bool Function SetOption(string asOption, string asValue) global native

; The value an option has now, with everything applied, including the menu. False, 0.0 or "" if there is no such option.
bool Function GetBoolOption(string asOption) global native
float Function GetFloatOption(string asOption) global native
; Works for options of any type. Don't cast the result to Bool, as "false" casts to True: use GetBoolOption.
string Function GetStringOption(string asOption) global native

; Undoes what scripts set for one option. Returns False if there is no such option.
bool Function ResetOption(string asOption) global native

; Undoes everything that scripts set, including by other mods.
Function ResetAllOptions() global native
