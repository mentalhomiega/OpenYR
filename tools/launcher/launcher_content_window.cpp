/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "launcher_content_window.h"

#include "launcher_report.h"

#include "launcher_core.h"
#include "launcher_system.h"
#include "resource.h"

#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <filesystem>
#include <map>

namespace launcher {
namespace {

using namespace content;

wchar_t const * const WindowClass = L"OpenYRContentWindow";
wchar_t const * const PaneClass = L"OpenYRContentPane";

enum ControlIdType {
	IdPlay = 1,
	IdOpenMods,
	IdStatus,
	IdFirstDynamic = 1000,
};

enum class ActionType { None, Detect, Browse, CopyPackage, CopySource, ModInstall, ModInstallFile, ModPlay, Cancel };

struct ActionEntryType
{
	ActionType Kind = ActionType::None;
	std::size_t Index = 0;
};

enum class IconType { Installed, Missing, Update, NotInstalled };

struct WindowStateType
{
	ContentWindowRequestType * Request = nullptr;
	ContentWindowResultType Result;

	HWND Window = nullptr;
	HWND Pane = nullptr;
	HWND Play = nullptr;
	HWND OpenMods = nullptr;
	HWND Status = nullptr;

	HFONT Font = nullptr;
	HFONT Bold = nullptr;
	HFONT Heading = nullptr;
	int Dpi = 96;

	std::vector<HWND> Controls;
	std::map<int, ActionEntryType> Actions;
	std::map<int, IconType> Icons;
	int NextId = IdFirstDynamic;
	int ContentHeight = 0;

	std::vector<PackageStatusType> Packages;
	std::vector<ModStatusType> Mods;
	std::vector<FoundSourceType> Sources;
	std::vector<std::wstring> Browsed;

