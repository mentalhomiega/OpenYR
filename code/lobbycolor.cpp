/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "lobbycolor.h"

#include "convert.h"
#include "_rules.h"
#include "csf.h"
#include "dbgprint.h"
#include "hsv.h"
#include "modlobby.h"
#include "netglobal.h"
#include "netshare.h"
#include "playercolor.h"
#include "rules.h"
#include "scheme.h"
#include "session.h"
#include "spawner.h"
#include "uicontrol.h"
#include "_uicontrol.h"

#include <algorithm>
#include <cctype>

namespace {

// The colors a UI file can list after the eight stock ones: the swatch, the color scheme the
// player is drawn in, the label of the name and the name shown when the string table lacks that
// label. No name is one of a stock color's, which the schemes Green and Red would be.
struct ExtraColorType
{
	unsigned char Red;
	unsigned char Green;
	unsigned char Blue;
	char const * Scheme;
	char const * Label;
	char const * Name;
};

ExtraColorType const EXTRA_COLORS[PLAYER_COLOR_LISTED_MAX - PLAYER_COLOR_SEATS] = {
	{148, 93, 239, "NeonBlue", "STT:PlayerColorLilac", "Lilac"},
	{115, 255, 231, "LightBlue", "STT:PlayerColorLightBlue", "Light Blue"},
	{255, 239, 99, "Yellow", "STT:PlayerColorLime", "Yellow"},
	{8, 195, 90, "Green", "STT:PlayerColorTeal", "Emerald"},
	{189, 85, 0, "Red", "STT:PlayerColorBrown", "Brown"},
	{128, 128, 128, "Grey", "STT:PlayerColorCharcoal", "Gray"},
	{255, 255, 255, "LightGrey", "", "Light Gray"},
	{40, 70, 170, "DarkBlue", "", "Dark Blue"},
};

// The colors the declaring mod lists in its options file's [MPColors], or none when it lists fewer than the eight stock ones.
std::vector<LobbyColorType> const & Mod_Colors(void)
{
	static std::vector<LobbyColorType> const none;
	std::vector<LobbyColorType> const & listed = Mod_Lobby().Colors;
	return(listed.size() >= (size_t)PLAYER_COLOR_SEATS ? listed : none);
}

int Clamped(int index)
{
	return(std::clamp(index, 0, Match_Color_Count() - 1));
}

// The scheme a mod color is drawn in: the rules' color closest to the swatch. The rules list the multiplayer colors first,
// each scheme once for the plain palette and once for the lit one, with the game's white flash color among them, so only
// the first colors, one more than the mod lists, are compared. A color whose game index (the fourth value of its [MPColors]
// line) names a stock color takes that color's scheme, as the stock table gives it. The result is kept until the schemes change.
int Mod_Color_Scheme(int index)
{
	static std::vector<int> schemes;
	static int built_for = -1;
	std::vector<LobbyColorType> const & colors = Mod_Colors();
	if (index < 0 || index >= (int)colors.size()) {
		return(-1);
	}
	if (built_for != ColorSchemes.Count()) {
		built_for = ColorSchemes.Count();
		schemes.assign(colors.size(), -1);
		for (size_t color = 0; color < colors.size(); color++) {
			int const given = colors[color].Index;
			if (given >= 0 && given < (int)sizeof(PLAYER_COLOR_SCHEME_TABLE) - 1) {
				schemes[color] = PLAYER_COLOR_SCHEME_TABLE[given];
				continue;
			}
			long best = -1;
			for (int candidate = 1; candidate < ColorSchemes.Count() && candidate < 2 * ((int)colors.size() + 1); candidate += 2) {
				HSVClass const & hsv = ColorSchemes[candidate]->HSV;
				RGBClass const rgb = hsv;
				long const red = rgb.Get_Red() - colors[color].Red;
				long const green = rgb.Get_Green() - colors[color].Green;
				long const blue = rgb.Get_Blue() - colors[color].Blue;
				long const distance = red * red + green * green + blue * blue;
				if (best < 0 || distance < best) {
					best = distance;
					schemes[color] = candidate;
				}
			}
		}
	}
	return(schemes[index]);
}

// "LightBlue" becomes "Light Blue".
std::string Spaced(std::string const & name)
{
	std::string text;
	for (size_t at = 0; at < name.size(); at++) {
		if (at > 0 && std::isupper((unsigned char)name[at]) && std::islower((unsigned char)name[at - 1])) {
			text += ' ';
		}
		text += name[at];
	}
	return(text);
}

int Lit_Scheme(std::string const & name)
{
	return(name.empty() ? -1 : Fetch_Scheme_Index_By_Name(name.c_str(), NUM_INTENSITY_LEVELS));
}

}


namespace {

bool WideLaunch = false;

// A LAN game holds up to 16 people, who need a color each, so its lobby offers all sixteen.
bool Offers_All_Colors(void)
{
	return(WideLaunch || Session.Type == GAME_IPX);
}

}


void Lobby_Colors_Widen(bool wide)
{
	WideLaunch = wide;
}


