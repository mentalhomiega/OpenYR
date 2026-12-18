/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "setup_wizard.h"

#include "resource.h"
#include "setup_names.h"
#include "setup_log.h"
#include "setup_system.h"
#include "ui_paint.h"

#include <commctrl.h>
#include <objbase.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <wincodec.h>

#include <algorithm>
#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>

#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 0x00000002
#endif

namespace setup {
namespace {

wchar_t const * const WindowClass = L"OpenYRSetupWindow";
wchar_t const * const AppTitle = L"OpenYR Setup";

enum ControlIdType
{
	IdNext = 1001,
	IdBack,
	IdCancel,
	IdBrowseFind,
	IdBrowseLocation,
	IdFindList,
	IdLocationEdit,
	IdDesktop,
	IdStart,
	IdDeleteData,
	IdShowLog,
	IdProgressBar,
	IdSendReport,
};

enum class PageType
{
	Welcome,
	Find,
	Location,
	Progress,
	Done,
	UninstallConfirm,
	UninstallDone,
	Failed,
	Count,
};

// The file each page is saved as when /SHOTDIR is given, in the order the pages are shown.
wchar_t const * const PageNames[] = {
	L"1-welcome",
	L"2-find",
	L"3-location",
	L"4-progress",
	L"5-done",
	L"u1-uninstall-confirm",
	L"u2-uninstall-done",
	L"6-failed",
};

// Layout in pixels at 96 dpi, scaled to the monitor's dpi when the window is made.
int const ClientWidth = 640;
int const ClientHeight = 428;

// The panel that holds the page, and the row of buttons under it.
RECT const PanelRect = {16, 60, 624, 360};
int const ButtonTop = 378;
int const ButtonHeight = 34;


// A static control reads '&' as a mnemonic, so each one is doubled to show as written.
void Set_Text(HWND control, std::wstring const & text)
{
	std::wstring escaped;
	escaped.reserve(text.size());
	for (wchar_t character : text) {
		escaped += character;
		if (character == L'&') {
			escaped += L'&';
		}
	}
	SetWindowTextW(control, escaped.c_str());
}


class ComScopeType
{
	public:
		ComScopeType(void) : Initialized(false)
		{
			Initialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
		}

		~ComScopeType(void)
		{
			if (Initialized) {
				CoUninitialize();
			}
		}

		ComScopeType(ComScopeType const &) = delete;
		ComScopeType & operator = (ComScopeType const &) = delete;

	private:
		bool Initialized;
};


/*
 * A folder picker, or false when the player cancels it or the dialog cannot be shown.
 */
bool Pick_Folder(HWND owner, std::wstring const & title, std::wstring & folder)
{
	ComScopeType com;

	IFileOpenDialog * dialog = nullptr;
	if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog)))) {
		return(false);
	}

	bool picked = false;
	FILEOPENDIALOGOPTIONS options = 0;
	if (SUCCEEDED(dialog->GetOptions(&options)) && SUCCEEDED(dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM))) {
		dialog->SetTitle(title.c_str());
		if (SUCCEEDED(dialog->Show(owner))) {
			IShellItem * item = nullptr;
			if (SUCCEEDED(dialog->GetResult(&item))) {
				PWSTR path = nullptr;
				if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path != nullptr) {
					folder = Normalize_Path(path);
					CoTaskMemFree(path);
					picked = true;
				}
				item->Release();
			}
		}
	}

	dialog->Release();
	return(picked);
}


void Schedule_Removal(std::wstring const & folder, std::wstring const & self)
{
	// The uninstaller stays on disk when its path would change meaning inside the cmd.exe line below.
	if (!Is_Safe_For_Cmd(folder) || !Is_Safe_For_Cmd(self)) {
		return;
	}

	wchar_t system[MAX_PATH] = {};
	GetSystemDirectoryW(system, MAX_PATH);

	std::wstring const command = std::wstring(L"/d /v:off /s /c \"ping -n 3 127.0.0.1 >nul & del /f /q \"") + self + L"\" & rmdir \"" + folder + L"\"\"";
	std::wstring line = std::wstring(system) + L"\\cmd.exe " + command;
	std::vector<wchar_t> buffer(line.begin(), line.end());
	buffer.push_back(L'\0');

	STARTUPINFOW startup{};
	startup.cb = sizeof(startup);
	PROCESS_INFORMATION process{};
	// CREATE_NO_WINDOW alone: with DETACHED_PROCESS the shell has no console at all, so Windows opens a visible one
	// for the ping it starts.
	if (CreateProcessW(nullptr, buffer.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process)) {
		CloseHandle(process.hThread);
		CloseHandle(process.hProcess);
	}
}


class WizardType
{
	public:
		WizardType(AppOptionsType & options);
		~WizardType(void);

		int Run(void);

		LRESULT Handle(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

	private:
		bool Create_Window(void);
		void Create_Pages(void);
		HWND Add_Control(PageType page, wchar_t const * kind, wchar_t const * text, DWORD style, int x, int y, int width, int height, int id = 0);
		void Place_Title_And_Body(PageType page, wchar_t const * title);
		int Scale(int value) const;
		void Apply_Dpi(int dpi);
		void Paint(HDC dc, RECT const &client);
		bool Handle_Key(MSG const &message);
		void Show_Failed(std::wstring const &error);
		void Draw_Item(DRAWITEMSTRUCT const &item);
		HBRUSH Colour_For(HDC dc, HWND control, bool edit);
		bool Is_Check(HWND control) const;
		int Step_Index(void) const;

		void Show_Page(PageType page);
		void Set_Buttons(void);
		void Refresh_Page_Text(void);
		void Refresh_Location_Status(void);

		void On_Next(void);
		void On_Back(void);
		void On_Cancel(void);
		void On_Browse_Find(void);
		void On_Browse_Location(void);
		void On_Install(void);
		void On_Uninstall(void);
		void On_Finish(void);
		void Report(int percent, std::wstring const & line);
		void Pump_Messages(void);
		void Shot_Tick(void);
		void Capture(PageType page);

		std::wstring Selected_Yuri(void) const;
		std::wstring Location_Folder(void) const;
		void Add_Yuri(std::wstring const & folder, std::wstring const & source);

		AppOptionsType & Options;
		std::vector<CandidateType> Candidates;
		std::wstring Yuri;
		InstalledType Before;

		HWND Window;
		HWND Title[static_cast<int>(PageType::Count)];
		HWND Body[static_cast<int>(PageType::Count)];
		std::vector<HWND> Controls[static_cast<int>(PageType::Count)];
		HWND Back;
		HWND Next;
		HWND Cancel;
		HWND FindList;
		HWND FindStatus;
		HWND LocationEdit;
		HWND LocationStatus;
		HWND DesktopCheck;
		HWND StartCheck;
		HWND DeleteDataCheck;
		HWND ProgressBar;
		HWND ShowLog;
		HWND SendReport;
		struct PlacedType
		{
			HWND Control;
			RECT Rect;
		};
		std::vector<PlacedType> Placed;
		bool LocationOk;
		std::wstring LogFile;
		uipaint::FontsType Fonts;
		PageType Page;
		bool Busy;
		bool Shot_Done;
		bool Shot_Progress;
		int ExitCode;
		int Dpi;
		std::wstring Left_Behind;
};


LRESULT CALLBACK Window_Procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	if (message == WM_NCCREATE) {
		CREATESTRUCTW const * create = reinterpret_cast<CREATESTRUCTW const *>(lparam);
		SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
	}