	// The control that shows the running job's progress and the button that cancels it.
	HWND JobText = nullptr;
	HWND JobButton = nullptr;
	bool Busy = false;
	bool CancelJob = false;
	bool CloseAfterJob = false;
	bool Done = false;
};


int Scale(WindowStateType const & state, int value)
{
	return MulDiv(value, state.Dpi, 96);
}


void Log(WindowStateType const & state, std::wstring const & line)
{
	if (state.Request->Log) {
		state.Request->Log(line);
	}
}


void Pump(void)
{
	MSG message{};
	while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}
}


HWND Add_Control(WindowStateType & state, HWND parent, wchar_t const * type, wchar_t const * text, DWORD style, int x, int y, int width, int height, int id, HFONT font)
{
	HWND const control = CreateWindowExW(0, type, text, WS_CHILD | WS_VISIBLE | style,
		Scale(state, x), Scale(state, y), Scale(state, width), Scale(state, height),
		parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
	if (control != nullptr) {
		SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
	}
	return control;
}


// A control in the scrolling pane, at the pane's own coordinates.
HWND Add_Row_Control(WindowStateType & state, wchar_t const * type, wchar_t const * text, DWORD style, int x, int y, int width, int height, HFONT font, int * id_out = nullptr)
{
	int const id = state.NextId++;
	HWND const control = Add_Control(state, state.Pane, type, text, style, x, y, width, height, id, font);
	state.Controls.push_back(control);
	if (id_out != nullptr) {
		*id_out = id;
	}
	return control;
}


HWND Text(WindowStateType & state, std::wstring const & text, int x, int y, int width, int height, HFONT font, DWORD style = SS_LEFT | SS_NOPREFIX)
{
	return Add_Row_Control(state, L"STATIC", text.c_str(), style, x, y, width, height, font);
}


HWND Button(WindowStateType & state, std::wstring const & text, int x, int y, int width, ActionType kind, std::size_t index, bool enabled = true)
{
	int id = 0;
	HWND const button = Add_Row_Control(state, L"BUTTON", text.c_str(), WS_TABSTOP | BS_PUSHBUTTON, x, y, width, 26, state.Font, &id);
	state.Actions[id] = {kind, index};
	if (!enabled) {
		EnableWindow(button, FALSE);
	}
	return button;
}


void Icon(WindowStateType & state, IconType kind, int x, int y)
{
	int id = 0;
	Add_Row_Control(state, L"STATIC", L"", SS_OWNERDRAW, x, y, 24, 24, state.Font, &id);
	state.Icons[id] = kind;
}


IconType Icon_For(StateType state, bool is_mod)
{
	switch (state) {
		case StateType::Installed:
			return IconType::Installed;
		case StateType::UpdateAvailable:
			return IconType::Update;
		case StateType::Missing:
			break;
	}
	return is_mod ? IconType::NotInstalled : IconType::Missing;
}


std::wstring State_Label(StateType state, bool is_mod)
{
	return (is_mod && state == StateType::Missing) ? std::wstring(L"Not installed") : std::wstring(State_Text(state));
}


void Draw_Icon(DRAWITEMSTRUCT const & item, IconType kind)
{
	HDC const dc = item.hDC;
	RECT const box = item.rcItem;
	int const size = std::min(box.right - box.left, box.bottom - box.top);
	int const left = box.left + 2;
	int const top = box.top + 2;
	int const right = box.left + size - 2;
	int const bottom = box.top + size - 2;
	int const mid_x = (left + right) / 2;
	int const mid_y = (top + bottom) / 2;

	FillRect(dc, &box, GetSysColorBrush(COLOR_BTNFACE));
	COLORREF const ink = GetSysColor(COLOR_WINDOWTEXT);
	HPEN const pen = CreatePen(PS_SOLID, std::max(2, size / 10), ink);
	HGDIOBJ const old_pen = SelectObject(dc, pen);
	HGDIOBJ const old_brush = SelectObject(dc, GetStockObject(NULL_BRUSH));

	switch (kind) {
		case IconType::Installed: {
			// A circle with a check mark.
			Ellipse(dc, left, top, right, bottom);
			POINT const check[] = {{left + size / 5 + 1, mid_y}, {mid_x - 1, bottom - size / 4 - 1}, {right - size / 5 - 1, top + size / 4 + 1}};
			Polyline(dc, check, 3);
			break;
		}
		case IconType::Missing: {
			// A triangle with an exclamation mark.
			POINT const triangle[] = {{mid_x, top}, {right, bottom}, {left, bottom}, {mid_x, top}};
			Polyline(dc, triangle, 4);
			MoveToEx(dc, mid_x, top + size / 3, nullptr);
			LineTo(dc, mid_x, bottom - size / 4 - 2);
			Ellipse(dc, mid_x - 1, bottom - size / 5 - 1, mid_x + 2, bottom - size / 5 + 2);
			break;
		}
		case IconType::Update: {
			// A circle with an up arrow.
			Ellipse(dc, left, top, right, bottom);
			MoveToEx(dc, mid_x, bottom - size / 4, nullptr);
			LineTo(dc, mid_x, top + size / 4);
			POINT const head[] = {{mid_x - size / 5, mid_y - 1}, {mid_x, top + size / 4}, {mid_x + size / 5, mid_y - 1}};
			Polyline(dc, head, 3);
			break;
		}
		case IconType::NotInstalled: {
			// A square with a plus sign.
			Rectangle(dc, left, top, right, bottom);
			MoveToEx(dc, mid_x, top + size / 4, nullptr);
			LineTo(dc, mid_x, bottom - size / 4);
			MoveToEx(dc, left + size / 4, mid_y, nullptr);
			LineTo(dc, right - size / 4, mid_y);
			break;
		}
	}

	SelectObject(dc, old_brush);
	SelectObject(dc, old_pen);
	DeleteObject(pen);
}


PackageStatusType const * Package_Status(WindowStateType const & state, std::wstring const & id)
{
	for (PackageStatusType const & status : state.Packages) {
		if (status.Package->Id == id) {
			return &status;
		}
	}
	return nullptr;
}


// The offers that can fix a package: sources that offer every file it lacks.
std::vector<std::pair<std::size_t, OfferType const *>> Offers_For(WindowStateType const & state, PackageStatusType const & status)
{
	std::vector<std::pair<std::size_t, OfferType const *>> usable;
	for (std::size_t index = 0; index < state.Sources.size(); index++) {
		FoundSourceType const & source = state.Sources[index];
		if (source.Verify == VerifyType::Mismatch) {
			continue;
		}
		for (OfferType const & offer : source.Offers) {
			if (offer.PackageId == status.Package->Id && (offer.Complete || status.State == StateType::Missing)) {
				bool covers = offer.Complete;
				if (!covers) {
					covers = true;
					for (std::wstring const & name : status.MissingFiles) {
						bool found = false;
						for (auto const & file : offer.Files) {
							found = found || _wcsicmp(file.second.c_str(), name.c_str()) == 0;
						}
						covers = covers && found;
					}
				}
				if (covers) {
					usable.emplace_back(index, &offer);
				}
			}
		}
	}
	return usable;
}


std::wstring Missing_Required_Names(WindowStateType const & state)
{
	std::wstring names;
	for (PackageStatusType const & status : state.Packages) {
		if (status.Package->Required && status.State == StateType::Missing) {
			names += (names.empty() ? L"" : L", ") + status.Package->Name;
		}
	}
	return names;
}


void Refresh_Model(WindowStateType & state)
{
	ContentWindowRequestType const & request = *state.Request;
	state.Packages = Package_States(*request.Data, request.Places);
	state.Mods = Mod_States(*request.Data, request.Places);
}


void Detect(WindowStateType & state)
{
	DiscoverOptionsType options = state.Request->Discover;
	options.Browsed.insert(options.Browsed.end(), state.Browsed.begin(), state.Browsed.end());
	state.Sources = Find_Sources(*state.Request->Data, options);
	Log(state, L"Detected " + std::to_wstring(state.Sources.size()) + L" source(s).");
	for (FoundSourceType const & source : state.Sources) {
		Log(state, L"  " + source.Name + L" in " + source.Folder);
	}
}


void Clear_Rows(WindowStateType & state)
{
	for (HWND control : state.Controls) {
		DestroyWindow(control);
	}
	state.Controls.clear();
	state.Actions.clear();
	state.Icons.clear();
	state.NextId = IdFirstDynamic;
	state.JobText = state.JobButton = nullptr;
}


void Set_Scroll_Range(WindowStateType & state)
{
	RECT client{};
	GetClientRect(state.Pane, &client);
	SCROLLINFO info{};
	info.cbSize = sizeof(info);
	info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
	info.nMin = 0;
	info.nMax = Scale(state, state.ContentHeight);
	info.nPage = static_cast<UINT>(client.bottom);
	info.nPos = 0;
	SetScrollInfo(state.Pane, SB_VERT, &info, TRUE);
}


void Build_Rows(WindowStateType & state)
{
	Clear_Rows(state);
	DataType const & data = *state.Request->Data;
	int y = 6;

	// Game content.
	Text(state, L"Game content", 10, y, 300, 24, state.Heading);
	Button(state, L"Detect installations", 640, y - 2, 140, ActionType::Detect, 0);
	y += 30;
	Text(state, L"OpenYR copies these files from your own copy of the game. We never download Red Alert 2 or Yuri's Revenge.", 10, y, 770, 20, state.Font);
	y += 28;

	if (state.Packages.empty()) {
		Text(state, L"The data file lists no game packages.", 10, y, 700, 20, state.Font);
		y += 28;
	}

	for (std::size_t index = 0; index < state.Packages.size(); index++) {
		PackageStatusType const & status = state.Packages[index];
		PackageType const & package = *status.Package;

		Icon(state, Icon_For(status.State, false), 10, y + 4);
		Text(state, package.Name, 48, y, 400, 20, state.Bold);
		Text(state, package.Description, 48, y + 20, 420, 34, state.Font);
		Text(state, package.Required ? L"Required" : L"Optional", 480, y + 2, 70, 20, state.Font);

		HWND const label = Text(state, State_Label(status.State, false), 556, y + 2, 112, 20, state.Bold);
		(void)label;

		auto const offers = Offers_For(state, status);
		if (status.State != StateType::Installed) {
			if (!offers.empty()) {
				Button(state, L"Copy from source", 676, y, 106, ActionType::CopyPackage, index);
			} else {
				Text(state, L"No source found", 676, y + 2, 106, 20, state.Font);
			}
		}
		y += 62;
	}

	// Sources.
	y += 6;
	Text(state, L"Sources found on this PC", 10, y, 400, 24, state.Heading);
	y += 30;
	Text(state, L"A source is recognised by the contents of its files, not by its name.", 10, y, 770, 20, state.Font);
	y += 28;

	if (state.Sources.empty()) {
		Text(state, L"No copy of the game was found. Insert a disc and press Detect installations, or choose a folder.", 10, y, 770, 20, state.Font);
		y += 28;
	}

	for (std::size_t index = 0; index < state.Sources.size(); index++) {
		FoundSourceType const & source = state.Sources[index];
		bool const mismatch = source.Verify == VerifyType::Mismatch;

		Icon(state, mismatch ? IconType::Missing : IconType::Installed, 10, y + 4);
		Text(state, source.Name, 48, y, 400, 20, state.Bold);
		Text(state, source.Folder, 48, y + 20, 520, 18, state.Font, SS_LEFT | SS_NOPREFIX | SS_PATHELLIPSIS);

		std::wstring offers;
		bool useful = false;
		for (OfferType const & offer : source.Offers) {
			DataType const & d = data;
			PackageType const * const package = d.Find_Package(offer.PackageId);
			PackageStatusType const * const status = Package_Status(state, offer.PackageId);
			offers += (offers.empty() ? L"" : L", ") + (package != nullptr ? package->Name : offer.PackageId);
			useful = useful || (status != nullptr && status->State != StateType::Installed);
		}
		std::wstring verify = L"Verified by file contents";
		if (source.Verify == VerifyType::Unverified) {
			verify = L"Not verified: found by file names only";
		} else if (mismatch) {
			verify = L"Not recognised: its files differ from the known copy";
		}
		Text(state, mismatch ? verify : L"Offers " + offers + L". " + verify + L".", 48, y + 38, 640, 18, state.Font, SS_LEFT | SS_NOPREFIX | SS_PATHELLIPSIS);

		if (!mismatch) {
			Button(state, L"Copy missing files", 650, y + 4, 132, ActionType::CopySource, index, useful);
		}
		y += 64;
	}

	Icon(state, IconType::NotInstalled, 10, y + 2);
	Text(state, L"Another folder", 48, y, 400, 20, state.Bold);
	Text(state, L"Choose a folder that holds your game files, such as a copy on another drive.", 48, y + 20, 520, 18, state.Font);
	Button(state, L"Browse...", 650, y + 2, 132, ActionType::Browse, 0);
	y += 52;

	// Mods.
	y += 6;
	Text(state, L"Mods (community works)", 10, y, 400, 24, state.Heading);
	y += 30;
	Text(state, L"Mods are made by their own teams. Each row links to the team's pages.", 10, y, 770, 20, state.Font);
	y += 28;

	if (state.Mods.empty()) {
		Text(state, L"The data file lists no mods.", 10, y, 700, 20, state.Font);
		y += 28;
	}

	bool const game_ready = Missing_Required_Names(state).empty();
	for (std::size_t index = 0; index < state.Mods.size(); index++) {
		ModStatusType const & status = state.Mods[index];
		ModType const & mod = *status.Mod;

		Icon(state, Icon_For(status.State, true), 10, y + 4);

		std::wstring title = mod.Name;
		std::wstring details;
		if (!mod.Version.empty()) {
			details = L"Version " + mod.Version;
		}
		if (!mod.Author.empty()) {
			details += (details.empty() ? L"" : L", ") + std::wstring(L"by ") + mod.Author;
		}
		Text(state, title, 48, y, 500, 20, state.Bold);
		if (!details.empty() && !status.InstalledVersion.empty() && status.State == StateType::UpdateAvailable) {
			details += L" (you have " + status.InstalledVersion + L")";
		}

		if (!mod.Links.empty()) {
			std::wstring links;
			for (LinkType const & link : mod.Links) {
				links += (links.empty() ? L"" : L"   ") + std::wstring(L"<a href=\"") + link.Url + L"\">" + link.Label + L"</a>";
			}
			Add_Row_Control(state, L"SysLink", links.c_str(), WS_TABSTOP, 48, y + 20, 520, 20, state.Font);
		}

		std::wstring note;
		if (!mod.Needs.empty()) {
			note = L"Needs ";
			for (std::size_t need = 0; need < mod.Needs.size(); need++) {
				ModType const * const other = data.Find_Mod(mod.Needs[need]);
				note += (need == 0 ? L"" : L", ") + (other != nullptr ? other->Name : mod.Needs[need]);
			}
			note += status.MissingNeeds.empty() ? L"." : L" (not installed).";
		}
		if (status.State == StateType::Missing && mod.Url.empty()) {
			note += (note.empty() ? L"" : L" ") + Mod_Install_Note(mod);
		}
		if (!mod.Description.empty()) {
			note = mod.Description + (note.empty() ? L"" : L" ") + note;
		}
		if (!details.empty()) {
			note = details + L". " + note;
		}
		Text(state, note, 48, mod.Links.empty() ? y + 22 : y + 42, 600, mod.Links.empty() ? 60 : 44, state.Font);

		Text(state, State_Label(status.State, true), 556, y + 2, 112, 20, state.Bold);
		HWND const state_text = state.Controls.back();
		(void)state_text;

		bool const can_play = status.State != StateType::Missing && status.MissingNeeds.empty() && game_ready;
		std::vector<ModActionType> const actions = Mod_Actions(status);
		bool const update = status.State == StateType::UpdateAvailable;
		for (std::size_t slot = 0; slot < actions.size(); slot++) {
			int const top = y + static_cast<int>(slot) * 30;
			switch (actions[slot]) {
				case ModActionType::Download:
				case ModActionType::OpenPage:
					Button(state, update ? L"Update" : L"Install", 676, top, 106, ActionType::ModInstall, index);
					break;
				case ModActionType::FromFile:
					Button(state, actions.size() == 1 ? L"Install from file..." : L"From file...", 676, top, 106, ActionType::ModInstallFile, index);
					break;
				case ModActionType::Play:
					Button(state, L"Play", 676, top, 106, ActionType::ModPlay, index, can_play);
					break;
			}
		}
		y += 86;
	}

	state.ContentHeight = y + 10;
	Set_Scroll_Range(state);

	std::wstring const missing = Missing_Required_Names(state);
	EnableWindow(state.Play, missing.empty());
	SetWindowTextW(state.Status, missing.empty() ? L"" : (L"Play is unavailable: " + missing + L" missing. Copy them from a source above.").c_str());
	InvalidateRect(state.Pane, nullptr, TRUE);
}


void Scroll_To(WindowStateType & state, int position)
{
	SCROLLINFO info{};
	info.cbSize = sizeof(info);
	info.fMask = SIF_ALL;
	GetScrollInfo(state.Pane, SB_VERT, &info);

	int const limit = std::max(0, info.nMax - static_cast<int>(info.nPage) + 1);
	position = std::max(0, std::min(position, limit));
	if (position == info.nPos) {
		return;
	}

	ScrollWindowEx(state.Pane, 0, info.nPos - position, nullptr, nullptr, nullptr, nullptr, SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
	info.fMask = SIF_POS;
	info.nPos = position;
	SetScrollInfo(state.Pane, SB_VERT, &info, TRUE);
}


// Disables every row control except the button of the running job, which becomes Cancel.
void Begin_Job(WindowStateType & state, HWND button, HWND text)
{
	state.Busy = true;
	state.CancelJob = false;
	state.JobText = text;
	state.JobButton = button;

	for (HWND control : state.Controls) {
		EnableWindow(control, FALSE);
	}
	EnableWindow(state.Play, FALSE);
	EnableWindow(state.OpenMods, FALSE);
	if (button != nullptr) {
		SetWindowTextW(button, L"Cancel");
		EnableWindow(button, TRUE);
		int const id = GetDlgCtrlID(button);
		state.Actions[id] = {ActionType::Cancel, 0};
	}
}


void End_Job(WindowStateType & state)
{
	state.Busy = false;
	state.JobText = state.JobButton = nullptr;
	Refresh_Model(state);
	Build_Rows(state);
	if (state.CloseAfterJob) {
		state.Done = true;
	}
}


void Show_Progress(WindowStateType & state, std::wstring const & stage, std::uint64_t done, std::uint64_t total)
{
	std::wstring text = stage;
	if (total != 0) {
		text += L" " + std::to_wstring(done * 100 / total) + L"%";
	}
	if (state.JobText != nullptr) {
		SetWindowTextW(state.JobText, text.c_str());
	}
	SetWindowTextW(state.Status, total != 0 ? (stage + L": " + Download_Size_Text(done) + L" of " + Download_Size_Text(total)).c_str() : stage.c_str());
	Pump();
}


// The state label and the button of a row, found from the button's position in the controls list.
HWND Label_Before(WindowStateType const & state, HWND button)
{
	// A row adds its state label shortly before its button, so the nearest earlier bold static is it.
	auto at = std::find(state.Controls.begin(), state.Controls.end(), button);
	while (at != state.Controls.begin()) {
		--at;
		wchar_t cls[16] = {};
		GetClassNameW(*at, cls, 16);
		RECT rect{};
		GetWindowRect(*at, &rect);
		POINT corner{rect.left, rect.top};
		ScreenToClient(state.Pane, &corner);
		if (_wcsicmp(cls, L"Static") == 0 && corner.x >= Scale(state, 550) && corner.x < Scale(state, 600)) {
			return *at;
		}
	}
	return nullptr;
}


// Keeps the window alive while a job runs on its worker thread: shows each progress line the job posts and passes the
// Cancel button on to the job. Returns when the job has returned.
void Wait_For_Worker(WindowStateType & state, WorkerType & worker)
{
	while (!worker.Finished()) {
		Pump();
		if (state.CancelJob) {
			worker.Cancel();
		}
		std::wstring stage;
		std::uint64_t done = 0;
		std::uint64_t total = 0;
		if (worker.Take_Progress(stage, done, total)) {
			Show_Progress(state, stage, done, total);
		}
		// Wakes for a message at once, and otherwise every 50 ms to look at the job again.
		MsgWaitForMultipleObjects(0, nullptr, FALSE, 50, QS_ALLINPUT);
	}
	worker.Join();
}


void Run_Copy(WindowStateType & state, FoundSourceType const & source, OfferType const & offer, bool replace, HWND button)
{
	DataType const & data = *state.Request->Data;
	Begin_Job(state, button, button != nullptr ? Label_Before(state, button) : nullptr);

	CopyOptionsType options;
	options.Cancelled = [&state]() { return state.CancelJob; };
	options.Progress = [&state](std::wstring const & name, std::uint64_t done, std::uint64_t total) {
		Show_Progress(state, L"Copying " + name, done, total);
	};

	std::wstring error;
	ResultType const result = Copy_Offer(data, offer, state.Request->Places.Install, replace, options, error);
	Log(state, L"Copy " + offer.PackageId + L" from " + source.Folder + (result == ResultType::Done ? L": done." : result == ResultType::Cancelled ? L": cancelled." : L": failed. " + error));
	End_Job(state);

	if (result == ResultType::Failed) {
		SetWindowTextW(state.Status, (L"The copy failed. " + error).c_str());
	}
}


void Copy_Package(WindowStateType & state, std::size_t index, HWND button)
{
	PackageStatusType const & status = state.Packages[index];
	auto const offers = Offers_For(state, status);
	if (offers.empty()) {
		return;
	}

	std::size_t chosen = 0;
	if (offers.size() > 1) {
		HMENU const menu = CreatePopupMenu();
		for (std::size_t item = 0; item < offers.size(); item++) {
			FoundSourceType const & source = state.Sources[offers[item].first];
			AppendMenuW(menu, MF_STRING, item + 1, (source.Name + L"  (" + source.Folder + L")").c_str());
		}
		RECT rect{};
		GetWindowRect(button, &rect);
		int const pick = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, rect.left, rect.bottom, 0, state.Window, nullptr);
		DestroyMenu(menu);
		if (pick == 0) {
			return;
		}
		chosen = static_cast<std::size_t>(pick - 1);
	}

	// The status and offers are copied first: the job rebuilds the rows.
	FoundSourceType const source = state.Sources[offers[chosen].first];
	OfferType const offer = *offers[chosen].second;
	Run_Copy(state, source, offer, status.State == StateType::UpdateAvailable, button);
}


void Copy_Source(WindowStateType & state, std::size_t index, HWND button)
{
	FoundSourceType const source = state.Sources[index];
	Begin_Job(state, button, nullptr);
	state.Busy = false;

	std::vector<OfferType> todo;
	for (OfferType const & offer : source.Offers) {
		PackageStatusType const * const status = Package_Status(state, offer.PackageId);
		if (status != nullptr && status->State != StateType::Installed) {
			todo.push_back(offer);
		}
	}

	state.Busy = true;
	CopyOptionsType options;
	options.Cancelled = [&state]() { return state.CancelJob; };
	options.Progress = [&state](std::wstring const & name, std::uint64_t done, std::uint64_t total) {
		Show_Progress(state, L"Copying " + name, done, total);
	};

	std::wstring error;
	ResultType result = ResultType::Done;
	for (OfferType const & offer : todo) {
		result = Copy_Offer(*state.Request->Data, offer, state.Request->Places.Install, false, options, error);
		Log(state, L"Copy " + offer.PackageId + L" from " + source.Folder + (result == ResultType::Done ? L": done." : result == ResultType::Cancelled ? L": cancelled." : L": failed. " + error));
		if (result != ResultType::Done) {
			break;
		}
	}
	End_Job(state);
	if (result == ResultType::Failed) {
		SetWindowTextW(state.Status, (L"The copy failed. " + error).c_str());
	}
}


void Open_Link(HWND owner, std::wstring const & url)
{
	if (url.size() > 8 && _wcsnicmp(url.c_str(), L"https://", 8) == 0) {
		ShellExecuteW(owner, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
	}
}


void Install_Mod_Row(WindowStateType & state, std::size_t index, HWND button)
{
	ModType const mod = *state.Mods[index].Mod;
	if (mod.Url.empty()) {
		std::wstring const page = Mod_Page(mod);
		Log(state, L"Install " + mod.Id + L": no download in the data file; opening " + page);
		Open_Link(state.Window, page);
		return;
	}

	Begin_Job(state, button, Label_Before(state, button));

	// The download, the checksum and the unpack run on a thread of their own, so the window goes on handling
	// messages (its Cancel button, a move or a close) between the blocking calls that report no progress.
	std::wstring error;
	ResultType result = ResultType::Failed;
	WorkerType worker([&mod, &state, &error, &result](std::function<bool()> const & cancelled, WorkerType::ProgressSinkType const & progress) {
		InstallOptionsType options;
		options.Cancelled = cancelled;
		options.Progress = progress;
		result = Install_Mod(mod, state.Request->Places, options, error);
	});
	Wait_For_Worker(state, worker);
	Log(state, L"Install " + mod.Id + (result == ResultType::Done ? L": done." : result == ResultType::Cancelled ? L": cancelled; the partial download is kept." : L": failed. " + error));
	End_Job(state);
	if (result == ResultType::Failed) {
		SetWindowTextW(state.Status, (L"The install failed. " + error + L" Nothing was changed.").c_str());
		Offer_Install_Report(state.Request->Places.Install, L"Installing " + mod.Name + L" failed. " + error);
	}
}


// A zip the player picks, or empty when the dialog is cancelled.
std::wstring Choose_Zip(WindowStateType const & state, std::wstring const & mod_name)
{
	wchar_t file[MAX_PATH] = {};
	std::wstring const title = L"Choose the zip file for " + mod_name;
	wchar_t const filter[] = L"Zip files (*.zip)\0*.zip\0All files\0*.*\0";
	OPENFILENAMEW dialog{};
	dialog.lStructSize = sizeof(dialog);
	dialog.hwndOwner = state.Window;
	dialog.lpstrFilter = filter;
	dialog.lpstrFile = file;
	dialog.nMaxFile = MAX_PATH;
	dialog.lpstrTitle = title.c_str();
	dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
	return GetOpenFileNameW(&dialog) ? std::wstring(file) : std::wstring();
}


// A folder the player picks, or empty when the dialog is cancelled.
std::wstring Choose_Mod_Folder(WindowStateType const & state, std::wstring const & mod_name)
{
	std::wstring const title = L"Choose the unpacked folder for " + mod_name;
	BROWSEINFOW info{};
	info.hwndOwner = state.Window;
	info.lpszTitle = title.c_str();
	info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
	PIDLIST_ABSOLUTE const picked = SHBrowseForFolderW(&info);
	if (picked == nullptr) {
		return std::wstring();
	}
	wchar_t path[MAX_PATH] = {};
	bool const ok = SHGetPathFromIDListW(picked, path) != FALSE;
	CoTaskMemFree(const_cast<ITEMIDLIST *>(picked));
	return ok ? std::wstring(path) : std::wstring();
}


// Installs the mod from a zip or folder. The path is asked for when empty.
void Install_Mod_File(WindowStateType & state, std::size_t index, HWND button, std::wstring path)
{
	ModType const mod = *state.Mods[index].Mod;
	if (path.empty()) {
		HMENU const menu = CreatePopupMenu();
		AppendMenuW(menu, MF_STRING, 1, L"A zip file...");
		AppendMenuW(menu, MF_STRING, 2, L"An unpacked folder...");
		RECT rect{};
		GetWindowRect(button, &rect);
		int const pick = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, rect.left, rect.bottom, 0, state.Window, nullptr);
		DestroyMenu(menu);
		if (pick == 0) {
			return;
		}
		path = pick == 1 ? Choose_Zip(state, mod.Name) : Choose_Mod_Folder(state, mod.Name);
		if (path.empty()) {
			return;
		}
	}

	Begin_Job(state, button, button != nullptr ? Label_Before(state, button) : nullptr);

	std::wstring error;
	ResultType result = ResultType::Failed;
	WorkerType worker([&mod, &state, &path, &error, &result](std::function<bool()> const & cancelled, WorkerType::ProgressSinkType const & progress) {
		InstallOptionsType options;
		options.Cancelled = cancelled;
		options.Progress = progress;
		result = Install_Mod_From_Path(mod, state.Request->Places, path, options, error);
	});
	Wait_For_Worker(state, worker);
	Log(state, L"Install " + mod.Id + L" from " + path + (result == ResultType::Done ? L": done." : result == ResultType::Cancelled ? L": cancelled." : L": failed. " + error));
	End_Job(state);
	if (result == ResultType::Failed) {
		SetWindowTextW(state.Status, (L"The install failed. " + error + L" Nothing was changed.").c_str());
	} else if (result == ResultType::Done) {
		SetWindowTextW(state.Status, (mod.Name + L" is installed.").c_str());
	}
}


void Browse(WindowStateType & state)
{
	BROWSEINFOW info{};
	info.hwndOwner = state.Window;
	info.lpszTitle = L"Choose the folder that holds your game files";
	info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
	PIDLIST_ABSOLUTE const picked = SHBrowseForFolderW(&info);
	if (picked == nullptr) {
		return;
	}

	wchar_t path[MAX_PATH] = {};
	bool const ok = SHGetPathFromIDListW(picked, path) != FALSE;
	CoTaskMemFree(const_cast<ITEMIDLIST *>(picked));
	if (!ok) {
		return;
	}

	FoundSourceType found;
	if (!Inspect_Folder(*state.Request->Data, path, found)) {
		SetWindowTextW(state.Status, L"That folder has none of the game files OpenYR looks for.");
		Log(state, std::wstring(L"Browse: nothing useful in ") + path);
		return;
	}
	state.Browsed.push_back(path);
	Log(state, std::wstring(L"Browse: ") + path + L" as " + found.Name);
	Detect(state);
	Build_Rows(state);
}


void Handle_Action(WindowStateType & state, int id)
{
	auto const found = state.Actions.find(id);
	if (found == state.Actions.end()) {
		return;
	}
	ActionEntryType const action = found->second;
	HWND const button = GetDlgItem(state.Pane, id);

	if (action.Kind == ActionType::Cancel) {
		state.CancelJob = true;
		return;
	}
	if (state.Busy) {
		return;
	}

	switch (action.Kind) {
		case ActionType::Detect:
			Detect(state);
			Refresh_Model(state);
			Build_Rows(state);
			break;
		case ActionType::Browse:
			Browse(state);
			break;
		case ActionType::CopyPackage:
			Copy_Package(state, action.Index, button);
			break;
		case ActionType::CopySource:
			Copy_Source(state, action.Index, button);
			break;
		case ActionType::ModInstall:
			Install_Mod_Row(state, action.Index, button);
			break;
		case ActionType::ModInstallFile:
			Install_Mod_File(state, action.Index, button, std::wstring());
			break;
		case ActionType::ModPlay:
			state.Result.Play = true;
			state.Result.ModChosen = true;
			state.Result.Mod = state.Mods[action.Index].Mod->Folder;
			state.Done = true;
			break;
		case ActionType::None:
		case ActionType::Cancel:
			break;
	}
}


bool Save_Window_Bitmap(HWND window, std::wstring const & path)
{
	RECT rect{};
	GetWindowRect(window, &rect);
	int const width = rect.right - rect.left;
	int const height = rect.bottom - rect.top;

	HDC const screen = GetDC(nullptr);
	HDC const memory = CreateCompatibleDC(screen);
	BITMAPINFO info{};
	info.bmiHeader.biSize = sizeof(info.bmiHeader);
	info.bmiHeader.biWidth = width;
	info.bmiHeader.biHeight = -height;
	info.bmiHeader.biPlanes = 1;
	info.bmiHeader.biBitCount = 32;
	info.bmiHeader.biCompression = BI_RGB;
	void * bits = nullptr;
	HBITMAP const bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
	HGDIOBJ const old = SelectObject(memory, bitmap);
	bool ok = bitmap != nullptr && PrintWindow(window, memory, PW_RENDERFULLCONTENT) != FALSE;

	if (ok) {
		BITMAPFILEHEADER file{};
		DWORD const image = static_cast<DWORD>(width) * static_cast<DWORD>(height) * 4;
		file.bfType = 0x4D42;
		file.bfOffBits = sizeof(file) + sizeof(info.bmiHeader);
		file.bfSize = file.bfOffBits + image;

		HANDLE const out = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		ok = out != INVALID_HANDLE_VALUE;
		if (ok) {
			DWORD wrote = 0;
			WriteFile(out, &file, sizeof(file), &wrote, nullptr);
			WriteFile(out, &info.bmiHeader, sizeof(info.bmiHeader), &wrote, nullptr);
			WriteFile(out, bits, image, &wrote, nullptr);
			CloseHandle(out);
		}
	}

	SelectObject(memory, old);
	DeleteObject(bitmap);
	DeleteDC(memory);
	ReleaseDC(nullptr, screen);
	return ok;
}


LRESULT CALLBACK Pane_Procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	WindowStateType * const state = reinterpret_cast<WindowStateType *>(GetWindowLongPtrW(window, GWLP_USERDATA));

	switch (message) {
		case WM_VSCROLL:
			if (state != nullptr) {
				SCROLLINFO info{};
				info.cbSize = sizeof(info);
				info.fMask = SIF_ALL;
				GetScrollInfo(window, SB_VERT, &info);
				int position = info.nPos;
				int const line = Scale(*state, 24);
				switch (LOWORD(wparam)) {
					case SB_LINEUP: position -= line; break;
					case SB_LINEDOWN: position += line; break;
					case SB_PAGEUP: position -= static_cast<int>(info.nPage); break;
					case SB_PAGEDOWN: position += static_cast<int>(info.nPage); break;
					case SB_THUMBTRACK:
					case SB_THUMBPOSITION: position = info.nTrackPos; break;
					default: break;
				}
				Scroll_To(*state, position);
			}
			return 0;

		case WM_MOUSEWHEEL:
			if (state != nullptr) {
				SCROLLINFO info{};
				info.cbSize = sizeof(info);
				info.fMask = SIF_POS;
				GetScrollInfo(window, SB_VERT, &info);
				Scroll_To(*state, info.nPos - GET_WHEEL_DELTA_WPARAM(wparam) * Scale(*state, 60) / WHEEL_DELTA);
			}
			return 0;

		case WM_COMMAND:
		case WM_NOTIFY:
		case WM_DRAWITEM:
			// The controls report to the main window, which owns the actions.
			return SendMessageW(GetParent(window), message, wparam, lparam);

		default:
			break;
	}
	return DefWindowProcW(window, message, wparam, lparam);
}


LRESULT CALLBACK Window_Procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	WindowStateType * const state = reinterpret_cast<WindowStateType *>(GetWindowLongPtrW(window, GWLP_USERDATA));