/// <summary>
/// Gives the number of colors the lobbies offer: the eight stock colors, or the count the UI
/// file's [Colors] section sets, from 8 to 16.
/// </summary>
int Lobby_Color_Count(void)
{
	int count = std::clamp(UIControls.LobbyColorCount, (int)PLAYER_COLOR_SEATS, (int)PLAYER_COLOR_LISTED_MAX);
	if (!Mod_Colors().empty()) {
		count = std::clamp((int)Mod_Colors().size(), (int)PLAYER_COLOR_SEATS, (int)PLAYER_COLOR_LISTED_MAX);
	}
	if (Offers_All_Colors()) {
		count = PLAYER_COLOR_LISTED_MAX;
	}
	NetGlobal::Set_Color_Limit(count);
	return(count);
}


/// <summary>
/// Gives the number of colors a match can seat: all the listed ones in a skirmish, which holds up to
/// sixteen houses, and the lobby's count otherwise, since a network packet carries only those.
/// </summary>
int Match_Color_Count(void)
{
	int const lobby = Lobby_Color_Count();
	return(Session.Type == GAME_SKIRMISH ? std::max(lobby, static_cast<int>(PLAYER_COLOR_LISTED_MAX)) : lobby);
}


bool Colors_Count_The_List(void)
{
	return(Spawner_Is_Requested() && Rule != NULL && Rule->PhobosKeys.IsUnlimitedColors);
}


int Launch_Color_Count(void)
{
	return(Colors_Count_The_List() ? std::min(ColorSchemes.Count() / 2, LAUNCH_COLOR_MAX) : Lobby_Color_Count());
}


RGBClass Lobby_Color_RGB(int index)
{
	index = Clamped(index);
	UILobbyColorType const & slot = UIControls.LobbyColors[index];
	std::vector<LobbyColorType> const & mod = Mod_Colors();
	if (index < (int)mod.size()) {
		return(RGBClass(mod[index].Red, mod[index].Green, mod[index].Blue));
	}
	if (slot.HasDisplay) {
		return(slot.Display);
	}
	if (index < PLAYER_COLOR_SEATS) {
		unsigned long const value = PlayerColorTable[index];
		return(RGBClass((unsigned char)(value & 0xFF), (unsigned char)((value >> 8) & 0xFF), (unsigned char)((value >> 16) & 0xFF)));
	}
	ExtraColorType const & extra = EXTRA_COLORS[index - PLAYER_COLOR_SEATS];
	return(RGBClass(extra.Red, extra.Green, extra.Blue));
}


unsigned long Lobby_Color_Ref(int index)
{
	RGBClass const rgb = Lobby_Color_RGB(index);
	return((unsigned long)rgb.Get_Red() | ((unsigned long)rgb.Get_Green() << 8) | ((unsigned long)rgb.Get_Blue() << 16));
}


/// <summary>
/// Gives the name the lobby shows for a color: the slot's tooltip when its label is in the string
/// table, else the name of the slot's color scheme with its words apart. A stock slot that sets
/// neither has no name here, and a slot after the eighth takes the name of its default.
/// </summary>
std::string Lobby_Color_Name(int index)
{
	index = Clamped(index);
	UILobbyColorType const & slot = UIControls.LobbyColors[index];
	if (!slot.Tooltip.empty()) {
		std::string const text = StringTable.Find_UTF8(slot.Tooltip.c_str());
		if (!text.empty()) {
			return(text);
		}
	}
	if (index < (int)Mod_Colors().size()) {
		return(Mod_Colors()[index].Name);
	}
	if (!slot.Scheme.empty()) {
		return(Spaced(slot.Scheme));
	}
	if (index < PLAYER_COLOR_SEATS) {
		return(std::string());
	}
	ExtraColorType const & extra = EXTRA_COLORS[index - PLAYER_COLOR_SEATS];
	std::string const text = extra.Label[0] != '\0' ? StringTable.Find_UTF8(extra.Label) : std::string();
	return(text.empty() ? extra.Name : text);
}


/// <summary>
/// Gives the scheme a color index is drawn in when the UI file or a slot after the eighth names
/// one, or -1 for a stock slot the UI file leaves alone. A name the rules' [Colors] does not
/// hold also gives -1.
/// </summary>
int Lobby_Color_Scheme(int index)
{
	if (index < 0 || index >= Match_Color_Count()) {
		return(-1);
	}
	UILobbyColorType const & slot = UIControls.LobbyColors[index];
	if (slot.Scheme.empty() && index < (int)Mod_Colors().size()) {
		return(Mod_Color_Scheme(index));
	}
	// A skirmish or LAN game seats up to sixteen, so a default extra color is drawn in its own swatch: the rules' schemes repeat the stock ones.
	if (slot.Scheme.empty() && index >= PLAYER_COLOR_SEATS && index >= (int)Mod_Colors().size() && (Session.Type == GAME_SKIRMISH || Offers_All_Colors())) {
		return(Custom_Color_Scheme_Index(Player_Color_From_RGB(Lobby_Color_RGB(index))));
	}
	std::string const & name = !slot.Scheme.empty() ? slot.Scheme : std::string(index >= PLAYER_COLOR_SEATS ? EXTRA_COLORS[index - PLAYER_COLOR_SEATS].Scheme : "");
	int const scheme = Lit_Scheme(name);
	if (scheme < 0 && !name.empty()) {
		DebugString("Lobby colors: slot %d names the color scheme %s, which [Colors] does not define\n", index + 1, name.c_str());
	}
	return(scheme);
}


int Lobby_Observer_Scheme(void)
{
	return(Lit_Scheme(UIControls.ObserverColor.Scheme));
}