	WizardType * wizard = reinterpret_cast<WizardType *>(GetWindowLongPtrW(window, GWLP_USERDATA));
	if (wizard != nullptr && message != WM_NCCREATE && message != WM_CREATE) {
		return(wizard->Handle(window, message, wparam, lparam));
	}
	return(DefWindowProcW(window, message, wparam, lparam));
}


WizardType::WizardType(AppOptionsType & options)
	: Options(options), Window(nullptr), Back(nullptr), Next(nullptr), Cancel(nullptr), FindList(nullptr),
	  FindStatus(nullptr), LocationEdit(nullptr), LocationStatus(nullptr), DesktopCheck(nullptr), StartCheck(nullptr),
	  DeleteDataCheck(nullptr), ProgressBar(nullptr), ShowLog(nullptr), SendReport(nullptr), LocationOk(true), Page(PageType::Welcome),
	  Busy(false), Shot_Done(false), Shot_Progress(false), ExitCode(0), Dpi(96)
{
	for (int index = 0; index < static_cast<int>(PageType::Count); index++) {
		Title[index] = nullptr;
		Body[index] = nullptr;
	}
}


WizardType::~WizardType(void)
{
	uipaint::Free_Fonts(Fonts);
}


int WizardType::Scale(int value) const
{
	return(uipaint::Scale(value, Dpi));
}


bool WizardType::Create_Window(void)
{
	WNDCLASSEXW cls{};
	cls.cbSize = sizeof(cls);
	cls.lpfnWndProc = Window_Procedure;
	cls.hInstance = GetModuleHandleW(nullptr);
	cls.hIcon = LoadIconW(cls.hInstance, MAKEINTRESOURCEW(IDI_OPENYR));
	cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	cls.hbrBackground = nullptr;
	cls.lpszClassName = WindowClass;
	RegisterClassExW(&cls);

	DWORD const style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
	Window = CreateWindowExW(0, WindowClass, AppTitle, style, CW_USEDEFAULT, CW_USEDEFAULT, 100, 100, nullptr, nullptr, cls.hInstance, this);
	if (Window == nullptr) {
		return(false);
	}

	// The window is made at the system's size, then sized and centred for the dpi of the monitor it opened on.
	Dpi = uipaint::Dpi_For_Window(Window);
	SIZE const size = uipaint::Window_Size_For_Client(Scale(ClientWidth), Scale(ClientHeight), style, 0, Dpi);
	RECT work{};
	SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
	SetWindowPos(Window, nullptr, work.left + ((work.right - work.left) - size.cx) / 2, work.top + ((work.bottom - work.top) - size.cy) / 2,
		size.cx, size.cy, SWP_NOZORDER | SWP_NOACTIVATE);
	uipaint::Dark_Title_Bar(Window);

	uipaint::Make_Fonts(Fonts, Dpi);
	Create_Pages();
	return(true);
}


HWND WizardType::Add_Control(PageType page, wchar_t const * kind, wchar_t const * text, DWORD style, int x, int y, int width, int height, int id)
{
	HWND const control = CreateWindowExW(0, kind, text, WS_CHILD | style, Scale(x), Scale(y), Scale(width), Scale(height),
		Window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
	SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(Fonts.Body), TRUE);
	if ((style & BS_OWNERDRAW) != 0 && wcscmp(kind, L"BUTTON") == 0) {
		uipaint::Make_Hover(control);
	}
	Placed.push_back({control, RECT{x, y, x + width, y + height}});
	Controls[static_cast<int>(page)].push_back(control);
	return(control);
}


void WizardType::Place_Title_And_Body(PageType page, wchar_t const * title)
{
	int const index = static_cast<int>(page);

	Title[index] = Add_Control(page, L"STATIC", title, SS_LEFT, 40, 74, 560, 32);
	SendMessageW(Title[index], WM_SETFONT, reinterpret_cast<WPARAM>(Fonts.Title), TRUE);

	Body[index] = Add_Control(page, L"STATIC", L"", SS_LEFT, 40, 122, 560, 180);
}