	switch (message) {
		case WM_COMMAND:
			if (state != nullptr && HIWORD(wparam) == BN_CLICKED) {
				int const id = LOWORD(wparam);
				if (id == IdPlay && !state->Busy) {
					state->Result.Play = true;
					state->Done = true;
				} else if (id == IdOpenMods && !state->Busy) {
					std::error_code ignored;
					std::filesystem::create_directories(std::filesystem::path(state->Request->Places.Mods), ignored);
					ShellExecuteW(window, L"open", state->Request->Places.Mods.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
				} else if (id >= IdFirstDynamic) {
					Handle_Action(*state, id);
				}
			}
			return 0;

		case WM_NOTIFY: {
			NMHDR const * const header = reinterpret_cast<NMHDR const *>(lparam);
			if (state != nullptr && (header->code == NM_CLICK || header->code == NM_RETURN) && !state->Busy) {
				NMLINK const * const link = reinterpret_cast<NMLINK const *>(lparam);
				Open_Link(window, link->item.szUrl);
			}
			return 0;
		}

		case WM_DRAWITEM:
			if (state != nullptr) {
				DRAWITEMSTRUCT const * const item = reinterpret_cast<DRAWITEMSTRUCT const *>(lparam);
				auto const icon = state->Icons.find(static_cast<int>(item->CtlID));
				if (icon != state->Icons.end()) {
					Draw_Icon(*item, icon->second);
					return TRUE;
				}
			}
			break;

		case WM_SIZE:
			if (state != nullptr && state->Pane != nullptr && wparam != SIZE_MINIMIZED) {
				RECT client{};
				GetClientRect(window, &client);
				int const footer = Scale(*state, 60);
				SetWindowPos(state->Pane, nullptr, 0, 0, client.right, client.bottom - footer, SWP_NOZORDER);
				SetWindowPos(state->Play, nullptr, client.right - Scale(*state, 150), client.bottom - Scale(*state, 46), Scale(*state, 136), Scale(*state, 32), SWP_NOZORDER);
				SetWindowPos(state->OpenMods, nullptr, Scale(*state, 12), client.bottom - Scale(*state, 46), Scale(*state, 140), Scale(*state, 32), SWP_NOZORDER);
				SetWindowPos(state->Status, nullptr, Scale(*state, 166), client.bottom - Scale(*state, 44), client.right - Scale(*state, 330), Scale(*state, 36), SWP_NOZORDER);
				Set_Scroll_Range(*state);
			}
			return 0;

		case WM_CLOSE:
			if (state != nullptr) {
				if (state->Busy) {
					state->CancelJob = true;
					state->CloseAfterJob = true;
				} else {
					state->Done = true;
				}
			}
			return 0;

		default:
			break;
	}
	return DefWindowProcW(window, message, wparam, lparam);
}


bool Register_Classes(void)
{
	static bool registered = false;
	if (registered) {
		return true;
	}

	HINSTANCE const instance = GetModuleHandleW(nullptr);
	WNDCLASSEXW window{};
	window.cbSize = sizeof(window);
	window.lpfnWndProc = Window_Procedure;
	window.hInstance = instance;
	window.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	window.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_OPENYR));
	window.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
	window.lpszClassName = WindowClass;

	WNDCLASSEXW pane = window;
	pane.lpfnWndProc = Pane_Procedure;
	pane.hIcon = nullptr;
	pane.lpszClassName = PaneClass;

	registered = RegisterClassExW(&window) != 0 && RegisterClassExW(&pane) != 0;
	return registered;
}

}


