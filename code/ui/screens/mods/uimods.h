/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "modchoice.h"
#include "modinstall.h"
#include "ui/uiscreen.h"

#include <memory>
#include <string>
#include <vector>

class UIViewClass;


struct ModPackResultType
{
	// Whether the file held a mission pack, and whether it was installed, with its folder and what to tell.
	bool IsPack = false;
	bool Installed = false;
	std::string Folder;
	std::string Text;
};


class UIModsServiceClass
{
	public:
		virtual ~UIModsServiceClass(void) = default;

		// Writes the list as the player's Mods= setting; false when the settings file cannot be written.
		virtual bool Save(std::string const & list) = 0;

		virtual std::string File_Name(void) = 0;

		// Opens the launcher's game files window; false when it cannot start.
		virtual bool Open_Content(void) = 0;

		// The folders in the Mods folders as they are now.
		virtual std::vector<ModChoiceType> Found(void) = 0;

		// The kind of each mod the data files know, for a mod installed without a Type in its mod.ini.
		virtual std::vector<ModKindEntryType> Kinds(void) { return(std::vector<ModKindEntryType>()); }

		// The install calls of modinstall.h.
		virtual std::vector<ModOfferType> Offers(void) = 0;
		virtual bool Open_Page(std::string const & id) = 0;
		virtual std::string Pick_Source(bool folder) = 0;
		virtual ModSourceType Identify_Source(std::string const & path, std::string const & preferred) = 0;
		virtual bool Install_From(std::string const & path, std::string const & preferred, bool add) = 0;
		virtual bool Install_Download(std::string const & id) = 0;

		// The file dropped on the window since the last call; empty for none.
		virtual std::string Dropped_File(void) { return(std::string()); }

		// Installs the mission pack in a zip or folder, if it is one, over this screen.
		virtual ModPackResultType Install_Pack(std::string const &) { return(ModPackResultType()); }

		// Deletes an installed mission pack once the player has agreed. True when it is gone; text says what came of it.
		virtual bool Remove_Pack(std::string const &, std::string const &, std::string &) { return(false); }
		virtual void Cancel_Install(void) = 0;
		virtual ModInstallStateType Install_State(void) = 0;
		virtual bool Take_Install_Result(ModInstallResultType & result) = 0;

		// The Browse view: the mod list, a direct download of an entry, and the watch on the Downloads folder.
		virtual void List_Begin(void) = 0;
		virtual ModListViewType List(std::string const & search) = 0;
		virtual bool List_Open(std::string const & id, bool website) = 0;
		virtual bool Install_Listed(std::string const & id) = 0;
		virtual void Downloads_Begin(void) = 0;
		virtual void Downloads_End(void) = 0;
		virtual ModDownloadType Downloads_Poll(void) = 0;
		virtual void Downloads_Dismiss(std::string const & path) = 0;
};


struct UIModRow
{
	int Id = 0;
	std::string Key;
	std::string Place;
	std::string Name;
	std::string Note;
	bool On = false;
	bool Locked = false;

	// A mod that can be installed but is not; it has no check box to tick.
	bool Missing = false;

	// The tree: a main game has a round button, an add-on (submod or mission pack) is indented under its game, and the
	// heading "Other mods" has neither. Kind is the kind in words.
	bool Round = false;
	bool Child = false;
	bool Header = false;
	std::string Kind;

	// A mission pack has no check box: its missions are in the mission list while its game is on.
	bool Pack = false;
};

// The row of Yuri's Revenge in the tree, the main game when no total conversion is on.
inline constexpr int UI_MODS_YURI_ID = 1 << 30;

// The heading "Other mods", which cannot be selected.
inline constexpr int UI_MODS_HEADER_ID = -(1 << 30);


// A row of the Browse list. Id is the index in the entries shown.
struct UIModBrowseRow
{
	int Id = 0;
	std::string Key;
	std::string Name;
	std::string Version;
	std::string Status;
	std::string Kind;
};


struct UIModsState
{
	std::vector<UIModRow> Rows;
	int Selected = 0;
	std::string Description;
	std::string Folder;
	std::string Status;
	bool Problem = false;
	std::string ToggleCaption;