void WizardType::Create_Pages(void)
{
	DWORD const push = BS_OWNERDRAW | WS_TABSTOP;
	DWORD const check = BS_OWNERDRAW | WS_TABSTOP;

	// Welcome: a short statement of what the setup does, and nothing to choose.
	Place_Title_And_Body(PageType::Welcome, L"Set up OpenYR");

	// Find: the Yuri's Revenge installs the search found, or a folder to browse to.
	Place_Title_And_Body(PageType::Find, L"Find Yuri's Revenge");
	FindList = Add_Control(PageType::Find, L"LISTBOX", L"", WS_VSCROLL | WS_TABSTOP | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS, 44, 174, 552, 100, IdFindList);
	SendMessageW(FindList, LB_SETITEMHEIGHT, 0, uipaint::Row_Height(Dpi));
	Add_Control(PageType::Find, L"BUTTON", L"Browse...", push, 40, 284, 130, 30, IdBrowseFind);
	FindStatus = Add_Control(PageType::Find, L"STATIC", L"", SS_LEFT, 40, 320, 560, 34);

	// Location: where OpenYR goes, the desktop shortcut, and what an install here would do.
	Place_Title_And_Body(PageType::Location, L"Where to install OpenYR");
	Add_Control(PageType::Location, L"STATIC", L"Install folder", SS_LEFT, 40, 184, 300, 18);
	LocationEdit = Add_Control(PageType::Location, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL, 50, 213, 420, 20, IdLocationEdit);
	Add_Control(PageType::Location, L"BUTTON", L"Browse...", push, 492, 206, 108, 32, IdBrowseLocation);
	DesktopCheck = Add_Control(PageType::Location, L"BUTTON", L"Create a desktop shortcut", check, 40, 250, 560, 24, IdDesktop);
	uipaint::Set_Checked(DesktopCheck, true);
	LocationStatus = Add_Control(PageType::Location, L"STATIC", L"", SS_LEFT, 40, 284, 560, 68, IdLocationEdit + 100);

	// Progress: the step being done and the bar.
	Place_Title_And_Body(PageType::Progress, L"Installing OpenYR");
	ProgressBar = Add_Control(PageType::Progress, L"STATIC", L"", SS_OWNERDRAW, 40, 190, 560, 30, IdProgressBar);

	// Done: what was installed, and whether to start the game.
	Place_Title_And_Body(PageType::Done, L"OpenYR is installed");
	StartCheck = Add_Control(PageType::Done, L"BUTTON", L"Start OpenYR", check, 40, 316, 560, 24, IdStart);
	uipaint::Set_Checked(StartCheck, true);
	uipaint::Set_Checked(DesktopCheck, Options.Desktop);

	// Uninstall: a confirmation with the one choice about the player's own files.
	Place_Title_And_Body(PageType::UninstallConfirm, L"Uninstall OpenYR");
	DeleteDataCheck = Add_Control(PageType::UninstallConfirm, L"BUTTON", L"Also delete my settings, saves and Debug log (default: keep them)", check, 40, 300, 560, 40, IdDeleteData);

	Place_Title_And_Body(PageType::UninstallDone, L"OpenYR is removed");

	// The error page: what failed, the log, and a way to send it.
	Place_Title_And_Body(PageType::Failed, L"OpenYR could not be installed");
	ShowLog = Add_Control(PageType::Failed, L"BUTTON", L"Show log", push, 40, 316, 130, 32, IdShowLog);
	SendReport = Add_Control(PageType::Failed, L"BUTTON", L"Send report", push, 180, 316, 130, 32, IdSendReport);

	// The buttons are shared by every page.
	int const widths = 104;
	int const gap = 8;
	int const right = ClientWidth - 16;
	struct ButtonSpecType { HWND * Target; wchar_t const * Text; int Id; };
	ButtonSpecType const specs[] = {
		{&Back, L"Back", IdBack}, {&Next, L"Next", IdNext}, {&Cancel, L"Cancel", IdCancel},
	};
	int left = right - 3 * widths - 2 * gap;
	for (ButtonSpecType const & spec : specs) {
		*spec.Target = CreateWindowExW(0, L"BUTTON", spec.Text, WS_CHILD | push, Scale(left), Scale(ButtonTop), Scale(widths), Scale(ButtonHeight), Window,
			reinterpret_cast<HMENU>(static_cast<INT_PTR>(spec.Id)), GetModuleHandleW(nullptr), nullptr);
		SendMessageW(*spec.Target, WM_SETFONT, reinterpret_cast<WPARAM>(Fonts.Bold), TRUE);
		uipaint::Make_Hover(*spec.Target);
		Placed.push_back({*spec.Target, RECT{left, ButtonTop, left + widths, ButtonTop + ButtonHeight}});
		left += widths + gap;
	}
}


void WizardType::Apply_Dpi(int dpi)
{
	Dpi = dpi;
	uipaint::Free_Fonts(Fonts);
	uipaint::Make_Fonts(Fonts, Dpi);

	for (PlacedType const & placed : Placed) {
		SetWindowPos(placed.Control, nullptr, Scale(placed.Rect.left), Scale(placed.Rect.top), Scale(placed.Rect.right - placed.Rect.left),
			Scale(placed.Rect.bottom - placed.Rect.top), SWP_NOZORDER | SWP_NOACTIVATE);
		bool title = false;
		for (HWND heading : Title) {
			title = title || heading == placed.Control;
		}
		bool const button = placed.Control == Back || placed.Control == Next || placed.Control == Cancel;
		SendMessageW(placed.Control, WM_SETFONT, reinterpret_cast<WPARAM>(title ? Fonts.Title : (button ? Fonts.Bold : Fonts.Body)), TRUE);
	}
	SendMessageW(FindList, LB_SETITEMHEIGHT, 0, uipaint::Row_Height(Dpi));
	InvalidateRect(Window, nullptr, TRUE);
}


bool WizardType::Is_Check(HWND control) const
{
	return(control == DesktopCheck || control == StartCheck || control == DeleteDataCheck);
}


// The step the page belongs to in the trail at the top of the window.
int WizardType::Step_Index(void) const
{
	switch (Page) {
		case PageType::Welcome: return(0);
		case PageType::Find: return(1);
		case PageType::Location: return(2);
		case PageType::Progress: return(Options.Uninstall ? 1 : 3);
		case PageType::Failed: return(3);
		case PageType::Done: return(4);
		case PageType::UninstallConfirm: return(0);
		case PageType::UninstallDone: return(2);
		default: return(0);
	}
}


HBRUSH WizardType::Colour_For(HDC dc, HWND control, bool edit)
{
	uipaint::PaletteType const & colours = uipaint::Palette();
	if (edit) {
		return(uipaint::Colour_Static(dc, colours.Field, colours.Text));
	}
	for (HWND heading : Title) {
		if (heading == control) {
			return(uipaint::Colour_Static(dc, colours.Panel, colours.TextHot));
		}
	}
	if (control == FindStatus) {
		return(uipaint::Colour_Static(dc, colours.Panel, colours.Muted));
	}
	if (control == LocationStatus && !LocationOk) {
		return(uipaint::Colour_Static(dc, colours.Panel, colours.TextHot));
	}
	return(uipaint::Colour_Static(dc, colours.Panel, colours.Text));
}


/*
 * The window behind its controls: the backdrop, the header with the step trail, the page's panel, and the frames of the
 * text field and the list. The controls on top paint themselves.
 */
