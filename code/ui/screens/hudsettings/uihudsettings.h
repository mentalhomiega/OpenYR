/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "hudlayout.h"
#include "settingregistry.h"
#include "ui/uiscreen.h"
#include "ui/uisettingpreview.h"
#include "ui/uisettingrows.h"

#include <functional>
#include <memory>
#include <span>
#include <string>
#include <vector>

class UIViewClass;

/*
 * The Interface page: the HUD elements that take settings, listed from the element table, laid out on a
 * stage where each one can be dragged, resized by its corner handle and nudged with the keys, with layout
 * presets and the controls of the one picked beside it. Each change is shown at once through the settings
 * preview hook. In a game the stage is the screen itself, over the real HUD; at the main menu it is a mock
 * of the screen. Nothing is kept until OK.
 */

// One element that takes settings.
struct UIHudElementType
{
	int Id = 0;
	std::string Name;
	std::string Label;
	bool Part = false;	// A part of the build panel, listed only while the separate parts switch is on.
	std::string Description;
};


// An element's rectangle as the layout places it, in frame pixels.
struct UIHudBoxType
{
	int Id = 0;
	int X = 0;
	int Y = 0;
	int Width = 0;
	int Height = 0;
	bool Settable = false;
	// The edges the element's place is held by, which a change of size leaves where they are.
	HudEdge HeldX = HudEdge::START;
	HudEdge HeldY = HudEdge::START;
};


// A starting layout the page offers: an interface style with every element at its defaults.
struct UIHudPresetType
{
	std::string Name;
	std::string Label;
	std::string Description;
	bool Modern = true;
};


// The layout at the screen's size. Scale is the window pixels one frame pixel covers.
struct UIHudLayoutType
{
	int Width = 0;
	int Height = 0;
	float Scale = 1.0f;
	float PageRatio = 0.0f;		// Window pixels in a dp of the page, or 0 where the page is not a tab column and a panel (the classic menu style).
	std::vector<UIHudBoxType> Boxes;
};


class UIHudSettingsServiceClass
{
	public:
		virtual ~UIHudSettingsServiceClass(void) = default;
		virtual bool In_Game(void) = 0;
		// The elements that take settings, in table order.
		virtual std::vector<UIHudElementType> Elements(void) = 0;
		virtual std::span<Setting<HudElementSettings> const> Setting_Rows(int id) = 0;
		virtual HudElementSettings Saved(int id) = 0;
		// The settings Reset element gives: the built-in ones, or a mod's.
		virtual HudElementSettings Defaults(int id) = 0;
		// Why the element's settings do nothing with the framework and interface style as given, or an empty text.
		virtual std::string Ignored_Reason(int id, bool framework, bool modern) = 0;
		// Where the layout puts the elements now in the interface style given, with the settings previewed.
		virtual UIHudLayoutType Layout(bool modern) = 0;
		// Keeps the settings of an element, of the framework, or of the separate parts switch.
		virtual void Apply(int id, HudElementSettings const & settings) = 0;
		virtual void Apply_Framework(bool on) = 0;
		virtual void Apply_Parts(bool on) = 0;
		virtual void Apply_Art(bool classic) = 0;
		// Keeps the HUD size in percent.
		virtual void Apply_Size(int percent) = 0;
		// Keeps the message size in percent, 0 for Auto.
		virtual void Apply_Message_Size(int percent) = 0;
		virtual std::vector<UIHudPresetType> Presets(void) = 0;
		// The interface style the game shows now, the one chosen for the next time the menus are left, and keeping a new choice.
		virtual bool Running_Modern(void) = 0;
		virtual bool Chosen_Modern(void) = 0;
		virtual void Apply_Style(bool modern) = 0;
};


// The interface style choice when another page of the same screen owns it: Get reads the pending choice and Set changes it.
struct UIHudStyleLink
{
	std::function<bool(void)> Get;
	std::function<void(bool modern)> Set;
};


// One line of the element list.
struct UIHudElementEntry
{
	std::string ElementId;
	std::string Label;
	// Why the element's settings do nothing now; empty when they apply.
	std::string Reason;
	bool Ignored = false;
	bool Part = false;		// Shown indented under the build panel.
	bool Listed = true;		// False for a part while the separate parts switch is off.
	std::string Description;
};


// One element on the stage: the box a press, a drag or the keys act on, in window pixels from the stage's top left corner.
// The picked one has the id outline-hit and its corner handle outline-grip; the others are box-<name>.
struct UIHudStageBox
{
	std::string ElementId;
	std::string GripId;
	std::string Label;
	std::string Classes;
	std::string Left;
	std::string Top;
	std::string Width;
	std::string Height;
	int Index = 0;			// The element's place in UIHudSettingsState::Elements.

	bool operator==(UIHudStageBox const &) const = default;
};


// One button of the layout presets.
struct UIHudPresetEntry
{
	std::string ElementId;
	std::string Label;
	std::string Description;
	bool Current = false;	// The layout on the page is this preset's.

	bool operator==(UIHudPresetEntry const &) const = default;
};


