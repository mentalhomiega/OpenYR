/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "cctooltip.h"

#include "_map.h"
#include "_rect.h"
#include "_surface.h"
#include "_uicontrol.h"
#include "_xmouse.h"
#include "dialog.h"
#include "dsurface.h"
#include "goptions.h"
#include "hud.h"
#include "house.h"
#include "houstype.h"
#include "hudlayout.h"
#include "interfacetips.h"
#include "playercolor.h"
#include "side.h"
#include "scheme.h"
#include "tab.h"
#include "ui/hud/uihud.h"
#include "uicontrol.h"
#include "viewzoom.h"
#include "watchhud.h"
#include "wwfont.h"

#include "color.hh"

#include <algorithm>


/// <summary>
/// Prepares a tooltip for display.
/// This routine measures the text, word wraps it to fit whichever region it will appear
/// over -- the tactical map or the sidebar -- and then nudges the box so that it stays
/// within that region rather than hanging off the edge of it.
/// </summary>
/// <returns>bool; Is the tooltip fit to be shown? A hidden mouse suppresses it.</returns>
bool CCToolTip::Update(ToolTipText * text)
{
	if (Get_Mouse_State() >= 0) {
		FontClass *font = Font_From_TPF(Style);
		char *string = text->Text;
		Rect rect;
		font->String_Pixel_Bounds(text->Text, rect);
		rect.Width += 4;
		rect.Height += 3;
		text->TextWidth = std::max(rect.Width, text->TextWidth);
		text->TextHeight = std::max(rect.Height, text->TextHeight);

		bool const is_long = IsCameoTip && Extended_Tips_On();
		if (is_long) {
			// A long text breaks at MaxWidth, or where it would leave the map area.
			int const room = ScreenTacticalRect.Width - HUD_TIP_PADDING * 2 - 8;
			int const widest = UIControls.ToolTipKeys.MaxWidth > 0 ? std::min(UIControls.ToolTipKeys.MaxWidth, room) : room;
			if (rect.Width - 4 > widest) {
				Format_Window_String(string, font, widest, text->TextWidth, text->TextHeight);
				font->String_Pixel_Bounds(text->Text, rect);
				text->TextWidth = rect.Width + 4;
				text->TextHeight = rect.Height + 3;
			}
		}

		Rect * trect;
		if (Modern_Interface()) {
			// Each element's Tip rule says where its tooltips show. One for the build panel sits on the map to the panel's
			// left, level with the pointer. With the panel's parts separate, it stands beside the part's frame, on its right
			// when the left has no room for it.
			Point2D const at(text->Pos.X, text->Pos.Y);
			Rect const panel = Hud_Tip_Box(HudTip::LEFT_OF_PANEL, at);
			if (panel.Is_Valid()) {
				int const width = text->TextWidth + HUD_TIP_PADDING * 2;
				text->Pos.X = panel.X - width - HUD_MARGIN;
				if (Hud_Separate_Parts_On() && text->Pos.X < 0) {
					text->Pos.X = panel.X + panel.Width + HUD_MARGIN;
				}
				text->Pos.Y = std::clamp(text->Pos.Y - text->TextHeight / 2, 0, std::max(0, int(ScreenTacticalRect.Height) - text->TextHeight));
				return(true);
			}

			// One for the command bar sits just above the bar, one for a replay's timeline above the time that shows there.
			Rect bar = Hud_Tip_Box(HudTip::ABOVE_ELEMENT, at);
			if (!bar.Is_Valid()) {
				bar = Hud_Tip_Box(HudTip::ABOVE_HOVER_TEXT, at);
				bar.Y -= bar.Height;
			}
			if (bar.Is_Valid()) {
				text->Pos.X = std::clamp(text->Pos.X - text->TextWidth / 2, 0, std::max(0, int(ScreenTacticalRect.Width) - text->TextWidth - HUD_TIP_PADDING * 2));
				int const height = text->TextHeight + HUD_TIP_PADDING;
				text->Pos.Y = std::max(0, bar.Y - height - HUD_MARGIN);

				// A tooltip that would cover the timers goes above them, where there is room. The layout measures their box in
				// the game's font; the movable HUD draws them in its own, which is up to a quarter wider.
				HudPlacement const timers = Hud_Drawn_Place(HUD_TIMERS);
				Rect const plates(timers.Box.X - HUD_TIP_PADDING, timers.Box.Y, timers.Box.Width + timers.Box.Width / 4 + HUD_TIP_PADDING * 2, timers.Box.Height);
				Rect const tip(text->Pos.X, text->Pos.Y, text->TextWidth + HUD_TIP_PADDING * 2, height);
				int const above = plates.Y - height - HUD_TIP_PADDING;
				if (timers.Visible && timers.Box.Is_Valid() && tip.Is_Overlapping(plates) && above >= 0) {
					text->Pos.Y = above;
				}
				return(true);
			}
			trect = &ScreenTacticalRect;
		} else {
			if (is_long && text->Pos.X > Sidebar_Screen_X() && (Extended_Tips_Anchored() || text->TextWidth >= SidebarRect.Width)) {
				// It stands on the map at the left of the sidebar.
				text->Pos.X = Sidebar_Screen_X() - text->TextWidth - 2;
				text->Pos.Y = std::clamp(text->Pos.Y - 24, 0, std::max(0, int(ScreenTacticalRect.Height) - text->TextHeight));
				return(true);
			}
			if (text->Pos.X <= Sidebar_Screen_X()) {
				trect = &ScreenTacticalRect;
			} else {
				trect = &SidebarRect;
				Map.SidebarClass::IsToRedraw = true;
			}
		}

		if (trect != NULL) {
			if (text->TextWidth >= trect->Width) {
				Format_Window_String(string, font, trect->Width - 4, text->TextWidth, text->TextHeight);
				font->String_Pixel_Bounds(text->Text, rect);
				rect.Width += 4;
				rect.Height += 3;
				text->TextWidth = std::max(rect.Width, text->TextWidth);
				text->TextHeight = std::max(rect.Height, text->TextHeight);
			}

			int x = text->Pos.X + text->TextWidth - trect->Width - trect->X;
			if (x > 0) {
				text->Pos.X -= x;
			}

			text->Pos.Y += 16;
			if (text->Pos.Y + text->TextHeight - trect->Height - trect->Y > 0) {
				text->Pos.Y = text->Pos.Y - text->TextHeight - 16;
			}
			if (text->Pos.Y < trect->Y) {
				text->Pos.Y = trect->Y;
			}
		}

		return(true);
	}

	return(false);
}