void WizardType::Paint(HDC dc, RECT const & client)
{
	uipaint::PaletteType const & colours = uipaint::Palette();
	int const line = std::max(1, Scale(2) / 2 + (Dpi >= 144 ? 1 : 0));
	uipaint::Fill(dc, client, colours.Ink);

	// The header: the icon, the name and the steps.
	HICON const icon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_OPENYR), IMAGE_ICON, Scale(32), Scale(32), LR_DEFAULTCOLOR));
	if (icon != nullptr) {
		DrawIconEx(dc, Scale(16), Scale(12), icon, Scale(32), Scale(32), 0, nullptr, DI_NORMAL);
		DestroyIcon(icon);
	}
	RECT name{Scale(58), Scale(11), Scale(300), Scale(29)};
	uipaint::Draw_Caps(dc, Options.Uninstall ? L"OpenYR Uninstall" : L"OpenYR Setup", name, Fonts.Bold, colours.TextHot, Dpi);
	RECT sub{Scale(58), Scale(28), Scale(300), Scale(46)};
	SelectObject(dc, Fonts.Body);
	SetBkMode(dc, TRANSPARENT);
	SetTextColor(dc, colours.Muted);
	DrawTextW(dc, L"Red Alert 2: Yuri's Revenge", -1, &sub, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);

	std::vector<std::wstring> steps = {L"Welcome", L"Game", L"Folder", L"Install", L"Done"};
	if (Options.Uninstall) {
		steps = {L"Confirm", L"Remove", L"Done"};
	}
	int const current = Step_Index();
	SelectObject(dc, Fonts.Caps);
	int const spacing = std::max(1, Scale(1));
	SetTextCharacterExtra(dc, spacing);
	std::vector<int> widths;
	int total = 0;
	int const glyph = Scale(16);
	int const between = Scale(16);
	for (std::wstring const & step : steps) {
		std::wstring upper = step;
		CharUpperBuffW(upper.data(), static_cast<DWORD>(upper.size()));
		SIZE extent{};
		GetTextExtentPoint32W(dc, upper.c_str(), static_cast<int>(upper.size()), &extent);
		widths.push_back(glyph + extent.cx);
		total += widths.back() + (total == 0 ? 0 : between);
	}
	SetTextCharacterExtra(dc, 0);
	int x = Scale(ClientWidth - 16) - total;
	int const middle = Scale(24);
	for (std::size_t index = 0; index < steps.size(); index++) {
		int const step = static_cast<int>(index);
		RECT mark{x, middle - Scale(5), x + Scale(11), middle + Scale(6)};
		COLORREF text = colours.Muted;
		HFONT font = Fonts.Caps;
		if (step < current) {
			// A tick: this step is done.
			uipaint::Draw_Check_Mark(dc, mark, colours.Muted, line + 1);
		} else if (step == current) {
			// A solid pointer and an underline: the step the setup is at.
			POINT const arrow[] = {{mark.left, mark.top}, {mark.right, middle}, {mark.left, mark.bottom}};
			HGDIOBJ const old_pen = SelectObject(dc, GetStockObject(NULL_PEN));
			HGDIOBJ const old_brush = SelectObject(dc, uipaint::Brush(colours.AccentStrong));
			Polygon(dc, arrow, 3);
			SelectObject(dc, old_brush);
			SelectObject(dc, old_pen);
			text = colours.TextHot;
			RECT underline{x, middle + Scale(11), x + widths[index], middle + Scale(11) + std::max(2, Scale(2))};
			uipaint::Fill(dc, underline, colours.AccentStrong);
		} else {
			// A hollow square: still to come.
			uipaint::Draw_Frame(dc, mark, 0, colours.DisabledText, CLR_NONE, line);
			text = colours.DisabledText;
		}
		RECT label{x + glyph, middle - Scale(9), x + widths[index], middle + Scale(9)};
		uipaint::Draw_Caps(dc, steps[index], label, font, text, Dpi, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
		x += widths[index] + between;
	}

	// The panel and the rule under the title.
	RECT const panel{Scale(PanelRect.left), Scale(PanelRect.top), Scale(PanelRect.right), Scale(PanelRect.bottom)};
	uipaint::Draw_Frame(dc, panel, Scale(14), colours.Edge, colours.Panel, line + 1);
	RECT rule{Scale(40), Scale(112), Scale(600), Scale(112) + std::max(1, Scale(1))};
	uipaint::Fill(dc, rule, colours.EdgeDim);

	if (Page == PageType::Location) {
		RECT field{Scale(40), Scale(206), Scale(480), Scale(238)};
		uipaint::Draw_Field(dc, field, GetFocus() == LocationEdit, Dpi);
	} else if (Page == PageType::Find) {
		RECT field{Scale(40), Scale(170), Scale(600), Scale(278)};
		uipaint::Draw_Field(dc, field, GetFocus() == FindList, Dpi);
	}
}


void WizardType::Draw_Item(DRAWITEMSTRUCT const & item)
{
	uipaint::PaletteType const & colours = uipaint::Palette();
	switch (item.CtlID) {
		case IdNext:
			uipaint::Draw_Button(item, Dpi, Fonts.Bold, colours.Ink, true);
			break;
		case IdBack:
		case IdCancel:
			uipaint::Draw_Button(item, Dpi, Fonts.Bold, colours.Ink, false);
			break;
		case IdBrowseFind:
		case IdBrowseLocation:
		case IdShowLog:
		case IdSendReport:
			uipaint::Draw_Button(item, Dpi, Fonts.Body, colours.Panel, false);
			break;
		case IdDesktop:
		case IdStart:
		case IdDeleteData:
			uipaint::Draw_Check(item, Dpi, Fonts.Body, colours.Panel);
			break;
		case IdFindList:
			uipaint::Draw_List_Row(item, Dpi, Fonts.Body);
			break;
		case IdProgressBar:
			uipaint::Draw_Progress(item, Dpi, Fonts.Bold, colours.Panel);
			break;
		default:
			break;
	}
}


/*
 * Enter presses the button that has the focus, or Next when the focus is on something else; Escape presses Cancel.
 * Tab and the arrow keys are left to IsDialogMessage.
 */
bool WizardType::Handle_Key(MSG const & message)
{
	if (message.message != WM_KEYDOWN || (message.wParam != VK_RETURN && message.wParam != VK_ESCAPE)) {
		return(false);
	}
	HWND const focus = GetFocus();
	if (focus != Window && !IsChild(Window, focus)) {
		return(false);
	}

	HWND target = message.wParam == VK_ESCAPE ? Cancel : Next;
	if (message.wParam == VK_RETURN) {
		int const id = GetDlgCtrlID(focus);
		bool const is_button = id == IdBack || id == IdNext || id == IdCancel || id == IdBrowseFind || id == IdBrowseLocation || id == IdShowLog || id == IdSendReport;
		if (is_button && IsWindowEnabled(focus)) {
			target = focus;
		}
	}
	if (IsWindowEnabled(target) && IsWindowVisible(target)) {
		SendMessageW(target, BM_CLICK, 0, 0);
	}
	return(true);
}


void WizardType::Show_Failed(std::wstring const & error)
{
	std::wstring text = error;
	std::wstring const log = Log_Path();
	if (!log.empty() && text.find(log) == std::wstring::npos) {
		text += L"\r\n\r\nThe install log lists every step with the Windows error code:\r\n" + log;
	}
	LogFile = log;
	Set_Text(Body[static_cast<int>(PageType::Failed)], text);
	EnableWindow(SendReport, GetFileAttributesW((Options.Folder + L"\\OpenYR.exe").c_str()) != INVALID_FILE_ATTRIBUTES);
	Show_Page(PageType::Failed);
}


