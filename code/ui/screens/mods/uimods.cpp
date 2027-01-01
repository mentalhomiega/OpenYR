/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/mods/uimods.h"

#include "ui/rml/rmlview.h"
#include "dbgprint.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>


static char const * const UI_MODS_HINT = "Each mod overrides the ones above it. Changes take effect after a restart.";
static char const * const UI_MODS_CONTENT_HINT = "The game files window is open.";
static char const * const UI_MODS_CONTENT_FAILED = "The game files window could not start: OpenYR.exe is missing from the game folder.";
static char const * const UI_MODS_PAGE_HINT = "The page is open in your browser. When the mod has downloaded, press Install from zip.";
static char const * const UI_MODS_PAGE_FAILED = "The page could not be opened in your browser.";
static char const * const UI_MODS_START_FAILED = "The install could not start.";
static char const * const UI_MODS_INSTALL_HINT = "You can leave this page; the install goes on.";
static char const * const UI_MODS_CHANGED_HINT = "Press OK to save the list. It takes effect when the game starts again.";


UIModsPresenterClass::UIModsPresenterClass(UIModsServiceClass & service, ModChoiceClass choice) :
	Choice(std::move(choice)),
	Service(service)
{
	Offers = Service.Offers();
	Choice.Apply_Kinds(Service.Kinds());
	State.TypeChoices = { {0, "All"}, {1, "Total conversions"}, {2, "Submods"}, {3, "Mission packs"}, {4, "Other"} };
	State.Installing = Service.Install_State().Busy;
	if (!Choice.Mods().empty()) {
		State.Selected = Choice.Mods().front().Id;
	}
	Show();

	// With a tree the page opens on its first row, Yuri's Revenge.
	if (State.Tree) {
		State.Selected = UI_MODS_YURI_ID;
		Show();
	}
}


static bool Same_Folder(std::string const & left, std::string const & right)
{
	return(left.size() == right.size() && std::equal(left.begin(), left.end(), right.begin(), [](unsigned char a, unsigned char b) { return(std::tolower(a) == std::tolower(b)); }));
}


ModOfferType const * UIModsPresenterClass::Offer_For(ModChoiceType const & mod) const
{
	std::string const name = Mod_Folder_Own_Name(mod.Folder);
	auto const found = std::find_if(Offers.begin(), Offers.end(), [&name](ModOfferType const & offer) { return(Same_Folder(offer.Folder, name)); });
	return((found != Offers.end()) ? &*found : nullptr);
}


// The offer of the selected row, whether the mod is installed or not.
ModOfferType const * UIModsPresenterClass::Selected_Offer(void) const
{
	int const index = -1 - State.Selected;
	if (index >= 0) {
		return((index < (int)Offers.size()) ? &Offers[index] : nullptr);
	}
	ModChoiceType const * const mod = Choice.Find(State.Selected);
	return((mod != nullptr) ? Offer_For(*mod) : nullptr);
}


void UIModsPresenterClass::Say(std::string const & message, bool problem)
{
	Message = message;
	State.Problem = problem;
}


void UIModsPresenterClass::Start(bool started)
{
	if (started) {
		State.Installing = true;
		State.InstallText = Service.Install_State().Stage;
		State.InstallPercent = 0;
	} else {
		Say(UI_MODS_START_FAILED, true);
	}
}


void UIModsPresenterClass::Get_Selected(void)
{
	ModOfferType const * const offer = Selected_Offer();
	if (offer == nullptr) {
		return;
	}
	if (offer->CanDownload) {
		Start(Service.Install_Download(offer->Id));
	} else if (offer->HasPage) {
		bool const opened = Service.Open_Page(offer->Id);
		Say(opened ? UI_MODS_PAGE_HINT : UI_MODS_PAGE_FAILED, !opened);
	}
}


// Asks for a zip or folder and installs it.
void UIModsPresenterClass::Take_Source(bool folder)
{
	std::string const path = Service.Pick_Source(folder);
	if (!path.empty()) {
		Use_Pack_Or_Source(path);
	}
}


// A mission pack has an install of its own, which needs no mod.ini; anything else is installed as a mod.
void UIModsPresenterClass::Use_Pack_Or_Source(std::string const & path)
{
	Busy = true;
	ModPackResultType const pack = State.Browsing ? ModPackResultType() : Service.Install_Pack(path);
	Busy = false;
	if (!pack.IsPack) {
		Use_Source(path);
		return;
	}
	if (pack.Installed) {
		Offers = Service.Offers();
		Choice.Add_Found(Service.Found());
		for (ModChoiceType const & mod : Choice.Mods()) {
			if (Same_Folder(Mod_Folder_Own_Name(mod.Folder), pack.Folder)) {
				State.Selected = mod.Id;
			}
		}
	}
	Say(pack.Text);
}


std::string UIModsPresenterClass::Preferred_Id(void) const
{
	if (State.Browsing) {
		return(SelectedEntry);
	}
	ModOfferType const * const offer = Selected_Offer();
	return((offer != nullptr) ? offer->Id : std::string());
}


