/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/* $Header: /CounterStrike/TAB.CPP 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : TAB.CPP                                                      *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 12/15/94                                                     *
 *                                                                                             *
 *                  Last Update : September 20, 1995 [JLB]                                     *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   TabClass::AI -- Handles player I/O with the tab buttons.                                  *
 *   TabClass::Draw_It -- Displays the tab buttons as necessary.                               *
 *   TabClass::One_Time -- Performs one time initialization of tab handler class.              *
 *   TabClass::TabClass -- Default construct for the tab button class.                         *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "tab.h"

#include "_convert.h"
#include "_tooltip.h"
#include "_map.h"
#include "_mixfile.h"
#include "_rules.h"
#include "_surface.h"
#include "_uicontrol.h"
#include "cctooltip.h"
#include "dialog.h"
#include "draw.h"
#include "dsurface.h"
#include "goptions.h"
#include "globals.h"
#include "hud.h"
#include "house.h"
#include "hudlayout.h"
#include "init.h"
#include "language/language.h"
#include "mixfile.h"
#include "queue.h"
#include "rules.h"
#include "savestream.h"
#include "scenario.h"
#include "scheme.h"
#include "session.h"
#include "shapeset.h"
#include "surface.h"
#include "techno.h"
#include "uicontrol.h"
#include "ui/hud/uihud.h"
#include "viewzoom.h"
#include "watchview.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

ShapeSet const * TabClass::TabShape = NULL;
ShapeSet const * TabClass::CreditsShape = NULL;
ShapeSet const * TabClass::SpacerShape = NULL;
ShapeSet const * TabClass::LeftCapShape = NULL;
ShapeSet const * TabClass::ButtonBackShape = NULL;
ShapeSet const * TabClass::RightCapShape = NULL;
ShapeSet const * TabClass::CommandShapes[COMMAND_COUNT];
ShapeButtonClass TabClass::CommandButtons[COMMAND_COUNT];
ShapeButtonClass TabClass::ToggleButton;
int TabClass::CommandSlot[COMMAND_COUNT];
bool TabClass::IsCommandButtonListed[COMMAND_COUNT];
bool TabClass::IsCommandButtonShown[COMMAND_COUNT];
bool TabClass::WasCommandDocument = false;
bool TabClass::WasSpectatorView = false;
Rect TabClass::CommandDocumentBox;
bool TabClass::IsToggleListed = false;
bool TabClass::IsCommandBarOpen = true;
bool TabClass::IsCommandIcons = false;

namespace {

// The ButtonList names, in CommandButtonType order (gamemd's table at 0x8427D0).
char const * const CommandNames[] = {
	"Team01", "Team02", "Team03", "TypeSelect", "Deploy", "AttackMove",
	"Guard", "Beacon", "Stop", "PlanningMode", "Cheer"
};

// The tooltips' fallback text, in CommandButtonType order, for when the string table lacks a "Tip:" label.
char const * const CommandTips[] = {
	"Team 1", "Team 2", "Team 3", "Select same type", "Deploy", "Attack move",
	"Guard", "Place beacon", "Stop", "Planning mode", "Cheer"
};

// The modern interface's icon sheet codes, in CommandButtonType order.
char const * const CommandIconCodes[] = {
	"C1", "C2", "C3", "TS", "DP", "AM", "GD", "BC", "ST", "PL", "CH"
};

// Padding between the modern command bar's frame and its icons.
int const COMMAND_ICON_PAD = 5;

ShapeSet const * CommandIconSet = NULL;

// Has a command bar gadget draw onto a surface whose top left corner is the screen point origin, or onto the frame again
// when the surface is NULL.
void Set_Canvas(ShapeButtonClass & gadget, Surface * canvas, Point2D const & origin)
{
	gadget.Canvas = canvas;
	gadget.DrawOffsetX = -origin.X;
	gadget.DrawOffsetY = -origin.Y;
}

enum {
	BUTTON_COMMAND = 300,
	BUTTON_COMMAND_TOGGLE = BUTTON_COMMAND + 20
};

}


/***********************************************************************************************
 * TabClass::TabClass -- Default construct for the tab button class.                           *
 *                                                                                             *
 *    The default constructor merely sets the tab buttons to default non-selected state.       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/15/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
TabClass::TabClass(void) :
	FlasherTimer(0),
	IsToRedraw(false),
	MoneyFlashTimer(0)
{
}


/// <summary>
/// Lists the members the tab bar holds.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void TabClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	// The credit readout and its timers are the player's and drawing moves them on, so they are no part of the game state.
	if (stream.Is_Steady()) {
		return;
	}

	stream.Serialize(Credits);
	stream.Serialize(FlasherTimer);

	// IsToRedraw -- a redraw flag; the load asks for a complete draw anyway.
	stream.Serialize(MoneyFlashTimer);
	// TabShape -- artwork fetched by One_Time.
}


/***********************************************************************************************
 * TabClass::Draw_It -- Displays the tab buttons as necessary.                                 *
 *                                                                                             *
 *    This routine is called whenever the display is being redrawn (in some fashion). The      *
 *    parameter can be used to force the tab buttons to redraw completely. The default action  *
 *    is to only redraw if the tab buttons have been explicitly flagged to be redraw. The      *
 *    result of this is the elimination of unnecessary redraws.                                *
 *                                                                                             *
 * INPUT:   complete -- bool; Force redraw of the entire tab button graphics?                  *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/15/1994 JLB : Created.                                                                 *
 *   05/19/1995 JLB : New EVA style.                                                           *
 *=============================================================================================*/