void WizardType::Show_Page(PageType page)
{
	Page = page;
	for (int index = 0; index < static_cast<int>(PageType::Count); index++) {
		for (HWND control : Controls[index]) {
			ShowWindow(control, index == static_cast<int>(page) ? SW_SHOW : SW_HIDE);
		}
	}

	// The buttons stay on every page, so they are shown here.
	ShowWindow(Next, SW_SHOW);
	ShowWindow(Back, SW_SHOW);
	ShowWindow(Cancel, SW_SHOW);

	Refresh_Page_Text();
	Set_Buttons();

	// The focus starts where the page's one choice is, so the keyboard works from the first key.
	HWND focus = Next;
	if (page == PageType::Find && IsWindowEnabled(FindList)) {
		focus = FindList;
	} else if (page == PageType::Location) {
		focus = LocationEdit;
	} else if (page == PageType::Failed) {
		focus = ShowLog;
	}
	if (!Busy && IsWindowEnabled(focus)) {
		SetFocus(focus);
	}
	InvalidateRect(Window, nullptr, FALSE);
	UpdateWindow(Window);
	Pump_Messages();
}


void WizardType::Set_Buttons(void)
{
	bool const working = Busy;
	bool const finished = Page == PageType::Done || Page == PageType::UninstallDone;

	EnableWindow(Back, !working && (Page == PageType::Find || Page == PageType::Location));
	EnableWindow(Cancel, !working);
	EnableWindow(Next, !working && (Page != PageType::Location || LocationOk));

	wchar_t const * next_text = L"Next";
	if (Page == PageType::Location) {
		next_text = L"Install";
	} else if (Page == PageType::UninstallConfirm) {
		next_text = L"Uninstall";
	} else if (Page == PageType::Failed) {
		next_text = L"Try again";
	} else if (finished) {
		next_text = L"Finish";
	}
	Set_Text(Next, next_text);
	Set_Text(Cancel, finished || Page == PageType::Failed ? L"Close" : L"Cancel");
}


void WizardType::Refresh_Page_Text(void)
{
	std::wstring const folder = Location_Folder();
	int const index = static_cast<int>(Page);

	switch (Page) {
		case PageType::Welcome:
			Set_Text(Body[index],
				L"This sets up OpenYR, an open-source rebuild of Red Alert 2: Yuri's Revenge.\r\n\r\n"
				L"OpenYR does not include the game. You need your own copy of Yuri's Revenge. "
				L"This setup does not change that copy: OpenYR reads the game's files from it.\r\n\r\n"
				L"OpenYR is installed into its own folder. The setup needs no administrator rights and writes "
				L"nothing into your Yuri's Revenge folder. Your settings and saves stay in OpenYR's folder, so an "
				L"update keeps them.");
			break;

		case PageType::Find:
			if (Candidates.empty()) {
				Set_Text(Body[index],
					L"No Yuri's Revenge install was found in the registry, the default Steam, Origin or EA App "
					L"folders, or the Steam libraries. Browse to the folder that holds ra2md.mix and ra2.mix.");
			} else {
				Set_Text(Body[index],
					L"Choose the Yuri's Revenge install that OpenYR reads its game files from. OpenYR only reads "
					L"them: your Yuri's Revenge folder is not changed.");
			}
			{
				std::wstring const chosen = Selected_Yuri();
				if (chosen.empty()) {
					Set_Text(FindStatus, L"No folder chosen yet.");
				} else {
					std::wstring source;
					for (CandidateType const & candidate : Candidates) {
						if (Same_Path(candidate.Folder, chosen)) {
							source = candidate.Source;
						}
					}
					std::wstring const how = source.empty() || source == L"given with /YR=" ? std::wstring(L"") : L" (found through " + source + L")";
					Set_Text(FindStatus, (L"Selected: " + chosen + how).c_str());
				}
			}
			break;

		case PageType::Location:
			{
				std::wstring summary = L"Yuri's Revenge found at " + Yuri + L"; OpenYR will be installed to " + folder + L"; your Yuri's Revenge folder is not changed.";
				Set_Text(Body[index], summary.c_str());
			}
			Refresh_Location_Status();
			break;

		case PageType::Progress:
			Set_Text(Title[index], Options.Uninstall ? L"Removing OpenYR" : (Before.Present ? L"Updating OpenYR" : L"Installing OpenYR"));
			Set_Text(Body[index], L"Working. This takes a few seconds.");
			uipaint::Set_Progress(ProgressBar, 0);
			break;

		case PageType::Done:
			{
				std::wstring const build = Options.Files.empty() ? std::wstring() : Package_Build(Options.Files).Build;
				std::wstring text;
				if (Before.Present) {
					text = L"OpenYR was updated from build " + (Before.Build.empty() ? std::wstring(L"unknown") : Before.Build) + L" to build " + (build.empty() ? std::wstring(L"unknown") : build) + L" in " + folder + L".";
				} else {
					text = L"OpenYR build " + (build.empty() ? std::wstring(L"unknown") : build) + L" is installed in " + folder + L".";
				}
				text += L"\r\n\r\nYour settings and saves are in " + folder + L"\\user. Your Yuri's Revenge folder " + Yuri + L" was not changed.";
				if (!Log_Path().empty()) {
					text += L"\r\n\r\nThe install log is " + Log_Path() + L".";
				}
				Set_Text(Title[index], Before.Present ? L"OpenYR is updated" : L"OpenYR is installed");
				Set_Text(Body[index], text.c_str());
			}
			break;

		case PageType::UninstallConfirm:
			Set_Text(Body[index],
				(L"OpenYR will be removed from " + folder + L": its program files, its shortcuts and its entry in "
				 L"Apps & Features. Your Yuri's Revenge folder " + Yuri + L" is not changed.\r\n\r\n"
				 L"Your settings and saves in " + folder + L"\\user are kept unless you tick the box below.").c_str());
			break;

		case PageType::UninstallDone:
			{
				std::wstring text = L"OpenYR was removed from " + folder + L".\r\n\r\n";
				if (Options.DeleteData) {
					text += L"Your settings, saves and Debug log were deleted.";
				} else {
					text += L"Your settings and saves were kept in " + folder + L"\\user. Install OpenYR again to use them.";
				}
				text += L"\r\n\r\nYour Yuri's Revenge folder " + Yuri + L" was not changed.";
				if (!Left_Behind.empty()) {
					text += L"\r\n\r\nSome files could not be removed: " + Left_Behind;
				}
				Set_Text(Body[index], text.c_str());
			}
			break;

		default:
			break;
	}
}