// Installs what the zip or folder holds, after a question when that mod is installed already.
void UIModsPresenterClass::Use_Source(std::string const & path)
{
	std::string const preferred = Preferred_Id();
	ModSourceType const source = Service.Identify_Source(path, preferred);
	if (!source.Error.empty()) {
		Say(source.Error, true);
	} else if (source.Replaces) {
		Waiting = source;
		State.Asking = true;
		Say(source.Name + " is installed already. Add files puts a patch or music pack on it; Replace installs this copy instead.");
	} else {
		Start(Service.Install_From(path, preferred, false));
	}
}


// The button that turns other mods on and off removes a mission pack, which is always on with its game.
void UIModsPresenterClass::Remove_Pack(ModChoiceType const & mod)
{
	int const id = mod.Id;
	std::string text;
	Busy = true;
	bool const removed = mod.Found && !State.Installing && Service.Remove_Pack(mod.Folder, mod.Name, text);
	Busy = false;
	if (removed) {
		Choice.Forget(id);
		Offers = Service.Offers();
		State.Selected = State.Tree ? UI_MODS_YURI_ID : 0;
	}
	Say(text, !removed && !text.empty());
}


void UIModsPresenterClass::Finish_Install(ModInstallResultType const & result)
{
	State.Installing = false;
	Offers = Service.Offers();
	Choice.Add_Found(Service.Found());
	Stop_Waiting();
	if (State.Browsing) {
		Reload_List();
	}

	for (ModChoiceType const & mod : Choice.Mods()) {
		if (result.Result == ModInstallResultType::DONE && Same_Folder(Mod_Folder_Own_Name(mod.Folder), result.Folder)) {
			State.Selected = mod.Id;
		}
	}
	// The rows of mods that are not installed are gone or moved, so a selection of one may name nothing now.
	if (State.Selected < 0 && Selected_Offer() != nullptr && Selected_Offer()->Installed) {
		State.Selected = Choice.Mods().empty() ? 0 : Choice.Mods().front().Id;
	}

	if (result.Result == ModInstallResultType::CANCELLED) {
		Say("The install was canceled. Nothing was changed.");
	} else if (result.Result == ModInstallResultType::FAILED) {
		Say(result.Name + " was not installed. " + result.Error, true);
	} else if (!result.MissingNeeds.empty()) {
		Say(result.Name + " is installed, but it needs " + result.MissingNeeds + ", which is not.", true);
	} else {
		ModChoiceType const * const mod = Choice.Find(State.Selected);
		bool const on = mod != nullptr && ModChoiceClass::Is_On(*mod);
		Say(result.Name + (on ? " is installed." : " is installed. Turn it on and press OK to play it."));
	}
}


/// <summary>
/// Carries out a request from the screen. Turning mods on and off, moving them and the launcher
/// check box change only the choice; OK writes what differs from what the screen opened with,
/// and stays open with the reason shown when it cannot be written. An install changes the Mods
/// folder at once, whatever closes the screen.
/// </summary>
void UIModsPresenterClass::Execute(UIIntent const & intent)
{
	ModSourceType const waiting = std::exchange(Waiting, ModSourceType());
	State.Asking = false;
	Say(std::string());

	if (intent.Name == "select") {
		int const index = -1 - intent.Value;
		if (Choice.Find(intent.Value) != nullptr || (index >= 0 && index < (int)Offers.size() && !Offers[index].Installed) || (State.Tree && intent.Value == UI_MODS_YURI_ID)) {
			State.Selected = intent.Value;
		}

	} else if (intent.Name == "toggle") {
		if (State.Tree && intent.Value == UI_MODS_YURI_ID) {
			State.Selected = intent.Value;
			Choice.Choose_Yuri();
		} else if (ModChoiceType const * const mod = Choice.Find(intent.Value)) {
			State.Selected = intent.Value;
			// A mission pack has no place in the list to turn on or off.
			if (Choice.Role(*mod) != ModKindType::MISSIONS) {
				Choice.Toggle(intent.Value);
			}
		}
		DebugString("MODS list %s\n", Choice.List().c_str());

	} else if (intent.Name == "act") {
		// The button under the list: Remove for a mission pack, and otherwise what the box of the row does.
		ModChoiceType const * const mod = Choice.Find(intent.Value);
		if (mod != nullptr && Choice.Role(*mod) == ModKindType::MISSIONS) {
			State.Selected = intent.Value;
			Remove_Pack(*mod);
			DebugString("MODS list %s\n", Choice.List().c_str());
		} else {
			Execute({"toggle", intent.Value});
		}

	} else if (intent.Name == "main") {
		// The round button of a main game: choosing the one that is chosen already changes nothing.
		ModChoiceType const * const mod = Choice.Find(intent.Value);
		if (State.Tree && intent.Value == UI_MODS_YURI_ID) {
			State.Selected = intent.Value;
			Choice.Choose_Yuri();
		} else if (mod != nullptr) {
			State.Selected = intent.Value;
			if (!ModChoiceClass::Is_On(*mod)) {
				Choice.Toggle(intent.Value);
			}
		}
		DebugString("MODS list %s\n", Choice.List().c_str());

	} else if (intent.Name == "move") {
		Choice.Move(State.Selected, intent.Value);
		DebugString("MODS list %s\n", Choice.List().c_str());

	} else if (intent.Name == "content") {
		bool const opened = Service.Open_Content();
		Say(opened ? UI_MODS_CONTENT_HINT : UI_MODS_CONTENT_FAILED, !opened);

	} else if (intent.Name == "stop") {
		Service.Cancel_Install();

	} else if (intent.Name == "get") {
		if (!State.Installing) {
			Get_Selected();
		}

	} else if (intent.Name == "fromzip" || intent.Name == "fromfolder") {
		if (!State.Installing) {
			Take_Source(intent.Name == "fromfolder");
		}

	} else if (Execute_Browse(intent)) {

	} else if (intent.Name == "replace" || intent.Name == "addfiles") {
		if (!State.Installing && !waiting.Path.empty()) {
			Start(Service.Install_From(waiting.Path, Preferred_Id(), intent.Name == "addfiles"));
		}

	} else if (intent.Name == "ok") {
		bool const list_changed = Choice.Is_Changed();

		if (!list_changed || Service.Save(Choice.List())) {
			Saved = list_changed;
			Stop_Waiting();
			Result = UI_RESULT_ACCEPTED;
		} else {
			Say("The list could not be saved to " + Service.File_Name() + ".", true);
		}

	} else if (intent.Name == "cancel") {
		Stop_Waiting();
		Result = UI_RESULT_CANCELLED;
	}

	Show();
}


