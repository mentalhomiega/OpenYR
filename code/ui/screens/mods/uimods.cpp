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
	AskedOriginally = Service.Ask_For_Mod();
	State.AskForMod = AskedOriginally;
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


// Asks for a zip or folder and installs what it holds, after a question when that mod is installed already.
void UIModsPresenterClass::Take_Source(bool folder)
{
	std::string const path = Service.Pick_Source(folder);
	if (path.empty()) {
		return;
	}

	ModOfferType const * const offer = Selected_Offer();
	std::string const preferred = (offer != nullptr) ? offer->Id : std::string();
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

	} else if (intent.Name == "ask") {
		State.AskForMod = !State.AskForMod;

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

	} else if (intent.Name == "replace") {
		if (!State.Installing && !waiting.Path.empty()) {
			ModOfferType const * const offer = Selected_Offer();
			Start(Service.Install_From(waiting.Path, (offer != nullptr) ? offer->Id : std::string()));
		}

	} else if (intent.Name == "ok") {
		bool const list_changed = Choice.Is_Changed();
		bool const ask_changed = State.AskForMod != AskedOriginally;

		if ((!list_changed || Service.Save(Choice.List())) && (!ask_changed || Service.Save_Ask_For_Mod(State.AskForMod))) {
			Saved = list_changed;
			Result = UI_RESULT_ACCEPTED;
		} else {
			Say("The list could not be saved to " + Service.File_Name() + ".", true);
		}

	} else if (intent.Name == "cancel") {
		Result = UI_RESULT_CANCELLED;
	}

	Show();
}


void UIModsPresenterClass::Refresh(void)
{
	if (!State.Installing) {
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

			UIModsState & state = Data.State;
			return(model.RegisterArray<std::vector<UIModRow>>()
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
				&& model.Bind("installpercent", &state.InstallPercent)
				&& model.Bind("askformod", &state.AskForMod));
		}

	private:
		UIModsPresenterClass & Data;
};

}


std::unique_ptr<UIViewClass> UI_Mods_View(UIModsPresenterClass & presenter)
{
	return(std::make_unique<UIModsViewClass>(presenter));
}
