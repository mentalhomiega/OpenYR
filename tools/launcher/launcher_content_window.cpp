/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "launcher_content_window.h"

#include "launcher_core.h"
#include "launcher_system.h"
#include "resource.h"
#include "ui_paint.h"

#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <map>

namespace launcher {
namespace {

using namespace content;

wchar_t const * const WindowClass = L"OpenYRContentWindow";
wchar_t const * const PaneClass = L"OpenYRContentPane";
wchar_t const * const WindowTitle = L"OpenYR game files";

enum ControlIdType {
	IdPlay = IDOK,
	IdClose = IDCANCEL,
	IdStatus = 3,
	IdFirstDynamic = 1000,
};

enum class ActionType { None, Detect, Browse, CopyPackage, CopySource, Cancel };

struct ActionEntryType
{
	ActionType Kind = ActionType::None;
	std::size_t Index = 0;

	// The text that shows the progress of the job this button started.
	HWND Label = nullptr;
};

enum class IconType { Installed, Missing, Update, Folder };

enum class DecorType { Icon, Heading };

struct DecorEntryType
{
	DecorType Kind = DecorType::Icon;
	IconType Icon = IconType::Installed;
};

enum class RoleType { Normal, Muted };

// Layout in pixels at 96 dpi.
int const ClientWidth = 806;
int const ClientHeight = 590;
int const TallClientHeight = 800;
int const PanelInset = 16;
int const HeaderHeight = 60;
int const FooterHeight = 70;
int const PaneMarginX = 6;
int const PaneMarginY = 14;

// The right edge of the rows inside the pane, which leaves room for the scroll bar.
int const RowRight = 728;

struct WindowStateType
{
	ContentWindowRequestType * Request = nullptr;
	ContentWindowResultType Result;

	HWND Window = nullptr;
	HWND Pane = nullptr;
	HWND Play = nullptr;
	HWND Status = nullptr;

	uipaint::FontsType Fonts;
	int Dpi = 96;

	std::vector<HWND> Controls;
	std::map<int, ActionEntryType> Actions;
	std::map<int, DecorEntryType> Decor;
	std::map<HWND, RoleType> Roles;
	int NextId = IdFirstDynamic;
	int ContentHeight = 0;

	std::vector<PackageStatusType> Packages;
	std::vector<FoundSourceType> Sources;
	std::vector<std::wstring> Browsed;

