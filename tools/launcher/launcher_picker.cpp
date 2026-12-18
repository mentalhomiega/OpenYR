/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "launcher_system.h"

#include "resource.h"
#include "ui_paint.h"

#include <algorithm>
#include <cwchar>

namespace launcher {
namespace {

wchar_t const * const PickerClass = L"OpenYRLauncherModPicker";
wchar_t const * const PickerTitle = L"OpenYR";

enum ControlIdType {
	IdList = 100,
	IdDescription,
	IdAsk,
	IdContent,
	IdPrompt,
	IdCaption,
	IdPlay = IDOK,
	IdCancel = IDCANCEL,
};

// Layout in pixels at 96 dpi.
int const ClientWidth = 520;
int const ClientHeight = 470;
RECT const PanelRect = {16, 60, 504, 410};
RECT const ListRect = {40, 104, 480, 272};

struct PickerStateType
{
	ModPickerRequestType * Request = nullptr;
	HWND List = nullptr;
	HWND Description = nullptr;
	HWND Ask = nullptr;
	uipaint::FontsType Fonts;
	bool Done = false;
	bool Play = false;
	int Dpi = 96;
};


int Scale(PickerStateType const & state, int value)
{
	return uipaint::Scale(value, state.Dpi);
}


int Selected_Row(HWND list)
{
	LRESULT const row = SendMessageW(list, LB_GETCURSEL, 0, 0);
	return row == LB_ERR ? -1 : static_cast<int>(row);
}


void Show_Description(PickerStateType & state)
{
	int const row = Selected_Row(state.List);
	if (row >= 0 && row < static_cast<int>(state.Request->Descriptions.size())) {
		// A static control reads '&' as a mnemonic, so each one is doubled.
		std::wstring text;
		for (wchar_t character : state.Request->Descriptions[row]) {
			text += character;
			if (character == L'&') {
				text += L'&';
			}
		}
		SetWindowTextW(state.Description, text.c_str());
	} else {
		SetWindowTextW(state.Description, L"");
	}
}


void Finish(PickerStateType & state, bool play, bool content = false)
{
	int const row = Selected_Row(state.List);
	if ((play || content) && row >= 0) {
		state.Request->Selected = row;
	}
	state.Request->DontAskAgain = uipaint::Is_Checked(state.Ask);
	state.Request->OpenContent = content;
	state.Play = play && row >= 0;
	state.Done = true;
}


HWND Add_Control(PickerStateType & state, HWND parent, wchar_t const * type, wchar_t const * text, DWORD style, int x, int y, int width, int height, int id, HFONT font)
{
	HWND const control = CreateWindowExW(0, type, text, WS_CHILD | WS_VISIBLE | style,
		Scale(state, x), Scale(state, y), Scale(state, width), Scale(state, height),
		parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
	if (control != nullptr) {
		SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
		if ((style & BS_OWNERDRAW) != 0 && wcscmp(type, L"BUTTON") == 0) {
			uipaint::Make_Hover(control);
		}
	}
	return control;
}


bool Create_Controls(PickerStateType & state, HWND window)
{
	ModPickerRequestType const & request = *state.Request;
	DWORD const push = BS_OWNERDRAW | WS_TABSTOP;

	Add_Control(state, window, L"STATIC", L"Choose what to play. OpenYR remembers your choice.", SS_LEFT, 40, 76, 440, 20, IdPrompt, state.Fonts.Body);
	state.List = Add_Control(state, window, L"LISTBOX", L"", WS_VSCROLL | WS_TABSTOP | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS, ListRect.left + 4, ListRect.top + 4, ListRect.right - ListRect.left - 8, ListRect.bottom - ListRect.top - 8, IdList, state.Fonts.Body);
	Add_Control(state, window, L"STATIC", L"Description", SS_LEFT, 40, 284, 440, 18, IdCaption, state.Fonts.Bold);
	state.Description = Add_Control(state, window, L"STATIC", L"", SS_LEFT, 40, 306, 440, 56, IdDescription, state.Fonts.Body);
	state.Ask = Add_Control(state, window, L"BUTTON", L"Do not ask again (turn it back on in the game under Options, Mods)", push, 40, 368, 440, 30, IdAsk, state.Fonts.Body);
	if (request.ContentButton) {
		Add_Control(state, window, L"BUTTON", L"Game files...", push, 16, 424, 140, 34, IdContent, state.Fonts.Body);
	}
	Add_Control(state, window, L"BUTTON", L"Play", push | WS_GROUP, 270, 424, 112, 34, IdPlay, state.Fonts.Bold);
	Add_Control(state, window, L"BUTTON", L"Cancel", push, 392, 424, 112, 34, IdCancel, state.Fonts.Bold);

	if (state.List == nullptr || state.Description == nullptr || state.Ask == nullptr) {
		return false;
	}

	SendMessageW(state.List, LB_SETITEMHEIGHT, 0, uipaint::Row_Height(state.Dpi));
	uipaint::Dark_Scroll_Bars(state.List);
	for (std::wstring const & name : request.Names) {
		SendMessageW(state.List, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name.c_str()));
	}

	int const selected = (request.Selected >= 0 && request.Selected < static_cast<int>(request.Names.size())) ? request.Selected : 0;
	SendMessageW(state.List, LB_SETCURSEL, static_cast<WPARAM>(selected), 0);
	uipaint::Set_Checked(state.Ask, request.DontAskAgain);

	Show_Description(state);
	return true;
}


// The window behind its controls: the backdrop, the header, the panel and the frame of the list.
void Paint(PickerStateType const & state, HDC dc, RECT const & client)
{
	uipaint::PaletteType const & colours = uipaint::Palette();
	uipaint::Fill(dc, client, colours.Ink);
	uipaint::Draw_Header(dc, state.Dpi, state.Fonts, IDI_OPENYR, L"OpenYR", L"Red Alert 2: Yuri's Revenge");

	int const line = std::max(1, Scale(state, 2) / 2 + (state.Dpi >= 144 ? 1 : 0));
	RECT const panel{Scale(state, PanelRect.left), Scale(state, PanelRect.top), Scale(state, PanelRect.right), Scale(state, PanelRect.bottom)};
	uipaint::Draw_Frame(dc, panel, Scale(state, 14), colours.Edge, colours.Panel, line + 1);

	RECT const field{Scale(state, ListRect.left), Scale(state, ListRect.top), Scale(state, ListRect.right), Scale(state, ListRect.bottom)};
	uipaint::Draw_Field(dc, field, GetFocus() == state.List, state.Dpi);
}


void Draw_Item(PickerStateType & state, DRAWITEMSTRUCT const & item)
{
	uipaint::PaletteType const & colours = uipaint::Palette();
	switch (item.CtlID) {
		case IdPlay:
			uipaint::Draw_Button(item, state.Dpi, state.Fonts.Bold, colours.Panel, true);
			break;
		case IdCancel:
			uipaint::Draw_Button(item, state.Dpi, state.Fonts.Bold, colours.Panel, false);
			break;
		case IdContent:
			uipaint::Draw_Button(item, state.Dpi, state.Fonts.Body, colours.Panel, false);
			break;
		case IdAsk:
			uipaint::Draw_Check(item, state.Dpi, state.Fonts.Body, colours.Panel);
			break;
		case IdList:
			uipaint::Draw_List_Row(item, state.Dpi, state.Fonts.Body);
			break;
		default:
			break;
	}
}


HBRUSH Colour_For(HDC dc, HWND control)
{
	uipaint::PaletteType const & colours = uipaint::Palette();
	int const id = GetDlgCtrlID(control);
	if (id == IdCaption) {
		return uipaint::Colour_Static(dc, colours.Panel, colours.Caption);
	}
	return uipaint::Colour_Static(dc, colours.Panel, id == IdDescription ? colours.Muted : colours.Text);
}


LRESULT CALLBACK Picker_Procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	PickerStateType * state = reinterpret_cast<PickerStateType *>(GetWindowLongPtrW(window, GWLP_USERDATA));