void TabClass::Draw_It(bool complete)
{
	// The credits are drawn again on the other surface when their document comes up or goes.
	bool const credits_switched = !Debug_Map && Prepare_Credits_Surface();
	if (!Debug_Map) {

		/*
		**	Redraw the top bar imagery if flagged to do so or if the entire display needs
		**	to be redrawn.
		*/
		// Yuri's Revenge has no tab bar above the tactical view; only the credit readout remains.
		if (complete || IsToRedraw || credits_switched) {
			Draw_Credits_Tab();
		}
	}

	if (!Debug_Map) {
		Credits.Graphic_Logic(complete || IsToRedraw || credits_switched);
		IsToRedraw = false;
		// Over the map, the bar is drawn after it, in Draw_Panel_Backdrops.
		if (!Map_Under_Hud()) {
			Draw_Command_Bar();
		}
	}

	BASECLASS::Draw_It(complete);
}


/// <summary>
/// Draws the tab backdrop for the credits and the mission timer.
/// This routine lays down the sidebar tab imagery that the credits readout is printed
/// over, and prints the mission timer alongside it whenever a timer is running. The
/// credit display calls this before it prints the new money value.
/// </summary>
void TabClass::Draw_Credits_Tab(void)
{
	Surface & canvas = Credits_Canvas();
	// Yuri's Revenge clears the readout with its own backdrop; TS used a frame of the tab art.
	if (Modern_Interface()) {
		Draw_Hud_Well(*SidebarSurface, Hud_Layout().Credits);
		if (PlayerPtr != NULL && !PlayerPtr->IsObserver) {
			Draw_Hud_Glyph(*SidebarSurface, Hud_Layout().Credits, HUD_GLYPH_CREDITS, Hud_Glyph_Color(HUD_GLYPH_CREDITS));
		}
	} else if (CreditsShape != NULL) {
		Draw_Shape(canvas, *SidebarDrawer, CreditsShape, 0, Point2D(0, 0), canvas.Get_Rect());
	} else {
		Draw_Shape(canvas, *SidebarDrawer, TabShape, 2, Point2D(0, 0), canvas.Get_Rect());
	}

	BASECLASS::IsToBlitSidebar = true;
}


/// <summary>
/// Does the classic credits' HUD document show their picture? The sidebar's document shows the rest of the column.
/// </summary>
bool TabClass::Credits_Are_Document(void)
{
	return(!Modern_Interface() && UIHud.Replaces("credits") && UIHud.Replaces("sidebar"));
}


Surface & TabClass::Credits_Canvas(void)
{
	return(Credits_Are_Document() && CreditsSurface != NULL ? *CreditsSurface : *SidebarSurface);
}


/// <summary>
/// Makes the credits' own surface while their document shows them, and gives it back once it is gone.
/// </summary>
/// <returns>True when the surface came or went, so the credits must be drawn again on the surface they now use.</returns>
bool TabClass::Prepare_Credits_Surface(void)
{
	if (!Credits_Are_Document()) {
		bool const had = CreditsSurface != NULL;
		Release_Credits_Surface();
		return(had);
	}
	if (CreditsSurface != NULL && CreditsSurface->Get_Width() == SIDE_WIDTH && CreditsSurface->Get_Height() == CREDITS_HEIGHT) {
		return(false);
	}
	delete CreditsSurface;
	CreditsSurface = new DSurface(SIDE_WIDTH, CREDITS_HEIGHT);
	return(true);
}


