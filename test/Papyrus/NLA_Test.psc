Scriptname NLA_Test Hidden
{In-game checks of the NLA script. Not shipped with the mod.

Run it with the "Run Papyrus Test" button on the mod's General menu page (Debug builds), then close the menu.
On games that have the console command (not 1.6.640):  cgf "NLA_Test.Run"
                                                       cgf "NLA_Test.Show" "bBowEnabled:NPC"

Run resets the script settings of the options it uses, and fails for an option that was changed in the mod's menu.}

Function Run() global
	int failures = 0

	string boolOption = "bBowEnabled:NPC"
	string floatOption = "fBowAccuracyMinMultiplier:NPC"
	string skillOption = "sSpellAccuracySkill:Player"
	string listOption = "sExcludeKeywords:NPC"

	NLA.ResetOption(boolOption)
	NLA.ResetOption(floatOption)
	NLA.ResetOption(skillOption)
	NLA.ResetOption(listOption)

	bool boolBefore = NLA.GetBoolOption(boolOption)
	float floatBefore = NLA.GetFloatOption(floatOption)
	string skillBefore = NLA.GetStringOption(skillOption)
	string listBefore = NLA.GetStringOption(listOption)
	float maxBefore = NLA.GetFloatOption("fBowAccuracyMaxMultiplier:NPC")

	; Each type
	if !NLA.SetOption(boolOption, false) || NLA.GetBoolOption(boolOption)
		failures += Fail("Bool False")
	endif
	if !NLA.SetOption(boolOption, true) || !NLA.GetBoolOption(boolOption)
		failures += Fail("Bool True")
	endif
	if !NLA.SetOption(floatOption, 1.5) || NLA.GetFloatOption(floatOption) != 1.5
		failures += Fail("Float")
	endif
	if !NLA.SetOption(floatOption, 2) || NLA.GetFloatOption(floatOption) != 2.0
		failures += Fail("Int for a Float")
	endif
	if !NLA.SetOption(skillOption, "Enchanting") || NLA.GetStringOption(skillOption) != "Enchanting"
		failures += Fail("Skill source")
	endif
	if !NLA.SetOption(listOption, "ActorTypeGhost,ActorTypeUndead") || NLA.GetStringOption(listOption) != "ActorTypeGhost,ActorTypeUndead"
		failures += Fail("Keyword list")
	endif
	if !NLA.SetOption(floatOption, 99.0) || NLA.GetFloatOption(floatOption) != 3.0
		failures += Fail("Clamping to the range")
	endif

	; What must be refused
	if NLA.SetOption("bNoSuchOption:NPC", true)
		failures += Fail("Unknown key accepted")
	endif
	if NLA.SetOption("bBowEnabled", true)
		failures += Fail("Missing section accepted")
	endif
	if NLA.SetOption("bBowSkillShots:Player", true)
		failures += Fail("NPC-only option accepted for Player")
	endif
	if NLA.SetOption(floatOption, "abc")
		failures += Fail("Text accepted for a Float")
	endif
	if NLA.SetOption(boolOption, 1.5)
		failures += Fail("1.5 accepted for a Bool")
	endif
	if NLA.SetOption(skillOption, "Cooking")
		failures += Fail("Unknown skill accepted")
	endif

	; Reset
	NLA.ResetOption(boolOption)
	NLA.ResetOption(floatOption)
	NLA.ResetOption(skillOption)
	NLA.ResetOption(listOption)
	if NLA.GetBoolOption(boolOption) != boolBefore || NLA.GetFloatOption(floatOption) != floatBefore
		failures += Fail("Reset of Bool/Float")
	endif
	; Raising the Min above can have raised the Max along with it.
	if NLA.GetFloatOption("fBowAccuracyMaxMultiplier:NPC") != maxBefore
		failures += Fail("Max restored with the Min")
	endif
	if NLA.GetStringOption(skillOption) != skillBefore || NLA.GetStringOption(listOption) != listBefore
		failures += Fail("Reset of Strings")
	endif

	if failures == 0
		Report("NLA test: all checks passed.")
	else
		Report("NLA test: " + failures + " check(s) failed. See NPCsLearnToAim.log and Papyrus.0.log.")
	endif
EndFunction

Function Show(string asOption) global
	Report(asOption + " = '" + NLA.GetStringOption(asOption) + "'")
EndFunction

; Shows a failed check right away and counts it.
int Function Fail(string asCheck) global
	Report("NLA test failed: " + asCheck)
	return 1
EndFunction

Function Report(string asText) global
	Debug.Trace(asText)
	Debug.MessageBox(asText)
EndFunction
