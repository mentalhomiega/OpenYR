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

/* $Header: /CounterStrike/SIDEBAR.H 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : SIDEBAR.H                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : October 20, 1994                                             *
 *                                                                                             *
 *                  Last Update : October 20, 1994   [JLB]                                     *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#pragma once

#include "control.h"
#include "gadget.h"
#include "power.h"
#include "shapebtn.h"
#include "stage.h"

#include <string>
#include <vector>

#include "rtti.hh"
#include "super.hh"


class InitClass {};
class FactoryClass;
class TechnoTypeClass;

class SidebarClass : public PowerClass
{
		typedef PowerClass BASECLASS;

	public:
		virtual void Serialize(SaveStreamClass & stream) override;

	public:
		/*
		**	These constants are used to control the sidebar rendering. They are instantiated
		**	as enumerations since C++ cannot use "const" in this context.
		*/
		enum SideBarClassEnums {
			SIDE_Y=158,						// The Y position of sidebar upper left corner, below the radar.
			VIEW_TOP=0,						// The tactical view starts at the top of the screen.
			COMMAND_BAR_HEIGHT=32,			// The strip below the tactical view kept for the command bar.
			SIDE_WIDTH=168,					// Width of the entire sidebar (in pixels).
			SIDE_BODY_Y=138,				/// Y position where the sidebar body (below the radar) begins.
			CREDITS_HEIGHT=16,				/// Height of the credits readout area at the top of the sidebar.

			COLUMN_ONE_X=24,				// Sidestrip upper left coordinates...
			COLUMN_ONE_Y=26,
			COLUMN_TWO_X=92,
			COLUMN_TWO_Y=26,

			BUTTON_ONE_X=31,				// Left button X coordinate.
			BUTTON_ONE_Y=-9,				// Left button Y coordinate.
			BUTTON_SPACING=27,				/// Spacing between the top row buttons (in pixels).

			GADGET_CAMEO=1000,				/// Tooltip ID of the first cameo slot.

			GRID_X=22,						// Upper left of the cameo grid, relative to the sidebar.
			GRID_Y=69,

			// One strip per sidebar tab: buildings, defenses, infantry, vehicles with aircraft, and the support powers tab.
			COLUMNS=5,
			SUPPORT_TAB=4					// The tab that holds superweapons and support powers when the modern sidebar has one.
		};

		static ShapeSet const * SidebarShape;

		/*
		 * This is the repeating middle section of the sidebar backdrop. It is stacked
		 * once for every visible object slot, so that one set of artwork covers the
		 * sidebar at whatever height the current screen resolution gives it.
		 */
		static ShapeSet const * SidebarMiddleShape;

		/*
		 * This is the bottom cap of the sidebar backdrop, drawn directly below the last
		 * of the stacked middle sections.
		 */
		static ShapeSet const * SidebarBottomShape;

		/*
		 * This is the small panel drawn below the bottom cap. It dresses up the strip of
		 * sidebar left over beneath the object slots.
		 */
		static ShapeSet const * SidebarAddonShape;

		SidebarClass(void);

		/*
		**	Initialization
		*/
		virtual void One_Time(void) override;                       // One-time inits
		void Fetch_Shared_Shapes(void);
		virtual void Init_Clear(void) override;                     // Clears all to known state
		virtual void Init_IO(void) override;                        // Inits button list
		virtual void Init_For_House(void) override;
		virtual void Clear_For_House(void) override;
		void Reload_Sidebar(void);							// Resets each strip to the sidebar grid
		void Layout_Strips(void);
		void Toggle_Cameo_Text(bool on);

		virtual void AI(KeyNumType & input, Point2D const & xy) override;
		virtual void Draw_It(bool complete) override;
		virtual void Reposition_Sidebar(void) override;
		virtual char const * Help_Text(int id) override;

		// What the repair button and its key do: start or end the repair mode, or turn the repair of structures on or off
		// under ExtendedPlayerRepair (Phobos).
		void Press_Repair(void);

		// Is the tooltip identifier one of a build cameo?
		static bool Is_Cameo_Id(int id);

		void Zoom_Mode_Control(void);
		bool Abandon_Production(RTTIType type, FactoryClass * factory);
		bool Activate(int control);
		bool Add(RTTIType type, int ID);
		bool Sidebar_Click(KeyNumType & input, int x, int y);

		// Shows the strip of the tab given; the other strips keep running out of sight.
		void Set_Tab(int tab);

		// Does the modern sidebar list superweapons and support powers on a tab of their own? A rule or map key
		// beats uimd.ini, which beats the player's SupportPowersTab option. The classic sidebar never has the tab.
		static bool Support_Tab_Wanted(void);

		// Are the queue count and the Hold and Ready labels set on dark plates? A rule or map key beats uimd.ini, which beats the player's
		// CameoLabelPlates option. The classic sidebar never has them.
		static bool Cameo_Plates_Wanted(void);

		// Is the tab drawn and clickable? The four stock tabs always are; the support powers tab only when wanted and drawn for the side.
		static bool Tab_Visible(int tab);

		// Brings the strips and the tab button in line with Support_Tab_Wanted, moving the superweapon cameos to the tab that holds them now.
		void Sync_Support_Tab(void);

		// Records a building that has just finished, for the structure or defense tab that lists it.
		void Note_Completed_Building(BuildingClass * building);

		// Finds again the completed buildings the factories hold, which a save does not keep.
		void Find_Completed_Buildings(void);

		// Forgets the building given, if a tab holds it as its completed building.
		void Forget_Completed_Building(ObjectClass const * building);

		// The completed building the tab holds, or NULL when it holds none that is still waiting to be placed.
		BuildingClass * Completed_Building(int tab);

		// Starts placing the tab's completed building, as clicking its cameo does.
		void Place_Completed_Building(int tab);

		// Flags every strip to redraw, for changes that can show on any tab.
		void Flag_Strips_To_Redraw(void);

		// Shows or hides the grid key on each of the first cameos while the grid build modifier is held. A change redraws the strips.
		void Set_Grid_Labels(bool shown);

		// Starts the cameo that the grid key at the index starts, as a left click on that cameo does. A key with no cameo does nothing.
		void Grid_Build(int index);

		// Presses a superweapon's cameo, as a click on it does. The superweapon sidebar uses it for its own cameos.
		static void Press_Super_Weapon(SuperWeaponType spc, bool right);

		// Lists the superweapons the sidebar holds a cameo for, in the order of its strip.
		void Super_Cameos(std::vector<SuperWeaponType> & list);

		// Makes the cameo of the object type given flash for a number of frames.
		void Flash_Cameo(TechnoTypeClass const * type, int frames);

		// Does the modern build panel block the map at this screen point? Only its drawn opaque pieces do: the radar,
		// buttons, readouts, power bar, tabs, scroll arrows, frame and the cameos that are shown. The empty cameo slots and the
		// backing between pieces let the map show through, so they pass clicks and bands to it, unless the panel is fully opaque.
		bool Panel_Blocks_Point(Point2D const & screen_point) const;

		// The tab currently shown.
		int ActiveTab;

		static ShapeButtonClass TabButton[COLUMNS];

		// The tab that lists superweapons: the support powers tab when it is on, else the defense tab.
		static int Super_Tab(void);

		// Whether the cameos show their grid keys, which the strips draw while the grid build modifier is held.
		static bool IsGridLabelShown;

		// The two buttons on the piece above the radar.
		static ShapeButtonClass OptionsButton;
		static ShapeButtonClass DiplomacyButton;
		static ShapeButtonClass BeaconButton;
		void Recalc(void);
		bool Factory_Link(FactoryClass * factory, RTTIType type, int id);
		bool Is_On_Sidebar(RTTIType type, int id) const;

		int Max_Visible(void);

		void Set_Cameo_Text(bool state);

		void Blit_Sidebar(bool complete);
		virtual void Draw_Panels(Surface & surface) override;
		void Draw_Build_Area(void);
		void Reposition_Panel(void);
		void Add_Tool_Tips(void);
		void Fit_Panel_To_Strip(void);
		void Flash_Ready_Tabs(void);
		static unsigned Tab_Flash_Mask(void);
		void Use_Hud_Icons(void);

		struct PanelIcon {
			ShapeButtonClass * Button;
			std::string Code;
		};
		static std::vector<PanelIcon> Panel_Icons(void);
		static std::vector<ShapeButtonClass *> Panel_Mode_Buttons(void);

		/*
		**	Each side strip is managed by this class. It handles all strip specific
		**	actions.
		*/
		class StripClass : public StageClass
		{
			public:
			class SelectClass : public ControlClass
			{
				public:
					SelectClass(void);

					void Set_Owner(StripClass & strip, int index);

					// Does what a left press on the cameo does, without a mouse event.
					void Press_Left(void);

					// Does what a right press on the cameo does, without a mouse event.
					void Press_Right(void);

					StripClass * Strip;
					int Index;

				protected:
					virtual int Action(unsigned flags, KeyNumType & key) override;
			};

			public:
				StripClass(void) {}
				StripClass(InitClass const &);

				void Serialize(SaveStreamClass & stream);

				bool Add(RTTIType type, int ID);

				// Takes the superweapon cameos of another strip into this one, keeping any this strip cannot hold. Returns whether any moved.
				bool Take_Superweapons(StripClass & from);

				bool Abandon_Production(FactoryClass const * factory);
				bool Scroll(bool up);
				bool Page(bool up);
				bool AI(KeyNumType & input, Point2D const & xy);
				char const * Help_Text(int id);
				void Draw_It(bool complete);
				void One_Time(int id);
				void Init_Clear(void);
				void Init_IO(int id);
				bool Recalc(void);
				void Sort(void);
				void Activate(void);
				void Deactivate(void);
				void Flag_To_Redraw(void);
				bool Factory_Link(FactoryClass * factory, RTTIType type, int id);
				void Flash_Cameo(TechnoTypeClass const * type, int frames);
				bool Is_Cameo_Flashing(TechnoTypeClass const * type) const;
				ShapeSet const * Get_Special_Cameo(SuperWeaponType type);

				// Draws a superweapon's cameo for the local player with its corner at the point, onto any surface,
				// with the charge clock, the state text and the darkening of a weapon the house cannot pay for.
				static void Draw_Special_Cameo(Surface & surface, Point2D const & at, SuperWeaponType spc);
				static int Column_Step(void);
				static int Slot_Columns(void);

				/*
				**	Working numbers used when rendering and processing the side strip.
				*/
				enum SideBarGeneralEnums {
					BUTTON_UP=200,
					BUTTON_DOWN=210,
					BUTTON_SELECT=220,
					MAX_BUILDABLES=225,				// Cameos a strip can hold when LargeSidebarStrips is set; also the array size.
					STRIP_CAMEO_CAPACITY=75,		// Cameos a strip holds by default, as gamemd's per-tab array does.
					CAMEO_FLASH_RATE=6,				/// Frames between one beat of a flashing cameo and the next.				// Maximum number of object types in sidebar.
					OBJECT_HEIGHT=50,				// Pixel height of each row of cameos.
					SLOT_COLUMNS=2,					// Cameos side by side in each row.
					OBJECT_WIDTH=64,				// Pixel width of each buildable object.
					MAX_VISIBLE=4,					// Number of object slots visible at any one time.
					MAX_SLOTS=60,					// Maximum number of object slots at any resolution.
					SCROLL_RATE=OBJECT_HEIGHT,		// The pixel jump while scrolling (larger is faster).
					UP_X_OFFSET=5,					// Scroll up arrow coordinates.
					UP_Y_OFFSET=25,					/// Y offset of the scroll arrows below the last object slot.
					DOWN_X_OFFSET=34,				// Scroll down arrow coordinates.
					DOWN_Y_OFFSET=UP_Y_OFFSET,
					TEXT_X_OFFSET=30,				// X offset to print "ready" text.
					TEXT_Y_OFFSET=2,				// Y offset to print "ready" text.
					CAMEO_TEXT_Y_OFFSET=41,			/// Y offset to print the cameo name text.
					QUEUE_COUNT_X_OFFSET=60			/// X offset to print the queued production count.
				};

				/*
				**	This is the coordinate of the upper left corner that this side strip
				**	uses for rendering.
				*/
				int X,Y;

				/*
				 * This is the area, in sidebar coordinates, covered by the strip's visible
				 * object slots, recomputed whenever the slot count changes.
				 */
				Rect ObjectRect;

				/*
				**	This is a unique identifier for the sidebar strip. Using this identifier,
				**	it is possible to differentiate the button messages that arrive from the
				**	common input button list.  It >MUST< be equal to the strip's index into
				**	the Column[] array, because the strip uses it to access the stripclass
				**	buttons.
				*/
				int ID;

				/*
				**	Shape numbers for the shapes in the STRIP.SHP file.
				*/
				enum SideBarStipShapeEnums {
					SB_BLANK,			// The blank rectangle to use if there are no objects present.
					SB_FRAME
				};

				/*
				**	If this particular side strip needs to be redrawn, then this flag
				**	will be true.
				*/
				bool IsToRedraw;

				/*
				 * If the entries this strip holds have changed since it was last put in order,
				 * then this flag will be true.
				 */
				bool IsToSort;

				/*
				**	If construction is in progress (no other objects in this strip can
				**	be started), then this flag will be true. It will be cleared when
				**	the strip is free to start production again.
				*/
				bool IsBuilding;

				/*
				**	This controls the sidebar slide direction. If this is true, then the sidebar
				**	will scroll downward -- revealing previous objects.
				*/
				bool IsScrollingDown;

				/*
				**	If the sidebar is scrolling, then this flag is true. Otherwise it is false.
				*/
				bool IsScrolling;

				/*
				**	This is the object (sidebar slot) that is flashing. Only one slot can be flashing
				**	at any one instant. This is usually the result of a click on the slot and construction
				**	has commenced.
				*/
				unsigned Flasher;

				/*
				**	As the sidebar scrolls up and down, this variable holds the index for the topmost
				**	visible sidebar slot.
				*/
				int TopIndex;

				/*
				**	This is the queued scroll direction and amount. The sidebar
				**	will scroll the number of slots indicated by this value. This
				**	value is set according to the scroll buttons.
				*/
				int Scroller;

				/*
				**	The sidebar has smooth scrolling. This is the number of pixels the sidebar
				**	has slide down. Thus, if this value were 5, then there would be 5 pixels of
				**	the TopIndex-1 sidebar object visible. When the Slid value reaches 24, then
				**	the value resets to zero and the TopIndex is decremented. For sliding in the
				**	opposite direction, change the IsScrollingDown flag.
				*/
				int Slid;

				/*
				**	The value of Slid the last time we rendered the sidebar.
				*/
				int LastSlid;

				/*
				**	This is the count of the number of sidebar slots that are active.
				*/
				int BuildableCount;

				/*
				**	This is the array of buildable object types. This array is sorted in the order
				**	that it is to be displayed. This array keeps track of which objects are building
				**	and ready to be placed. The very nature of this method precludes simultaneous
				**	construction of the same object type.
				*/
				struct BuildType {
					BuildType(void) :
						BuildableID(0),
						BuildableType(RTTI_NONE),
						Factory(NULL)
					{}
					BuildType(int id, RTTIType type, FactoryClass *factory=NULL) :
						BuildableID(id),
						BuildableType(type),
						Factory(factory)
					{}

					bool operator==(const BuildType & other) const {
						return(BuildableID == other.BuildableID && BuildableType == other.BuildableType);
					}

					bool operator!=(const BuildType & other) const {
						return(BuildableID != other.BuildableID || BuildableType != other.BuildableType);
					}

					// Carries the sidebar slot to or from a save game.
					template<typename S>
					void Serialize(S & stream)
					{
						stream.Serialize(BuildableID);
						stream.Serialize(BuildableType);
						stream.Serialize(Factory);
					}

					int BuildableID;
					RTTIType BuildableType;
					FactoryClass * Factory;								// Production manager.
				};
				BuildType Buildables[MAX_BUILDABLES];

				/*
				 * The cameos a trigger action has set flashing, and the frame each stops at. A flash
				 * is a visual cue only, so it is not saved.
				 */
				struct CameoFlashType {
					TechnoTypeClass const * Type;
					int EndFrame;
				};
				std::vector<CameoFlashType> CameoFlashes;

				/*
				**	Pointer to the shape data for small versions of the logos. These are used as
				**	placeholder pieces on the side bar.
				*/
				static ShapeSet * LogoShapes;

				/*
				**	This points to the animation sequence of frames used to mark the passage of time
				**	as an object is undergoing construction.
				*/
				static ShapeSet const * ClockShapes;
				static ShapeSet const * RechargeClockShapes;
				static ShapeSet const * DarkenShapes;

				static ShapeButtonClass UpButton[COLUMNS];
				static ShapeButtonClass DownButton[COLUMNS];
				static SelectClass SelectButton[COLUMNS][MAX_SLOTS];

		} Column[COLUMNS];

		/*
		 * If the player has asked for cameo text, then this flag will be true. With it
		 * set, every build cameo is captioned with its name and cost, so the pop-up help
		 * for a cameo mentions only the cost.
		 */
		bool IsCameoText;

		/*
		**	If the sidebar is active then this flag is true.
		*/
		bool IsSidebarActive;

		/*
		**	This flag tells the rendering system that the sidebar needs to be redrawn.
		*/
		bool IsToRedraw;

		/*
		 * If something outside of the sidebar's own rendering has drawn over the
		 * sidebar -- a tooltip, for instance -- then this flag will be true. It forces
		 * the next render to rebuild the sidebar in full rather than just the parts
		 * that changed, and is cleared once that render has taken place.
		 */
		bool IsForceCompleteRedraw;

		/*
		 * If the only thing that changed is the credits readout, then this flag will be
		 * true. It lets the blitter copy just the credits strip at the top of the
		 * sidebar to the visible page rather than the whole sidebar.
		 */
		bool IsToRedrawCredits;

		class SBGadgetClass: public GadgetClass {
			public:
				SBGadgetClass(void);

			protected:
				virtual int Action(unsigned flags, KeyNumType & key) override;
		};

		/*
		**	This is the button that is used to collapse and expand the sidebar.
		**	These buttons must be available to derived classes, for Save/Load.
		*/
		static ShapeButtonClass Repair;
		static ShapeButtonClass Upgrade;
		static ShapeButtonClass Power;
		static ShapeButtonClass Waypoint;
		static SBGadgetClass Background;

		/*
		 * Set whenever anything rasterizes onto the sidebar surface; tells
		 * Blit_Sidebar that the surface must be copied to the visible page.
		 */
		static bool IsToBlitSidebar;

		bool Scroll(bool up, int column);
		bool Page(bool up, int column);

	private:
		bool Activate_Repair(int control);
		bool Activate_Upgrade(int control);
		bool Activate_Demolish(int control);
		int Which_Column(RTTIType type, int id);

		bool IsRepairActive;
		bool IsUpgradeActive;
		bool IsDemolishActive;

		// The completed building each of the structure and defense tabs holds, or NULL.
		BuildingClass * CompletedBuilding[2];
};


// Is the classic sidebar laid out as the first side's? A side can choose with Sidebar.GDIPositions (Phobos).
bool Sidebar_Is_First_Layout(void);


void Queue_Produce(RTTIType type, int id, int count = 1);
