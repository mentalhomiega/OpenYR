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
	State.Installing = Service.Install_State().Busy;
	if (!Choice.Mods().empty()) {
		State.Selected = Choice.Mods().front().Id;
	}
	Show();
}


static bool Same_Folder(std::string const & left, std::string const & right)
{
	return(left.size() == right.size() && std::equal(left.begin(), left.end(), right.begin(), [](unsigned char a, unsigned char b) { return(std::tolower(a) == std::tolower(b)); }));
}


// The folder's own name, its last part.
static std::string Own_Name(std::string const & folder)
{
	std::string::size_type const end = folder.find_last_not_of("\\/");
	if (end == std::string::npos) {
		return(std::string());
	}
	std::string::size_type const start = folder.find_last_of("\\/", end);
	return(folder.substr(start == std::string::npos ? 0 : start + 1, end - (start == std::string::npos ? 0 : start + 1) + 1));
}


ModOfferType const * UIModsPresenterClass::Offer_For(ModChoiceType const & mod) const
{
	std::string const name = Own_Name(mod.Folder);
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
		Use_Source(path);
	}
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
		Say(source.Name + " is installed already. Replace it with this copy?");
	} else {
		Start(Service.Install_From(path, preferred));
	}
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
		if (result.Result == ModInstallResultType::DONE && Same_Folder(Own_Name(mod.Folder), result.Folder)) {
			State.Selected = mod.Id;
		}
	}
	// The rows of mods that are not installed are gone or moved, so a selection of one may name nothing now.
	if (State.Selected < 0 && Selected_Offer() != nullptr && Selected_Offer()->Installed) {
		State.Selected = Choice.Mods().empty() ? 0 : Choice.Mods().front().Id;
	}

	if (result.Result == ModInstallResultType::CANCELLED) {
		Say("The install was cancelled. Nothing was changed.");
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
		if (Choice.Find(intent.Value) != nullptr || (index >= 0 && index < (int)Offers.size() && !Offers[index].Installed)) {
			State.Selected = intent.Value;
		}

	} else if (intent.Name == "toggle") {
		if (Choice.Find(intent.Value) != nullptr) {
			State.Selected = intent.Value;
			Choice.Toggle(intent.Value);
		}

	} else if (intent.Name == "move") {
		Choice.Move(State.Selected, intent.Value);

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

	} else if (intent.Name == "replace") {
		if (!State.Installing && !waiting.Path.empty()) {
			Start(Service.Install_From(waiting.Path, Preferred_Id()));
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


void UIModsPresenterClass::Reload_List(void)
{
	List = Service.List(State.Search);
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


void UIModsPresenterClass::Show(void)
{
	State.Rows.clear();
	for (ModChoiceType const & mod : Choice.Mods()) {
		UIModRow row;
		row.Id = mod.Id;
		row.Key = "mod-" + std::to_string(mod.Id);
		row.Name = mod.Name;
		row.On = ModChoiceClass::Is_On(mod);
		row.Locked = ModChoiceClass::Is_Locked(mod);

		int const place = Choice.Place(mod.Id);
		row.Place = (place > 0) ? std::to_string(place) : std::string();

		ModOfferType const * const offer = Offer_For(mod);
		if (row.Locked) {
			row.Note = "command line";
		}
		if (!mod.Found) {
			row.Note += row.Note.empty() ? "not found" : ", not found";
		} else if (offer != nullptr && offer->Update) {
			row.Note += row.Note.empty() ? "update available" : ", update available";
		}
		State.Rows.push_back(row);
	}
	for (int index = 0; index < (int)Offers.size(); index++) {
		ModOfferType const & offer = Offers[index];
		if (offer.Installed) {
			continue;
		}
		UIModRow row;
		row.Id = -1 - index;
		row.Key = "get-" + offer.Id;
		row.Name = offer.Name;
		row.Note = "not installed";
		row.Locked = true;
		row.Missing = true;
		State.Rows.push_back(row);
	}

	ModChoiceType const * selected = Choice.Find(State.Selected);
	ModOfferType const * const offer = Selected_Offer();
	if (selected == nullptr && offer == nullptr && !State.Rows.empty()) {
		State.Selected = State.Rows.front().Id;
		Show();
		return;
	}

	State.CanToggle = selected != nullptr && Choice.Can_Toggle(selected->Id);
	State.CanRaise = selected != nullptr && Choice.Can_Move(selected->Id, -1);
	State.CanLower = selected != nullptr && Choice.Can_Move(selected->Id, 1);
	State.ToggleCaption = (selected != nullptr && ModChoiceClass::Is_On(*selected)) ? "Turn Off" : "Turn On";
	State.CanGet = offer != nullptr && (!offer->Installed || offer->Update) && (offer->CanDownload || offer->HasPage);
	State.GetCaption = (offer != nullptr && offer->CanDownload) ? "Download" : "Open page...";

	State.Description.clear();
	State.Folder.clear();
	if (selected != nullptr) {
		State.Description = selected->Description.empty() ? "This mod has no description." : selected->Description;
		State.Folder = selected->Folder;
	} else if (offer != nullptr) {
		State.Description = offer->Description;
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
	} else if (selected != nullptr && !State.CanToggle) {
		State.Status = "Mods= cannot list a folder whose name holds a comma or semicolon or starts or ends with a space.";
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
		State.GetCaption = entry->CanDownload ? "Download" : "Get...";
		State.CanWebsite = entry->HasWebsite;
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

			Rml::StructHandle<UIModBrowseRow> browse = model.RegisterStruct<UIModBrowseRow>();
			if (!browse) {
				return(false);
			}
			browse.RegisterMember("id", &UIModBrowseRow::Id);
			browse.RegisterMember("key", &UIModBrowseRow::Key);
			browse.RegisterMember("name", &UIModBrowseRow::Name);
			browse.RegisterMember("version", &UIModBrowseRow::Version);
			browse.RegisterMember("status", &UIModBrowseRow::Status);

			UIModsState & state = Data.State;
			return(model.RegisterArray<std::vector<UIModBrowseRow>>()
				&& model.Bind("browsing", &state.Browsing)
				&& model.Bind("browserows", &state.BrowseRows)
				&& model.Bind("browseselected", &state.BrowseSelected)
				&& model.Bind("search", &state.Search)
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