struct UIHudSettingsState
{
	bool InGame = false;
	// The switches of HudFramework and HudSeparateParts, as the registry's rows give them. A page without the second has an
	// empty row.
	UISettingRow Framework;
	UISettingRow Parts;
	// The switch of PanelArt, as the registry's row gives it, or an empty row on a page without it.
	UISettingRow Art;
	// The HUD size row (HudScale). A page without it has an empty row.
	UISettingRow Size;
	// The Message Size row (MessageSize), which applies with and without the movable HUD. A page without it has an empty row.
	UISettingRow Message;
	// Whether the Advanced part of the page, which holds the two switches, is open.
	bool Advanced = false;
	std::vector<UIHudPresetEntry> Presets;
	// "Modern compact", or a note that the layout is the player's own.
	std::string PresetState;		// What the card of the pending layout says.
	std::string PresetNote;
	// Set in a game while the chosen interface style differs from the one shown.
	std::string StyleNote;
	std::vector<UIHudElementEntry> Elements;
	int Selected = -1;
	// The picked element's name, why its settings do nothing now, and what it shows.
	std::string Name;
	std::string Reason;
	std::string Description;
	// Where the picked element stands and how it looks, and what a drag last snapped it to.
	std::string Status;
	std::string Snap;
	// The controls of the picked element: size, opacity and shown first, then the folded position rows.
	std::vector<UISettingRow> Rows;
	std::vector<UIHudStageBox> Boxes;
	// The marker round the picked element, the guide lines of a snap and, at the menu, the mock screen with the elements
	// that take no settings, in window pixels from the stage's top left corner. The caption is the element's name.
	UISettingPreviewScreen Preview;
	// In a game the page moves aside from the picked element: the tab column beside the build panel at the right edge, or
	// the build panel beside the tab column at the left edge.
	bool DockRight = false;
	bool DockLeft = false;
};


// A line a box can snap to along one axis, in frame pixels. An edge of the screen takes the same edge of the box, and its
// centre the box's centre; an edge of another element takes either edge of the box, so boxes can line up or meet.
struct UIHudSnapLine
{
	int At = 0;
	HudEdge Edge = HudEdge::START;
	bool Screen = false;
	std::string Name;	// "the screen's left edge", "the Radar's top edge".
};


// A move along one axis: the offset change, and the line it snapped to, or -1.
struct UIHudAxisMove
{
	int Delta = 0;
	int Snapped = -1;
};

class UIHudSettingsPresenterClass : public UIPresenterClass
{
	public:
		UIHudSettingsPresenterClass(UIHudSettingsServiceClass & service, UISettingRow framework, UISettingRow parts = UISettingRow(), UIHudStyleLink style = UIHudStyleLink(), UISettingRow size = UISettingRow(), UISettingRow art = UISettingRow(), UISettingRow message = UISettingRow());
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UIHudSettingsState State;
		// Set when a variable changed since the view last read it.
		bool Changed = false;
		bool PreviewChanged = false;

		// The values pending for the element at the index of State.Elements.
		HudElementSettings Pending_Of(int index) const;
		bool Framework_On(void) const;
		bool Parts_On(void) const;
		bool Art_On(void) const;
		// The interface style chosen on the page, and the one the stage shows: the running one in a game.
		bool Style_Modern(void) const;
		bool Shown_Modern(void) const;

	private:
		enum class DragMode { NONE, MOVE, RESIZE };

		void Select(int index);
		void Build_Rows(void);
		void Refresh_Entries(void);
		void Refresh_Presets(void);
		void Update_Preview(void);
		void Preview_Element(int index);
		void Store_Rows(void);
		void Reset_Element(int index);
		void Reset_Page(void);
		void Apply(void);
		void Apply_Preset(int index);
		void Changed_Element(void);
		bool Start_Drag(DragMode mode, int x, int y);
		void Drag_To(int x, int y);
		void Move_Selected(int dx, int dy, bool drag);
		void Resize_Selected(int dx, int dy);
		void Scale_Selected(int step);
		void Mark_Snap(int line_x, int line_y);
		float Stage_Scale(void) const;
		std::string Name_Place(UIHudBoxType const & box, float top, float unit) const;

		UIHudSettingsServiceClass & Service;
		UIHudStyleLink Style;
		bool OwnStyle = true;
		std::vector<int> Ids;
		std::vector<HudElementSettings> Saved;
		std::vector<HudElementSettings> Pending;
		std::vector<UIHudPresetType> PresetTypes;
		UIHudLayoutType Layout;
		bool PositionOpen = false;

		// The stage's size in window pixels, as the view measures it; 0 until it has.
		int StageWidth = 0;
		int StageHeight = 0;

		DragMode Dragging = DragMode::NONE;
		int DragX = 0;
		int DragY = 0;
		HudElementSettings DragStart = {};
		UIHudBoxType DragBox;
		// What a drag may snap to along each axis: the screen's edges and centre and the other elements' edges, in frame pixels.
		std::vector<UIHudSnapLine> LinesX;
		std::vector<UIHudSnapLine> LinesY;
		// The frame coordinate of the line the drag snapped to on each axis, or INT_MIN.
		int GuideX;
		int GuideY;
};


// The lines of a screen extent long: its start, centre and end. vertical names them top and bottom.
std::vector<UIHudSnapLine> UI_Hud_Screen_Lines(int extent, bool vertical);

// The offset change that moves a box by the wanted amount along one axis: the position snaps to the nearest of the lines
// within a few units, and always leaves at least a part of the box on screen. start and length describe the box, extent the
// screen, all in frame pixels.
UIHudAxisMove UI_Hud_Move_Along_Axis(int start, int length, int delta, int extent, std::span<UIHudSnapLine const> lines);

// The same with the screen's edges and centre as the only lines when snap is set, and none otherwise.
int UI_Hud_Moved_Along_Axis(int start, int length, int delta, int extent, bool snap);

std::unique_ptr<UIViewClass> UI_Hud_Settings_View(UIHudSettingsPresenterClass & presenter);

// The presenter with the settings as they stand now, for the Interface tab of the Settings screen. A style link makes the
// page's presets change the interface style that another page holds; without one the page keeps the choice itself on OK.
std::unique_ptr<UIHudSettingsPresenterClass> UI_Hud_Settings_New_Presenter(UIHudStyleLink style = UIHudStyleLink());

// Shows the page on its own, as the classic menu style opens it. OK keeps the changes and saves the settings.
void UI_Hud_Settings_Dialog(void);