ContentWindowResultType Show_Content_Window(ContentWindowRequestType & request)
{
	ContentWindowResultType none;
	if (request.Data == nullptr || !Register_Classes()) {
		return none;
	}

	INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_LINK_CLASS | ICC_STANDARD_CLASSES};
	InitCommonControlsEx(&controls);
	OleInitialize(nullptr);

	WindowStateType state;
	state.Request = &request;

	HDC const screen = GetDC(nullptr);
	state.Dpi = GetDeviceCaps(screen, LOGPIXELSY);
	ReleaseDC(nullptr, screen);

	NONCLIENTMETRICSW metrics{};
	metrics.cbSize = sizeof(metrics);
	bool fonts = SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(metrics), &metrics, 0) != FALSE;
	if (fonts) {
		state.Font = CreateFontIndirectW(&metrics.lfMessageFont);
		LOGFONTW bold = metrics.lfMessageFont;
		bold.lfWeight = FW_BOLD;
		state.Bold = CreateFontIndirectW(&bold);
		LOGFONTW heading = bold;
		heading.lfHeight = heading.lfHeight * 13 / 10;
		state.Heading = CreateFontIndirectW(&heading);
	}
	if (state.Font == nullptr || state.Bold == nullptr || state.Heading == nullptr) {
		state.Font = state.Bold = state.Heading = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
		fonts = false;
	}

	Recover_Mod_Installs(*request.Data, request.Places);
	Refresh_Model(state);
	Detect(state);
	Refresh_Model(state);

	DWORD const style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
	RECT work{};
	SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);

	// A picture of the window shows every section, so its window is taller.
	int const wanted_client_height = Scale(state, request.Tall ? 1000 : 720);
	RECT frame{0, 0, Scale(state, 806), wanted_client_height};
	AdjustWindowRectEx(&frame, style, FALSE, WS_EX_CONTROLPARENT);
	int const width = frame.right - frame.left;
	int height = frame.bottom - frame.top;
	int const available = (work.bottom - work.top) - Scale(state, 20);
	if (height > available) {
		height = available;
	}
	int const left = work.left + ((work.right - work.left) - width) / 2;
	int const top = work.top + ((work.bottom - work.top) - height) / 2;

	state.Window = CreateWindowExW(WS_EX_CONTROLPARENT, WindowClass, L"OpenYR - Game content and mods", style, left, top, width, height, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
	if (state.Window == nullptr) {
		return none;
	}
	SetWindowLongPtrW(state.Window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&state));

	state.Pane = CreateWindowExW(0, PaneClass, L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_CLIPCHILDREN, 0, 0, 100, 100, state.Window, nullptr, GetModuleHandleW(nullptr), nullptr);
	SetWindowLongPtrW(state.Pane, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&state));
	state.OpenMods = Add_Control(state, state.Window, L"BUTTON", L"Open mod folder", WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10, IdOpenMods, state.Font);
	state.Status = Add_Control(state, state.Window, L"STATIC", L"", SS_LEFT | SS_NOPREFIX, 0, 0, 10, 10, IdStatus, state.Font);
	state.Play = Add_Control(state, state.Window, L"BUTTON", L"Play OpenYR", WS_TABSTOP | BS_DEFPUSHBUTTON, 0, 0, 10, 10, IdPlay, state.Bold);

	RECT client{};
	GetClientRect(state.Window, &client);
	SendMessageW(state.Window, WM_SIZE, SIZE_RESTORED, MAKELPARAM(client.right, client.bottom));
	Build_Rows(state);

	ShowWindow(state.Window, SW_SHOW);
	SetForegroundWindow(state.Window);
	UpdateWindow(state.Window);

	if (!request.InstallFileMod.empty()) {
		for (std::size_t index = 0; index < state.Mods.size(); index++) {
			if (state.Mods[index].Mod->Id == request.InstallFileMod) {
				Install_Mod_File(state, index, nullptr, request.InstallFilePath);
			}
		}
		state.Done = state.Done || request.ScreenshotPath.empty();
	}

	bool shot_taken = request.ScreenshotPath.empty();
	int shot_delay = 0;
	MSG message;
	while (!state.Done) {
		if (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
			if (message.message == WM_QUIT) {
				break;
			}
			if (!IsDialogMessageW(state.Window, &message)) {
				TranslateMessage(&message);
				DispatchMessageW(&message);
			}
			continue;
		}

		if (!shot_taken && ++shot_delay > 20) {
			Save_Window_Bitmap(state.Window, request.ScreenshotPath);
			shot_taken = true;
			state.Done = true;
		}
		MsgWaitForMultipleObjects(0, nullptr, FALSE, 50, QS_ALLINPUT);
	}

	DestroyWindow(state.Window);
	if (fonts) {
		DeleteObject(state.Font);
		DeleteObject(state.Bold);
		DeleteObject(state.Heading);
	}
	OleUninitialize();
	return state.Result;
}

}
