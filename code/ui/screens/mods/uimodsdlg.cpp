/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "restart.h"
#include "always.h"

#include "_deploymentconfig.h"
#include "_rules.h"
#include "cdfile.h"
#include "ccfile.h"
#include "ccini.h"
#include "deploymentconfig.h"
#include "droppedfile.h"
#include "gamedirs.h"
#include "mods.h"
#include "msgbox.h"
#include "ui/screens/missionbrowser/uimissionbrowser.h"
#include "ui/screens/mods/uimods.h"
#include "ui/screens/packinstall/uipackinstalldlg.h"
#include "updatecheck.h"
#include "ui/uienginehost.h"
#include "ui/uiview.h"


namespace
{

class UIModsEngineServiceClass : public UIModsServiceClass
{
	public:
		virtual bool Save(std::string const & list) override
		{
			std::string const before = Configured_Mod_List(ConfigINI, "");
			bool const present = Has_Mod_List(ConfigINI);
			Put_Mod_List(ConfigINI, list);

			CCFileClass file(DeploymentConfig.SettingsFile.c_str());
			if (ConfigINI.Save(file, false) > 0) {
				return(true);
			}

			if (present) {
				Put_Mod_List(ConfigINI, before);
			} else {
				Clear_Mod_List(ConfigINI);
			}
			return(false);
		}

		virtual bool Open_Content(void) override
		{
			return(Content_Window_Open());
		}

		virtual std::vector<ModChoiceType> Found(void) override { return(Found_Mod_Choices(Data_Directory())); }
		virtual std::vector<ModKindEntryType> Kinds(void) override { return(Mod_Kinds()); }
		virtual std::vector<ModOfferType> Offers(void) override { return(Mod_Offers()); }
		virtual bool Open_Page(std::string const & id) override { return(Mod_Open_Page(id)); }
		virtual std::string Pick_Source(bool folder) override { return(Mod_Pick_Source(folder)); }
		virtual ModSourceType Identify_Source(std::string const & path, std::string const & preferred) override { return(Mod_Identify_Source(path, preferred)); }
		virtual bool Install_From(std::string const & path, std::string const & preferred, bool add) override { return(Mod_Install_From(path, preferred, add)); }
		virtual std::string Dropped_File(void) override { return(Dropped_File_Take()); }

		virtual ModPackResultType Install_Pack(std::string const & path) override
		{
			PackAddedType const added = UI_Pack_Install(path, true);
			ModPackResultType result;
			result.IsPack = !added.NoPack;
			result.Installed = added.Installed;
			result.Folder = Mod_Folder_Own_Name(added.Folder);
			result.Text = added.Note;
			if (added.Installed) {
				result.Text = added.Name + " was added. " + (added.Listed ? "Its missions are in the mission list, under Custom." : "Its missions are listed while its game is the main game.") + (added.Note.empty() ? "" : " " + added.Note);
				UI_Mission_Browser_Open_Pack(result.Folder);
			}
			return(result);
		}

		virtual bool Remove_Pack(std::string const & folder, std::string const & name, std::string & text) override { return(UI_Pack_Remove(folder, name, text)); }
		virtual bool Install_Download(std::string const & id) override { return(Mod_Install_Download(id)); }
		virtual void Cancel_Install(void) override { Mod_Install_Cancel(); }
		virtual ModInstallStateType Install_State(void) override { return(Mod_Install_State()); }
		virtual bool Take_Install_Result(ModInstallResultType & result) override { return(Mod_Install_Take_Result(result)); }

		virtual void List_Begin(void) override { Mod_List_Begin(); }
		virtual ModListViewType List(std::string const & search) override { return(Mod_List_View(search)); }
		virtual bool List_Open(std::string const & id, bool website) override { return(Mod_List_Open(id, website)); }
		virtual bool Install_Listed(std::string const & id) override { return(Mod_Install_Listed(id)); }
		virtual void Downloads_Begin(void) override { Mod_Downloads_Begin(); }
		virtual void Downloads_End(void) override { Mod_Downloads_End(); }
		virtual ModDownloadType Downloads_Poll(void) override { return(Mod_Downloads_Poll()); }
		virtual void Downloads_Dismiss(std::string const & path) override { Mod_Downloads_Dismiss(path); }

		virtual std::string File_Name(void) override
		{
			char const * user = CDFileClass::User_Path();
			return(std::string(user != NULL ? user : "") + DeploymentConfig.SettingsFile);
		}
};

UIModsEngineServiceClass _Service;

}


UIModsServiceClass & UI_Mods_Service(void)
{
	return(_Service);
}


// Tells the player the saved mod list needs a restart and offers to do it now.
static void Offer_Restart(void)
{
	// A restart would cut a running install off.
	if (Mod_Install_State().Busy) {
		WWMessageBox()._Process("The new mod list takes effect when the game restarts. A mod is still installing, so let it finish first.", 0, "OK");
		return;
	}
	if (WWMessageBox()._Process("The new mod list takes effect when the game restarts.", 0, "Restart now", "Later") == 0 && Restart_Game_Start()) {
		Restart_Game_Leave();
	}
}


std::unique_ptr<UIModsPresenterClass> UI_Mods_New_Presenter(void)
{
	Dropped_File_Take();
	return(std::make_unique<UIModsPresenterClass>(UI_Mods_Service(), Mod_Choices(Configured_Mod_List(ConfigINI, DeploymentConfig.Mods.c_str()).c_str(), Data_Directory())));
}


void UI_Mods_Settled(UIModsPresenterClass & presenter)
{
	if (presenter.Result != UI_RESULT_ACCEPTED || !presenter.Saved) {
		return;
	}

	Offer_Restart();
}


/// <summary>
/// Shows the Mods screen over the player's list, as last saved in their settings file or else
/// the deployment's, and the mods the command line names. When OK saves a changed list, a
/// message says it takes effect after a restart.
/// </summary>
void UI_Mods_Dialog(void)
{
	std::unique_ptr<UIModsPresenterClass> presenter = UI_Mods_New_Presenter();
	std::unique_ptr<UIViewClass> view = UI_Mods_View(*presenter);

	// Checks the modal result, which can differ from the presenter's when the session ends during the run.
	UIResult const result = UI_Run_Modal(*view);
	if (result != UI_RESULT_ACCEPTED || !presenter->Saved) {
		return;
	}

	Offer_Restart();
}
