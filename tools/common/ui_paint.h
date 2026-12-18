/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <windows.h>

#include <string>

/*
 * The one paint helper of the setup and the launcher's content window. It draws the modern menu style of the game
 * (ui/themes/modern, "Bracket") with plain GDI: dark panels in frames with the top-right and bottom-left corners cut,
 * cut-corner buttons, and the menus' colours (the default Soviet tint of tint-soviet.rcss). Every size is in pixels at
 * 96 dpi and is scaled with Scale(). A state is never shown by colour alone: a pressed button moves, a disabled one has
 * a dashed edge, a focused one a dotted rectangle, a chosen list row a pointer and bold text, a check box a check mark.
 */
namespace uipaint {

struct PaletteType
{
	COLORREF Ink;           // the window behind everything (--t-ink)
	COLORREF Panel;         // the panels, solid (--t-panel over the ink)
	COLORREF Field;         // text fields and lists (--t-field-solid)
	COLORREF Edge;          // the frames (--t-edge)
	COLORREF EdgeDim;       // quiet frames (--t-edge-dim)
	COLORREF Caption;       // headings and captions (--t-caption)
	COLORREF Text;          // body text (--t-text)
	COLORREF TextHot;       // the confirming button and the title (--t-text-hot)
	COLORREF Muted;         // secondary text (--t-muted)
	COLORREF Face;          // a button (--t-face-bottom)
	COLORREF Hover;         // a button under the pointer (--t-hover-bottom)
	COLORREF Press;         // a pressed button (--t-press-top)
	COLORREF Accent;        // the confirming button and the progress bar (--t-accent)
	COLORREF AccentStrong;  // hover and focus (--t-accent-strong)
	COLORREF Select;        // the chosen row, the primary button's fill (--t-select)
	COLORREF Track;         // the progress track (--t-track)
	COLORREF DisabledFace;  // --t-disabled-bottom
	COLORREF DisabledEdge;  // --t-disabled-edge
	COLORREF DisabledText;  // --t-disabled-text
};

PaletteType const & Palette(void);

// Pixels for a size given at 96 dpi.
int Scale(int value, int dpi);

// The dpi of the window's monitor. OPENYR_UI_DPI in the environment overrides it, which the screenshots use.
int Dpi_For_Window(HWND window);

// The outer size of a window with this client size and style at this dpi.
SIZE Window_Size_For_Client(int client_width, int client_height, DWORD style, DWORD ex_style, int dpi);

// Writes the windows client area to a PNG file, for the screenshots the setup and the content window take on request.
bool Save_Window_Png(HWND window, std::wstring const & path, std::wstring & error);

// Resizes the window until its client area is exactly this size, whatever dpi its frame was measured at.
void Fit_Client_Size(HWND window, int client_width, int client_height);

// Hides the window from the screen while it keeps being drawn, so PrintWindow still saves its picture. For the picture runs.
void Cloak_Window(HWND window);

// The title bar in the dark colours, where the system supports it.
void Dark_Title_Bar(HWND window);

struct FontsType
{
	HFONT Body = nullptr;
	HFONT Bold = nullptr;
	HFONT Title = nullptr;    // page titles
	HFONT Caps = nullptr;     // small bold headings, drawn in capitals with Draw_Caps
};

void Make_Fonts(FontsType & fonts, int dpi);
void Free_Fonts(FontsType & fonts);

HBRUSH Brush(COLORREF colour);

void Fill(HDC dc, RECT const & rect, COLORREF colour);

// The cut-corner frame: top-right and bottom-left corners cut by cut pixels. fill may be CLR_NONE for no fill.
void Draw_Frame(HDC dc, RECT const & rect, int cut, COLORREF edge, COLORREF fill, int line, bool dashed = false);

// Small bold heading in capitals with the letters spread, as the menus' headings.
void Draw_Caps(HDC dc, std::wstring const & text, RECT const & rect, HFONT font, COLORREF colour, int dpi, UINT format = DT_LEFT | DT_SINGLELINE | DT_NOPREFIX);

// A tick, in the rectangle, in the pen's colour. Used by the check box and the step list.
void Draw_Check_Mark(HDC dc, RECT const & rect, COLORREF colour, int line);

// The frame behind a text field. The field is made without a border and sits inside it.
void Draw_Field(HDC dc, RECT const & rect, bool focused, int dpi);

// Owner-draw push button (BS_OWNERDRAW). backdrop is what the button sits on, behind its cut corners.
void Draw_Button(DRAWITEMSTRUCT const & item, int dpi, HFONT font, COLORREF backdrop, bool primary);

// Owner-draw check box (BS_OWNERDRAW). The state is kept by Is_Checked, since an owner-draw button does not toggle.
void Draw_Check(DRAWITEMSTRUCT const & item, int dpi, HFONT font, COLORREF backdrop);

// Owner-draw list box row (LBS_OWNERDRAWFIXED); the row height is Row_Height.
void Draw_List_Row(DRAWITEMSTRUCT const & item, int dpi, HFONT font);
int Row_Height(int dpi);

// Owner-draw progress bar (SS_OWNERDRAW) with its percentage written in it.
void Draw_Progress(DRAWITEMSTRUCT const & item, int dpi, HFONT font, COLORREF backdrop);
void Set_Progress(HWND bar, int percent);

// The top of a window: the icon at 16,12, the name in spread capitals and the subtitle under it, at 96 dpi positions.
void Draw_Header(HDC dc, int dpi, FontsType const & fonts, int icon_resource, std::wstring const & name, std::wstring const & subtitle);

// Gives a scroll bar or list the dark look of the menus, where the system supports it.
void Dark_Scroll_Bars(HWND control);

// Makes a button repaint when the pointer enters and leaves it. Call once for every owner-draw button.
void Make_Hover(HWND button);

// Check box state of an owner-draw check box; a click toggles it with Toggle_Check.
bool Is_Checked(HWND box);
void Set_Checked(HWND box, bool checked);
void Toggle_Check(HWND box);

// For WM_CTLCOLORSTATIC and WM_CTLCOLOREDIT: sets the text colours on dc and returns the brush to hand back.
HBRUSH Colour_Static(HDC dc, COLORREF background, COLORREF text);

}
