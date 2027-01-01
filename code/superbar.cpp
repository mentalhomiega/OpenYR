/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "superbar.h"

#include "_map.h"
#include "_rules.h"
#include "_uicontrol.h"
#include "_xmouse.h"
#include "cameopcx.h"
#include "dialog.h"
#include "gadget.h"
#include "font.h"
#include "globals.h"
#include "gscreen.h"
#include "house.h"
#include "houstype.h"
#include "hud.h"
#include "mouse.hh"
#include "msglist.h"
#include "phobosplayer.h"
#include "rect.h"
#include "rules.h"
#include "scheme.h"
#include "session.h"
#include "side.h"
#include "sidebar.h"
#include "super.h"
#include "superbarlayout.h"
#include "suprtype.h"
#include "surface.h"
#include "uicontrol.h"
#include "viewzoom.h"

#include "color.hh"
#include "watchview.h"

#include <algorithm>
#include <string>
#include <vector>


namespace {

// What a point over the column is over besides a cameo.
int const HIT_NONE = -1;
int const HIT_TOGGLE = -2;

// The column's state as the last draw left it, in screen coordinates.
struct BarStateType
{
	std::vector<SuperWeaponType> Weapons;
	std::vector<SuperBarPlace> Places;
	Point2D Origin;				// The corner places are measured from: the top left of the first cameo.
	Rect Toggle;				// The toggle button, or an empty rectangle without its picture.
	std::vector<Rect> Columns;	// The backing of each column that holds a cameo.
	int Top = -1;				// The screen row the column starts at, or -1 while it draws nothing.
	int Right = -1;				// The screen column just right of everything the column draws, or -1 while it draws nothing.
};

BarStateType State;
bool IsHidden = false;
bool IsGadgetAdded = false;


// The mouse gadget over the column. It owns no drawing: Super_Bar_Draw draws on the frame.
class SuperBarGadgetClass : public GadgetClass
{
	public:
		SuperBarGadgetClass(void);