void WizardType::Refresh_Location_Status(void)
{
	std::wstring const folder = Location_Folder();
	InstalledType const here = Read_Installed(folder);

	std::wstring const build = Options.Files.empty() ? std::wstring() : Package_Build(Options.Files).Build;
	std::wstring text;
	if (here.Present) {
		text = L"OpenYR build " + (here.Build.empty() ? std::wstring(L"unknown") : here.Build) + L" is installed here. It will be updated to build " + (build.empty() ? std::wstring(L"unknown") : build) + L". Your settings and saves in " + folder + L"\\user are kept.";
	} else {
		text = L"A new install. Settings and saves will be kept in " + folder + L"\\user.";
	}

	std::wstring const problem = Check_Install_Folder(folder, Yuri);
	LocationOk = problem.empty();
	if (!problem.empty()) {
		text = L"Cannot install here.\r\n" + problem;
	} else {
		text = L"Ready to install.\r\n" + text;
	}
	Set_Text(LocationStatus, text.c_str());
	if (Page == PageType::Location) {
		EnableWindow(Next, !Busy && LocationOk);
	}
	InvalidateRect(LocationStatus, nullptr, TRUE);
}


std::wstring WizardType::Selected_Yuri(void) const
{
	if (FindList == nullptr) {
		return(std::wstring());
	}

	LRESULT const index = SendMessageW(FindList, LB_GETCURSEL, 0, 0);
	if (index == LB_ERR || index < 0 || static_cast<std::size_t>(index) >= Candidates.size()) {
		return(std::wstring());
	}
	return(Candidates[static_cast<std::size_t>(index)].Folder);
}


std::wstring WizardType::Location_Folder(void) const
{
	if (LocationEdit == nullptr) {
		return(std::wstring());
	}

	int const length = GetWindowTextLengthW(LocationEdit);
	std::wstring text(static_cast<std::size_t>(length), L'\0');
	if (length > 0) {
		GetWindowTextW(LocationEdit, text.data(), length + 1);
	}
	return(Normalize_Path(text));
}


void WizardType::Add_Yuri(std::wstring const & folder, std::wstring const & source)
{
	CandidateType candidate;
	candidate.Folder = folder;
	candidate.Source = source;
	Candidates.push_back(candidate);

	SendMessageW(FindList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(folder.c_str()));
}


int WizardType::Run(void)
{
	if (!Create_Window()) {
		return(1);
	}

	std::vector<CandidateType> found = Find_Yuri_Installs(FindOptionsType());
	Candidates.clear();
	for (CandidateType const & candidate : found) {
		Add_Yuri(candidate.Folder, candidate.Source);
	}

	// A folder given with /YR= is selected, and listed if the search did not find it.
	if (!Options.Yuri.empty()) {
		std::wstring const given = Normalize_Path(Options.Yuri);
		std::size_t index = 0;
		while (index < Candidates.size() && !Same_Path(Candidates[index].Folder, given)) {
			index++;
		}
		if (index == Candidates.size()) {
			Add_Yuri(given, L"given with /YR=");
		}
		for (index = 0; index < Candidates.size(); index++) {
			if (Same_Path(Candidates[index].Folder, given)) {
				SendMessageW(FindList, LB_SETCURSEL, static_cast<WPARAM>(index), 0);
				break;
			}
		}
	} else if (!Candidates.empty()) {
		SendMessageW(FindList, LB_SETCURSEL, 0, 0);
	}

	SetWindowTextW(LocationEdit, (Options.Folder.empty() ? Default_Install_Folder() : Normalize_Path(Options.Folder)).c_str());

	if (Options.Uninstall) {
		Yuri = Read_Installed(Options.Folder).Yuri;
		Show_Page(PageType::UninstallConfirm);
	} else {
		if (!Options.HasPackage) {
			MessageBoxW(nullptr, L"This setup has no OpenYR package inside it. Download the setup again, or build it with scripts\\package_modern.ps1.", AppTitle, MB_ICONERROR | MB_OK);
			DestroyWindow(Window);
			return(1);
		}
		Show_Page(PageType::Welcome);
	}

	ShowWindow(Window, SW_SHOW);
	UpdateWindow(Window);

	if (!Options.ShotFolder.empty()) {
		SetTimer(Window, 1, 700, nullptr);
	}

	MSG message{};
	while (GetMessageW(&message, nullptr, 0, 0) > 0) {
		if (Handle_Key(message) || IsDialogMessageW(Window, &message)) {
			continue;
		}
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}

	return(ExitCode);
}