	bool Busy = false;
	bool CancelJob = false;
	bool CloseAfterJob = false;
	bool Done = false;
};


int Scale(WindowStateType const & state, int value)
{
	return uipaint::Scale(value, state.Dpi);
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


// A control in the scrolling pane, at the pane's own coordinates.
HWND Add_Row_Control(WindowStateType & state, wchar_t const * type, wchar_t const * text, DWORD style, int x, int y, int width, int height, HFONT font, int * id_out = nullptr)
{
	int const id = state.NextId++;
	HWND const control = CreateWindowExW(0, type, text, WS_CHILD | WS_VISIBLE | style,
		Scale(state, x), Scale(state, y), Scale(state, width), Scale(state, height),
		state.Pane, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
	if (control != nullptr) {
		SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
		state.Controls.push_back(control);
	}
	if (id_out != nullptr) {
		*id_out = id;
	}
	return control;
}


HWND Text(WindowStateType & state, std::wstring const & text, int x, int y, int width, int height, HFONT font, RoleType role = RoleType::Normal, DWORD style = SS_LEFT | SS_NOPREFIX)
{
	HWND const control = Add_Row_Control(state, L"STATIC", text.c_str(), style, x, y, width, height, font);
	state.Roles[control] = role;
	return control;
}


HWND Button(WindowStateType & state, std::wstring const & text, int x, int y, int width, ActionType kind, std::size_t index, bool enabled = true, HWND label = nullptr)
{
	int id = 0;
	HWND const button = Add_Row_Control(state, L"BUTTON", text.c_str(), WS_TABSTOP | BS_OWNERDRAW, x, y, width, 30, state.Fonts.Body, &id);
	state.Actions[id] = {kind, index, label};
	uipaint::Make_Hover(button);
	if (!enabled) {
		EnableWindow(button, FALSE);
	}
	return button;
}


void Icon(WindowStateType & state, IconType kind, int x, int y)
{
	int id = 0;
	Add_Row_Control(state, L"STATIC", L"", SS_OWNERDRAW, x, y, 24, 24, state.Fonts.Body, &id);
	state.Decor[id] = {DecorType::Icon, kind};
}


void Heading(WindowStateType & state, std::wstring const & text, int y)
{
	int id = 0;
	Add_Row_Control(state, L"STATIC", text.c_str(), SS_OWNERDRAW, 6, y, RowRight - 6, 26, state.Fonts.Caps, &id);
	state.Decor[id] = {DecorType::Heading, IconType::Installed};
}


IconType Icon_For(StateType state)
{
	switch (state) {
		case StateType::Installed:
			return IconType::Installed;
		case StateType::UpdateAvailable:
			return IconType::Update;
		case StateType::Missing:
			break;
	}
	return IconType::Missing;
}


// The icons differ in shape, so the state never rests on colour: a circle with a tick is installed, a triangle with a
// bar is missing, a circle with an arrow is an update, an open folder outline is a place to look.
void Draw_Icon(DRAWITEMSTRUCT const & item, IconType kind, int dpi)
{
	uipaint::PaletteType const & colours = uipaint::Palette();
	HDC const dc = item.hDC;
	RECT const box = item.rcItem;
	uipaint::Fill(dc, box, colours.Panel);

	int const size = std::min(box.right - box.left, box.bottom - box.top);
	int const line = std::max(2, uipaint::Scale(2, dpi));
	int const left = box.left + line;
	int const top = box.top + line;
	int const right = box.left + size - line;
	int const bottom = box.top + size - line;
	int const mid_x = (left + right) / 2;
	int const mid_y = (top + bottom) / 2;

	COLORREF const ink = kind == IconType::Missing ? colours.AccentStrong : (kind == IconType::Folder ? colours.Muted : colours.Text);
	LOGBRUSH const solid{BS_SOLID, ink, 0};
	HPEN const pen = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_FLAT | PS_JOIN_MITER, static_cast<DWORD>(line), &solid, 0, nullptr);
	HGDIOBJ const old_pen = SelectObject(dc, pen);
	HGDIOBJ const old_brush = SelectObject(dc, GetStockObject(NULL_BRUSH));

	switch (kind) {
		case IconType::Installed: {
			Ellipse(dc, left, top, right, bottom);
			RECT const tick{left + size / 5, mid_y - size / 6, right - size / 5, bottom - size / 5};
			uipaint::Draw_Check_Mark(dc, tick, ink, line);
			break;
		}
		case IconType::Missing: {
			POINT const triangle[] = {{mid_x, top}, {right, bottom}, {left, bottom}, {mid_x, top}};
			Polyline(dc, triangle, 4);
			MoveToEx(dc, mid_x, top + size / 3, nullptr);
			LineTo(dc, mid_x, bottom - size / 4 - 2);
			Ellipse(dc, mid_x - 1, bottom - size / 5 - 1, mid_x + 2, bottom - size / 5 + 2);
			break;
		}
		case IconType::Update: {
			Ellipse(dc, left, top, right, bottom);
			MoveToEx(dc, mid_x, bottom - size / 4, nullptr);
			LineTo(dc, mid_x, top + size / 4);
			POINT const head[] = {{mid_x - size / 5, mid_y - 1}, {mid_x, top + size / 4}, {mid_x + size / 5, mid_y - 1}};
			Polyline(dc, head, 3);
			break;
		}
		case IconType::Folder: {
			POINT const outline[] = {{left, bottom}, {left, top + size / 5}, {mid_x - size / 8, top + size / 5}, {mid_x, top + size / 8}, {right, top + size / 8}, {right, bottom}, {left, bottom}};
			Polyline(dc, outline, 7);
			break;
		}
	}

	SelectObject(dc, old_brush);
	SelectObject(dc, old_pen);
	DeleteObject(pen);
}


// A small bold heading in capitals with a rule under it, as the menus draw theirs.
void Draw_Heading(DRAWITEMSTRUCT const & item, HFONT font, int dpi)
{
	uipaint::PaletteType const & colours = uipaint::Palette();
	wchar_t text[128] = {};
	GetWindowTextW(item.hwndItem, text, 128);

	uipaint::Fill(item.hDC, item.rcItem, colours.Panel);
	RECT label = item.rcItem;
	label.bottom -= uipaint::Scale(5, dpi);
	uipaint::Draw_Caps(item.hDC, text, label, font, colours.Caption, dpi, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	RECT rule{item.rcItem.left, item.rcItem.bottom - std::max(1, uipaint::Scale(1, dpi)), item.rcItem.right, item.rcItem.bottom};
	uipaint::Fill(item.hDC, rule, colours.EdgeDim);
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
	state.Decor.clear();
	state.Roles.clear();
	state.NextId = IdFirstDynamic;
}


void Set_Scroll_Range(WindowStateType & state)
{
	RECT client{};
	GetClientRect(state.Pane, &client);
	SCROLLINFO info{};
	info.cbSize = sizeof(info);
	info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
	info.nMin = 0;
	info.nMax = Scale(state, state.ContentHeight) - 1;
	info.nPage = static_cast<UINT>(client.bottom);
	info.nPos = 0;
	SetScrollInfo(state.Pane, SB_VERT, &info, TRUE);
}


void Build_Rows(WindowStateType & state)
{
	Clear_Rows(state);
	DataType const & data = *state.Request->Data;
	int y = 4;

	// The game's own packages.
	Heading(state, L"Game files", y);
	Button(state, L"Detect installations", RowRight - 150, y - 2, 150, ActionType::Detect, 0);
	y += 36;
	Text(state, L"OpenYR copies these files from your own copy of the game. We never download Red Alert 2 or Yuri's Revenge.", 6, y, RowRight - 6, 20, state.Fonts.Body, RoleType::Muted);
	y += 30;

	if (state.Packages.empty()) {
		Text(state, L"The data file lists no game packages.", 6, y, 700, 20, state.Fonts.Body);
		y += 28;
	}

	for (std::size_t index = 0; index < state.Packages.size(); index++) {
		PackageStatusType const & status = state.Packages[index];
		PackageType const & package = *status.Package;

		Icon(state, Icon_For(status.State), 6, y + 4);
		Text(state, package.Name, 44, y, 396, 20, state.Fonts.Bold);
		Text(state, package.Description, 44, y + 22, 396, 36, state.Fonts.Body, RoleType::Muted);
		Text(state, package.Required ? L"Required" : L"Optional", 446, y + 2, 74, 20, state.Fonts.Body, RoleType::Muted);
		HWND const label = Text(state, std::wstring(State_Text(status.State)), 520, y + 2, 100, 20, state.Fonts.Bold);

		auto const offers = Offers_For(state, status);
		if (status.State != StateType::Installed) {
			if (!offers.empty()) {
				Button(state, L"Copy from source", RowRight - 110, y, 110, ActionType::CopyPackage, index, true, label);
			} else {
				Text(state, L"No source found", RowRight - 110, y + 2, 110, 20, state.Fonts.Body, RoleType::Muted);
			}
		}
		y += 66;
	}

	// The copies of the game that were found.
	y += 8;
	Heading(state, L"Sources found on this PC", y);
	y += 36;
	Text(state, L"A source is recognised by the contents of its files, not by its name.", 6, y, RowRight - 6, 20, state.Fonts.Body, RoleType::Muted);
	y += 30;

	if (state.Sources.empty()) {
		Text(state, L"No copy of the game was found. Insert a disc and press Detect installations, or choose a folder.", 6, y, RowRight - 6, 20, state.Fonts.Body);
		y += 30;
	}

	for (std::size_t index = 0; index < state.Sources.size(); index++) {
		FoundSourceType const & source = state.Sources[index];
		bool const mismatch = source.Verify == VerifyType::Mismatch;

		Icon(state, mismatch ? IconType::Missing : IconType::Installed, 6, y + 4);
		Text(state, source.Name, 44, y, 400, 20, state.Fonts.Bold);
		Text(state, source.Folder, 44, y + 22, 540, 18, state.Fonts.Body, RoleType::Muted, SS_LEFT | SS_NOPREFIX | SS_PATHELLIPSIS);

		std::wstring offers;
		bool useful = false;
		for (OfferType const & offer : source.Offers) {
			PackageType const * const package = data.Find_Package(offer.PackageId);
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
		Text(state, mismatch ? verify : L"Offers " + offers + L". " + verify + L".", 44, y + 42, 540, 18, state.Fonts.Body, RoleType::Muted, SS_LEFT | SS_NOPREFIX | SS_PATHELLIPSIS);

		if (!mismatch) {
			Button(state, L"Copy missing files", RowRight - 140, y + 4, 140, ActionType::CopySource, index, useful);
		}
		y += 68;
	}

	Icon(state, IconType::Folder, 6, y + 2);
	Text(state, L"Another folder", 44, y, 400, 20, state.Fonts.Bold);
	Text(state, L"Choose a folder that holds your game files, such as a copy on another drive.", 44, y + 22, 540, 18, state.Fonts.Body, RoleType::Muted);
	Button(state, L"Browse...", RowRight - 140, y + 2, 140, ActionType::Browse, 0);
	y += 56;

	state.ContentHeight = y + 10;
	Set_Scroll_Range(state);

	std::wstring const missing = Missing_Required_Names(state);
	EnableWindow(state.Play, missing.empty());
	SetWindowTextW(state.Status, missing.empty() ? L"" : (L"Play is unavailable: " + missing + L" missing. Copy them from a source above.").c_str());
	InvalidateRect(state.Window, nullptr, FALSE);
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


// Scrolls the pane just far enough to show a control the keyboard moved to.
void Ensure_Visible(WindowStateType & state, HWND control)
{
	RECT rect{};
	GetWindowRect(control, &rect);
	POINT top_left{rect.left, rect.top};
	POINT bottom_right{rect.right, rect.bottom};
	ScreenToClient(state.Pane, &top_left);
	ScreenToClient(state.Pane, &bottom_right);

	RECT client{};
	GetClientRect(state.Pane, &client);
	SCROLLINFO info{};
	info.cbSize = sizeof(info);
	info.fMask = SIF_POS;
	GetScrollInfo(state.Pane, SB_VERT, &info);

	int const margin = Scale(state, 8);
	if (top_left.y < 0) {
		Scroll_To(state, info.nPos + top_left.y - margin);
	} else if (bottom_right.y > client.bottom) {
		Scroll_To(state, info.nPos + bottom_right.y - client.bottom + margin);
	}
}


// Disables every row control except the button of the running job, which becomes Cancel.
void Begin_Job(WindowStateType & state, HWND button)
{
	state.Busy = true;
	state.CancelJob = false;

	for (HWND control : state.Controls) {
		EnableWindow(control, FALSE);
	}
	EnableWindow(state.Play, FALSE);
	if (button != nullptr) {
		SetWindowTextW(button, L"Cancel");
		EnableWindow(button, TRUE);
		state.Actions[GetDlgCtrlID(button)].Kind = ActionType::Cancel;
	}
}


void End_Job(WindowStateType & state)
{
	state.Busy = false;
	Refresh_Model(state);
	Build_Rows(state);
	if (state.CloseAfterJob) {
		state.Done = true;
	}
}


void Show_Progress(WindowStateType & state, HWND label, std::wstring const & stage, std::uint64_t done, std::uint64_t total)
{
	std::wstring text = stage;
	if (total != 0) {
		text += L" " + std::to_wstring(done * 100 / total) + L"%";
	}
	if (label != nullptr) {
		SetWindowTextW(label, text.c_str());
	}
	SetWindowTextW(state.Status, total != 0 ? (stage + L": " + Download_Size_Text(done) + L" of " + Download_Size_Text(total)).c_str() : stage.c_str());
	Pump();
}


void Run_Copy(WindowStateType & state, FoundSourceType const & source, OfferType const & offer, bool replace, HWND button, HWND label)
{
	DataType const & data = *state.Request->Data;
	Begin_Job(state, button);

	CopyOptionsType options;
	options.Cancelled = [&state]() { return state.CancelJob; };
	options.Progress = [&state, label](std::wstring const & name, std::uint64_t done, std::uint64_t total) {
		Show_Progress(state, label, L"Copying " + name, done, total);
	};

	std::wstring error;
	ResultType const result = Copy_Offer(data, offer, state.Request->Places.Install, replace, options, error);
	Log(state, L"Copy " + offer.PackageId + L" from " + source.Folder + (result == ResultType::Done ? L": done." : result == ResultType::Cancelled ? L": cancelled." : L": failed. " + error));
	End_Job(state);

	if (result == ResultType::Failed) {
		SetWindowTextW(state.Status, (L"The copy failed. " + error).c_str());
	}
}


void Copy_Package(WindowStateType & state, std::size_t index, HWND button, HWND label)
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
	Run_Copy(state, source, offer, status.State == StateType::UpdateAvailable, button, label);
}


void Copy_Source(WindowStateType & state, std::size_t index, HWND button)
{
	FoundSourceType const source = state.Sources[index];
	Begin_Job(state, button);

	std::vector<OfferType> todo;
	for (OfferType const & offer : source.Offers) {
		PackageStatusType const * const status = Package_Status(state, offer.PackageId);
		if (status != nullptr && status->State != StateType::Installed) {
			todo.push_back(offer);
		}
	}

	CopyOptionsType options;
	options.Cancelled = [&state]() { return state.CancelJob; };
	options.Progress = [&state](std::wstring const & name, std::uint64_t done, std::uint64_t total) {
		Show_Progress(state, nullptr, L"Copying " + name, done, total);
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
			Copy_Package(state, action.Index, button, action.Label);
			break;
		case ActionType::CopySource:
			Copy_Source(state, action.Index, button);
			break;
		case ActionType::None:
		case ActionType::Cancel:
			break;
	}
}


void Layout(WindowStateType & state)
{
	RECT client{};
	GetClientRect(state.Window, &client);
	int const pane_left = Scale(state, PanelInset + PaneMarginX);
	int const pane_top = Scale(state, HeaderHeight + PaneMarginY);
	int const pane_width = client.right - 2 * pane_left;
	int const pane_height = client.bottom - Scale(state, FooterHeight) - Scale(state, PaneMarginY) - pane_top;
	SetWindowPos(state.Pane, nullptr, pane_left, pane_top, pane_width, pane_height, SWP_NOZORDER);
	SetWindowPos(state.Play, nullptr, client.right - Scale(state, 16 + 160), client.bottom - Scale(state, 54), Scale(state, 160), Scale(state, 38), SWP_NOZORDER);
	SetWindowPos(state.Status, nullptr, Scale(state, 20), client.bottom - Scale(state, 54), client.right - Scale(state, 220), Scale(state, 38), SWP_NOZORDER);
	Set_Scroll_Range(state);
}


// The window behind its controls: the backdrop, the header and the panel that holds the pane.
void Paint(WindowStateType const & state, HDC dc, RECT const & client)
{
	uipaint::PaletteType const & colours = uipaint::Palette();
	uipaint::Fill(dc, client, colours.Ink);
	uipaint::Draw_Header(dc, state.Dpi, state.Fonts, IDI_OPENYR, L"OpenYR game files", L"Red Alert 2: Yuri's Revenge");

	int const line = std::max(1, Scale(state, 2) / 2 + (state.Dpi >= 144 ? 1 : 0));
	RECT const panel{Scale(state, PanelInset), Scale(state, HeaderHeight), client.right - Scale(state, PanelInset), client.bottom - Scale(state, FooterHeight)};
	uipaint::Draw_Frame(dc, panel, Scale(state, 14), colours.Edge, colours.Panel, line + 1);
}


void Draw_Item(WindowStateType & state, DRAWITEMSTRUCT const & item)
{
	uipaint::PaletteType const & colours = uipaint::Palette();
	if (item.CtlID == IdPlay) {
		uipaint::Draw_Button(item, state.Dpi, state.Fonts.Bold, colours.Ink, true);
		return;
	}

	auto const decor = state.Decor.find(static_cast<int>(item.CtlID));
	if (decor != state.Decor.end()) {
		if (decor->second.Kind == DecorType::Icon) {
			Draw_Icon(item, decor->second.Icon, state.Dpi);
		} else {
			Draw_Heading(item, state.Fonts.Caps, state.Dpi);
		}
		return;
	}

	if (state.Actions.count(static_cast<int>(item.CtlID)) != 0) {
		uipaint::Draw_Button(item, state.Dpi, state.Fonts.Body, colours.Panel, false);
	}
}


HBRUSH Colour_For(WindowStateType const & state, HDC dc, HWND control)
{
	uipaint::PaletteType const & colours = uipaint::Palette();
	if (control == state.Status) {
		return uipaint::Colour_Static(dc, colours.Ink, colours.TextHot);
	}
	auto const role = state.Roles.find(control);
	bool const muted = role != state.Roles.end() && role->second == RoleType::Muted;
	return uipaint::Colour_Static(dc, colours.Panel, muted ? colours.Muted : colours.Text);
}


LRESULT CALLBACK Pane_Procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	WindowStateType * const state = reinterpret_cast<WindowStateType *>(GetWindowLongPtrW(window, GWLP_USERDATA));

	switch (message) {
		case WM_ERASEBKGND: {
			RECT client{};
			GetClientRect(window, &client);
			uipaint::Fill(reinterpret_cast<HDC>(wparam), client, uipaint::Palette().Panel);
			return 1;
		}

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
		case WM_DRAWITEM:
		case WM_CTLCOLORSTATIC:
			// The controls report to the main window, which owns the actions and the colours.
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
		case WM_ERASEBKGND:
			return 1;

		case WM_PAINT: {
			PAINTSTRUCT paint{};
			HDC const dc = BeginPaint(window, &paint);
			if (state != nullptr) {
				RECT client{};
				GetClientRect(window, &client);

				// Drawn off screen and copied once, so a repaint does not flicker.
				HDC const memory = CreateCompatibleDC(dc);
				HBITMAP const bitmap = CreateCompatibleBitmap(dc, client.right, client.bottom);
				HGDIOBJ const old = SelectObject(memory, bitmap);
				Paint(*state, memory, client);
				BitBlt(dc, 0, 0, client.right, client.bottom, memory, 0, 0, SRCCOPY);
				SelectObject(memory, old);
				DeleteObject(bitmap);
				DeleteDC(memory);
			}
			EndPaint(window, &paint);
			return 0;
		}

		case WM_CTLCOLORSTATIC:
			if (state != nullptr) {
				return reinterpret_cast<LRESULT>(Colour_For(*state, reinterpret_cast<HDC>(wparam), reinterpret_cast<HWND>(lparam)));
			}
			break;

		case WM_COMMAND:
			if (state != nullptr && HIWORD(wparam) == BN_CLICKED) {
				int const id = LOWORD(wparam);
				if (id == IdPlay && !state->Busy) {
					state->Result.Play = true;
					state->Done = true;
				} else if (id == IdClose) {
					SendMessageW(window, WM_CLOSE, 0, 0);
				} else if (id >= IdFirstDynamic) {
					Handle_Action(*state, id);
				}
			}
			return 0;

		case WM_DRAWITEM:
			if (state != nullptr) {
				Draw_Item(*state, *reinterpret_cast<DRAWITEMSTRUCT const *>(lparam));
				return TRUE;
			}
			break;

		case WM_SIZE:
			if (state != nullptr && state->Pane != nullptr && wparam != SIZE_MINIMIZED) {
				Layout(*state);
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
	window.hbrBackground = nullptr;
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

	INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES};
	InitCommonControlsEx(&controls);
	OleInitialize(nullptr);

	WindowStateType state;
	state.Request = &request;
	state.Dpi = uipaint::Dpi_For_Window(nullptr);
	uipaint::Make_Fonts(state.Fonts, state.Dpi);

	Recover_Mod_Installs(*request.Data, request.Places);
	Refresh_Model(state);
	Detect(state);
	Refresh_Model(state);

	// A picture run is cloaked (drawn but not shown) and never takes the focus.
	bool const shot = !request.ScreenshotPath.empty();
	DWORD const style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
	DWORD const ex_style = WS_EX_CONTROLPARENT | (shot ? WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW : 0);
	RECT work{};
	SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);

	int client_height = Scale(state, request.Tall ? TallClientHeight : ClientHeight);
	SIZE size = uipaint::Window_Size_For_Client(Scale(state, ClientWidth), client_height, style, ex_style, state.Dpi);
	int const available = (work.bottom - work.top) - Scale(state, 20);
	if (size.cy > available && !shot) {
		client_height -= size.cy - available;
		size.cy = available;
	}
	int const width = size.cx;
	int const height = size.cy;
	int const left = work.left + ((work.right - work.left) - width) / 2;
	int const top = work.top + ((work.bottom - work.top) - height) / 2;

	state.Window = CreateWindowExW(ex_style, WindowClass, WindowTitle, style, left, top, width, height, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
	if (state.Window == nullptr) {
		uipaint::Free_Fonts(state.Fonts);
		return none;
	}
	SetWindowLongPtrW(state.Window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&state));
	uipaint::Dark_Title_Bar(state.Window);
	if (shot) {
		uipaint::Cloak_Window(state.Window);
	}
	uipaint::Fit_Client_Size(state.Window, Scale(state, ClientWidth), client_height);

	state.Pane = CreateWindowExW(WS_EX_CONTROLPARENT, PaneClass, L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_CLIPCHILDREN, 0, 0, 100, 100, state.Window, nullptr, GetModuleHandleW(nullptr), nullptr);
	SetWindowLongPtrW(state.Pane, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&state));
	uipaint::Dark_Scroll_Bars(state.Pane);
	state.Status = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 0, 0, 10, 10, state.Window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IdStatus)), GetModuleHandleW(nullptr), nullptr);
	SendMessageW(state.Status, WM_SETFONT, reinterpret_cast<WPARAM>(state.Fonts.Body), TRUE);
	state.Play = CreateWindowExW(0, L"BUTTON", L"Play OpenYR", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 10, 10, state.Window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IdPlay)), GetModuleHandleW(nullptr), nullptr);
	SendMessageW(state.Play, WM_SETFONT, reinterpret_cast<WPARAM>(state.Fonts.Bold), TRUE);
	uipaint::Make_Hover(state.Play);
	SendMessageW(state.Window, DM_SETDEFID, IdPlay, 0);

	Layout(state);
	Build_Rows(state);

	ShowWindow(state.Window, shot ? SW_SHOWNOACTIVATE : SW_SHOW);
	if (!shot) {
		SetForegroundWindow(state.Window);
		if (IsWindowEnabled(state.Play)) {
			SetFocus(state.Play);
		}
	}
	UpdateWindow(state.Window);

	bool shot_taken = !shot;
	int shot_delay = 0;
	HWND last_focus = nullptr;
	MSG message;
	while (!state.Done) {
		if (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
			if (message.message == WM_QUIT) {
				break;
			}
			// Enter presses the row button that has the focus; the owner-drawn buttons are not push buttons to the dialog code.
			HWND const pressed = GetFocus();
			if (message.message == WM_KEYDOWN && message.wParam == VK_RETURN && pressed != nullptr && GetParent(pressed) == state.Pane && IsWindowEnabled(pressed)) {
				SendMessageW(pressed, BM_CLICK, 0, 0);
				continue;
			}
			if (!IsDialogMessageW(state.Window, &message)) {
				TranslateMessage(&message);
				DispatchMessageW(&message);
			}

			HWND const focus = GetFocus();
			if (focus != last_focus && focus != nullptr && GetParent(focus) == state.Pane) {
				Ensure_Visible(state, focus);
			}
			last_focus = focus;
			continue;
		}

		if (!shot_taken && ++shot_delay > 20) {
			std::wstring error;
			if (!uipaint::Save_Window_Png(state.Window, request.ScreenshotPath, error)) {
				Log(state, L"The picture could not be saved: " + error);
			}
			shot_taken = true;
			state.Done = true;
		}
		MsgWaitForMultipleObjects(0, nullptr, FALSE, 50, QS_ALLINPUT);
	}

	DestroyWindow(state.Window);
	uipaint::Free_Fonts(state.Fonts);
	OleUninitialize();
	return state.Result;
}

}