	private:
		virtual int Clicked_On(KeyNumType & key, unsigned flags, int x, int y) override;
};


SuperBarGadgetClass::SuperBarGadgetClass(void) :
	GadgetClass(0, 0, 1, 1, LEFTUP|LEFTPRESS|RIGHTPRESS)
{
}


SuperBarGadgetClass & Gadget(void)
{
	static SuperBarGadgetClass gadget;
	return(gadget);
}


// The picture of the player's side that the member names, or NULL before a side is known or when the side names none.
Surface const * Side_Picture(std::string SideClass::* name)
{
	SideClass const * side = PlayerPtr != NULL ? PlayerPtr->Acted_Side() : NULL;
	return(side != NULL ? PCX_Cameo(side->*name) : NULL);
}


bool Is_Listed(SuperWeaponTypeClass const & type)
{
	// The player's file can leave out the weapons the mod marks as less important.
	if (type.InterfaceKeys.Significance < PhobosPlayer.SuperBarSignificance) {
		return(false);
	}
	bool const allowed = type.SuperBarAllow >= 0 ? type.SuperBarAllow != 0 : Rule->IsSuperBarAllowByDefault;
	if (!allowed) {
		return(false);
	}
	return(type.SuperBarRequiredHouses.Count() == 0 || type.SuperBarRequiredHouses.Is_In_List(PlayerPtr->OwnCountry));
}


// The weapons the column lists: those on the sidebar that their type allows, with the ones that name the
// player's country in SuperWeaponSidebar.PriorityHouses first and every group otherwise in strip order.
std::vector<SuperWeaponType> Listed_Weapons(void)
{
	std::vector<SuperWeaponType> weapons;
	if (PlayerPtr == NULL) {
		return(weapons);
	}

	std::vector<SuperWeaponType> all;
	Map.Super_Cameos(all);
	for (SuperWeaponType spc : all) {
		if ((unsigned)spc < (unsigned)PlayerPtr->SuperWeapon.Count() && Is_Listed(*SuperWeaponTypes[spc])) {
			weapons.push_back(spc);
		}
	}
	std::stable_partition(weapons.begin(), weapons.end(), [](SuperWeaponType spc) {
		return(SuperWeaponTypes[spc]->SuperBarPriorityHouses.Is_In_List(PlayerPtr->OwnCountry));
	});
	return(weapons);
}


int Hit_At(int x, int y)
{
	if (State.Toggle.Width > 0 && State.Toggle.Is_Point_Within(Point2D(x, y))) {
		return(HIT_TOGGLE);
	}
	int const place = Super_Bar_Hit(State.Places, x - State.Origin.X, y - State.Origin.Y);
	if (place >= 0 && place < (int)State.Weapons.size()) {
		return(place);
	}
	return(HIT_NONE);
}


int SuperBarGadgetClass::Clicked_On(KeyNumType & key, unsigned flags, int x, int y)
{
	flags &= Flags;
	int const hit = Hit_At(x, y);
	if (flags == 0 || hit == HIT_NONE) {
		return(false);
	}

	Map.Override_Mouse_Shape(MOUSE_NORMAL, false);
	if (flags & (LEFTPRESS | RIGHTPRESS)) {
		bool const right = (flags & RIGHTPRESS) != 0;
		if (hit == HIT_TOGGLE) {
			if (!right) {
				Super_Bar_Toggle();
			}
		} else {
			SidebarClass::Press_Super_Weapon(State.Weapons[hit], right);
		}
		key = KN_NONE;
	}
	return(true);
}


void Draw_Piece(Surface & surface, Surface const * picture, Point2D const & at)
{
	if (picture != NULL) {
		Draw_PCX_Cameo(surface, *picture, at, surface.Get_Rect());
	}
}


// The weapon's name beside the cameo the mouse is over, in the frame of a tooltip in the modern interface.
void Draw_Hover_Label(Surface & surface, int place)
{
	Rect const label = Super_Bar_Label_Rect(place);
	if (label.Width > 0) {
		if (Modern_Interface()) {
			Draw_Hud_Frame(surface, Rect(label.X - HUD_TIP_PADDING - 1, label.Y - HUD_TIP_PADDING, label.Width + HUD_TIP_PADDING * 2 + 2, label.Height + HUD_TIP_PADDING * 2));
		}
		Fancy_Text_Print(SuperWeaponTypes[State.Weapons[place]]->Full_Name(), surface, surface.Get_Rect(), label.Top_Left(), Fetch_Scheme_By_Name("LightGrey"), TBLACK, TextPrintType(TPF_EFNT|TPF_FULLSHADOW));
	}
}

}


/// <summary>
/// Where the name of the weapon at the place is printed: beside its cameo, or just below the messages and the
/// ShowFPS counts when beside it would print over them.
/// </summary>
Rect Super_Bar_Label_Rect(int place)
{
	if (place < 0 || place >= (int)State.Places.size()) {
		return(Rect(0, 0, 0, 0));
	}
	char const * name = SuperWeaponTypes[State.Weapons[place]]->Full_Name();
	if (name == NULL || name[0] == '\0') {
		return(Rect(0, 0, 0, 0));
	}

	int const height = 12;
	int const width = Font_From_TPF(TPF_EFNT)->String_Pixel_Width(name);
	SuperBarPlace const & where = State.Places[place];
	int const gap = Modern_Interface() ? HUD_TIP_PADDING + HUD_MARGIN : 4;
	Rect label(State.Origin.X + where.X + SUPERBAR_CAMEO_WIDTH + gap, State.Origin.Y + where.Y + (SUPERBAR_CAMEO_HEIGHT - height) / 2, width, height);

	int const below = std::max(Session.Messages.Bottom_Y(), Frame_Rates_Bottom());
	if (label.X + label.Width > Session.Messages.Text_Left() && label.Y < below && label.Y + label.Height > ScreenTacticalRect.Y) {
		label.Y = below + (Modern_Interface() ? HUD_TIP_PADDING + 2 : 2);
	}
	return(label);
}