// Whether a kind of mod is shown for the Type selector: 0 all, 1 total conversions, 2 submods, 3 mission packs, 4 the rest.
static bool Shown_For_Type(int filter, ModKindType kind)
{
	switch (filter) {
		case 1:
			return(kind == ModKindType::TOTAL);
		case 2:
			return(kind == ModKindType::SUBMOD);
		case 3:
			return(kind == ModKindType::MISSIONS);
		case 4:
			return(kind == ModKindType::ORDINARY);
		default:
			return(true);
	}
}


void UIModsPresenterClass::Reload_List(void)
{
	List = Service.List(State.Search);
	List.Entries.erase(std::remove_if(List.Entries.begin(), List.Entries.end(), [this](ModListEntryType const & entry) { return(!Shown_For_Type(State.TypeFilter, entry.Kind)); }), List.Entries.end());
}


void UIModsPresenterClass::Stop_Waiting(void)
{
	if (State.Waiting || State.Offering) {
		Service.Downloads_End();
	}
	State.Waiting = false;
	State.Offering = false;
	Downloading = false;
}


ModListEntryType const * UIModsPresenterClass::Selected_Entry(void) const
{
	for (ModListEntryType const & entry : List.Entries) {
		if (entry.Id == SelectedEntry) {
			return(&entry);
		}
	}
	return(nullptr);
}


// Opens the selected entry's page and starts watching Downloads, or installs its direct download.
void UIModsPresenterClass::Get_Listed(void)
{
	ModListEntryType const * const entry = Selected_Entry();
	if (entry == nullptr || (entry->Installed && !entry->Update)) {
		return;
	}
	if (entry->CanDownload) {
		Start(Service.Install_Listed(entry->Id));
	} else if (entry->HasPage && Service.List_Open(entry->Id, false)) {
		Service.Downloads_Begin();
		State.Waiting = true;
		State.Offering = false;
	} else {
		Say(UI_MODS_PAGE_FAILED, true);
	}
}


// The Browse view's requests. False when the request is not one of them.
bool UIModsPresenterClass::Execute_Browse(UIIntent const & intent)
{
	if (intent.Name == "browse") {
		State.Browsing = true;
		State.Search.clear();
		SelectedEntry.clear();
		Service.List_Begin();
		Reload_List();
	} else if (intent.Name == "back") {
		Stop_Waiting();
		State.Browsing = false;
	} else if (intent.Name == "bselect") {
		if (intent.Value >= 0 && intent.Value < (int)List.Entries.size()) {
			SelectedEntry = List.Entries[intent.Value].Id;
		}
	} else if (intent.Name == "search") {
		State.Search = intent.Text.substr(0, 60);
		Reload_List();
	} else if (intent.Name == "type") {
		State.TypeFilter = std::clamp(intent.Value, 0, (int)State.TypeChoices.size() - 1);
		Reload_List();
	} else if (intent.Name == "bget") {
		if (!State.Installing) {
			Get_Listed();
		}
	} else if (intent.Name == "bsite") {
		ModListEntryType const * const entry = Selected_Entry();
		if (entry != nullptr && !Service.List_Open(entry->Id, true)) {
			Say(UI_MODS_PAGE_FAILED, true);
		}
	} else if (intent.Name == "bwait") {
		Stop_Waiting();
		Say("Stopped waiting for the download.");
	} else if (intent.Name == "offeryes") {
		if (State.Offering && !State.Installing) {
			std::string const path = OfferPath;
			Stop_Waiting();
			Use_Source(path);
		}
	} else if (intent.Name == "offerno") {
		if (State.Offering) {
			Service.Downloads_Dismiss(OfferPath);
			State.Offering = false;
		}
	} else {
		return(false);
	}
	return(true);
}