void TabClass::Release_Credits_Surface(void)
{
	delete CreditsSurface;
	CreditsSurface = NULL;
}


/***********************************************************************************************
 * TabClass::AI -- Handles player I/O with the tab buttons.                                    *
 *                                                                                             *
 *    This routine is called every game tick and passed whatever key the player has supplied.  *
 *    If the input selects a tab button, then the graphic gets updated accordingly.            *
 *                                                                                             *
 * INPUT:   input -- The player's input character (might be mouse click).                      *
 *                                                                                             *
 *          x,y   -- Mouse coordinates at time of input.                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/15/1994 JLB : Created.                                                                 *
 *   12/31/1994 JLB : Uses mouse coordinate parameters.                                        *
 *   05/31/1995 JLB : Fixed to handle mouse shape properly.                                    *
 *   08/25/1995 JLB : Handles new scrolling option.                                            *
 *=============================================================================================*/
void TabClass::AI(KeyNumType &input, Point2D const & xy)
{
	if (MoneyFlashTimer == 1) {
		IsToRedraw = true;
		Flag_To_Redraw();
	}

	Credits.AI();
	Track_Command_Bar_Document();
	if (IsCommandIcons) {
		for (int index = 0; index < COMMAND_COUNT; index++) {
			CommandButtons[index].Track_Hover(xy);
		}
	}
	Command_Bar_AI(input);
	BASECLASS::AI(input, xy);
}


