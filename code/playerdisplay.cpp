/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "playerdisplay.h"

#include "dsurface.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "houstype.h"
#include "lightcon.h"
#include "lobbycolor.h"
#include "playercolor.h"
#include "scheme.h"
#include "session.h"
#include "uicontrol.h"

#include "_uicontrol.h"

namespace
{

// The scheme indexes the views draw with. Each is built on first use and then kept.
struct ViewSchemes
{
	bool Built = false;
	int Count = 0;
	int Stock[PLAYER_COLOR_LISTED_MAX] = {};
	int Safe[PLAYER_COLOR_LISTED_MAX] = {};
	int Own = 0;
	int Ally = 0;
	int Enemy = 0;
	HousesType Neutral = (HousesType)-1;
	HousesType Special = (HousesType)-1;
};

ViewSchemes Schemes;


void Build_Schemes(void)
{
	// The color-blind safe colors cover the first eight lobby colors; a color after them keeps its own scheme.
	Schemes.Count = Match_Color_Count();
	for (int seat = 0; seat < Schemes.Count; seat++) {
		Schemes.Stock[seat] = Session.Color_Index_To_Scheme(seat);
		Schemes.Safe[seat] = seat < PLAYER_COLOR_SEATS ? Custom_Color_Scheme_Index(Player_Color_From_RGB(UIControls.ColorBlindSafeColors[seat])) : Schemes.Stock[seat];
	}
	Schemes.Own = Custom_Color_Scheme_Index(Player_Color_From_RGB(UIControls.PlayerColorOwn));
	Schemes.Ally = Custom_Color_Scheme_Index(Player_Color_From_RGB(UIControls.PlayerColorAlly));
	Schemes.Enemy = Custom_Color_Scheme_Index(Player_Color_From_RGB(UIControls.PlayerColorEnemy));
	Schemes.Neutral = HouseTypeClass::From_Name("Neutral");
	Schemes.Special = HouseTypeClass::From_Name("Special");
	Schemes.Built = true;
}


// A stock lobby scheme becomes its color-blind safe scheme. Any other scheme is returned as it is.
int Safe_Scheme(int scheme)
{
	for (int seat = 0; seat < Schemes.Count; seat++) {
		if (scheme == Schemes.Stock[seat]) {
			return(Schemes.Safe[seat]);
		}
	}
	return(scheme);
}


// Neutral, special and observing houses keep the color they have, in every view.
bool Keeps_Own_Color(HouseClass const * house)
{
	return(house->IsObserver || house->Class->HeapID == Schemes.Neutral || house->Class->HeapID == Schemes.Special);
}

}


/// <summary>
/// Gives the scheme index a house is drawn with on this machine.
/// </summary>
/// <param name="house">The house to draw.</param>
/// <returns>Returns with the index into the color scheme list.</returns>
int House_Display_Scheme(HouseClass const * house)
{
	int const view = Options.PlayerColorView;
	if (view == PLAYER_VIEW_DEFAULT) {
		return(house->Scheme);
	}

	if (!Schemes.Built) {
		Build_Schemes();
	}

	if (view == PLAYER_VIEW_COLORBLIND_SAFE) {
		return(house->CustomColor != 0 ? house->Scheme : Safe_Scheme(house->Scheme));
	}

	if (PlayerPtr == NULL || Keeps_Own_Color(house)) {
		return(house->Scheme);
	}
	if (house == PlayerPtr) {
		return(Schemes.Own);
	}
	return(PlayerPtr->Is_Ally(house) ? Schemes.Ally : Schemes.Enemy);
}


/// <summary>
/// Gives the remap color a house's radar dots, range rings and lasers are drawn with.
/// The house's own remap color is returned when its view scheme is its stored scheme, so the default
/// view draws exactly as before.
/// </summary>
/// <param name="house">The house to draw.</param>
/// <returns>Returns with the RGB color.</returns>
RGBClass House_Display_RGB(HouseClass const * house)
{
	int const scheme = House_Display_Scheme(house);
	return(scheme == house->Scheme ? house->RemapColorRGB : Scheme_Remap_RGB(scheme));
}


/// <summary>
/// Gives the scheme a stock lobby color is drawn with when no house stands for it, such as on the
/// loading screen.
/// </summary>
/// <param name="scheme">A stock scheme index, as Session.Color_Index_To_Scheme gives it.</param>
/// <returns>Returns with the scheme index to draw.</returns>
int Scheme_Display_Index(int scheme)
{
	if (Options.PlayerColorView != PLAYER_VIEW_COLORBLIND_SAFE) {
		return(scheme);
	}
	if (!Schemes.Built) {
		Build_Schemes();
	}
	return(Safe_Scheme(scheme));
}


ColorScheme const * Player_Scheme(NodeNameType const * node)
{
	int const index = Scheme_Display_Index(Session.Scheme_For_Color(node->Player.Color, node->Player.CustomColor));
	if (index < 0 || index >= ColorSchemes.Count()) {
		return(NULL);
	}
	return(ColorSchemes[index]);
}


/// <summary>
/// Gives the radar color of a scheme, from its bright entry at the display's pixel format.
/// </summary>
/// <param name="scheme">The index into the color scheme list.</param>
/// <returns>Returns with the RGB color.</returns>
RGBClass Scheme_Remap_RGB(int scheme)
{
	ColorScheme const * colors = ColorSchemes[scheme];
	return(Scheme_Entry_RGB(*colors, colors->Bright));
}


/// <summary>
/// Gives the color a scheme draws an entry of its palette in, at the display's pixel format.
/// </summary>
RGBClass Scheme_Entry_RGB(ColorScheme const & scheme, int entry)
{
	unsigned short c = scheme.Converter->Convert_Pixel(entry);
	int r = (c >> DSurface::RedRight) << DSurface::RedLeft;
	int g = (c >> DSurface::GreenRight) << DSurface::GreenLeft;
	int b = (c >> DSurface::BlueRight) << DSurface::BlueLeft;
	return(RGBClass(r, g, b));
}


/// <summary>
/// Gives the color a scheme prints plain text in, which is the color the document-drawn HUD copies. The light of the map does not
/// dim it.
/// </summary>
RGBClass Scheme_Text_RGB(ColorScheme & scheme)
{
	ColorScheme const & unlit = *Text_Scheme(&scheme);
	return(Scheme_Entry_RGB(unlit, unlit.Color));
}


/// <summary>
/// Drops the cached scheme indexes, so the next draw looks them up again.
/// </summary>
void Player_View_Changed(void)
{
	Schemes.Built = false;
}


void Post_Player_Message(char const * text, int ticks)
{
	Session.Messages.Add_Message(NULL, 0, text, House_Display_Scheme(PlayerPtr), TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), ticks);
}