// Looks for the file the player downloaded, and asks before installing it. A .7z, .rar or installer is never opened.
void UIModsPresenterClass::Poll_Downloads(void)
{
	ModDownloadType const found = Service.Downloads_Poll();
	Downloading = found.Active;
	if (found.Kind == ModDownloadType::NONE) {
		return;
	}
	if (found.Kind == ModDownloadType::ZIP) {
		OfferPath = found.Path;
		OfferText = "Found " + found.Name + " (" + found.Size + ") in your Downloads folder. Install it?";
		State.Offering = true;
		return;
	}
	Service.Downloads_Dismiss(found.Path);
	if (found.Kind == ModDownloadType::PACKED) {
		Say(found.Name + " is a packed file the game cannot open. Unpack it yourself, then press Install from folder.", true);
	} else {
		Say(found.Name + " is an installer. The game never runs installers. Unpack the mod yourself, then press Install from folder.", true);
	}
}


void UIModsPresenterClass::Refresh(void)
{
	bool changed = false;
	if (!Busy && !State.Installing && !State.Asking) {
		std::string const dropped = Service.Dropped_File();
		if (!dropped.empty()) {
			Use_Pack_Or_Source(dropped);
			Show();
			return;
		}
	}
	if (State.Browsing) {
		// The list is read again now and then while the online copy loads.
		if (List.Loading && (++Frames % 15) == 0) {
			Reload_List();
			changed = true;
		}
		if (State.Waiting && !State.Offering && !State.Installing && !State.Asking) {
			bool const was_downloading = Downloading;
			std::string const was_message = Message;
			Poll_Downloads();
			changed = changed || was_downloading != Downloading || State.Offering || was_message != Message;
		}
	}
	if (!State.Installing) {
		if (changed) {
			Show();
		}
		return;
	}

	ModInstallResultType result;
	if (Service.Take_Install_Result(result)) {
		Finish_Install(result);
	} else {
		ModInstallStateType const install = Service.Install_State();
		State.Installing = install.Busy;
		State.InstallPercent = std::max(0, install.Percent);
		State.InstallText = (install.Percent >= 0) ? install.Stage + " (" + std::to_string(install.Percent) + "%)" : install.Stage + "...";
	}
	Show();
}


// "A", "A and B", "A, B and C".
static std::string Joined_Names(std::vector<std::string> const & names)
{
	std::string text;
	for (std::size_t index = 0; index < names.size(); index++) {
		text += (index == 0) ? "" : (index + 1 == names.size()) ? " and " : ", ";
		text += names[index];
	}
	return(text);
}


// The name a mod goes by on the page: the installed mod's name, else the name content.ini or the list gives it, else the folder.
std::string UIModsPresenterClass::Display_Name(std::string const & folder) const
{
	for (ModChoiceType const & mod : Choice.Mods()) {
		if (Same_Folder(Mod_Folder_Own_Name(mod.Folder), folder)) {
			return(mod.Name);
		}
	}
	for (ModOfferType const & offer : Offers) {
		if (Same_Folder(offer.Folder, folder)) {
			return(offer.Name);
		}
	}
	return(folder);
}


// What turning the selected mod on or off takes with it, in words.
std::string UIModsPresenterClass::Plan_Text(ModToggleType const & plan, bool turning_on) const
{
	std::vector<std::string> off;
	for (int id : plan.Off) {
		off.push_back(Choice.Find(id)->Name);
	}
	std::vector<std::string> on;
	for (int id : plan.On) {
		on.push_back(Choice.Find(id)->Name);
	}

	std::string text;
	if (!on.empty()) {
		text = "Turning this on also turns on " + Joined_Names(on) + ".";
	}
	if (!off.empty()) {
		text += std::string(text.empty() ? "" : " ") + (turning_on ? "Choosing this turns off " : "Turning this off also turns off ") + Joined_Names(off) + ".";
	}
	return(text);
}


// The element id of a mod's row, from its folder's own name so that it stays the same whatever the order: "mod-HighTech". A
// name with other characters than letters, digits, - and _, or one an earlier row has, gets its number.
std::string UIModsPresenterClass::Row_Key(ModChoiceType const & mod) const
{
	std::string const name = Mod_Folder_Own_Name(mod.Folder);
	std::string const key = "mod-" + name;
	bool const plain = !name.empty() && std::all_of(name.begin(), name.end(), [](char ch) { return(std::isalnum((unsigned char)ch) || ch == '-' || ch == '_'); });
	bool const used = std::any_of(State.Rows.begin(), State.Rows.end(), [&key](UIModRow const & row) { return(row.Key == key); });
	return((plain && !used) ? key : "mod-" + std::to_string(mod.Id));
}