bool Super_Bar_Enabled(void)
{
	return(UIControls.IsSuperBar && GameActive && ScenarioActive && !Debug_Map && PlayerPtr != NULL && !Is_Watching_Match() && Map.IsSidebarActive);
}


bool Super_Bar_Shown(void)
{
	return(Super_Bar_Enabled() && !IsHidden);
}


void Super_Bar_Toggle(void)
{
	IsHidden = !IsHidden;
}


void Super_Bar_Activate(bool on)
{
	if (on) {
		Gadget().Zap();
		Map.Add_A_Button(Gadget());
		IsGadgetAdded = true;
	} else if (IsGadgetAdded) {
		Map.Remove_A_Button(Gadget());
		IsGadgetAdded = false;
	}
}


/// <summary>
/// Lays the column out for this frame and draws it. The column starts at the top left of the map area, and its
/// toggle button sits at that corner. The area ends above the command bar. The column is a third of the map area
/// wide at most.
/// </summary>
void Super_Bar_Draw(Surface & surface)
{
	State.Weapons.clear();
	State.Places.clear();
	State.Columns.clear();
	State.Toggle = Rect(0, 0, 0, 0);
	State.Top = -1;
	State.Right = -1;
	if (!Super_Bar_Enabled()) {
		return;
	}

	SuperBarLayoutType const & layout = UIControls.SuperBarLayout;
	Rect const view = ScreenTacticalRect;
	bool const modern = Modern_Interface();
	int const margin = modern ? HUD_MARGIN : 2;
	int const left = view.X + margin;
	int const top = view.Y + margin;
	State.Top = top;
	int const bottom = view.Y + view.Height - (modern ? SidebarClass::COMMAND_BAR_HEIGHT + HUD_MARGIN * 3 : margin);

	Surface const * toggle = Side_Picture(IsHidden ? &SideClass::SuperBarOffPCX : &SideClass::SuperBarOnPCX);
	Surface const * head = Side_Picture(&SideClass::SuperBarTopPCX);
	Surface const * middle = Side_Picture(&SideClass::SuperBarCenterPCX);
	Surface const * tail = Side_Picture(&SideClass::SuperBarBottomPCX);

	int const toggle_height = toggle != NULL ? toggle->Get_Height() : 0;
	if (toggle != NULL) {
		State.Toggle = Rect(left, top, toggle->Get_Width(), toggle_height);
		State.Right = left + toggle->Get_Width();
		Draw_Piece(surface, toggle, Point2D(left, top));
	}
	if (IsHidden) {
		return;
	}

	int const head_height = head != NULL ? head->Get_Height() : 0;
	int const tail_height = tail != NULL ? tail->Get_Height() : 0;
	State.Origin = Point2D(left, top + toggle_height + head_height);
	State.Weapons = Listed_Weapons();
	State.Places = Super_Bar_Places(layout, (int)State.Weapons.size(), view.Width / 3, bottom - State.Origin.Y - tail_height);
	State.Weapons.resize(State.Places.size());

	// One backing per column: the top piece above its first cameo, the middle piece at each row and the bottom piece below the last.
	int const column_step = SUPERBAR_CAMEO_WIDTH + std::max(layout.Interval, 0);
	int const row_step = std::max(layout.CameoHeight, 1);
	std::vector<int> rows;
	for (SuperBarPlace const & place : State.Places) {
		if (place.Column >= (int)rows.size()) {
			rows.resize(place.Column + 1, 0);
		}
		rows[place.Column]++;
	}
	for (int column = 0; column < (int)rows.size(); column++) {
		int const x = left + column * column_step;
		int const y = State.Origin.Y;
		int const last = y + (rows[column] - 1) * row_step + SUPERBAR_CAMEO_HEIGHT;
		State.Columns.push_back(Rect(x, y - head_height, SUPERBAR_CAMEO_WIDTH + layout.LeftOffset, last + tail_height - (y - head_height)));
		State.Right = std::max(State.Right, x + SUPERBAR_CAMEO_WIDTH + layout.LeftOffset);
		Draw_Piece(surface, head, Point2D(x, y - head_height));
		for (int row = 0; row < rows[column]; row++) {
			Draw_Piece(surface, middle, Point2D(x, y + row * row_step));
		}
		Draw_Piece(surface, tail, Point2D(x, last));
	}

	for (int place = 0; place < (int)State.Places.size(); place++) {
		SuperBarPlace const & where = State.Places[place];
		SidebarClass::StripClass::Draw_Special_Cameo(surface, Point2D(State.Origin.X + where.X, State.Origin.Y + where.Y), State.Weapons[place]);
	}

	// The gadget covers the toggle and every column, so a click on them reaches the column and not the map.
	Rect bounds = State.Toggle;
	for (Rect const & column : State.Columns) {
		bounds = bounds.Width > 0 ? Union(bounds, column) : column;
	}
	Gadget().X = bounds.X;
	Gadget().Y = bounds.Y;
	Gadget().Width = bounds.Width;
	Gadget().Height = bounds.Height;
}


