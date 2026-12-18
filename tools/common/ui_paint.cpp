/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui_paint.h"

#include <commctrl.h>
#include <objbase.h>
#include <wincodec.h>

#include <algorithm>
#include <cwchar>
#include <map>
#include <vector>

namespace uipaint {
namespace {

wchar_t const * const PropChecked = L"uipaint.checked";
wchar_t const * const PropHover = L"uipaint.hover";
wchar_t const * const PropPercent = L"uipaint.percent";

int const FrameCut = 8;       // the cut of a panel or button corner at 96 dpi
int const FrameLine = 3;      // the frame is 1.5 px at 96 dpi, doubled here and halved in Line_Width

// The line width in pixels for a frame, 1.5 dp rounded to a whole pixel and never under one.
int Line_Width(int dpi)
{
	return std::max(1, MulDiv(FrameLine, dpi, 192));
}

template <typename FunctionType>
FunctionType User32_Function(char const * name)
{
	HMODULE const module = GetModuleHandleW(L"user32.dll");
	return module != nullptr ? reinterpret_cast<FunctionType>(reinterpret_cast<void *>(GetProcAddress(module, name))) : nullptr;
}

}


PaletteType const & Palette(void)
{
	// tint-soviet.rcss, the default tint. The panel is --t-panel laid over the ink.
	static PaletteType const palette = {
		RGB(0x0b, 0x05, 0x04), RGB(0x1b, 0x09, 0x08), RGB(0x10, 0x05, 0x05), RGB(0xe6, 0x27, 0x19), RGB(0x6f, 0x2f, 0x2a),
		RGB(0xf0, 0xad, 0xa8), RGB(0xf3, 0xe9, 0xe8), RGB(0xff, 0xff, 0xff), RGB(0xc9, 0x9f, 0x9c), RGB(0x36, 0x14, 0x12),
		RGB(0x56, 0x1a, 0x15), RGB(0x24, 0x0c, 0x0a), RGB(0xf3, 0x21, 0x12), RGB(0xfb, 0x74, 0x6a), RGB(0x7a, 0x20, 0x1a),
		RGB(0x37, 0x17, 0x15), RGB(0x19, 0x15, 0x15), RGB(0x3b, 0x31, 0x30), RGB(0x7b, 0x66, 0x65),
	};
	return palette;
}


int Scale(int value, int dpi)
{
	return MulDiv(value, dpi, 96);
}


int Dpi_For_Window(HWND window)
{
	wchar_t text[16] = {};
	if (GetEnvironmentVariableW(L"OPENYR_UI_DPI", text, 16) > 0) {
		int const forced = _wtoi(text);
		if (forced >= 96 && forced <= 480) {
			return forced;
		}
	}

	auto const for_window = User32_Function<UINT (WINAPI *)(HWND)>("GetDpiForWindow");
	if (for_window != nullptr && window != nullptr) {
		UINT const dpi = for_window(window);
		if (dpi != 0) {
			return static_cast<int>(dpi);
		}
	}

	HDC const screen = GetDC(nullptr);
	int const dpi = GetDeviceCaps(screen, LOGPIXELSY);
	ReleaseDC(nullptr, screen);
	return dpi > 0 ? dpi : 96;
}


SIZE Window_Size_For_Client(int client_width, int client_height, DWORD style, DWORD ex_style, int dpi)
{
	RECT frame{0, 0, client_width, client_height};
	auto const adjust = User32_Function<BOOL (WINAPI *)(LPRECT, DWORD, BOOL, DWORD, UINT)>("AdjustWindowRectExForDpi");
	if (adjust != nullptr) {
		adjust(&frame, style, FALSE, ex_style, static_cast<UINT>(dpi));
	} else {
		AdjustWindowRectEx(&frame, style, FALSE, ex_style);
	}
	return SIZE{frame.right - frame.left, frame.bottom - frame.top};
}


void Fit_Client_Size(HWND window, int client_width, int client_height)
{
	RECT client{};
	RECT outer{};
	GetClientRect(window, &client);
	GetWindowRect(window, &outer);
	int const width = (outer.right - outer.left) + (client_width - client.right);
	int const height = (outer.bottom - outer.top) + (client_height - client.bottom);
	SetWindowPos(window, nullptr, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}


void Cloak_Window(HWND window)
{
	HMODULE const dwm = LoadLibraryExW(L"dwmapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	if (dwm == nullptr) {
		return;
	}
	auto const set = reinterpret_cast<HRESULT (WINAPI *)(HWND, DWORD, void const *, DWORD)>(reinterpret_cast<void *>(GetProcAddress(dwm, "DwmSetWindowAttribute")));
	if (set != nullptr) {
		BOOL const cloaked = TRUE;
		set(window, 13, &cloaked, sizeof(cloaked));
	}
	FreeLibrary(dwm);
}


void Dark_Title_Bar(HWND window)
{
	HMODULE const dwm = LoadLibraryExW(L"dwmapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	if (dwm == nullptr) {
		return;
	}
	auto const set = reinterpret_cast<HRESULT (WINAPI *)(HWND, DWORD, void const *, DWORD)>(reinterpret_cast<void *>(GetProcAddress(dwm, "DwmSetWindowAttribute")));
	if (set != nullptr) {
		BOOL const dark = TRUE;
		set(window, 20, &dark, sizeof(dark));
		COLORREF const caption = Palette().Panel;
		COLORREF const text = Palette().Caption;
		COLORREF const border = Palette().EdgeDim;
		set(window, 35, &caption, sizeof(caption));
		set(window, 36, &text, sizeof(text));
		set(window, 34, &border, sizeof(border));
	}
	FreeLibrary(dwm);
}


void Make_Fonts(FontsType & fonts, int dpi)
{
	auto const make = [dpi](int points, int weight) {
		LOGFONTW face{};
		face.lfHeight = -MulDiv(points, dpi, 72);
		face.lfWeight = weight;
		face.lfCharSet = DEFAULT_CHARSET;
		face.lfQuality = CLEARTYPE_QUALITY;
		wcscpy_s(face.lfFaceName, L"Segoe UI");
		return CreateFontIndirectW(&face);
	};
	fonts.Body = make(9, FW_NORMAL);
	fonts.Bold = make(9, FW_BOLD);
	fonts.Title = make(15, FW_SEMIBOLD);
	fonts.Caps = make(8, FW_BOLD);
}


void Free_Fonts(FontsType & fonts)
{
	for (HFONT * font : {&fonts.Body, &fonts.Bold, &fonts.Title, &fonts.Caps}) {
		if (*font != nullptr) {
			DeleteObject(*font);
			*font = nullptr;
		}
	}
}


HBRUSH Brush(COLORREF colour)
{
	static std::map<COLORREF, HBRUSH> brushes;
	auto found = brushes.find(colour);
	if (found == brushes.end()) {
		found = brushes.emplace(colour, CreateSolidBrush(colour)).first;
	}
	return found->second;
}


void Fill(HDC dc, RECT const & rect, COLORREF colour)
{
	FillRect(dc, &rect, Brush(colour));
}


void Draw_Frame(HDC dc, RECT const & rect, int cut, COLORREF edge, COLORREF fill, int line, bool dashed)
{
	// The line is centred on the polygon, so the polygon sits half a line inside the rectangle.
	int const half = line / 2;
	int const left = rect.left + half;
	int const top = rect.top + half;
	int const right = rect.right - 1 - (line - 1 - half);
	int const bottom = rect.bottom - 1 - (line - 1 - half);
	int const step = std::min(cut, std::min(right - left, bottom - top) / 2);
	POINT const points[] = {
		{left, top}, {right - step, top}, {right, top + step}, {right, bottom}, {left + step, bottom}, {left, bottom - step},
	};

	HBRUSH const brush = fill == CLR_NONE ? static_cast<HBRUSH>(GetStockObject(NULL_BRUSH)) : Brush(fill);
	// A dashed pen only draws at one pixel wide, which is what a disabled control uses.
	LOGBRUSH solid{BS_SOLID, edge, 0};
	HPEN const pen = dashed ? CreatePen(PS_DOT, 1, edge) : ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_FLAT | PS_JOIN_MITER, static_cast<DWORD>(line), &solid, 0, nullptr);
	HGDIOBJ const old_pen = SelectObject(dc, pen);
	HGDIOBJ const old_brush = SelectObject(dc, brush);
	int const old_mode = SetBkMode(dc, TRANSPARENT);
	Polygon(dc, points, 6);
	SetBkMode(dc, old_mode);
	SelectObject(dc, old_brush);
	SelectObject(dc, old_pen);
	DeleteObject(pen);
}


void Draw_Caps(HDC dc, std::wstring const & text, RECT const & rect, HFONT font, COLORREF colour, int dpi, UINT format)
{
	std::wstring upper = text;
	CharUpperBuffW(upper.data(), static_cast<DWORD>(upper.size()));
	HGDIOBJ const old_font = SelectObject(dc, font);
	int const old_spacing = SetTextCharacterExtra(dc, std::max(1, Scale(1, dpi)));
	COLORREF const old_colour = SetTextColor(dc, colour);
	int const old_mode = SetBkMode(dc, TRANSPARENT);
	RECT box = rect;
	DrawTextW(dc, upper.c_str(), static_cast<int>(upper.size()), &box, format);
	SetBkMode(dc, old_mode);
	SetTextColor(dc, old_colour);
	SetTextCharacterExtra(dc, old_spacing);
	SelectObject(dc, old_font);
}


void Draw_Check_Mark(HDC dc, RECT const & rect, COLORREF colour, int line)
{
	int const width = rect.right - rect.left;
	int const height = rect.bottom - rect.top;
	POINT const tick[] = {
		{rect.left + width * 2 / 10, rect.top + height * 11 / 20},
		{rect.left + width * 4 / 10, rect.top + height * 15 / 20},
		{rect.left + width * 8 / 10, rect.top + height * 5 / 20},
	};
	LOGBRUSH solid{BS_SOLID, colour, 0};
	HPEN const pen = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_SQUARE | PS_JOIN_MITER, static_cast<DWORD>(std::max(2, line)), &solid, 0, nullptr);
	HGDIOBJ const old = SelectObject(dc, pen);
	Polyline(dc, tick, 3);
	SelectObject(dc, old);
	DeleteObject(pen);
}