UIModRow UIModsPresenterClass::Entry_Row(ModChoiceType const & mod, bool child) const
{
	UIModRow row;
	row.Id = mod.Id;
	row.Key = Row_Key(mod);
	row.Name = mod.Name;
	row.On = ModChoiceClass::Is_On(mod);
	row.Locked = ModChoiceClass::Is_Locked(mod);
	row.Child = child;

	ModKindType const role = Choice.Role(mod);
	row.Round = role == ModKindType::TOTAL;
	row.Kind = Mod_Kind_Label(role);
	row.Pack = role == ModKindType::MISSIONS;

	int const place = Choice.Place(mod.Id);
	row.Place = (place > 0 && !row.Pack) ? std::to_string(place) : std::string();

	auto const note = [&row](std::string const & text) {
		if (!text.empty()) {
			row.Note += row.Note.empty() ? text : ", " + text;
		}
	};
	ModOfferType const * const offer = Offer_For(mod);
	if (row.Locked) {
		note("Command line");
	}
	if (!mod.Found) {
		note("Not found");
	} else if (offer != nullptr && offer->Update) {
		note("Update available");
	}
	if (!row.Pack) {
		note(Choice.Rule_Note(mod.Id));
	} else if (mod.Found && Is_Pack_Listed(mod)) {
		note("In mission list");
	}
	return(row);
}


// Whether the mission list has the pack's missions with the main game chosen here.
bool UIModsPresenterClass::Is_Pack_Listed(ModChoiceType const & mod) const
{
	ModChoiceType const * const main = Choice.Main_Game();
	return(Same_Folder(ModChoiceClass::Parent_Name(mod), main != nullptr ? Mod_Folder_Own_Name(main->Folder) : std::string()));
}


UIModRow UIModsPresenterClass::Offer_Row(int index, bool child) const
{
	ModOfferType const & offer = Offers[index];
	UIModRow row;
	row.Id = -1 - index;
	row.Key = "get-" + offer.Id;
	row.Name = offer.Name;
	row.Note = "Not installed";
	row.Locked = true;
	row.Missing = true;
	row.Child = child;
	row.Round = offer.Kind == ModKindType::TOTAL;
	row.Kind = Mod_Kind_Label((offer.Kind == ModKindType::SUBMOD && offer.For.empty()) ? ModKindType::ORDINARY : offer.Kind);
	return(row);
}


/// <summary>
/// Lays the mods out as a tree: Yuri's Revenge with the mission packs for it, each total conversion with its mission packs
/// and submods, then "Other mods" with the ordinary mods and any add-on whose game is not known. A mod that can be
/// installed but is not keeps its place.
/// </summary>
void UIModsPresenterClass::Show_Tree(void)
{
	auto const offer_kind = [](ModOfferType const & offer) {
		return((offer.Kind == ModKindType::SUBMOD && offer.For.empty()) ? ModKindType::ORDINARY : offer.Kind);
	};

	std::vector<int> placed;
	std::vector<int> placed_offers;
	auto const is_placed = [](std::vector<int> const & ids, int id) { return(std::find(ids.begin(), ids.end(), id) != ids.end()); };

	// The mission packs and then the submods of the game with this folder name; empty names Yuri's Revenge.
	auto const add_children = [&](std::string const & folder) {
		for (ModKindType const kind : {ModKindType::MISSIONS, ModKindType::SUBMOD}) {
			for (ModChoiceType const & mod : Choice.Mods()) {
				if (Choice.Role(mod) == kind && Same_Folder(ModChoiceClass::Parent_Name(mod), folder)) {
					State.Rows.push_back(Entry_Row(mod, true));
					placed.push_back(mod.Id);
				}
			}
			for (int index = 0; index < (int)Offers.size(); index++) {
				ModOfferType const & offer = Offers[index];
				if (!offer.Installed && offer_kind(offer) == kind && Same_Folder(Mod_Folder_Own_Name(offer.For), folder)) {
					State.Rows.push_back(Offer_Row(index, true));
					placed_offers.push_back(index);
				}
			}
		}
	};

	UIModRow yuri;
	yuri.Id = UI_MODS_YURI_ID;
	yuri.Key = "mod-yuri";
	yuri.Name = "Yuri's Revenge";
	yuri.Round = true;
	yuri.On = Choice.Main_Game() == nullptr;
	State.Rows.push_back(yuri);
	add_children(std::string());

	for (ModChoiceType const & mod : Choice.Mods()) {
		if (Choice.Role(mod) == ModKindType::TOTAL) {
			State.Rows.push_back(Entry_Row(mod, false));
			placed.push_back(mod.Id);
			add_children(Mod_Folder_Own_Name(mod.Folder));
		}
	}
	for (int index = 0; index < (int)Offers.size(); index++) {
		ModOfferType const & offer = Offers[index];
		if (!offer.Installed && offer_kind(offer) == ModKindType::TOTAL) {
			State.Rows.push_back(Offer_Row(index, false));
			placed_offers.push_back(index);
			add_children(offer.Folder);
		}
	}

	std::vector<UIModRow> other;
	for (ModChoiceType const & mod : Choice.Mods()) {
		if (!is_placed(placed, mod.Id)) {
			UIModRow row = Entry_Row(mod, false);
			std::string const needs = Choice.Needs_Folder(mod);
			if (!needs.empty() && row.Note.empty()) {
				row.Note = "Needs " + Display_Name(needs);
			}
			other.push_back(row);
		}
	}
	for (int index = 0; index < (int)Offers.size(); index++) {
		if (!Offers[index].Installed && !is_placed(placed_offers, index)) {
			other.push_back(Offer_Row(index, false));
		}
	}
	if (!other.empty()) {
		UIModRow header;
		header.Id = UI_MODS_HEADER_ID;
		header.Key = "mod-others";
		header.Name = "Other mods";
		header.Header = true;
		header.Locked = true;
		State.Rows.push_back(header);
		State.Rows.insert(State.Rows.end(), other.begin(), other.end());
	}
}


