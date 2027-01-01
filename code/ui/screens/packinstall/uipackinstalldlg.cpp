/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/packinstall/uipackinstalldlg.h"

#include "_deploymentconfig.h"
#include "_rules.h"
#include "campaign.h"
#include "ccini.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "gamedirs.h"
#include "init.h"
#include "modinstall.h"
#include "mods.h"
#include "msgbox.h"
#include "packcontent.h"
#include "restart.h"
#include "strutil.h"
#include "ui/screens/missionbrowser/uimissionbrowser.h"
#include "ui/screens/mods/uimods.h"
#include "ui/screens/packinstall/uipackinstall.h"
#include "ui/uienginehost.h"
#include "ui/uiview.h"


namespace
{

// The folder of the total conversion that runs; empty for Yuri's Revenge.
std::string Running_Game_Folder(void)
{
	for (ModClass const & mod : Active_Mods()) {
		if (mod.Kind == ModKindType::TOTAL) {
			return(Mod_Folder_Own_Name(mod.Folder));
		}
	}
	return(std::string());
}


class UIPackInstallEngineServiceClass : public UIPackInstallServiceClass
{
	public:
		virtual bool Look_Begin(std::string const & path) override { return(Pack_Look_Begin(path)); }
		virtual bool Look_Take(PackLookType & look) override { return(Pack_Look_Take(look)); }
		virtual void Look_End(void) override { Pack_Look_End(); }
		virtual void Choose_Game(std::string const & folder) override { Pack_Choose_Game(folder); }
		virtual std::string Keep_Both(void) override { return(Pack_Keep_Both()); }
		virtual std::uint64_t Free_Space(std::string & disk) override { return(Pack_Free_Space(disk)); }
		virtual bool Unpack_Begin(void) override { return(Pack_Unpack_Begin()); }
		virtual void Cancel(void) override { Mod_Install_Cancel(); }
		virtual ModInstallStateType Install_State(void) override { return(Mod_Install_State()); }
		virtual bool Take_Result(ModInstallResultType & result) override { return(Mod_Install_Take_Result(result)); }
		virtual std::string Running_Game(void) override { return(Running_Game_Folder()); }
};


// Saves the list of mods with that game on, and starts the game again with it.
void Restart_With(std::string const & game)
{
	ModChoiceClass choice = Mod_Choices(Configured_Mod_List(ConfigINI, DeploymentConfig.Mods.c_str()).c_str(), Data_Directory());
	choice.Apply_Kinds(Mod_Kinds());
	bool chosen = false;
	if (game.empty()) {
		chosen = choice.Choose_Yuri();
	}
	for (ModChoiceType const & mod : std::vector<ModChoiceType>(choice.Mods())) {
		if (!game.empty() && Equals_No_Case(Mod_Folder_Own_Name(mod.Folder), game) && !ModChoiceClass::Is_On(mod)) {
			chosen = choice.Toggle(mod.Id);
		}
	}
	if (chosen && UI_Mods_Service().Save(choice.List()) && Restart_Game_Start()) {
		Restart_Game_Leave();
	}
}

}


void UI_Packs_Changed(void)
{
	Find_Mission_Packs(Mod_Kinds());
	Forget_Pack_Campaigns();
	Init_Campaigns();
}


std::string UI_Pack_Pick(void)
{
	return(Mod_Pick_Source(false, true));
}


PackAddedType UI_Pack_Install(std::string const & path, bool or_mod)
{
	PackAddedType added;
	if (path.empty()) {
		return(added);
	}

	UIPackInstallEngineServiceClass service;
	UIPackInstallPresenterClass presenter(service, path, or_mod);
	std::unique_ptr<UIViewClass> view = UI_Pack_Install_View(presenter);
	UI_Run_Modal(*view);
	view.reset();
	Pack_Look_End();
	added.NoPack = presenter.NoPack;
	if (!presenter.Installed) {
		return(added);
	}

	added.Installed = true;
	added.Name = presenter.Name;
	auto const installed = [&presenter](void) -> ModClass const * {
		for (ModClass const & pack : Installed_Mission_Packs()) {
			if (Equals_No_Case(Mod_Folder_Own_Name(pack.Folder), presenter.Folder)) {
				return(&pack);
			}
		}
		return(nullptr);
	};

	// What was known of an earlier copy of the pack no longer holds.
	if (ModClass const * const before = installed()) {
		Pack_Content_Forget(before->Folder);
	}
	UI_Packs_Changed();
	ModClass const * pack = installed();
	if (pack != nullptr && pack->BattleFile.empty()) {
		added.Folder = pack->Folder;
		bool const has_list = Pack_Write_List(added.Folder);
		if (!has_list) {
			std::string error;
			Pack_Content_Forget(added.Folder);
			Pack_Remove(added.Folder, error);
		}
		UI_Packs_Changed();
		pack = installed();
		if (!has_list) {
			added = PackAddedType();
			added.Note = "No missions were found in " + presenter.Name + ", so it was not added.";
			return(added);
		}
	}
	added.Listed = pack != nullptr;
	added.Folder = pack != nullptr ? pack->Folder : std::string();
	if (presenter.LeftOut > 0) {
		added.Note = presenter.LeftOut == 1 ? "One file the game does not use was left out." : std::to_string(presenter.LeftOut) + " files the game does not use were left out.";
	}
	DebugString("[Mods] The pack %s was added%s.\n", added.Name.c_str(), added.Listed ? "" : " for another game");

	if (presenter.Restart) {
		UI_Mission_Browser_Open_Pack(presenter.Folder);
		Restart_With(presenter.Game.Folder);
	}
	return(added);
}


bool UI_Pack_Remove(std::string const & folder, std::string const & name, std::string & text)
{
	text.clear();
	if (!Pack_Is_Ours(folder)) {
		text = name + " is not in the Mods folder beside the game, so the game cannot remove it.";
		return(false);
	}
	std::string const question = "Delete " + name + " and all its files? This cannot be undone.";
	if (WWMessageBox()._Process(question.c_str(), 1, "Delete", "Cancel") != 0) {
		return(false);
	}
	Pack_Content_Forget(folder);
	bool const removed = Pack_Remove(folder, text);
	UI_Packs_Changed();
	if (removed) {
		text = name + " was removed.";
	}
	return(removed);
}