/***********************************************************************************************
 * TabClass::One_Time -- Performs one time initialization of tab handler class.                *
 *                                                                                             *
 *    This routine will perform any one time initializations of the tab handler class. This    *
 *    typically includes the loading of the shapes that appear on it.                          *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/20/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void TabClass::One_Time(void)
{
	BASECLASS::One_Time();
}


/// <summary>
/// Initializes the tab bar for the player's house.
/// This routine is called once the player's house has been established. It fetches the
/// tab artwork and resets the credits readout so that it will tick up from nothing.
/// </summary>
void TabClass::Init_For_House(void)
{
	BASECLASS::Init_For_House();
	TabShape = (ShapeSet const *)MixFileClass::Retrieve("TABS.SHP");
	CreditsShape = (ShapeSet const *)MixFileClass::Retrieve("CREDITS.SHP");
	Credits.Current = 0;

	SpacerShape = (ShapeSet const *)MixFileClass::Retrieve("LSPACER.SHP");
	LeftCapShape = (ShapeSet const *)MixFileClass::Retrieve("LENDCAP.SHP");
	ButtonBackShape = (ShapeSet const *)MixFileClass::Retrieve("BTTNBKGD.SHP");
	RightCapShape = (ShapeSet const *)MixFileClass::Retrieve("RENDCAP.SHP");
	Load_Command_Shapes();

	bool multiplayer = Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH;
	std::vector<std::string> const & names = multiplayer ? UIControls.MultiplayerCommandBarButtons : UIControls.CommandBarButtons;
	for (int index = 0; index < COMMAND_COUNT; index++) {
		CommandSlot[index] = -1;
	}

	// An unknown name still takes up its place in the row.
	for (int position = 0; position < (int)names.size(); position++) {
		for (int index = 0; index < COMMAND_COUNT; index++) {
			if (std::strcmp(names[position].c_str(), CommandNames[index]) == 0) {
				CommandSlot[index] = position;
				break;
			}
		}
	}

	Use_Command_Icons();
	Place_Command_Buttons();
}


/// <summary>
/// Gives the modern command bar the side's icon sheets in place of Yuri's Revenge's buttons, when
/// every command in the row has one. Otherwise the bar keeps the Yuri's Revenge art.
/// </summary>
void TabClass::Load_Command_Shapes(void)
{
	for (int index = 0; index < COMMAND_COUNT; index++) {
		char name[16];
		std::snprintf(name, sizeof(name), "BUTTON%02d.SHP", index);
		CommandShapes[index] = (ShapeSet const *)MixFileClass::Retrieve(name);
	}
}


bool TabClass::Command_Bar_Art_Ready(void)
{
	return(LeftCapShape != NULL && ButtonBackShape != NULL && RightCapShape != NULL);
}


void TabClass::Use_Command_Icons(void)
{
	IsCommandIcons = false;
	CommandIconSet = Hud_Icon(CommandIconCodes[0]);
	for (int index = 0; index < COMMAND_COUNT; index++) {
		CommandButtons[index].IsHudIcon = false;
	}
	if (!Modern_Interface()) {
		return;
	}

	ShapeSet const * icons[COMMAND_COUNT] {};
	for (int index = 0; index < COMMAND_COUNT; index++) {
		icons[index] = Hud_Icon(CommandIconCodes[index]);
		if (icons[index] == NULL && CommandSlot[index] >= 0) {
			return;
		}
	}
	for (int index = 0; index < COMMAND_COUNT; index++) {
		CommandShapes[index] = icons[index];
		CommandButtons[index].IsHudIcon = true;
	}
	IsCommandIcons = true;
}


void TabClass::Clear_For_House(void)
{
	Release_Command_Strip();
	Release_Credits_Surface();
	TabShape = NULL;
	CreditsShape = NULL;
	SpacerShape = NULL;
	LeftCapShape = NULL;
	ButtonBackShape = NULL;
	RightCapShape = NULL;
	for (int index = 0; index < COMMAND_COUNT; index++) {
		CommandShapes[index] = NULL;
		CommandButtons[index].Set_Shape(NULL);
	}
	ToggleButton.Set_Shape(NULL);
	IsCommandIcons = false;
	BASECLASS::Clear_For_House();
}


/// <summary>
/// Flashes the credits readout to catch the player's eye.
/// This routine is used when something has happened that the player really ought to
/// notice about the state of his funds, such as running short of cash. The tab bar is
/// flagged for redraw and the money display pulses for a moment before settling down.
/// </summary>
void TabClass::Flash_Money(void)
{
	IsToRedraw = true;
	Flag_To_Redraw();
	MoneyFlashTimer = 7;
}


/// <summary>
/// Rebuilds the button list and adds the command bar's buttons to it.
/// </summary>
void TabClass::Init_IO(void)
{
	BASECLASS::Init_IO();

	for (int index = 0; index < COMMAND_COUNT; index++) {
		IsCommandButtonListed[index] = false;
		IsCommandButtonShown[index] = false;
	}
	IsToggleListed = false;
	Place_Command_Buttons();
}


/// <summary>
/// Measures the command bar from its artwork and the screen size, as gamemd's FUN_0072fc60 does.
/// The bar fills the bottom 32 rows left of the sidebar: the spacer from the left edge, then
/// the left end cap, as many button backgrounds as fit, and the right end cap against the
/// sidebar. A closed bar has its left end cap next to the right one and no buttons.
/// </summary>
TabClass::CommandBarLayout TabClass::Command_Bar_Layout(void)
{
	CommandBarLayout layout {};
	layout.Y = VisibleRect.Height - SidebarClass::COMMAND_BAR_HEIGHT;
	if (!Command_Bar_Art_Ready()) {
		return(layout);
	}

	int capwidth = LeftCapShape->Get_Width();
	int backwidth = std::max(1, ButtonBackShape->Get_Width());
	int rightwidth = RightCapShape->Get_Width();

	// The modern interface's bar sits in a frame in the bottom-left corner, with just the slots it uses.
	if (Modern_Interface()) {
		int used = 0;
		for (int index = 0; index < COMMAND_COUNT; index++) {
			if (CommandShapes[index] != NULL) {
				used = std::max(used, CommandSlot[index] + 1);
			}
		}
		layout.Y = VisibleRect.Height - SidebarClass::COMMAND_BAR_HEIGHT - HUD_MARGIN - 3;
		if (IsCommandIcons) {
			layout.ButtonX = HUD_MARGIN + COMMAND_ICON_PAD;
			layout.OpenCapX = layout.ButtonX;
			layout.ClosedCapX = layout.ButtonX;
			layout.Slots = used;
			layout.RightCapX = layout.ButtonX + std::max(0, used * (HUD_BUTTON_SIZE + HUD_BUTTON_GAP) - HUD_BUTTON_GAP) + COMMAND_ICON_PAD - 3;
			return(layout);
		}
		layout.OpenCapX = HUD_MARGIN + 3;
		layout.ClosedCapX = layout.OpenCapX;
		layout.ButtonX = layout.OpenCapX + capwidth;
		layout.Slots = used;
		layout.RightCapX = layout.ButtonX + (IsCommandBarOpen ? used * backwidth : 0);
		return(layout);
	}

	layout.RightCapX = VisibleRect.Width - Sidebar_Surface_Width() - rightwidth;
	layout.Slots = std::max(0, (VisibleRect.Width - capwidth - Sidebar_Surface_Width() - rightwidth) / backwidth);
	layout.ButtonX = layout.RightCapX - layout.Slots * backwidth;
	layout.OpenCapX = layout.ButtonX - capwidth;
	layout.ClosedCapX = layout.RightCapX - capwidth;
	return(layout);
}


/// <summary>
/// The screen rectangle of the modern interface's command bar frame, which the map does not
/// take clicks inside. It is empty until the bar's artwork is loaded.
/// </summary>
Rect TabClass::Command_Bar_Frame(void)
{
	if (!Command_Bar_Art_Ready()) {
		return(Rect(0, 0, 0, 0));
	}
	CommandBarLayout const layout = Command_Bar_Layout();
	int const right = layout.RightCapX + 3;
	return(Rect(HUD_MARGIN, layout.Y - 3, right - HUD_MARGIN, SidebarClass::COMMAND_BAR_HEIGHT + 6));
}


/// <summary>
/// Finds the centre of the command bar button with the given ButtonList name, in screen pixels.
/// Returns false when the bar does not show that button.
/// </summary>
bool TabClass::Command_Button_Center(char const * name, Point2D & center)
{
	for (int index = 0; index < COMMAND_COUNT; index++) {
		if (std::strcmp(name, CommandNames[index]) == 0 && IsCommandButtonShown[index]) {
			Rect const box = Command_Button_Shown_Rect(index);
			center = Point2D(box.X + box.Width / 2, box.Y + box.Height / 2);
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Is the modern bar drawn by its HUD document, with its buttons as the document's, rather than by this class?
/// </summary>
bool TabClass::Command_Bar_Is_Document(void)
{
	return(Modern_Interface() && UIHud.Replaces("command-bar"));
}


/// <summary>
/// Does the classic strip's HUD document show its picture? The strip's gadgets stay where they are laid out.
/// </summary>
bool TabClass::Command_Strip_Is_Document(void)
{
	return(!Modern_Interface() && UIHud.Replaces("command-bar"));
}


Rect TabClass::Command_Strip_Rect(void)
{
	return(Rect(0, VisibleRect.Height - SidebarClass::COMMAND_BAR_HEIGHT, VisibleRect.Width - Sidebar_Surface_Width(), SidebarClass::COMMAND_BAR_HEIGHT));
}


bool TabClass::Is_Command_Button_Id(unsigned id)
{
	return(id >= BUTTON_COMMAND && id < BUTTON_COMMAND + COMMAND_COUNT);
}


bool TabClass::Command_Bar_Uses_Icons(void)
{
	return(IsCommandIcons && Command_Bar_Art_Ready());
}


/// <summary>
/// The button's place in frame pixels where its gadget lays it out, or inside the HUD element's box when the modern
/// document draws the bar, at the element's scale.
/// </summary>
Rect TabClass::Command_Button_Rect(int index)
{
	ShapeButtonClass const & button = CommandButtons[index];
	if (!Command_Bar_Is_Document()) {
		return(Rect(button.X, button.Y, button.Width, button.Height));
	}

	HudLayoutClass layout(Hud_Current_Input(true));
	Rect const box = layout.Box(HUD_COMMAND_BAR);
	int const scale = layout.Applied_Settings(HUD_COMMAND_BAR).Scale;
	int const pitch = HUD_BUTTON_SIZE + HUD_BUTTON_GAP;
	return(Rect(box.X + (COMMAND_ICON_PAD + CommandSlot[index] * pitch) * scale / 100, box.Y + COMMAND_ICON_PAD * scale / 100,
		HUD_BUTTON_SIZE * scale / 100, HUD_BUTTON_SIZE * scale / 100));
}


/// <summary>
/// The button's place in frame pixels where the screen shows it, which differs from its gadget's while the classic strip's
/// document moves or scales the strip.
/// </summary>
Rect TabClass::Command_Button_Shown_Rect(int index)
{
	Rect const box = Command_Button_Rect(index);
	return(Command_Strip_Is_Document() ? Hud_Strip_Shown_Rect(box) : box);
}


std::vector<TabClass::CommandBarButton> TabClass::Command_Bar_Buttons(void)
{
	std::vector<CommandBarButton> buttons;
	for (int index = 0; index < COMMAND_COUNT; index++) {
		if (IsCommandButtonShown[index]) {
			buttons.push_back({index, CommandNames[index], CommandIconCodes[index], Command_Button_Shown_Rect(index), CommandButtons[index].Is_Disabled()});
		}
	}
	std::sort(buttons.begin(), buttons.end(), [](CommandBarButton const & left, CommandBarButton const & right) {
		return(CommandSlot[left.Index] < CommandSlot[right.Index]);
	});
	return(buttons);
}


void TabClass::Press_Command_Button(int index)
{
	if (index >= 0 && index < COMMAND_COUNT && IsCommandButtonShown[index] && !CommandButtons[index].Is_Disabled()) {
		Do_Command(CommandButtonType(index));
	}
}


bool TabClass::Disable_Command_Button(char const * name, bool disabled)
{
	for (int index = 0; index < COMMAND_COUNT; index++) {
		if (std::strcmp(name, CommandNames[index]) == 0) {
			disabled ? CommandButtons[index].Disable() : CommandButtons[index].Enable();
			return(true);
		}
	}
	return(false);
}


/// <summary>
/// Hands the bar's buttons to its HUD document, or takes them back, when the document comes or goes or moves. A spectator
/// has no bar.
/// </summary>
void TabClass::Track_Command_Bar_Document(void)
{
	bool const document = Command_Bar_Is_Document();
	bool const spectator = Spectator_View_On();
	Rect const box = document ? Hud_Place(HUD_COMMAND_BAR).Box : Rect(0, 0, 0, 0);
	if (document != WasCommandDocument || box != CommandDocumentBox || spectator != WasSpectatorView) {
		WasSpectatorView = spectator;
		WasCommandDocument = document;
		CommandDocumentBox = box;
		Place_Command_Buttons();
	}
}


/// <summary>
/// Positions the command bar's buttons and keeps the input list holding exactly the ones the
/// bar shows: the end cap that opens or closes the bar, and while it is open, each listed
/// command whose place in the row fits on the screen.
/// </summary>
void TabClass::Place_Command_Buttons(void)
{
	CommandBarLayout layout = Command_Bar_Layout();
	bool ready = Command_Bar_Art_Ready() && !Spectator_View_On();

	ToggleButton.ID = BUTTON_COMMAND_TOGGLE;
	ToggleButton.IsSticky = true;
	ToggleButton.ShapeDrawer = SidebarDrawer;
	ToggleButton.Set_Shape(LeftCapShape);
	ToggleButton.Set_Position(IsCommandBarOpen ? layout.OpenCapX : layout.ClosedCapX, layout.Y);
	ToggleButton.Flag_To_Redraw();
	bool toggle = ready && !IsCommandIcons;
	if (toggle != IsToggleListed) {
		if (toggle) {
			ToggleButton.Zap();
			Add_A_Button(ToggleButton);
		} else {
			Remove_A_Button(ToggleButton);
		}
		IsToggleListed = toggle;
	}

	bool const document = Command_Bar_Is_Document();

	// The modern icon bar has no end cap and stays open.
	int backwidth = ready ? ButtonBackShape->Get_Width() : 0;
	int pitch = IsCommandIcons ? HUD_BUTTON_SIZE + HUD_BUTTON_GAP : backwidth;
	int y = IsCommandIcons ? layout.Y + COMMAND_ICON_PAD - 3 : layout.Y;
	for (int index = 0; index < COMMAND_COUNT; index++) {
		ShapeButtonClass & button = CommandButtons[index];
		int x = layout.ButtonX + CommandSlot[index] * pitch;
		bool shown = ready && CommandSlot[index] >= 0 && CommandShapes[index] != NULL
			&& (IsCommandIcons ? CommandSlot[index] < layout.Slots : IsCommandBarOpen && x + backwidth <= layout.RightCapX);

		button.ID = BUTTON_COMMAND + index;
		button.IsSticky = true;
		button.ShapeDrawer = SidebarDrawer;
		button.IsPressed = false;
		button.Set_Shape(CommandShapes[index]);
		button.Set_Position(x, y);
		button.Flag_To_Redraw();

		// A document takes the clicks of its buttons, so only the tooltips stay with this class.
		bool const listed = shown && !document;
		if (listed != IsCommandButtonListed[index]) {
			if (listed) {
				button.Zap();
				Add_A_Button(button);
			} else {
				Remove_A_Button(button);
			}
			IsCommandButtonListed[index] = listed;
		}
		IsCommandButtonShown[index] = shown;

		if (ToolTips != NULL) {
			if (shown) {
				ToolTip tooltip;
				tooltip.ID = button.ID;
				tooltip.Text = TXT_NONE;
				Rect const box = Command_Button_Rect(index);
				tooltip.Region.Set(box.X, box.Y, box.Width, box.Height);
				ToolTips->Replace(&tooltip);
			} else {
				ToolTips->Remove(button.ID);
			}
		}
	}
}


/// <summary>
/// The tooltip for a command bar button is its "Tip:" label from the string table, as gamemd's;
/// other gadgets get the sidebar's text.
/// </summary>
char const * TabClass::Help_Text(int id)
{
	if (id >= BUTTON_COMMAND && id < BUTTON_COMMAND + COMMAND_COUNT) {
		static std::string _text;
		std::string const label = std::string("Tip:") + CommandNames[id - BUTTON_COMMAND];
		_text = Panel_Text(label.c_str(), CommandTips[id - BUTTON_COMMAND]);
		return(_text.c_str());
	}
	return(BASECLASS::Help_Text(id));
}


/// <summary>
/// Draws the command bar over the finished map, for the modern interface and for the classic one while the map takes the
/// whole screen.
/// </summary>
void TabClass::Draw_Panel_Backdrops(Surface & surface)
{
	Draw_Command_Bar();
	BASECLASS::Draw_Panel_Backdrops(surface);
}


/// <summary>
/// Draws the classic strip's spacer, button backgrounds and right end cap onto a surface whose top left corner is the
/// screen point origin.
/// </summary>
void TabClass::Draw_Classic_Backdrop(Surface & surface, Point2D const & origin, CommandBarLayout const & layout)
{
	Rect const clip = surface.Get_Rect();
	Draw_Shape(surface, *SidebarDrawer, SpacerShape, 0, Point2D(0, layout.Y) - origin, clip);
	if (IsCommandBarOpen) {
		for (int slot = 0; slot < layout.Slots; slot++) {
			Draw_Shape(surface, *SidebarDrawer, ButtonBackShape, 0, Point2D(layout.ButtonX + slot * ButtonBackShape->Get_Width(), layout.Y) - origin, clip);
		}
	}
	Draw_Shape(surface, *SidebarDrawer, RightCapShape, 0, Point2D(layout.RightCapX, layout.Y) - origin, clip);
}


/// <summary>
/// Draws the classic strip onto its own surface, for its HUD document to show, when something on it changed: the layout, the
/// end cap that opens or closes it, or a button that was drawn, pressed, released or enabled or disabled since. Otherwise the
/// surface is left as it is, so that the document sends nothing.
/// </summary>
void TabClass::Draw_Command_Strip(void)
{
	Rect const strip = Command_Strip_Rect();
	CommandBarLayout const layout = Command_Bar_Layout();

	// What the surface was last drawn for, and the gadgets whose state it shows: the end cap and each button listed.
	struct DrawnKey {
		int Y, ButtonX, Slots, RightCapX;
		bool Open;
		bool operator==(DrawnKey const &) const = default;
	};
	static DrawnKey _drawn {};
	DrawnKey const key {layout.Y, layout.ButtonX, layout.Slots, layout.RightCapX, IsCommandBarOpen};

	bool dirty = key != _drawn;
	if (CommandStripSurface == NULL || CommandStripSurface->Get_Width() != strip.Width || CommandStripSurface->Get_Height() != strip.Height) {
		delete CommandStripSurface;
		CommandStripSurface = new DSurface(strip.Width, strip.Height);
		dirty = true;
	}

	ShapeButtonClass * gadgets[COMMAND_COUNT + 1];
	int count = 0;
	if (IsToggleListed) {
		gadgets[count++] = &ToggleButton;
	}
	for (int index = 0; index < COMMAND_COUNT; index++) {
		if (IsCommandButtonListed[index]) {
			gadgets[count++] = &CommandButtons[index];
		}
	}
	for (int index = 0; index < count; index++) {
		Set_Canvas(*gadgets[index], CommandStripSurface, strip.Top_Left());
		dirty |= gadgets[index]->IsDrawn || gadgets[index]->Is_To_Redraw();
	}
	if (!dirty) {
		return;
	}

	_drawn = key;
	CommandStripSurface->Fill(0);
	Draw_Classic_Backdrop(*CommandStripSurface, strip.Top_Left(), layout);
	for (int index = 0; index < count; index++) {
		gadgets[index]->Draw_Me(true);
		gadgets[index]->IsDrawn = false;
	}
}


/// <summary>
/// Gives back the strip's own surface and lets its buttons draw onto the frame again, once the strip's document is gone.
/// </summary>
void TabClass::Release_Command_Strip(void)
{
	if (CommandStripSurface == NULL) {
		return;
	}
	delete CommandStripSurface;
	CommandStripSurface = NULL;
	for (ShapeButtonClass & button : CommandButtons) {
		Set_Canvas(button, NULL, Point2D(0, 0));
		button.Flag_To_Redraw();
	}
	Set_Canvas(ToggleButton, NULL, Point2D(0, 0));
	ToggleButton.Flag_To_Redraw();
}


/// <summary>
/// Draws the command bar's background under its buttons, as TabClass::Draw (0x6D0A20) does.
/// The bar is redrawn every frame because the tactical view's background pass can cover it.
/// </summary>
void TabClass::Draw_Command_Bar(void)
{
	if (SpacerShape == NULL || ButtonBackShape == NULL || RightCapShape == NULL || CompositeSurface == NULL || UIHud.Is_Suspended() || Spectator_View_On()) {
		return;
	}

	if (Command_Strip_Is_Document()) {
		Draw_Command_Strip();
		return;
	}
	Release_Command_Strip();

	CommandBarLayout layout = Command_Bar_Layout();
	Rect clip = CompositeSurface->Get_Rect();

	if (Modern_Interface()) {
		// Init_For_House can run before the player's side is known.
		if (Hud_Icon(CommandIconCodes[0]) != CommandIconSet) {
			Load_Command_Shapes();
			Use_Command_Icons();
			Map.Place_Command_Buttons();
			layout = Command_Bar_Layout();
		}
		if (!Command_Bar_Is_Document()) {
			Draw_Hud_Frame(*CompositeSurface, Command_Bar_Frame());
		}
		if (IsCommandBarOpen && !IsCommandIcons) {
			for (int slot = 0; slot < layout.Slots; slot++) {
				Draw_Shape(*CompositeSurface, *SidebarDrawer, ButtonBackShape, 0, Point2D(layout.ButtonX + slot * ButtonBackShape->Get_Width(), layout.Y), clip);
			}
		}
	} else {
		Draw_Classic_Backdrop(*CompositeSurface, Point2D(0, 0), layout);
	}

	ToggleButton.Flag_To_Redraw();
	for (int index = 0; index < COMMAND_COUNT; index++) {
		if (IsCommandButtonListed[index]) {
			CommandButtons[index].Flag_To_Redraw();
		}
	}
}


/// <summary>
/// Acts on a click on the command bar: the end cap opens or closes the bar, and a command
/// button runs its command. The click is consumed either way.
/// </summary>
void TabClass::Command_Bar_AI(KeyNumType & input)
{
	if (input == (BUTTON_COMMAND_TOGGLE | KN_BUTTON)) {
		ToggleButton.IsPressed = false;
		input = KN_NONE;
		IsCommandBarOpen = !IsCommandBarOpen;
		Place_Command_Buttons();
		return;
	}

	for (int index = 0; index < COMMAND_COUNT; index++) {
		if (input == ((BUTTON_COMMAND + index) | KN_BUTTON)) {
			CommandButtons[index].IsPressed = false;
			input = KN_NONE;
			Do_Command(CommandButtonType(index));
			return;
		}
	}
}


/// <summary>
/// Runs a command bar button's command through the matching keyboard command. A team button
/// makes the selection into its team while the team is empty and selects the team otherwise.
/// The Beacon button starts beacon placement as the PlaceBeacon command does.
/// </summary>
void TabClass::Do_Command(CommandButtonType command)
{
	struct CommandKeyword {
		CommandButtonType Command;
		char const * Name;
	};
	static CommandKeyword const keywords[] = {
		{COMMAND_TYPE_SELECT, "SelectType"},
		{COMMAND_DEPLOY, "DeployObject"},
		{COMMAND_GUARD, "GuardObject"},
		{COMMAND_STOP, "StopObject"},
		{COMMAND_ATTACK_MOVE, "AttackMove"},
		{COMMAND_BEACON, "PlaceBeacon"},
		{COMMAND_CHEER, "AllToCheer"},
	};
	for (CommandKeyword const & keyword : keywords) {
		if (keyword.Command == command) {
			Execute_Command(keyword.Name);
			return;
		}
	}

	switch (command) {
		case COMMAND_TEAM01:
		case COMMAND_TEAM02:
		case COMMAND_TEAM03:
		{
			int team = command - COMMAND_TEAM01 + 1;
			bool empty = !Team_Has_Members(team);
			char name[32];
			std::snprintf(name, sizeof(name), empty ? "TeamCreate_%d" : "TeamSelect_%d", team);
			Execute_Command(name);
			break;
		}

		// A click toggles planning mode: the first click starts it and the next one commits the plan.
		case COMMAND_PLANNING_MODE:
			Map.Planning_Mode_Control(-1, -1);
			break;

		default:
			break;
	}
}