void Draw_Field(HDC dc, RECT const & rect, bool focused, int dpi)
{
	Draw_Frame(dc, rect, Scale(5, dpi), focused ? Palette().AccentStrong : Palette().Edge, Palette().Field, focused ? Line_Width(dpi) + 1 : Line_Width(dpi));
}


void Draw_Button(DRAWITEMSTRUCT const & item, int dpi, HFONT font, COLORREF backdrop, bool primary)
{
	PaletteType const & colours = Palette();
	HDC const dc = item.hDC;
	RECT const box = item.rcItem;
	bool const disabled = (item.itemState & ODS_DISABLED) != 0;
	bool const pressed = !disabled && (item.itemState & ODS_SELECTED) != 0;
	bool const hover = !disabled && GetPropW(item.hwndItem, PropHover) != nullptr;
	bool const focus = (item.itemState & ODS_FOCUS) != 0;
	int const line = Line_Width(dpi);

	Fill(dc, box, backdrop);

	COLORREF edge = primary ? colours.Accent : colours.Edge;
	COLORREF fill = primary ? colours.Select : colours.Face;
	COLORREF text = primary ? colours.TextHot : colours.Text;
	if (disabled) {
		edge = colours.DisabledEdge;
		fill = colours.DisabledFace;
		text = colours.DisabledText;
	} else if (pressed) {
		edge = colours.AccentStrong;
		fill = colours.Press;
	} else if (hover || focus) {
		edge = colours.AccentStrong;
		fill = hover ? colours.Hover : fill;
	}
	Draw_Frame(dc, box, Scale(FrameCut, dpi), edge, fill, hover || focus ? line + 1 : line, disabled);

	RECT label = box;
	if (primary) {
		// The confirming button has a solid bar at its left, so it reads by shape as well as colour.
		RECT bar{box.left + line + Scale(2, dpi), box.top + Scale(FrameCut, dpi), box.left + line + Scale(2, dpi) + Scale(3, dpi), box.bottom - Scale(FrameCut, dpi) / 2 - line};
		bar.top = box.top + (box.bottom - box.top) / 4;
		bar.bottom = box.bottom - (box.bottom - box.top) / 4;
		Fill(dc, bar, disabled ? colours.DisabledText : colours.AccentStrong);
		label.left += Scale(5, dpi);
	}
	if (pressed) {
		OffsetRect(&label, Scale(1, dpi), Scale(1, dpi));
	}

	wchar_t caption[128] = {};
	GetWindowTextW(item.hwndItem, caption, 128);
	HGDIOBJ const old_font = SelectObject(dc, font);
	SetBkMode(dc, TRANSPARENT);
	SetTextColor(dc, text);
	DrawTextW(dc, caption, -1, &label, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	SelectObject(dc, old_font);

	if (focus && !disabled) {
		RECT ring = box;
		InflateRect(&ring, -Scale(5, dpi), -Scale(5, dpi));
		SetTextColor(dc, colours.TextHot);
		SetBkColor(dc, fill);
		DrawFocusRect(dc, &ring);
	}
}


void Draw_Check(DRAWITEMSTRUCT const & item, int dpi, HFONT font, COLORREF backdrop)
{
	PaletteType const & colours = Palette();
	HDC const dc = item.hDC;
	RECT const box = item.rcItem;
	bool const disabled = (item.itemState & ODS_DISABLED) != 0;
	bool const checked = Is_Checked(item.hwndItem);
	bool const hover = !disabled && GetPropW(item.hwndItem, PropHover) != nullptr;
	int const line = Line_Width(dpi);

	Fill(dc, box, backdrop);

	int const side = Scale(18, dpi);
	RECT square{box.left + Scale(2, dpi), box.top + ((box.bottom - box.top) - side) / 2, 0, 0};
	square.right = square.left + side;
	square.bottom = square.top + side;
	COLORREF const edge = disabled ? colours.DisabledEdge : (hover ? colours.AccentStrong : colours.Edge);
	Draw_Frame(dc, square, Scale(4, dpi), edge, checked && !disabled ? colours.Select : colours.Field, line, disabled);
	if (checked) {
		RECT mark = square;
		InflateRect(&mark, -Scale(3, dpi), -Scale(3, dpi));
		Draw_Check_Mark(dc, mark, disabled ? colours.DisabledText : colours.TextHot, line + 1);
	}

	RECT label{square.right + Scale(9, dpi), box.top, box.right, box.bottom};
	wchar_t caption[256] = {};
	GetWindowTextW(item.hwndItem, caption, 256);
	HGDIOBJ const old_font = SelectObject(dc, font);
	SetBkMode(dc, TRANSPARENT);
	SetTextColor(dc, disabled ? colours.DisabledText : colours.Text);
	RECT measure = label;
	DrawTextW(dc, caption, -1, &measure, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT);
	int const text_height = measure.bottom - measure.top;
	label.top = box.top + std::max<LONG>(0, ((box.bottom - box.top) - text_height) / 2);
	label.bottom = label.top + text_height;
	DrawTextW(dc, caption, -1, &label, DT_LEFT | DT_WORDBREAK | DT_NOPREFIX);
	SelectObject(dc, old_font);

	if ((item.itemState & ODS_FOCUS) != 0) {
		RECT ring{square.left - Scale(3, dpi), box.top + 1, std::min<LONG>(box.right - 1, label.left + (measure.right - measure.left) + Scale(4, dpi)), box.bottom - 1};
		SetTextColor(dc, colours.TextHot);
		SetBkColor(dc, backdrop);
		DrawFocusRect(dc, &ring);
	}
}


int Row_Height(int dpi)
{
	return Scale(26, dpi);
}


void Draw_List_Row(DRAWITEMSTRUCT const & item, int dpi, HFONT font)
{
	PaletteType const & colours = Palette();
	HDC const dc = item.hDC;
	RECT const box = item.rcItem;
	bool const chosen = (item.itemState & ODS_SELECTED) != 0;

	Fill(dc, box, chosen ? colours.Select : colours.Field);
	if (static_cast<int>(item.itemID) < 0) {
		if ((item.itemState & ODS_FOCUS) != 0) {
			DrawFocusRect(dc, &box);
		}
		return;
	}

	int const mid = (box.top + box.bottom) / 2;
	int const size = Scale(5, dpi);
	RECT label = box;
	label.left += Scale(26, dpi);
	label.right -= Scale(8, dpi);
	if (chosen) {
		// A pointer and a bar at the left mark the chosen row, so it is not colour alone.
		RECT bar{box.left, box.top, box.left + Scale(4, dpi), box.bottom};
		Fill(dc, bar, colours.AccentStrong);
		POINT const arrow[] = {{box.left + Scale(12, dpi), mid - size}, {box.left + Scale(12, dpi) + size, mid}, {box.left + Scale(12, dpi), mid + size}};
		HGDIOBJ const old_pen = SelectObject(dc, GetStockObject(NULL_PEN));
		HGDIOBJ const old_brush = SelectObject(dc, Brush(colours.TextHot));
		Polygon(dc, arrow, 3);
		SelectObject(dc, old_brush);
		SelectObject(dc, old_pen);
	}

	wchar_t text[1024] = {};
	SendMessageW(item.hwndItem, LB_GETTEXT, item.itemID, reinterpret_cast<LPARAM>(text));
	HGDIOBJ const old_font = SelectObject(dc, font);
	SetBkMode(dc, TRANSPARENT);
	SetTextColor(dc, chosen ? colours.TextHot : colours.Text);
	DrawTextW(dc, text, -1, &label, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_PATH_ELLIPSIS);
	SelectObject(dc, old_font);

	if ((item.itemState & ODS_FOCUS) != 0) {
		RECT ring = box;
		InflateRect(&ring, -Scale(3, dpi), -Scale(3, dpi));
		SetTextColor(dc, colours.TextHot);
		SetBkColor(dc, chosen ? colours.Select : colours.Field);
		DrawFocusRect(dc, &ring);
	}
}


void Set_Progress(HWND bar, int percent)
{
	SetPropW(bar, PropPercent, reinterpret_cast<HANDLE>(static_cast<INT_PTR>(std::clamp(percent, 0, 100) + 1)));
	InvalidateRect(bar, nullptr, FALSE);
}


void Draw_Progress(DRAWITEMSTRUCT const & item, int dpi, HFONT font, COLORREF backdrop)
{
	PaletteType const & colours = Palette();
	HDC const dc = item.hDC;
	RECT const box = item.rcItem;
	int const percent = std::max(0, static_cast<int>(reinterpret_cast<INT_PTR>(GetPropW(item.hwndItem, PropPercent))) - 1);
	int const line = Line_Width(dpi);

	Fill(dc, box, backdrop);
	Draw_Frame(dc, box, Scale(FrameCut, dpi), colours.EdgeDim, colours.Track, line);

	RECT inner = box;
	InflateRect(&inner, -(line + Scale(3, dpi)), -(line + Scale(3, dpi)));
	RECT done = inner;
	done.right = inner.left + (inner.right - inner.left) * percent / 100;
	if (done.right > done.left) {
		Fill(dc, done, colours.Accent);
		// Tick marks every tenth, so the amount can be read without the colour.
		for (int tenth = 1; tenth < 10; tenth++) {
			int const x = inner.left + (inner.right - inner.left) * tenth / 10;
			RECT tick{x, inner.top, x + 1, inner.bottom};
			if (x < done.right) {
				Fill(dc, tick, colours.Select);
			}
		}
	}

	wchar_t text[16] = {};
	swprintf_s(text, L"%d%%", percent);
	HGDIOBJ const old_font = SelectObject(dc, font);
	SetBkMode(dc, TRANSPARENT);
	// The percentage is drawn on a dark plate so it stays readable over either part of the bar.
	SIZE extent{};
	GetTextExtentPoint32W(dc, text, static_cast<int>(wcslen(text)), &extent);
	RECT plate{(box.left + box.right - extent.cx) / 2 - Scale(6, dpi), inner.top, (box.left + box.right + extent.cx) / 2 + Scale(6, dpi), inner.bottom};
	Fill(dc, plate, colours.Field);
	SetTextColor(dc, colours.TextHot);
	DrawTextW(dc, text, -1, &plate, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	SelectObject(dc, old_font);
}


namespace {

LRESULT CALLBACK Hover_Procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam, UINT_PTR, DWORD_PTR)
{
	switch (message) {
		case WM_MOUSEMOVE:
			if (GetPropW(window, PropHover) == nullptr) {
				TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, window, 0};
				TrackMouseEvent(&track);
				SetPropW(window, PropHover, reinterpret_cast<HANDLE>(1));
				InvalidateRect(window, nullptr, FALSE);
			}
			break;
		case WM_MOUSELEAVE:
			RemovePropW(window, PropHover);
			InvalidateRect(window, nullptr, FALSE);
			break;
		case WM_NCDESTROY:
			RemovePropW(window, PropHover);
			RemovePropW(window, PropChecked);
			RemovePropW(window, PropPercent);
			RemoveWindowSubclass(window, Hover_Procedure, 1);
			break;
		default:
			break;
	}
	return DefSubclassProc(window, message, wparam, lparam);
}

}


