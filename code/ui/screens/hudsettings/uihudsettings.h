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

#include <memory>
#include <span>
#include <string>
#include <vector>

class UIViewClass;

/*
 * The Interface page: the HUD elements that take settings, listed from the element table, and the
 * controls of the one picked. Each change is shown at once through the settings preview hook, so the
 * element moves, grows or fades on the screen behind the page. In a game the picked element is
 * outlined and can be dragged; at the main menu a small mock of the screen shows its place.
 * Nothing is kept until OK.
 */

// One element that takes settings.
struct UIHudElementType
{
	int Id = 0;
	std::string Name;
	std::string Label;
	bool Part = false;	// A part of the build panel, listed only while the separate parts switch is on.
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
		// Why the element's settings do nothing with the framework as given, or an empty text.
		virtual std::string Ignored_Reason(int id, bool framework) = 0;
		// Where the layout puts the elements now, with the settings previewed.
		virtual UIHudLayoutType Layout(void) = 0;
		// Keeps the settings of an element, of the framework, or of the separate parts switch.
		virtual void Apply(int id, HudElementSettings const & settings) = 0;
		virtual void Apply_Framework(bool on) = 0;
		virtual void Apply_Parts(bool on) = 0;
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
};


struct UIHudSettingsState
{
	bool InGame = false;
	// The switches of HudFramework and HudSeparateParts, as the registry's rows give them. A page without the second has an
	// empty row.
	UISettingRow Framework;
	UISettingRow Parts;
	std::vector<UIHudElementEntry> Elements;
	int Selected = -1;
	std::string Reason;
	// The controls of the picked element: a heading, then its rows.
	std::vector<UISettingRow> Rows;
	// In a game the shapes outline the picked element in window pixels; at the menu they are a mock of the
	// screen in dp. The caption is the element's name.
	UISettingPreviewScreen Preview;
	// The box a drag or the arrow keys act on, in window pixels, and its classes. An empty width hides it.
	std::string HitLeft = "0px";
	std::string HitTop = "0px";
	std::string HitWidth = "0px";
	std::string HitHeight = "0px";
	std::string HitClasses = "outline-hit hidden";
	// In a game the page moves aside from the picked element: the tab column beside the build panel at the right edge, or
	// the build panel beside the tab column at the left edge.
	bool DockRight = false;
	bool DockLeft = false;
};


class UIHudSettingsPresenterClass : public UIPresenterClass
{
	public:
		UIHudSettingsPresenterClass(UIHudSettingsServiceClass & service, UISettingRow framework, UISettingRow parts = UISettingRow());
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

	private:
		void Select(int index);
		void Build_Rows(void);
		void Refresh_Entries(void);
		void Update_Preview(void);
		void Preview_Element(int index);
		void Store_Rows(void);
		void Reset_Element(int index);
		void Apply(void);
		void Move_Selected(int dx, int dy, bool drag);

		UIHudSettingsServiceClass & Service;
		std::vector<int> Ids;
		std::vector<HudElementSettings> Saved;
		std::vector<HudElementSettings> Pending;
		UIHudLayoutType Layout;

		bool Dragging = false;
		int DragX = 0;
		int DragY = 0;
		int DragOffsetX = 0;
		int DragOffsetY = 0;
		UIHudBoxType DragBox;
};


// The offset change that moves a box by the wanted amount along one axis: the position snaps to the screen's
// edges and centre within a few units when snap is set, and always leaves at least a part of the box on screen.
// start and length describe the box, extent the screen, all in frame pixels.
int UI_Hud_Moved_Along_Axis(int start, int length, int delta, int extent, bool snap);

std::unique_ptr<UIViewClass> UI_Hud_Settings_View(UIHudSettingsPresenterClass & presenter);

// The presenter with the settings as they stand now, for the Interface tab of the Settings screen.
std::unique_ptr<UIHudSettingsPresenterClass> UI_Hud_Settings_New_Presenter(void);

// Shows the page on its own, as the classic menu style opens it. OK keeps the changes and saves the settings.
void UI_Hud_Settings_Dialog(void);