	switch (message) {
		case WM_ERASEBKGND:
			return 1;

		case WM_PAINT: {
			PAINTSTRUCT paint{};
			HDC const dc = BeginPaint(window, &paint);
			if (state != nullptr) {
				RECT client{};
				GetClientRect(window, &client);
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
			return reinterpret_cast<LRESULT>(Colour_For(reinterpret_cast<HDC>(wparam), reinterpret_cast<HWND>(lparam)));

		case WM_CTLCOLORLISTBOX:
			return reinterpret_cast<LRESULT>(uipaint::Colour_Static(reinterpret_cast<HDC>(wparam), uipaint::Palette().Field, uipaint::Palette().Text));

		case WM_MEASUREITEM: {
			MEASUREITEMSTRUCT * const item = reinterpret_cast<MEASUREITEMSTRUCT *>(lparam);
			if (state != nullptr && item->CtlType == ODT_LISTBOX) {
				item->itemHeight = static_cast<UINT>(uipaint::Row_Height(state->Dpi));
				return TRUE;
			}
			break;
		}

		case WM_DRAWITEM:
			if (state != nullptr) {
				Draw_Item(*state, *reinterpret_cast<DRAWITEMSTRUCT const *>(lparam));
				return TRUE;
			}
			break;

		case WM_COMMAND:
			if (state == nullptr) {
				return 0;
			}
			if (LOWORD(wparam) == IdList) {
				if (HIWORD(wparam) == LBN_SELCHANGE) {
					Show_Description(*state);
				} else if (HIWORD(wparam) == LBN_DBLCLK && Selected_Row(state->List) >= 0) {
					Finish(*state, true);
				} else if (HIWORD(wparam) == LBN_SETFOCUS || HIWORD(wparam) == LBN_KILLFOCUS) {
					InvalidateRect(window, nullptr, FALSE);
				}
			} else if (HIWORD(wparam) == BN_CLICKED) {
				if (LOWORD(wparam) == IdPlay) {
					Finish(*state, true);
				} else if (LOWORD(wparam) == IdContent) {
					Finish(*state, false, true);
				} else if (LOWORD(wparam) == IdCancel) {
					Finish(*state, false);
				} else if (LOWORD(wparam) == IdAsk) {
					uipaint::Toggle_Check(reinterpret_cast<HWND>(lparam));
				}
			}
			return 0;

		case WM_CLOSE:
			if (state != nullptr) {
				Finish(*state, false);
			}
			return 0;

		default:
			break;
	}

	return DefWindowProcW(window, message, wparam, lparam);
}

}


bool Show_Mod_Picker(ModPickerRequestType & request)
{
	if (request.Names.empty() || request.Names.size() != request.Descriptions.size()) {
		return false;
	}

	static bool registered = false;
	if (!registered) {
		WNDCLASSEXW cls{};
		cls.cbSize = sizeof(cls);
		cls.lpfnWndProc = Picker_Procedure;
		cls.hInstance = GetModuleHandleW(nullptr);
		cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		cls.hIcon = LoadIconW(cls.hInstance, MAKEINTRESOURCEW(IDI_OPENYR));
		cls.hbrBackground = nullptr;
		cls.lpszClassName = PickerClass;
		registered = RegisterClassExW(&cls) != 0;
		if (!registered) {
			return false;
		}
	}

	PickerStateType state;
	state.Request = &request;
	state.Dpi = uipaint::Dpi_For_Window(nullptr);
	uipaint::Make_Fonts(state.Fonts, state.Dpi);

	DWORD const style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
	SIZE const size = uipaint::Window_Size_For_Client(Scale(state, ClientWidth), Scale(state, ClientHeight), style, WS_EX_CONTROLPARENT, state.Dpi);
	int const left = (GetSystemMetrics(SM_CXSCREEN) - size.cx) / 2;
	int const top = (GetSystemMetrics(SM_CYSCREEN) - size.cy) / 3;

	HWND const window = CreateWindowExW(WS_EX_CONTROLPARENT, PickerClass, PickerTitle, style, left, top, size.cx, size.cy, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
	if (window == nullptr) {
		uipaint::Free_Fonts(state.Fonts);
		return false;
	}

	SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&state));
	uipaint::Dark_Title_Bar(window);
	uipaint::Fit_Client_Size(window, Scale(state, ClientWidth), Scale(state, ClientHeight));
	if (!Create_Controls(state, window)) {
		DestroyWindow(window);
		uipaint::Free_Fonts(state.Fonts);
		return false;
	}
	SendMessageW(window, DM_SETDEFID, IdPlay, 0);

	ShowWindow(window, SW_SHOW);
	SetForegroundWindow(window);
	SetFocus(state.List);

	MSG message;
	while (!state.Done && GetMessageW(&message, nullptr, 0, 0) > 0) {
		// Enter presses the button that has the focus, or Play from the list; the owner-drawn buttons are not push buttons to the dialog code.
		if (message.message == WM_KEYDOWN && message.wParam == VK_RETURN) {
			HWND const focus = GetFocus();
			int const id = focus != nullptr ? GetDlgCtrlID(focus) : 0;
			if (id == IdContent || id == IdCancel || id == IdAsk || id == IdPlay) {
				SendMessageW(focus, BM_CLICK, 0, 0);
			} else {
				SendMessageW(GetDlgItem(window, IdPlay), BM_CLICK, 0, 0);
			}
			continue;
		}
		if (!IsDialogMessageW(window, &message)) {
			TranslateMessage(&message);
			DispatchMessageW(&message);
		}
	}

	DestroyWindow(window);
	uipaint::Free_Fonts(state.Fonts);
	return state.Play;
}

}
