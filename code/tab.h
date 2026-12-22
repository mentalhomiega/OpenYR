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

/* $Header: /CounterStrike/TAB.H 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : TAB.H                                                        *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 12/15/94                                                     *
 *                                                                                             *
 *                  Last Update : December 15, 1994 [JLB]                                      *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "credits.h"
#include "sidebar.h"

#include <vector>

class TabClass: public SidebarClass
{
		typedef SidebarClass BASECLASS;

	public:
		TabClass(void);

		virtual void Serialize(SaveStreamClass & stream) override;

		virtual void AI(KeyNumType &input, Point2D const & xy) override;
		virtual void Draw_It(bool complete=false) override;
		virtual void Draw_Panel_Backdrops(Surface & surface) override;
		static void Draw_Credits_Tab(void);

		// The surface the credits readout draws on: the credits' own while their HUD document shows them, the sidebar's otherwise.
		static Surface & Credits_Canvas(void);
		void Flash_Money(void);

		virtual void One_Time(void) override;							// One-time inits
		void Redraw_Tab(void) {IsToRedraw = true;Flag_To_Redraw();};

		virtual void Init_For_House(void) override;
		virtual void Clear_For_House(void) override;
		virtual void Init_IO(void) override;
		virtual char const * Help_Text(int id) override;

		CreditClass Credits;

		CDTimerClass<FrameTimerClass> FlasherTimer;

	protected:

		/*
		**	If the tab graphic is to be redrawn, then this flag is true.
		*/
		bool IsToRedraw;

	private:

		CDTimerClass<FrameTimerClass> MoneyFlashTimer;

		static ShapeSet const * TabShape;
		static ShapeSet const * CreditsShape;

		/*
		 * The command bar along the bottom of the tactical view. Its buttons are the commands
		 * UIMD.INI lists in [AdvancedCommandBar] ButtonList, or [MultiplayerAdvancedCommandBar]
		 * in a multiplayer game, placed left to right in list order.
		 */
		enum CommandButtonType {
			COMMAND_TEAM01,
			COMMAND_TEAM02,
			COMMAND_TEAM03,
			COMMAND_TYPE_SELECT,
			COMMAND_DEPLOY,
			COMMAND_ATTACK_MOVE,
			COMMAND_GUARD,
			COMMAND_BEACON,
			COMMAND_STOP,
			COMMAND_PLANNING_MODE,
			COMMAND_CHEER,
			COMMAND_COUNT
		};

		struct CommandBarLayout {
			int Y;
			int ButtonX;
			int Slots;
			int OpenCapX;
			int ClosedCapX;
			int RightCapX;
		};

		static CommandBarLayout Command_Bar_Layout(void);
		void Place_Command_Buttons(void);
		static void Draw_Command_Bar(void);
		static void Draw_Classic_Backdrop(Surface & surface, Point2D const & origin, CommandBarLayout const & layout);
		static void Draw_Command_Strip(void);
		static void Release_Command_Strip(void);
		void Command_Bar_AI(KeyNumType & input);
		static void Do_Command(CommandButtonType command);
		static void Use_Command_Icons(void);
		static void Load_Command_Shapes(void);
		static bool Command_Bar_Art_Ready(void);
		static bool Command_Bar_Is_Document(void);
		static bool Command_Strip_Is_Document(void);
		static bool Credits_Are_Document(void);
		static bool Prepare_Credits_Surface(void);
		static void Release_Credits_Surface(void);
		static Rect Command_Button_Rect(int index);
		static Rect Command_Button_Shown_Rect(int index);
		void Track_Command_Bar_Document(void);

		static ShapeSet const * SpacerShape;
		static ShapeSet const * LeftCapShape;
		static ShapeSet const * ButtonBackShape;
		static ShapeSet const * RightCapShape;
		static ShapeSet const * CommandShapes[COMMAND_COUNT];
		static ShapeButtonClass CommandButtons[COMMAND_COUNT];
		static ShapeButtonClass ToggleButton;
		static int CommandSlot[COMMAND_COUNT];
		static bool IsCommandButtonListed[COMMAND_COUNT];		// The button's gadget is in the input list.
		static bool IsCommandButtonShown[COMMAND_COUNT];		// The bar shows the button, as a gadget or in its document.
		static bool WasCommandDocument;
		static bool WasSpectatorView;
		static Rect CommandDocumentBox;
		static bool IsToggleListed;
		static bool IsCommandBarOpen;
		static bool IsCommandIcons;

	public:
		// The modern command bar's frame at its natural size and place, which does not follow the HUD element's settings.
		static Rect Command_Bar_Frame(void);
		static bool Command_Button_Center(char const * name, Point2D & center);

		// The classic command strip where its gadgets stand and its picture is drawn, at its natural size: the bottom rows left
		// of the sidebar's column. Its HUD document shows the picture where the element's settings put it.
		static Rect Command_Strip_Rect(void);

		// Is the gadget region with that id one of the command bar's buttons, whose tooltip moves with the strip?
		static bool Is_Command_Button_Id(unsigned id);

		// What the HUD document of the command bar (docs/INGAME_UI.md) shows: one entry for each button of the list. The box is
		// where the screen shows the button.
		struct CommandBarButton {
			int Index;				// The button's number, which Press_Command_Button takes.
			char const * Name;		// Its ButtonList name, such as "Deploy".
			char const * Code;		// The code of its icon sheet, such as "DP".
			Rect Box;				// In frame pixels, where the bar stands now.
			bool Disabled;
		};

		// Can the bar be a document: does it have the art, and an icon sheet for each button it lists?
		static bool Command_Bar_Uses_Icons(void);
		static std::vector<CommandBarButton> Command_Bar_Buttons(void);

		// Runs the button's command as a click on it does, unless the button is disabled.
		static void Press_Command_Button(int index);

		// Disables or enables a button by its ButtonList name, as the gadget does. Returns false for an unknown name.
		static bool Disable_Command_Button(char const * name, bool disabled);
};