void Draw_Header(HDC dc, int dpi, FontsType const & fonts, int icon_resource, std::wstring const & name, std::wstring const & subtitle)
{
	HICON const icon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(icon_resource), IMAGE_ICON, Scale(32, dpi), Scale(32, dpi), LR_DEFAULTCOLOR));
	if (icon != nullptr) {
		DrawIconEx(dc, Scale(16, dpi), Scale(12, dpi), icon, Scale(32, dpi), Scale(32, dpi), 0, nullptr, DI_NORMAL);
		DestroyIcon(icon);
	}
	RECT title{Scale(58, dpi), Scale(11, dpi), Scale(400, dpi), Scale(29, dpi)};
	Draw_Caps(dc, name, title, fonts.Bold, Palette().TextHot, dpi);
	RECT sub{Scale(58, dpi), Scale(28, dpi), Scale(400, dpi), Scale(46, dpi)};
	SelectObject(dc, fonts.Body);
	SetBkMode(dc, TRANSPARENT);
	SetTextColor(dc, Palette().Muted);
	DrawTextW(dc, subtitle.c_str(), -1, &sub, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);
}


void Dark_Scroll_Bars(HWND control)
{
	HMODULE const theme = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	if (theme == nullptr) {
		return;
	}
	auto const set = reinterpret_cast<HRESULT (WINAPI *)(HWND, LPCWSTR, LPCWSTR)>(reinterpret_cast<void *>(GetProcAddress(theme, "SetWindowTheme")));
	if (set != nullptr) {
		set(control, L"DarkMode_Explorer", nullptr);
	}
	FreeLibrary(theme);
}