/// <summary>
/// Takes down the tooltip that is being displayed.
/// This routine flags whatever the tooltip was covering for a redraw, so that the map or
/// the sidebar paints back over the hole it leaves, and then lets the tooltip manager
/// forget it.
/// </summary>
void CCToolTip::Reset(const ToolTipText * text)
{
	bool redraw = false;
	if (Modern_Interface()) {
		// A modern tooltip lies on the map, which the map redraw below restores.
	} else {
		if (text->Pos.X >= Sidebar_Screen_X()) {
			redraw = true;
		}
	}

	if (redraw) {
		Map.SidebarClass::IsToRedraw = true;
		Map.SidebarClass::IsForceCompleteRedraw = true;
	}
	Map.Flag_To_Redraw();
	BASECLASS::Reset(text);
}


/// <summary>
/// Draws the tooltip that is currently active.
/// This routine records which surface the draw is destined for before handing the work
/// over to the tooltip manager.
/// </summary>
/// <param name="sidebar">Is the sidebar surface the one being drawn to?</param>
void CCToolTip::Draw_Current(bool sidebar)
{
	UseSidebarSurface = sidebar;

	// Placement flags the sidebar for a redraw, and the sidebar clears that flag at the end
	// of its own draw, so placement has to be worked out in the tactical pass.
	BASECLASS::Draw_Current(!sidebar);
}


/// <summary>
/// Draws the tooltip box and its text.
/// This routine works out which of the game's surfaces the tooltip falls upon -- the
/// tactical composite or the sidebar -- and paints the frame and the text there. A
/// tooltip that lands across the boundary between the two is not drawn at all.
/// </summary>
void CCToolTip::Draw(const ToolTipText * text)
{
	Rect drawrect;
	Point2D point = Point2D(text->Pos.X, text->Pos.Y);
	Surface * surface = NULL;

	if (UIHud.Replaces("tooltip")) {
		return;
	}

	if (Modern_Interface()) {
		if (!UseSidebarSurface) {
			surface = CompositeSurface;
		}
	} else {
		int offset = Sidebar_Screen_X();
		if (point.X + text->TextWidth <= offset) {
			surface = CompositeSurface;
		} else if (UseSidebarSurface == true && point.X >= offset) {
			surface = SidebarSurface;
			point.X -= offset;
			Map.IsToBlitSidebar = true;
		}
	}

	if (surface != NULL && Modern_Interface()) {
		drawrect.Set(point.X, point.Y, text->TextWidth + HUD_TIP_PADDING * 2, text->TextHeight + HUD_TIP_PADDING);
		Draw_Hud_Frame(*surface, drawrect);
		Rect const inner(drawrect.X + HUD_TIP_PADDING + 2, drawrect.Y + HUD_TIP_PADDING / 2 + 1, text->TextWidth, text->TextHeight);
		Fancy_Text_Print(text->Text, *surface, inner, Point2D(0, 0), Fetch_Scheme_By_Name("LightGrey"), TBLACK, Style);
	} else if (surface != NULL) {
		drawrect.Set(point.X, point.Y, text->TextWidth, text->TextHeight);
		Draw_Tip_Plate(*surface, drawrect);

		RGBClass border;
		ColorScheme * scheme;
		Classic_Colors(border, scheme);
		surface->Draw_Rect(drawrect, DSurface::Build_Hicolor_Pixel(border));
		point.X = 2;
		point.Y = 1;
		Fancy_Text_Print(text->Text, *surface, drawrect, point, scheme, TBLACK, Style);
	}
}


void CCToolTip::Classic_Colors(RGBClass & border, ColorScheme * & scheme)
{
	// A side's ToolTipColor replaces the green of the border and the text.
	border = RGBClass(0, 255, 0);
	scheme = Fetch_Scheme_By_Name("Green");
	SideType const side = PlayerPtr != NULL ? PlayerPtr->Class->Side : SIDE_NONE;
	if (side != SIDE_NONE && side < Sides.Count() && Sides[side]->IsToolTipColor) {
		border = RGBClass(Sides[side]->ToolTipColor[0], Sides[side]->ToolTipColor[1], Sides[side]->ToolTipColor[2]);
		scheme = ColorSchemes[Custom_Color_Scheme_Index(Player_Color_From_RGB(border))];
	}
}


/// <summary>
/// Fetches the text to display for a tooltip.
/// This routine is called by the tooltip manager when a region becomes due for display.
/// The game map supplies the string, and nothing is offered while the mouse is hidden.
/// </summary>
/// <returns>Returns with a pointer to the help text, or NULL if there is none.</returns>
const char * CCToolTip::ToolTip_Text(int id)
{
	if (Get_Mouse_State() < 0) {
		return(NULL);
	}
	if (char const * const tip = Watch_Hud_Tip(id)) {
		return(tip);
	}
	IsCameoTip = Map.Is_Cameo_Id(id);
	return(Map.Help_Text(id));
}