	// What the selected mod is: "Total conversion", "Submod of Mental Omega", "Mission pack for Yuri's Revenge".
	std::string KindLine;

	// The list shows the tree of main games and their add-ons; without any kind of mod it stays a flat list.
	bool Tree = false;
	bool CanToggle = false;
	bool CanRaise = false;
	bool CanLower = false;

	// The button that gets the selected mod, its download or its page; hidden when it has neither.
	bool CanGet = false;
	std::string GetCaption;

	// The row below the list shows one of three things: the install buttons, the question whether to replace an
	// installed mod, or the running install with its progress.
	bool Asking = false;
	bool Installing = false;
	std::string InstallText;
	int InstallPercent = 0;

	// The Browse view replaces the list of installed mods. Status words are written out (Installed, Update available),
	// not only coloured.
	bool Browsing = false;
	std::vector<UIModBrowseRow> BrowseRows;
	int BrowseSelected = -1;
	std::string Search;

	// The Type selector beside the search: All, Total conversions, Submods, Mission packs, Other.
	std::vector<UIChoice> TypeChoices;
	int TypeFilter = 0;
	std::string BrowseNote;
	std::string BrowseFacts;
	std::string BrowseTested;
	std::string BrowseLinks;
	bool CanWebsite = false;

	// Get opened the mod's page and the game is watching Downloads; Offering asks about the finished file.
	bool Waiting = false;
	bool Offering = false;
};


class UIModsPresenterClass : public UIPresenterClass
{
	public:
		UIModsPresenterClass(UIModsServiceClass & service, ModChoiceClass choice);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		ModChoiceClass Choice;
		UIModsState State;

		// Whether OK wrote a changed list, which takes effect when the game starts again.
		bool Saved = false;

	private:
		void Show(void);
		void Say(std::string const & message, bool problem = false);
		void Get_Selected(void);
		void Take_Source(bool folder);
		void Start(bool started);
		void Finish_Install(ModInstallResultType const & result);
		void Use_Source(std::string const & path);
		void Use_Pack_Or_Source(std::string const & path);
		void Remove_Pack(ModChoiceType const & mod);
		bool Is_Pack_Listed(ModChoiceType const & mod) const;
		void Reload_List(void);
		void Poll_Downloads(void);
		bool Execute_Browse(UIIntent const & intent);
		void Get_Listed(void);
		void Stop_Waiting(void);
		void Show_Browse(void);
		void Show_Tree(void);
		std::string Row_Key(ModChoiceType const & mod) const;
		UIModRow Entry_Row(ModChoiceType const & mod, bool child) const;
		UIModRow Offer_Row(int index, bool child) const;
		std::string Display_Name(std::string const & folder) const;
		std::string Plan_Text(ModToggleType const & plan, bool turning_on) const;
		std::string Preferred_Id(void) const;
		ModListEntryType const * Selected_Entry(void) const;
		ModOfferType const * Selected_Offer(void) const;
		ModOfferType const * Offer_For(ModChoiceType const & mod) const;

		// The mods that can be installed. One that is not installed has a row with the id -1 - its index.
		std::vector<ModOfferType> Offers;

		// The chosen zip or folder that waits for the answer whether to replace the installed mod.
		ModSourceType Waiting;

		// Set while the install of a mission pack is open over the screen.
		bool Busy = false;

		// The Browse list as last read, and the finished download that waits for the player's answer.
		ModListViewType List;
		std::string SelectedEntry;
		std::string OfferPath;
		std::string OfferText;
		bool Downloading = false;
		unsigned Frames = 0;

		// What the last action came to, shown until the next one.
		std::string Message;

		UIModsServiceClass & Service;
};


std::unique_ptr<UIViewClass> UI_Mods_View(UIModsPresenterClass & presenter);

UIModsServiceClass & UI_Mods_Service(void);

void UI_Mods_Dialog(void);
// The presenter of the Mods page, with the mod list as it stands now.
std::unique_ptr<UIModsPresenterClass> UI_Mods_New_Presenter(void);
// Tells the player the new mod list takes effect at the next start, when the page closed with it saved.
void UI_Mods_Settled(UIModsPresenterClass & presenter);