/// <summary>
/// Draws the name of the weapon under the mouse beside its cameo. Call it after the messages are drawn: the label
/// of a cameo in the rightmost column starts where the message text starts.
/// </summary>
void Super_Bar_Draw_Hover(Surface & surface)
{
	int const hover = Hit_At(Get_Mouse_X(), Get_Mouse_Y());
	if (hover >= 0) {
		Draw_Hover_Label(surface, hover);
	}
}


bool Super_Bar_Blocks_Point(Point2D const & screen_point)
{
	if (State.Toggle.Width > 0 && State.Toggle.Is_Point_Within(screen_point)) {
		return(true);
	}
	for (Rect const & column : State.Columns) {
		if (column.Is_Point_Within(screen_point)) {
			return(true);
		}
	}
	return(false);
}


void Super_Bar_Fire(int place)
{
	if (!Super_Bar_Enabled()) {
		return;
	}
	std::vector<SuperWeaponType> const weapons = Listed_Weapons();
	if (place >= 0 && place < (int)weapons.size()) {
		SidebarClass::Press_Super_Weapon(weapons[place], false);
	}
}


bool Super_Bar_Center(int place, Point2D & center)
{
	if (place == -1 && State.Toggle.Width > 0) {
		center = Point2D(State.Toggle.X + State.Toggle.Width / 2, State.Toggle.Y + State.Toggle.Height / 2);
		return(true);
	}
	if (place >= 0 && place < (int)State.Places.size()) {
		center = Point2D(State.Origin.X + State.Places[place].X + SUPERBAR_CAMEO_WIDTH / 2, State.Origin.Y + State.Places[place].Y + SUPERBAR_CAMEO_HEIGHT / 2);
		return(true);
	}
	return(false);
}


int Super_Bar_Top(void)
{
	return(State.Top);
}


int Super_Bar_Right(void)
{
	return(State.Right);
}


int Super_Bar_Text_Left(int stock_left)
{
	return(State.Right >= 0 ? std::max(stock_left, State.Right + SUPERBAR_TEXT_GAP) : stock_left);
}


int Super_Bar_Count(void)
{
	return(Super_Bar_Enabled() ? (int)Listed_Weapons().size() : 0);
}


int Super_Bar_Weapon_At(int place)
{
	std::vector<SuperWeaponType> const weapons = Listed_Weapons();
	return(place >= 0 && place < (int)weapons.size() ? (int)weapons[place] : -1);
}