LRESULT WizardType::Handle(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
		case WM_ERASEBKGND:
			return(1);

		case WM_PAINT:
			{
				PAINTSTRUCT paint{};
				HDC const dc = BeginPaint(window, &paint);
				RECT client{};
				GetClientRect(window, &client);

				// Drawn off screen and copied once, so a page change does not flicker.
				HDC const memory = CreateCompatibleDC(dc);
				HBITMAP const bitmap = CreateCompatibleBitmap(dc, client.right, client.bottom);
				HGDIOBJ const old = SelectObject(memory, bitmap);
				Paint(memory, client);
				BitBlt(dc, 0, 0, client.right, client.bottom, memory, 0, 0, SRCCOPY);
				SelectObject(memory, old);
				DeleteObject(bitmap);
				DeleteDC(memory);
				EndPaint(window, &paint);
			}
			return(0);

		case WM_CTLCOLORSTATIC:
			return(reinterpret_cast<LRESULT>(Colour_For(reinterpret_cast<HDC>(wparam), reinterpret_cast<HWND>(lparam), false)));

		case WM_CTLCOLOREDIT:
			return(reinterpret_cast<LRESULT>(Colour_For(reinterpret_cast<HDC>(wparam), reinterpret_cast<HWND>(lparam), true)));

		case WM_CTLCOLORLISTBOX:
			return(reinterpret_cast<LRESULT>(uipaint::Colour_Static(reinterpret_cast<HDC>(wparam), uipaint::Palette().Field, uipaint::Palette().Text)));

		case WM_MEASUREITEM:
			{
				MEASUREITEMSTRUCT * const item = reinterpret_cast<MEASUREITEMSTRUCT *>(lparam);
				if (item->CtlType == ODT_LISTBOX) {
					item->itemHeight = static_cast<UINT>(uipaint::Row_Height(Dpi));
					return(TRUE);
				}
			}
			break;

		case WM_DRAWITEM:
			Draw_Item(*reinterpret_cast<DRAWITEMSTRUCT const *>(lparam));
			return(TRUE);

		case WM_DPICHANGED:
			if (GetEnvironmentVariableW(L"OPENYR_UI_DPI", nullptr, 0) == 0) {
				RECT const * const suggested = reinterpret_cast<RECT const *>(lparam);
				Apply_Dpi(static_cast<int>(LOWORD(wparam)));
				SetWindowPos(window, nullptr, suggested->left, suggested->top, suggested->right - suggested->left, suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
			}
			return(0);

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IdNext:
					On_Next();
					return(0);
				case IdBack:
					On_Back();
					return(0);
				case IdCancel:
					On_Cancel();
					return(0);
				case IdBrowseFind:
					On_Browse_Find();
					return(0);
				case IdBrowseLocation:
					On_Browse_Location();
					return(0);
				case IdDesktop:
				case IdStart:
				case IdDeleteData:
					uipaint::Toggle_Check(reinterpret_cast<HWND>(lparam));
					return(0);
				case IdShowLog:
					if (!LogFile.empty()) {
						ShellExecuteW(window, L"open", L"notepad.exe", (L"\"" + LogFile + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
					}
					return(0);
				case IdSendReport:
					{
						// The launcher of an earlier install sends the log; it asks before it uploads anything.
						std::wstring const launcher = Options.Folder + L"\\OpenYR.exe";
						ShellExecuteW(window, L"open", launcher.c_str(), L"/SENDLOG", Options.Folder.c_str(), SW_SHOWNORMAL);
					}
					return(0);
				case IdLocationEdit:
					if (HIWORD(wparam) == EN_CHANGE && Page == PageType::Location) {
						Refresh_Location_Status();
					} else if (HIWORD(wparam) == EN_SETFOCUS || HIWORD(wparam) == EN_KILLFOCUS) {
						InvalidateRect(window, nullptr, FALSE);
					}
					return(0);
				case IdFindList:
					if (HIWORD(wparam) == LBN_SELCHANGE) {
						Refresh_Page_Text();
					} else if (HIWORD(wparam) == LBN_SETFOCUS || HIWORD(wparam) == LBN_KILLFOCUS) {
						InvalidateRect(window, nullptr, FALSE);
					}
					return(0);
				default:
					break;
			}
			break;

		case WM_TIMER:
			if (wparam == 1) {
				Shot_Tick();
			}
			return(0);

		case WM_CLOSE:
			if (Busy) {
				return(0);
			}
			DestroyWindow(window);
			return(0);

		case WM_DESTROY:
			PostQuitMessage(0);
			return(0);

		default:
			break;
	}
	return(DefWindowProcW(window, message, wparam, lparam));
}


void WizardType::On_Next(void)
{
	switch (Page) {
		case PageType::Welcome:
			Show_Page(PageType::Find);
			break;

		case PageType::Find:
			{
				std::wstring const chosen = Selected_Yuri();
				if (chosen.empty() || !Is_Yuri_Folder(chosen)) {
					MessageBoxW(Window, L"Choose a Yuri's Revenge folder: one that holds ra2md.mix and ra2.mix.", AppTitle, MB_ICONWARNING | MB_OK);
					return;
				}
				Yuri = chosen;
				Show_Page(PageType::Location);
			}
			break;

		case PageType::Location:
			On_Install();
			break;

		case PageType::Done:
			On_Finish();
			break;

		case PageType::UninstallConfirm:
			On_Uninstall();
			break;

		case PageType::UninstallDone:
			On_Finish();
			break;
		case PageType::Failed:
			Show_Page(PageType::Location);
			break;

		default:
			break;
	}
}


void WizardType::On_Back(void)
{
	if (Page == PageType::Location) {
		Show_Page(PageType::Find);
	} else if (Page == PageType::Find) {
		Show_Page(PageType::Welcome);
	}
}


void WizardType::On_Cancel(void)
{
	if (Page == PageType::Failed) {
		ExitCode = 1;
		DestroyWindow(Window);
		return;
	}
	if (Page == PageType::Done || Page == PageType::UninstallDone) {
		On_Finish();
		return;
	}

	ExitCode = 3;
	DestroyWindow(Window);
}


void WizardType::On_Browse_Find(void)
{
	std::wstring folder;
	if (!Pick_Folder(Window, L"Choose the Yuri's Revenge folder", folder)) {
		return;
	}

	if (!Is_Yuri_Folder(folder)) {
		MessageBoxW(Window, (L"That folder does not hold ra2md.mix and ra2.mix:\r\n\r\n" + folder).c_str(), AppTitle, MB_ICONWARNING |	// The page already shows the problem, in plain words, and keeps Install off.
	if (!problem.empty()) {
		return;
	}

	for (std::size_t index = 0; index < Candidates.size(); index++) {
		if (Same_Path(Candidates[index].Folder, folder)) {
			SendMessageW(FindList, LB_SETCURSEL, static_cast<WPARAM>(index), 0);
			Refresh_Page_Text();
			return;
		}
	}

	Add_Yuri(folder, L"");
	SendMessageW(FindList, LB_SETCURSEL, static_cast<WPARAM>(Candidates.size() - 1), 0);
	Refresh_Page_Text();
}


void WizardType::On_Browse_Location(void)
{
	std::wstring folder;
	if (!Pick_Folder(Window, L"Choose the folder for OpenYR", folder)) {
		return;
	}

	SetWindowTextW(LocationEdit, folder.c_str());
}


void WizardType::On_Install(void)
{
	std::wstring const folder = Location_Folder();
	std::wstring const problem = Check_Install_Folder(folder, Yuri);
	if (!problem.empty()) {
		MessageBoxW(Window, problem.c_str(), AppTitle, MB_ICONWARNING | MB_OK);
		return;
	}

	Before = Read_Installed(folder);
	bool const desktop = uipaint::Is_Checked(DesktopCheck);
	Options.Folder = folder;
	Options.Desktop = desktop;

	Busy = true;
	Show_Page(PageType::Progress);

	InstallType request;
	request.Yuri = Yuri;
	request.Folder = folder;
	request.Desktop = desktop;
	request.UninstallerSource = Options.Self;
	request.UninstallerBytes = Options.StubBytes;

	std::wstring error;
	bool const ok = Install_Package(request, Options.Files, [this](int percent, std::wstring const & line) {
		Report(percent, line);
	}, error);
	Busy = false;

	if (!ok) {
		ExitCode = 1;
		Show_Failed(error);
		return;
	}| MB_OK);
		Show_Page(PageType::Location);
		return;
	}

	Show_Page(PageType::Done);
}


void WizardType::On_Uninstall(void)
{
	std::wstring const folder = Options.Folder;
	Busy = true;
	Show_Page(PageType::Progress);

	UninstallType request;
	request.Folder = folder;
	request.DeleteData = uipaint::Is_Checked(DeleteDataCheck);
	Options.DeleteData = request.DeleteData;

	std::wstring error;
	std::vector<std::wstring> left;
	bool const ok = Uninstall_Package(request, [this](int percent, std::wstring const & line) {
		Report(percent, line);
	}, error, left);
	Busy = false;

	// The uninstaller itself is still running, so it is the one file that is expected to remain.
	std::wstring remaining;
	for (std::wstring const & name : left) {
		if (_wcsicmp(name.c_str(), L"Uninstall OpenYR.exe") == 0) {
			continue;
		}
		remaining += (remaining.empty() ? L"" : L", ") + name;
	}
	Left_Behind = remaining;

	if (!ok && !error.empty()) {
		MessageBoxW(Window, error.c_str(), AppTitle, MB_ICONERROR | MB_OK);
	}
	Show_Page(PageType::UninstallDone);
}


void WizardType::On_Finish(void)
{
	if (Page == PageType::Done) {
		if (uipaint::Is_Checked(StartCheck)) {
			std::wstring error;
			if (!Launch_Game(Options.Folder, error)) {
				MessageBoxW(Window, error.c_str(), AppTitle, MB_ICONERROR | MB_OK);
			}
		}
	}

	if (Page == PageType::UninstallDone && Options.RunsFromInstall) {
		Schedule_Removal(Options.Folder, Options.Self);
	}

	DestroyWindow(Window);
}


void WizardType::Report(int percent, std::wstring const & line)
{
	if (!line.empty()) {
		Set_Text(Body[static_cast<int>(Page)], line.c_str());
	}
	if (percent >= 0) {
		uipaint::Set_Progress(ProgressBar, percent);
	}

	// The window is painted before anything reads it, so a saved page shows the bar and the line.
	RedrawWindow(Window, nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN | RDW_INVALIDATE);
	Pump_Messages();

	if (!Options.ShotFolder.empty() && !Shot_Progress && percent >= 50) {
		Shot_Progress = true;
		Capture(PageType::Progress);
	}
}


void WizardType::Pump_Messages(void)
{
	MSG message{};
	while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
		TranslateMessage(&message);
		DispatchMessageW(&message);
	}
}