void UIModsPresenterClass::Show(void)
{
	State.Rows.clear();
	State.Tree = std::any_of(Choice.Mods().begin(), Choice.Mods().end(), [this](ModChoiceType const & mod) { return(Choice.Role(mod) != ModKindType::ORDINARY); })
		|| std::any_of(Offers.begin(), Offers.end(), [](ModOfferType const & offer) { return(!offer.Installed && offer.Kind != ModKindType::ORDINARY); });

	if (State.Tree) {
		Show_Tree();
	} else {
		for (ModChoiceType const & mod : Choice.Mods()) {
			State.Rows.push_back(Entry_Row(mod, false));
		}
		for (int index = 0; index < (int)Offers.size(); index++) {
			if (!Offers[index].Installed) {
				State.Rows.push_back(Offer_Row(index, false));
			}
		}
	}

	ModChoiceType const * selected = Choice.Find(State.Selected);
	ModOfferType const * const offer = Selected_Offer();
	bool const yuri = State.Tree && State.Selected == UI_MODS_YURI_ID;
	if (selected == nullptr && offer == nullptr && !yuri && !State.Rows.empty()) {
		State.Selected = State.Rows.front().Id;
		Show();
		return;
	}

	ModToggleType const plan = (selected != nullptr) ? Choice.Plan_Toggle(selected->Id) : (yuri ? Choice.Plan_Yuri() : ModToggleType());
	bool const on = selected != nullptr && ModChoiceClass::Is_On(*selected);
	bool const pack = selected != nullptr && Choice.Role(*selected) == ModKindType::MISSIONS;
	State.CanToggle = pack ? (selected->Found && !State.Installing) : plan.Allowed;
	State.CanRaise = selected != nullptr && !pack && Choice.Can_Move(selected->Id, -1);
	State.CanLower = selected != nullptr && !pack && Choice.Can_Move(selected->Id, 1);
	State.ToggleCaption = yuri ? "Choose" : pack ? "Remove" : on ? "Turn Off" : "Turn On";
	State.CanGet = offer != nullptr && (!offer->Installed || offer->Update) && (offer->CanDownload || offer->HasPage);
	State.GetCaption = (offer != nullptr && offer->CanDownload) ? "Download" : "Open page...";

	// What the selected mod is, in words.
	State.KindLine.clear();
	if (selected != nullptr) {
		ModKindType const role = Choice.Role(*selected);
		std::string const game = ModChoiceClass::Parent_Name(*selected).empty() ? std::string("Yuri's Revenge") : Display_Name(Mod_Folder_Own_Name(selected->For));
		State.KindLine = (role == ModKindType::SUBMOD) ? "Submod of " + game : (role == ModKindType::MISSIONS) ? "Mission pack for " + game : Mod_Kind_Label(role);
	} else if (offer != nullptr && offer->Kind != ModKindType::ORDINARY) {
		std::string const game = offer->For.empty() ? std::string("Yuri's Revenge") : Display_Name(Mod_Folder_Own_Name(offer->For));
		State.KindLine = (offer->Kind == ModKindType::SUBMOD && !offer->For.empty()) ? "Submod of " + game : (offer->Kind == ModKindType::MISSIONS) ? "Mission pack for " + game : Mod_Kind_Label(offer->Kind);
	} else if (yuri) {
		State.KindLine = "Main game";
	}

	State.Description.clear();
	State.Folder.clear();
	if (selected != nullptr) {
		State.Description = selected->Description.empty() ? "This mod has no description." : selected->Description;
		State.Folder = selected->Folder;
	} else if (offer != nullptr) {
		State.Description = offer->Description;
	} else if (yuri) {
		State.Description = "The game as it comes, with no total conversion. Choosing it turns the total conversion off.";
	}

	if (!Message.empty()) {
		State.Status = Message;
	} else if (State.Installing) {
		State.Status = UI_MODS_INSTALL_HINT;
	} else if (selected == nullptr && offer != nullptr) {
		State.Status = offer->Note;
	} else if (selected != nullptr && ModChoiceClass::Is_Locked(*selected)) {
		State.Status = "Named on the command line, so it stays on until the game starts without it.";
	} else if (selected != nullptr && !selected->Found) {
		State.Status = "The folder does not exist, so the game skips this mod.";
	} else if (pack && Is_Pack_Listed(*selected)) {
		State.Status = "Always on with its game. The missions are in the mission list, under Custom.";
	} else if (pack) {
		std::string const game = ModChoiceClass::Parent_Name(*selected);
		State.Status = "The missions are in the mission list while " + (game.empty() ? std::string("Yuri's Revenge") : Display_Name(game)) + " is the main game.";
	} else if (!plan.Needs.empty()) {
		State.Status = "Needs " + Display_Name(plan.Needs) + ", which is not installed. Get it first.";
	} else if (plan.Locked != 0) {
		State.Status = Choice.Find(plan.Locked)->Name + " is named on the command line, so it stays on and this cannot be changed.";
	} else if (selected != nullptr && !State.CanToggle) {
		State.Status = "Mods= cannot list a folder whose name holds a comma or semicolon or starts or ends with a space.";
	} else if (plan.Allowed && (!plan.On.empty() || !plan.Off.empty())) {
		State.Status = Plan_Text(plan, yuri || !on);
	} else {
		State.Status = Choice.Is_Changed() ? UI_MODS_CHANGED_HINT : UI_MODS_HINT;
	}

	if (State.Browsing) {
		Show_Browse();
	}
}


