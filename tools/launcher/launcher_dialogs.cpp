/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "launcher_system.h"

#include <commctrl.h>

/*
 * The launcher's dialogs. They need version 6 of the common controls, which only a program whose manifest names it
 * loads, so they have a file of their own: OpenYRGame.exe links the rest of launcher_system.h without that manifest.
 */
namespace launcher {
namespace {

wchar_t const * const AppTitle = L"OpenYR";
wchar_t const * const ProgressClass = L"OpenYRLauncherProgress";

bool Silent_Run = false;


LRESULT CALLBACK Progress_Procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	// The window has no close button, but Alt+F4 must not destroy it while the update runs.
	if (message == WM_CLOSE) {
		return 0;
	}
	return DefWindowProcW(window, message, wparam, lparam);
}

}


void Set_Silent(bool silent)
{
	Silent_Run = silent;
}


bool Ask_Update(std::wstring const & question)
{
	if (Silent_Run) {
		return false;
	}

	TASKDIALOG_BUTTON const buttons[] = {
		{IDYES, L"Yes"},
		{IDNO, L"Not now"},
	};

	TASKDIALOGCONFIG config{};
	config.cbSize = sizeof(config);
	config.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION;
	config.dwCommonButtons = 0;
	config.pszWindowTitle = AppTitle;
	config.pszMainIcon = TD_INFORMATION_ICON;
	config.pszMainInstruction = question.c_str();
	config.pButtons = buttons;
	config.cButtons = 2;
	config.nDefaultButton = IDYES;

	int chosen = IDNO;
	if (FAILED(TaskDialogIndirect(&config, &chosen, nullptr, nullptr))) {
		// Without the dialog the answer is no; the launcher must not update unasked.
		return false;
	}
	return chosen == IDYES;
}


bool Ask_Send(std::wstring const & instruction, std::wstring const & content, std::wstring const & detail, std::wstring const & yes_label, std::wstring const & no_label)
{
	if (Silent_Run) {
		return false;
	}

	TASKDIALOG_BUTTON const buttons[] = {
		{IDYES, yes_label.c_str()},
		{IDNO, no_label.c_str()},
	};

	TASKDIALOGCONFIG config{};
	config.cbSize = sizeof(config);
	config.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_EXPAND_FOOTER_AREA | TDF_SIZE_TO_CONTENT;
	config.pszWindowTitle = AppTitle;
	config.pszMainIcon = TD_INFORMATION_ICON;
	config.pszMainInstruction = instruction.c_str();
	config.pszContent = content.c_str();
	config.pszExpandedInformation = detail.c_str();
	config.pszCollapsedControlText = L"Show what is sent";
	config.pszExpandedControlText = L"Hide what is sent";
	config.pButtons = buttons;
	config.cButtons = 2;
	config.nDefaultButton = IDNO;

	int chosen = IDNO;
	if (FAILED(TaskDialogIndirect(&config, &chosen, nullptr, nullptr))) {
		return false;
	}
	return chosen == IDYES;
}


void Show_Message(std::wstring const & text, bool is_error)
{
	if (Silent_Run) {
		return;
	}
	MessageBoxW(nullptr, text.c_str(), AppTitle, MB_OK | (is_error ? MB_ICONERROR : MB_ICONINFORMATION) | MB_TOPMOST);
}


ProgressWindowType::ProgressWindowType(void)
	: Window(nullptr), Line(nullptr), Bar(nullptr), Font(nullptr)
{
}


ProgressWindowType::~ProgressWindowType(void)
{
	Close();
}


bool ProgressWindowType::Create(std::wstring const & title)
{
	static bool registered = false;
	if (!registered) {
		WNDCLASSEXW cls{};
		cls.cbSize = sizeof(cls);
		cls.lpfnWndProc = Progress_Procedure;
		cls.hInstance = GetModuleHandleW(nullptr);
		cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
		cls.lpszClassName = ProgressClass;
		registered = RegisterClassExW(&cls) != 0;
		if (!registered) {
			return false;
		}
	}

	HDC const screen = GetDC(nullptr);
	int const dpi = GetDeviceCaps(screen, LOGPIXELSY);
	ReleaseDC(nullptr, screen);
	auto scale = [dpi](int value) { return MulDiv(value, dpi, 96); };

	RECT frame{0, 0, scale(440), scale(120)};
	AdjustWindowRectEx(&frame, WS_OVERLAPPED | WS_CAPTION, FALSE, 0);
	Window = CreateWindowExW(0, ProgressClass, title.c_str(), WS_OVERLAPPED | WS_CAPTION,
		CW_USEDEFAULT, CW_USEDEFAULT, frame.right - frame.left, frame.bottom - frame.top, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
	if (Window == nullptr) {
		return false;
	}

	Font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
	Line = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT, scale(16), scale(16), scale(408), scale(20), Window, nullptr, GetModuleHandleW(nullptr), nullptr);
	Bar = CreateWindowExW(0, PROGRESS_CLASSW, L"", WS_CHILD | WS_VISIBLE, scale(16), scale(50), scale(408), scale(18), Window, nullptr, GetModuleHandleW(nullptr), nullptr);
	SendMessageW(Line, WM_SETFONT, reinterpret_cast<WPARAM>(Font), TRUE);
	SendMessageW(Bar, PBM_SETRANGE32, 0, 100);

	ShowWindow(Window, SW_SHOW);
	UpdateWindow(Window);
	Pump();
	return true;
}


void ProgressWindowType::Set_Line(std::wstring const & text)
{
	if (Line != nullptr) {
		SetWindowTextW(Line, text.c_str());
	}
	Pump();
}


void ProgressWindowType::Set_Percent(int percent)
{
	if (Bar == nullptr) {
		return;
	}

	bool const marquee = percent < 0;
	LONG_PTR style = GetWindowLongPtrW(Bar, GWL_STYLE);
	style = marquee ? (style | PBS_MARQUEE) : (style & ~static_cast<LONG_PTR>(PBS_MARQUEE));
	SetWindowLongPtrW(Bar, GWL_STYLE, style);
	SendMessageW(Bar, PBM_SETMARQUEE, marquee ? TRUE : FALSE, 30);
	if (!marquee) {
		SendMessageW(Bar, PBM_SETPOS, static_cast<WPARAM>(percent > 100 ? 100 : percent), 0);
	}
	Pump();
}


void ProgressWindowType::Pump(void)
{
	Pump_Messages();
}


void ProgressWindowType::Close(void)
{
	if (Window != nullptr) {
		DestroyWindow(Window);
		Window = nullptr;
		Line = nullptr;
		Bar = nullptr;
	}
}

}