void WizardType::Capture(PageType page)
{
	std::wstring error;
	wchar_t const * name = PageNames[static_cast<int>(page)];
	if (page == PageType::Progress && Options.Uninstall) {
		name = L"u3-uninstall-progress";
	}
	std::wstring const path = Options.ShotFolder + L"\\" + name + L".png";
	Make_Folders(Options.ShotFolder);
	if (!Save_Window_Png(Window, path, error)) {
		Log_Line(Options.LogFile, L"Screenshot failed: " + error);
	}
}


/*
 * With /SHOTDIR the window walks its pages by itself, saving each one as it is shown. The install
 * runs during the Install page, which is why its progress is saved at half way.
 */
void WizardType::Shot_Tick(void)
{
	if (Busy || Shot_Done) {
		return;
	}

	if (Page == PageType::Progress) {
		return;
	}

	Capture(Page);

	if (Page == PageType::Done) {
		// The error page is shown once with a sample message, so it is saved too.
		Show_Failed(L"Could not put the game files in C:\\Games\\OpenYR (Windows error 5: Access is denied) while replacing OpenYRGame.exe. A program may be holding the file open.");
		Capture(PageType::Failed);
		Shot_Done = true;
		DestroyWindow(Window);
		return;
	}

	// The uninstall ends through its finish step, so a copy running from the install folder removes itself.
	if (Page == PageType::UninstallDone) {
		Shot_Done = true;
		On_Finish();
		return;
	}

	On_Next();
}

}


int Run_Window(AppOptionsType & options)
{
	WizardType wizard(options);
	return(wizard.Run());
}


bool Save_Window_Png(HWND window, std::wstring const & path, std::wstring & error)
{
	RECT client{};
	GetClientRect(window, &client);
	int const width = client.right - client.left;
	int const height = client.bottom - client.top;
	if (width <= 0 || height <= 0) {
		error = L"The window has no size.";
		return(false);
	}

	HDC const screen = GetDC(window);
	HDC const memory = CreateCompatibleDC(screen);
	HBITMAP const bitmap = CreateCompatibleBitmap(screen, width, height);
	HGDIOBJ const old = SelectObject(memory, bitmap);
	PrintWindow(window, memory, PW_CLIENTONLY | PW_RENDERFULLCONTENT);
	SelectObject(memory, old);
	DeleteDC(memory);
	ReleaseDC(window, screen);

	ComScopeType com;
	IWICImagingFactory * factory = nullptr;
	if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)))) {
		DeleteObject(bitmap);
		error = L"Windows Imaging Component is not available.";
		return(false);
	}

	bool ok = false;
	IWICBitmap * wic = nullptr;
	IWICStream * stream = nullptr;
	IWICBitmapEncoder * encoder = nullptr;
	IWICBitmapFrameEncode * frame = nullptr;
	IPropertyBag2 * options = nullptr;

	if (SUCCEEDED(factory->CreateBitmapFromHBITMAP(bitmap, nullptr, WICBitmapIgnoreAlpha, &wic))
		&& SUCCEEDED(factory->CreateStream(&stream))
		&& SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE))
		&& SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder))
		&& SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache))
		&& SUCCEEDED(encoder->CreateNewFrame(&frame, &options))
		&& SUCCEEDED(frame->Initialize(options))
		&& SUCCEEDED(frame->SetSize(static_cast<UINT>(width), static_cast<UINT>(height)))) {
		WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGR;
		ok = SUCCEEDED(frame->SetPixelFormat(&format))
			&& SUCCEEDED(frame->WriteSource(wic, nullptr))
			&& SUCCEEDED(frame->Commit())
			&& SUCCEEDED(encoder->Commit());
	}

	if (!ok) {
		error = L"Could not save " + path;
	}

	if (options != nullptr) options->Release();
	if (frame != nullptr) frame->Release();
	if (encoder != nullptr) encoder->Release();
	if (stream != nullptr) stream->Release();
	if (wic != nullptr) wic->Release();
	factory->Release();
	DeleteObject(bitmap);
	return(ok);
}


void Schedule_Self_Removal(std::wstring const & folder, std::wstring const & self)
{
	Schedule_Removal(folder, self);
}

}