void Make_Hover(HWND button)
{
	SetWindowSubclass(button, Hover_Procedure, 1, 0);
}


bool Is_Checked(HWND box)
{
	return GetPropW(box, PropChecked) != nullptr;
}


void Set_Checked(HWND box, bool checked)
{
	if (checked) {
		SetPropW(box, PropChecked, reinterpret_cast<HANDLE>(1));
	} else {
		RemovePropW(box, PropChecked);
	}
	InvalidateRect(box, nullptr, FALSE);
}


void Toggle_Check(HWND box)
{
	Set_Checked(box, !Is_Checked(box));
}


HBRUSH Colour_Static(HDC dc, COLORREF background, COLORREF text)
{
	SetTextColor(dc, text);
	SetBkColor(dc, background);
	SetBkMode(dc, OPAQUE);
	return Brush(background);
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
	PrintWindow(window, memory, PW_CLIENTONLY | 0x00000002);
	SelectObject(memory, old);
	DeleteDC(memory);
	ReleaseDC(window, screen);

	HRESULT const com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	IWICImagingFactory * factory = nullptr;
	if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)))) {
		DeleteObject(bitmap);
		if (SUCCEEDED(com)) {
			CoUninitialize();
		}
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
	if (SUCCEEDED(com)) {
		CoUninitialize();
	}
	return(ok);
}

}