// The Browse view's rows, the selected entry's details and the line under them.
void UIModsPresenterClass::Show_Browse(void)
{
	State.BrowseRows.clear();
	int selected = -1;
	for (int index = 0; index < (int)List.Entries.size(); index++) {
		ModListEntryType const & entry = List.Entries[index];
		UIModBrowseRow row;
		row.Id = index;
		row.Key = "browse-" + entry.Id;
		row.Name = entry.Name;
		row.Version = entry.Version.empty() ? std::string() : "v" + entry.Version;
		row.Status = entry.Update ? "Update available" : entry.Installed ? "Installed" : std::string();
		row.Kind = Mod_Kind_Label(entry.Kind);
		State.BrowseRows.push_back(row);
		if (entry.Id == SelectedEntry) {
			selected = index;
		}
	}
	if (selected < 0 && !List.Entries.empty()) {
		selected = 0;
		SelectedEntry = List.Entries.front().Id;
	}
	State.BrowseSelected = selected;

	ModListEntryType const * const entry = Selected_Entry();
	State.Folder.clear();
	State.BrowseFacts.clear();
	State.BrowseTested.clear();
	State.BrowseLinks.clear();
	State.KindLine.clear();
	State.CanGet = false;
	State.CanWebsite = false;
	if (entry != nullptr) {
		State.Description = entry->Description.empty() ? "This mod has no description." : entry->Description;
		State.BrowseFacts = (entry->Author.empty() ? "Author not listed" : "By " + entry->Author) + "  |  "
			+ (entry->Version.empty() ? "Version not listed" : "Version " + entry->Version) + "  |  "
			+ (entry->Size.empty() ? "Size not listed" : entry->Size);
		State.BrowseTested = entry->Tested ? "Tested with OpenYR" : "Not tested yet";
		State.BrowseLinks = entry->Links.empty() ? "No links listed" : "Links: " + entry->Links;
		State.CanGet = (!entry->Installed || entry->Update) && (entry->CanDownload || entry->HasPage);
		State.GetCaption = entry->CanDownload ? "Download" : "Open page...";
		State.CanWebsite = entry->HasWebsite;
		if (entry->Kind == ModKindType::SUBMOD) {
			State.KindLine = entry->ForName.empty() ? std::string("Submod") : "Submod of " + entry->ForName;
		} else if (entry->Kind == ModKindType::MISSIONS) {
			State.KindLine = "Mission pack for " + (entry->ForName.empty() ? std::string("Yuri's Revenge") : entry->ForName);
		} else {
			State.KindLine = Mod_Kind_Label(entry->Kind);
		}
	} else {
		State.Description = List.Loading ? std::string() : (List.Total > 0 ? "No mod matches the search." : "The list has no mods.");
	}

	if (!Message.empty()) {
		State.Status = Message;
	} else if (State.Installing) {
		State.Status = UI_MODS_INSTALL_HINT;
	} else if (State.Offering) {
		State.Status = OfferText;
	} else if (State.Waiting) {
		State.Status = Downloading ? "Waiting for the download. It is still in progress in your browser."
			: "Waiting for the download. Save the file in your browser; the game looks in your Downloads folder.";
	} else if (entry != nullptr && !entry->ForName.empty() && !entry->ForInstalled && !entry->Installed
		&& (entry->Kind == ModKindType::SUBMOD || entry->Kind == ModKindType::MISSIONS)) {
		State.Status = entry->ForName + " is not installed. Get it first; this " + (entry->Kind == ModKindType::SUBMOD ? "submod" : "mission pack") + " goes on it. You can still download this one.";
	} else if (List.Loading) {
		State.Status = "Loading the mod list...";
	} else if (List.Source.empty()) {
		State.Status = "No mod list is available." + (List.Problem.empty() ? std::string() : " " + List.Problem);
	} else {
		State.Status = "Showing the " + List.Source + "." + (List.Problem.empty() ? std::string() : " " + List.Problem);
	}
}


namespace
{

class UIModsViewClass : public UIRmlViewClass
{
	public:
		explicit UIModsViewClass(UIModsPresenterClass & presenter) :
			UIRmlViewClass(presenter, "mods.rml", "mods"),
			Data(presenter)
		{
		}

		virtual void Sync(void) override
		{
			Model.DirtyAllVariables();
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIModRow> row = model.RegisterStruct<UIModRow>();
			if (!row) {
				return(false);
			}
			row.RegisterMember("id", &UIModRow::Id);
			row.RegisterMember("key", &UIModRow::Key);
			row.RegisterMember("place", &UIModRow::Place);
			row.RegisterMember("name", &UIModRow::Name);
			row.RegisterMember("note", &UIModRow::Note);
			row.RegisterMember("on", &UIModRow::On);
			row.RegisterMember("locked", &UIModRow::Locked);
			row.RegisterMember("missing", &UIModRow::Missing);
			row.RegisterMember("round", &UIModRow::Round);
			row.RegisterMember("child", &UIModRow::Child);
			row.RegisterMember("header", &UIModRow::Header);
			row.RegisterMember("kind", &UIModRow::Kind);
			row.RegisterMember("pack", &UIModRow::Pack);

			Rml::StructHandle<UIModBrowseRow> browse = model.RegisterStruct<UIModBrowseRow>();
			if (!browse) {
				return(false);
			}
			browse.RegisterMember("id", &UIModBrowseRow::Id);
			browse.RegisterMember("key", &UIModBrowseRow::Key);
			browse.RegisterMember("name", &UIModBrowseRow::Name);
			browse.RegisterMember("version", &UIModBrowseRow::Version);
			browse.RegisterMember("status", &UIModBrowseRow::Status);
			browse.RegisterMember("kind", &UIModBrowseRow::Kind);

			Rml::StructHandle<UIChoice> choice = model.RegisterStruct<UIChoice>();
			if (!choice) {
				return(false);
			}
			choice.RegisterMember("label", &UIChoice::Label);
			choice.RegisterMember("value", &UIChoice::Value);

			UIModsState & state = Data.State;
			return(model.RegisterArray<std::vector<UIModBrowseRow>>()
				&& model.Bind("browsing", &state.Browsing)
				&& model.Bind("browserows", &state.BrowseRows)
				&& model.Bind("browseselected", &state.BrowseSelected)
				&& model.Bind("search", &state.Search)
				&& model.RegisterArray<std::vector<UIChoice>>()
				&& model.Bind("typechoices", &state.TypeChoices)
				&& model.Bind("typefilter", &state.TypeFilter)
				&& model.Bind("kindline", &state.KindLine)
				&& model.Bind("browsefacts", &state.BrowseFacts)
				&& model.Bind("browsetested", &state.BrowseTested)
				&& model.Bind("browselinks", &state.BrowseLinks)
				&& model.Bind("canwebsite", &state.CanWebsite)
				&& model.Bind("waiting", &state.Waiting)
				&& model.Bind("offering", &state.Offering)
				&& model.RegisterArray<std::vector<UIModRow>>()
				&& model.Bind("rows", &state.Rows)
				&& model.Bind("selected", &state.Selected)
				&& model.Bind("description", &state.Description)
				&& model.Bind("folder", &state.Folder)
				&& model.Bind("status", &state.Status)
				&& model.Bind("problem", &state.Problem)
				&& model.Bind("togglecaption", &state.ToggleCaption)
				&& model.Bind("cantoggle", &state.CanToggle)
				&& model.Bind("canraise", &state.CanRaise)
				&& model.Bind("canlower", &state.CanLower)
				&& model.Bind("canget", &state.CanGet)
				&& model.Bind("getcaption", &state.GetCaption)
				&& model.Bind("asking", &state.Asking)
				&& model.Bind("installing", &state.Installing)
				&& model.Bind("installtext", &state.InstallText)
				&& model.Bind("installpercent", &state.InstallPercent));
		}

	private:
		UIModsPresenterClass & Data;
};

}


std::unique_ptr<UIViewClass> UI_Mods_View(UIModsPresenterClass & presenter)
{
	return(std::make_unique<UIModsViewClass>(presenter));
}
