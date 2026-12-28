/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Places the elements of hudelements.cpp, and keeps the player's settings for them (docs/INGAME_UI.md, "HUD framework").

#include "always.h"

#include "hudlayout.h"

#include "_map.h"
#include "_rect.h"
#include "_tactica.h"
#include "dbgprint.h"
#include "dialog.h"
#include "font.h"
#include "globals.h"
#include "goptions.h"
#include "hud.h"
#include "hudmod.h"
#include "hudsettings.h"
#include "settingregistry.h"
#include "sidebar.h"
#include "tab.h"
#include "tactical.h"
#include "ui/uisettingpreview.h"
#include "vidscale.h"
#include "viewzoom.h"
#include "watchhud.h"
#include "watchview.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iterator>
#include <optional>
#include <string>
#include <vector>


namespace
{

// The rows every element's settings are made from. An element takes the rows whose bit its Settings field holds.
constexpr char const * INTERFACE_PAGE = "interface";

// The position rows fold away on the Interface page, where dragging the element is the usual way to place it.
constexpr char const * POSITION_FOLD = "Position";

constexpr Setting<HudElementSettings> Setting_Rows[] = {
	{ .Key = "OffsetX", .Number = &HudElementSettings::OffsetX, .Default = 0, .Min = -4096, .Max = 4096,
		.Page = INTERFACE_PAGE, .Label = "Horizontal position",
		.Tip = "Moves the element right, or left below zero, in interface units. One unit is one pixel of the interface before it is scaled.", .Fold = POSITION_FOLD },
	{ .Key = "OffsetY", .Number = &HudElementSettings::OffsetY, .Default = 0, .Min = -4096, .Max = 4096,
		.Page = INTERFACE_PAGE, .Label = "Vertical position",
		.Tip = "Moves the element down, or up below zero, in interface units.", .Fold = POSITION_FOLD },
	{ .Key = "Scale", .Number = &HudElementSettings::Scale, .Default = 100, .Min = 25, .Max = 400,
		.Page = INTERFACE_PAGE, .Label = "Size",
		.Tip = "The element's size in percent of its natural size. Dragging the corner handle of the element changes it too.", .Unit = "%" },
	{ .Key = "Opacity", .Number = &HudElementSettings::Opacity, .Default = 100, .Min = 0, .Max = 100,
		.Page = INTERFACE_PAGE, .Label = "Opacity",
		.Tip = "How solid the element is. At 0 the map shows through it completely.", .Unit = "%" },
	{ .Key = "Visible", .Flag = &HudElementSettings::Visible, .Default = true,
		.Page = INTERFACE_PAGE, .Label = "Visible",
		.Tip = "Turns the element off or on without losing its other settings." },
};

constexpr unsigned Setting_Row_Bits[] = {
	HUD_SETTING_OFFSET,
	HUD_SETTING_OFFSET,
	HUD_SETTING_SCALE,
	HUD_SETTING_OPACITY,
	HUD_SETTING_VISIBLE,
};

constexpr int SETTING_ROWS = int(std::size(Setting_Rows));
static_assert(std::size(Setting_Row_Bits) == SETTING_ROWS);


// The settings sections, such as HudTimers for the element named "timers".
std::string Section_Name(char const * name)
{
	std::string section = "Hud";
	bool upper = true;
	for (char const * letter = name; *letter != '\0'; letter++) {
		if (*letter == '-') {
			upper = true;
			continue;
		}
		section += upper ? char(std::toupper((unsigned char)*letter)) : *letter;
		upper = false;
	}
	return(section);
}


// The registry rows of each element, made once from the table: Setting_Rows with the element's section, for the
// settings the element takes.
class GeneratedRowsClass
{
	public:
		GeneratedRowsClass(void)
		{
			for (HudElementType const & element : Hud_Builtin_Elements()) {
				Sections[element.Id] = Section_Name(element.Name);
				Labels[element.Id] = Hud_Element_Label(element.Id);
				for (int row = 0; row < SETTING_ROWS; row++) {
					if ((element.Settings & Setting_Row_Bits[row]) != 0) {
						Setting<HudElementSettings> setting = Setting_Rows[row];
						setting.Section = Sections[element.Id].c_str();
						// A folded row takes a group of its own, since a page shows each group whole, in or out of a fold.
						setting.Group = (setting.Fold != nullptr) ? setting.Fold : Labels[element.Id].c_str();
						Rows[element.Id].push_back(setting);
						RowIndex[element.Id].push_back(row);
					}
				}
			}
		}

		std::string Sections[HUD_ELEMENT_COUNT];
		std::string Labels[HUD_ELEMENT_COUNT];
		std::vector<Setting<HudElementSettings>> Rows[HUD_ELEMENT_COUNT];
		std::vector<int> RowIndex[HUD_ELEMENT_COUNT];
};


GeneratedRowsClass const & Generated_Rows(void)
{
	static GeneratedRowsClass const _rows;
	return(_rows);
}


HudElementSettings const & Default_Settings(void)
{
	static HudElementSettings const _defaults = []() {
		HudElementSettings settings;
		Settings_Reset(std::span<Setting<HudElementSettings> const>(Setting_Rows), settings);
		return(settings);
	}();
	return(_defaults);
}


// The value a settings screen previews for each element and row, until it is reverted.
std::optional<int> Previews[HUD_ELEMENT_COUNT][SETTING_ROWS];

// The value a settings screen previews for HudFramework, until it is reverted.
std::optional<bool> FrameworkPreview;

// The value a settings screen previews for HudSeparateParts, until it is reverted.
std::optional<bool> PartsPreview;

// The value a settings screen previews for PanelArt, until it is reverted.
std::optional<bool> ArtPreview;
// The value a settings screen previews for HudScale, until it is reverted.
std::optional<int> ScalePreview;

// The value a settings screen previews for MessageSize, until it is reverted.
std::optional<int> MessagePreview;

// Auto message size draws each pixel of the game's font at least this many screen pixels high.
constexpr double AUTO_MESSAGE_PIXELS = 1.5;


Rect Gadget_Rect(GadgetClass const & gadget)
{
	return(Rect(gadget.X, gadget.Y, gadget.Width, gadget.Height));
}


Rect Reported_Rect(HudReport report)
{
	switch (report) {
		case HudReport::MAP:
			return(Tactical_View_Rect());

		case HudReport::CLASSIC_BUTTONS:
			return(Union(Union(Gadget_Rect(SidebarClass::Repair), Gadget_Rect(SidebarClass::Upgrade)), Gadget_Rect(SidebarClass::Power)));

		case HudReport::CLASSIC_RADAR:
			return(Map.Radar_Button_Rect());

		case HudReport::CLASSIC_POWER_BAR:
			return(Map.Bar_Rect() + Point2D(Sidebar_Screen_X(), 0));

		case HudReport::CLASSIC_TABS: {
			Rect tabs = Gadget_Rect(SidebarClass::TabButton[0]);
			for (ShapeButtonClass const & tab : SidebarClass::TabButton) {
				tabs = Union(tabs, Gadget_Rect(tab));
			}
			return(tabs);
		}

		case HudReport::CLASSIC_GRID:
			return(Map.Column[Map.ActiveTab].ObjectRect + SidebarRect.Top_Left());

		case HudReport::NONE:
			break;
	}
	return(Rect(0, 0, 0, 0));
}

}


std::span<HudElementType const> Hud_Elements(void)
{
	std::span<HudElementType const> const mod = Hud_Mod_Elements();
	return(!mod.empty() && Hud_Framework_On() ? mod : Hud_Builtin_Elements());
}


HudElementType const & Hud_Element(HudElementId id)
{
	return(Hud_Elements()[id]);
}


HudPlacementRule const & Hud_Placement_Rule(HudElementId id, bool modern)
{
	HudElementType const & element = Hud_Element(id);
	return(modern ? element.Modern : element.Classic);
}


std::string Hud_Element_Label(HudElementId id)
{
	HudElementType const & element = Hud_Element(id);
	if (element.Label != nullptr) {
		return(element.Label);
	}
	std::string label = element.Name;
	bool first = true;
	for (char & letter : label) {
		if (letter == '-') {
			letter = ' ';
		} else if (first) {
			letter = char(std::toupper((unsigned char)letter));
		}
		first = false;
	}
	return(label);
}


std::vector<HudElementId> Hud_Settable_Elements(void)
{
	std::vector<HudElementId> settable;
	for (HudElementType const & element : Hud_Elements()) {
		if (element.Settings != 0) {
			settable.push_back(element.Id);
		}
	}
	return(settable);
}


bool Hud_Takes_Settings(HudElementId id, bool modern)
{
	HudElementType const & element = Hud_Element(id);
	return(element.Settings != 0 && !(element.ClassicOnlySettings && modern));
}


bool Hud_Framework_On(void)
{
	return(FrameworkPreview.value_or(Options.HudFramework));
}


bool Hud_Separate_Parts_On(void)
{
	return(PartsPreview.value_or(Options.HudSeparateParts));
}


bool Hud_Classic_Panel_Art(void)
{
	return(ArtPreview.value_or(Options.PanelArt == PANEL_ART_CLASSIC));
}


int Hud_Scale_Percent(void)
{
	return(ScalePreview.value_or(Options.HudScale));
}


int Hud_Message_Size_Percent(void)
{
	int const chosen = MessagePreview.value_or(Options.MessageSize);
	if (chosen > 0) {
		return(std::clamp(chosen, 50, 200));
	}
	return(std::max(100, (int)std::lround(100.0 * AUTO_MESSAGE_PIXELS / InterfaceScale)));
}


std::span<HudElementId const> Hud_Panel_Parts(void)
{
	static std::vector<HudElementId> const _parts = []() {
		std::vector<HudElementId> parts;
		for (HudElementType const & element : Hud_Builtin_Elements()) {
			if (element.Part) {
				parts.push_back(element.Id);
			}
		}
		return(parts);
	}();
	return(_parts);
}


std::string Hud_Settings_Ignored_Reason(HudElementId id, bool modern, bool framework)
{
	if (!framework) {
		return("Turn on the document-drawn HUD to use these settings.");
	}
	if (Hud_Element(id).ClassicOnlySettings && modern) {
		return("The modern build panel shows the credits as part of its readouts, so these settings do not apply.");
	}
	if (Hud_Element(id).Part && !modern) {
		return("The classic sidebar moves as one element, so these settings do not apply.");
	}
	if (Hud_Element(id).Part && !Hud_Separate_Parts_On()) {
		return("Turn on separate build panel parts to use these settings.");
	}
	if (Hud_Kind(id, modern) == HudKind::OLD) {
		return("The classic interface draws this element itself, so these settings do not apply.");
	}
	if (Hud_Placement_Rule(id, modern).Place == HudPlace::ABSENT) {
		return("This interface style does not show this element.");
	}
	return(std::string());
}


void Hud_Settings_Set(HudElementId id, HudElementSettings const & settings)
{
	Options.HudElements[id] = settings;
	for (std::optional<int> & preview : Previews[id]) {
		preview.reset();
	}
}


void Hud_Framework_Set(bool on)
{
	Options.HudFramework = on;
	FrameworkPreview.reset();
}


void Hud_Separate_Parts_Set(bool on)
{
	Options.HudSeparateParts = on;
	PartsPreview.reset();
}


void Hud_Panel_Art_Set(bool classic)
{
	Options.PanelArt = classic ? PANEL_ART_CLASSIC : PANEL_ART_MODERN;
	ArtPreview.reset();
}


void Hud_Scale_Set(int percent)
{
	Options.HudScale = percent;
	ScalePreview.reset();
}


void Hud_Message_Size_Set(int percent)
{
	Options.MessageSize = percent;
	MessagePreview.reset();
}


std::span<Setting<HudElementSettings> const> Hud_Setting_Rows(HudElementId id)
{
	return(std::span<Setting<HudElementSettings> const>(Generated_Rows().Rows[id]));
}


HudKind Hud_Kind(HudElementId id, bool modern)
{
	HudElementType const & element = Hud_Element(id);
	return(modern ? element.Kind : element.ClassicKind.value_or(element.Kind));
}


char const * Hud_Kind_Name(HudKind kind)
{
	switch (kind) {
		case HudKind::DOCUMENT: return("document");
		case HudKind::GAME: return("game");
		case HudKind::OLD: return("old");
	}
	return("?");
}


char const * Hud_Place_Name(HudPlace place)
{
	switch (place) {
		case HudPlace::ABSENT: return("absent");
		case HudPlace::LAYOUT: return("layout");
		case HudPlace::REPORTED: return("reported");
		case HudPlace::OWN: return("own");
		case HudPlace::WORLD: return("world");
		case HudPlace::POINTER: return("pointer");
		case HudPlace::SCREEN: return("screen");
	}
	return("?");
}


HudLayoutClass::HudLayoutClass(HudLayoutInput const & input) :
	Input(input)
{
}


HudAxisRule const & HudLayoutClass::Rule(HudElementId id, bool vertical) const
{
	HudPlacementRule const & rule = Hud_Placement_Rule(id, Input.Modern);
	return(vertical ? rule.Y : rule.X);
}


HudElementSettings HudLayoutClass::Applied_Settings(HudElementId id) const
{
	if (Hud_Element(id).Part && !(Input.Modern && Hud_Separate_Parts_On())) {
		return(Default_Settings());
	}
	if (Hud_Element(id).ClassicOnlySettings && Input.Modern) {
		return(Default_Settings());
	}
	HudElementSettings applied = Hud_Framework_On() ? Hud_Default_Settings(id) : Default_Settings();
	if (Input.PlayerSettings) {
		HudElementSettings const player = Hud_Effective_Settings(id);
		for (int row = 0; row < SETTING_ROWS; row++) {
			if ((Hud_Element(id).Settings & Setting_Row_Bits[row]) != 0) {
				Setting_Set(Setting_Rows[row], applied, Setting_Value(Setting_Rows[row], player));
			}
		}
		if (Input.Modern && Hud_Element(id).FollowsHudScale) {
			applied.Scale = applied.Scale * Hud_Scale_Percent() / 100;
		}
	}
	if (id == HUD_MESSAGES) {
		applied.Scale = applied.Scale * Hud_Message_Size_Percent() / 100;
	}
	return(applied);
}


HudElementSettings HudLayoutClass::Look(HudElementId id) const
{
	HudElementSettings look = Applied_Settings(id);
	for (HudElementId parent = Parent(id); parent != HUD_SCREEN; parent = Parent(parent)) {
		HudElementSettings const above = Applied_Settings(parent);
		look.Opacity = look.Opacity * above.Opacity / 100;
		look.Visible = look.Visible && above.Visible;
	}
	return(look);
}


HudElementSettings HudLayoutClass::Chain_Settings(HudElementId id) const
{
	HudElementSettings settings = Applied_Settings(id);
	if (Hud_Element(id).Part) {
		settings.OffsetX = 0;
		settings.OffsetY = 0;
		settings.Scale = 100;
	}
	return(settings);
}


HudElementId HudLayoutClass::Part_Of(HudElementId id) const
{
	for (; id != HUD_SCREEN; id = Parent(id)) {
		if (Hud_Element(id).Part) {
			return(id);
		}
	}
	return(HUD_SCREEN);
}


bool HudLayoutClass::Is_Moved(HudElementId part) const
{
	HudElementSettings const settings = Applied_Settings(part);
	return(settings.OffsetX != 0 || settings.OffsetY != 0 || settings.Scale != 100 || !settings.Visible);
}


unsigned HudLayoutClass::Moved_Parts(void)
{
	unsigned moved = 0;
	std::span<HudElementId const> const parts = Hud_Panel_Parts();
	for (size_t index = 0; index < parts.size(); index++) {
		if (Hud_Placement_Rule(parts[index], Input.Modern).Place == HudPlace::LAYOUT && Is_Moved(parts[index])) {
			moved |= 1u << index;
		}
	}
	return(moved);
}


// The part at its own scale, held by the edges the panel is held by, then moved by its offset.
Rect HudLayoutClass::Moved_Box(HudElementId part, Rect const & docked) const
{
	HudElementSettings const settings = Applied_Settings(part);
	HudPlacementRule const & panel = Hud_Placement_Rule(HUD_BUILD_PANEL, Input.Modern);
	auto held = [](int start, int length, int scaled, HudEdge edge) {
		switch (edge) {
			case HudEdge::CENTER: return(start + (length - scaled) / 2);
			case HudEdge::END: return(start + length - scaled);
			case HudEdge::START: break;
		}
		return(start);
	};
	int const width = docked.Width * settings.Scale / 100;
	int const height = docked.Height * settings.Scale / 100;
	return(Rect(held(docked.X, docked.Width, width, panel.X.Edge) + settings.OffsetX,
		held(docked.Y, docked.Height, height, panel.Y.Edge) + settings.OffsetY, width, height));
}


Rect HudLayoutClass::Docked(HudElementId id)
{
	if (Hud_Placement_Rule(id, Input.Modern).Place != HudPlace::LAYOUT) {
		return(Rect(0, 0, 0, 0));
	}
	return(Rect(Start(id, false), Start(id, true), Length(id, false), Length(id, true)));
}


// The strip of the panel a part's frame takes: the panel's width, from a margin above the part to a margin below it, or to
// the panel's own edge for the top and the bottom part.
Rect HudLayoutClass::Part_Band(HudElementId part)
{
	Rect const panel = Docked(HUD_BUILD_PANEL);
	Rect const docked = Docked(part);
	std::span<HudElementId const> const parts = Hud_Panel_Parts();
	int const margin = HUD_MARGIN * Parent_Scale(part) / 100;
	int const top = (part == parts.front()) ? panel.Y : docked.Y - margin;
	int const bottom = (part == parts.back()) ? panel.Y + panel.Height : docked.Y + docked.Height + margin;
	return(Rect(panel.X, top, panel.Width, bottom - top));
}


std::vector<HudPanelFrame> HudLayoutClass::Panel_Frames(unsigned moved)
{
	bool const visible = Place(HUD_BUILD_PANEL).Visible;
	std::span<HudElementId const> const parts = Hud_Panel_Parts();
	std::vector<HudPanelFrame> frames;
	if (moved == 0) {
		Rect const panel = Docked(HUD_BUILD_PANEL);
		frames.push_back(HudPanelFrame{HUD_BUILD_PANEL, panel, panel, (1u << parts.size()) - 1, visible});
		return(frames);
	}

	// The parts left in the panel share a frame with their neighbours that are left too.
	std::optional<HudPanelFrame> run;
	for (size_t index = 0; index < parts.size(); index++) {
		if ((moved & (1u << index)) != 0) {
			if (run) {
				frames.push_back(*run);
				run.reset();
			}
			continue;
		}
		// The bands are strips of the panel's width, one under the next.
		Rect const band = Part_Band(parts[index]);
		if (!run) {
			run = HudPanelFrame{HUD_BUILD_PANEL, band, band, 0, visible};
		}
		run->Box.Height = band.Y + band.Height - run->Box.Y;
		run->Band = run->Box;
		run->Parts |= 1u << index;
	}
	if (run) {
		frames.push_back(*run);
	}

	for (size_t index = 0; index < parts.size(); index++) {
		if ((moved & (1u << index)) != 0) {
			HudElementId const part = parts[index];
			frames.push_back(HudPanelFrame{part, Part_Frame(part), Part_Band(part), 1u << index, Place(part).Visible});
		}
	}
	return(frames);
}


Rect HudLayoutClass::Part_Frame(HudElementId part)
{
	Rect const band = Part_Band(part);
	if (!Is_Moved(part)) {
		return(band);
	}
	Rect const docked = Docked(part);
	return(Hud_Rect_Mapped(band, docked, Moved_Box(part, docked)));
}


std::optional<HudPanelFrame> HudLayoutClass::Panel_Frame_At(Point2D const & point)
{
	std::vector<HudPanelFrame> const frames = Panel_Frames(Moved_Parts());
	for (auto frame = frames.rbegin(); frame != frames.rend(); ++frame) {
		if (frame->Visible && frame->Box.Is_Point_Within(point)) {
			return(*frame);
		}
	}
	return(std::nullopt);
}


int HudLayoutClass::Edge_Position(HudElementId id, HudEdge edge, bool vertical)
{
	int start = 0;
	int length = vertical ? Input.Height : Input.Width;
	if (id != HUD_SCREEN) {
		start = Start(id, vertical);
		length = (edge == HudEdge::START) ? 0 : Length(id, vertical);
	}
	switch (edge) {
		case HudEdge::START: return(start);
		case HudEdge::CENTER: return(start + length / 2);
		case HudEdge::END: return(start + length);
	}
	return(start);
}


HudElementId HudLayoutClass::Parent(HudElementId id) const
{
	HudElementType const & element = Hud_Element(id);
	HudElementId const parent = Input.Modern ? element.Parent : element.ClassicParent.value_or(element.Parent);
	if (parent == HUD_SCREEN || Hud_Placement_Rule(parent, Input.Modern).Place == HudPlace::ABSENT) {
		return(HUD_SCREEN);
	}
	return(parent);
}


int HudLayoutClass::Parent_Scale(HudElementId id) const
{
	int scale = 100;
	for (HudElementId parent = Parent(id); parent != HUD_SCREEN; parent = Parent(parent)) {
		scale = scale * Chain_Settings(parent).Scale / 100;
	}
	return(scale);
}


int HudLayoutClass::Anchor(HudElementId id, bool vertical)
{
	HudAxisRule const & rule = Rule(id, vertical);
	HudElementSettings const settings = Chain_Settings(id);
	int offset = rule.Offset * Parent_Scale(id) / 100 + (vertical ? settings.OffsetY : settings.OffsetX);
	if (id == HUD_CAMEO_GRID && vertical && Tabs_Across()) {
		offset += HUD_TAB_ROW_HEIGHT;
	}
	if (vertical && Input.Watch.On && (id == HUD_MESSAGES || id == HUD_FPS)) {
		offset += Input.Watch.TextTop;
	}
	return(Edge_Position(rule.Target, rule.TargetEdge, vertical) + offset);
}


bool HudLayoutClass::Tabs_Across(void)
{
	if (!Input.Modern) {
		return(false);
	}
	int const spare = Length(HUD_TABS, true) - SidebarClass::COLUMNS * HUD_TAB_WIDTH;
	return(spare < (SidebarClass::COLUMNS - 1) * HUD_TAB_MIN_GAP);
}


int HudLayoutClass::Start(HudElementId id, bool vertical)
{
	Axis & axis = Axes[id][vertical];
	if (axis.HasStart || Depth > HUD_ELEMENT_COUNT * 4) {
		return(axis.Start);
	}

	Depth++;
	int const anchor = Anchor(id, vertical);
	switch (Rule(id, vertical).Edge) {
		case HudEdge::START: axis.Start = anchor; break;
		case HudEdge::CENTER: axis.Start = anchor - Length(id, vertical) / 2; break;
		case HudEdge::END: axis.Start = anchor - Length(id, vertical); break;
	}
	axis.HasStart = true;
	Depth--;
	return(axis.Start);
}


int HudLayoutClass::Length(HudElementId id, bool vertical)
{
	Axis & axis = Axes[id][vertical];
	if (axis.HasLength || Depth > HUD_ELEMENT_COUNT * 4) {
		return(axis.Length);
	}

	Depth++;
	HudAxisRule const & rule = Rule(id, vertical);
	int const scale = Chain_Settings(id).Scale * Parent_Scale(id) / 100;
	int const extra = rule.Size * scale / 100;
	int length = 0;
	switch (rule.Length) {
		case HudLength::FIXED: length = extra; break;
		case HudLength::ROWS: length = extra * Input.Rows; break;
		case HudLength::MEASURED: length = Measured(rule.Measure) * scale / 100; break;
		case HudLength::MATCH: length = Match_Length(rule.SizeTarget, vertical, scale) + extra; break;
		case HudLength::MAP: length = Map_Length(id, vertical, scale); break;
		case HudLength::TO: length = Edge_Position(rule.SizeTarget, rule.SizeEdge, vertical) + extra - Start(id, vertical); break;
	}
	axis.Length = std::max(length, 0);
	axis.HasLength = true;
	Depth--;
	return(axis.Length);
}


int HudLayoutClass::Match_Length(HudElementId target, bool vertical, int scale)
{
	if (target == HUD_SCREEN) {
		return((vertical ? Input.Height : Input.Width) * scale / 100);
	}
	return(Length(target, vertical));
}


// The box takes the map's shape inside limits: the widest it may be is the horizontal rule's target length plus its Size, the
// height stays between the vertical rule's Min and Max, and the width between the horizontal rule's Min and that widest. A
// shape past the limits leaves bars in the box. With no map, or when the other axis does not use MAP too, the horizontal axis
// is as wide as it may be and the vertical one is its Size high.
int HudLayoutClass::Map_Length(HudElementId id, bool vertical, int scale)
{
	HudAxisRule const & across = Rule(id, false);
	HudAxisRule const & down = Rule(id, true);
	int const widest = Match_Length(across.SizeTarget, false, scale) + across.Size * scale / 100;
	if (across.Length != HudLength::MAP || down.Length != HudLength::MAP || Input.MapWidth <= 0 || Input.MapHeight <= 0) {
		return(vertical ? down.Size * scale / 100 : widest);
	}
	int const shortest = down.Min * scale / 100;
	int const tallest = std::max(shortest, down.Max * scale / 100);
	int const height = std::clamp((widest * Input.MapHeight + Input.MapWidth / 2) / Input.MapWidth, shortest, tallest);
	if (vertical) {
		return(height);
	}
	int const narrowest = std::min(across.Min * scale / 100, widest);
	return(std::clamp((height * Input.MapWidth + Input.MapHeight / 2) / Input.MapHeight, narrowest, widest));
}


int HudLayoutClass::Measured(HudMeasure measure) const
{
	switch (measure) {
		case HudMeasure::WATCH_PAGES_HEIGHT: return(Input.Watch.PagesHeight);
		case HudMeasure::WATCH_TABLE_WIDTH: return(Input.Watch.TableWidth);
		case HudMeasure::WATCH_TABLE_HEIGHT: return(Input.Watch.TableHeight);
		case HudMeasure::WATCH_VIEWS_HEIGHT: return(Input.Watch.ViewsHeight);
		case HudMeasure::WATCH_VALUES_HEIGHT: return(Input.Watch.ValuesHeight);
		case HudMeasure::WATCH_CARD_HEIGHT: return(Input.Watch.CardHeight);
		case HudMeasure::WATCH_OUT_HEIGHT: return(Input.Watch.OutHeight);
		case HudMeasure::WATCH_SKIP_WIDTH: return(Input.Watch.SkipWidth);
		case HudMeasure::WATCH_TIMELINE_WIDTH: return(Input.Watch.TimelineWidth);
		default: break;
	}
	if (measure == HudMeasure::COMMAND_BAR_WIDTH) {
		return(TabClass::Command_Bar_Frame().Width);
	}
	if (measure == HudMeasure::NONE || TacticalMap == nullptr) {
		return(0);
	}
	std::vector<Tactical::SuperTimerLine> const lines = TacticalMap->Super_Timer_Lines();
	if (measure == HudMeasure::TIMER_HEIGHT) {
		return(int(lines.size()) * HUD_TIMER_LINE_HEIGHT);
	}
	FontClass const * font = Font_From_TPF(TPF_EFNT);
	int widest = 0;
	for (Tactical::SuperTimerLine const & line : lines) {
		widest = std::max(widest, font->String_Pixel_Width(line.Text.c_str()));
	}
	return(widest);
}


bool HudLayoutClass::Is_For_Viewer(HudElementId id) const
{
	HudAudience const audience = Hud_Element(id).Audience;
	return(audience == HudAudience::ALL || !Input.Modern || (audience == HudAudience::SPECTATOR) == Input.Watch.On);
}


HudPlacement HudLayoutClass::Place(HudElementId id)
{
	HudPlacementRule const & natural = Hud_Placement_Rule(id, Input.Modern);
	static HudPlacementRule const _absent;
	HudPlacementRule const & rule = Is_For_Viewer(id) ? natural : _absent;
	HudElementSettings const look = Look(id);

	HudPlacement placement;
	placement.Place = rule.Place;
	placement.Opacity = look.Opacity;
	placement.Visible = look.Visible;
	placement.Box = Rect(0, 0, 0, 0);
	if (rule.Place == HudPlace::LAYOUT) {
		placement.Box = Docked(id);
		HudElementId const part = Part_Of(id);
		if (part != HUD_SCREEN && Is_Moved(part)) {
			Rect const docked = Docked(part);
			placement.Box = Hud_Rect_Mapped(placement.Box, docked, Moved_Box(part, docked));
		}
	} else if (rule.Place == HudPlace::REPORTED) {
		placement.Box = Reported_Rect(rule.Report);
		HudElementId const parent = Parent(id);
		if (Input.PlayerSettings && parent != HUD_SCREEN && Hud_Placement_Rule(parent, Input.Modern).Place == HudPlace::LAYOUT) {
			HudLayoutInput natural = Input;
			natural.PlayerSettings = false;
			placement.Box = Hud_Rect_Mapped(placement.Box, HudLayoutClass(natural).Box(parent), Box(parent));
		}
	}
	return(placement);
}


Rect Hud_Rect_Mapped(Rect const & rect, Rect const & from, Rect const & to)
{
	auto across = [](int at, int from_start, int to_start, int from_length, int to_length) {
		return(to_start + (at - from_start) * to_length / std::max(1, from_length));
	};
	int const left = across(rect.X, from.X, to.X, from.Width, to.Width);
	int const top = across(rect.Y, from.Y, to.Y, from.Height, to.Height);
	int const right = across(rect.X + rect.Width, from.X, to.X, from.Width, to.Width);
	int const bottom = across(rect.Y + rect.Height, from.Y, to.Y, from.Height, to.Height);
	return(Rect(left, top, right - left, bottom - top));
}


Rect Hud_Classic_Credits_Slot(Rect const & sidebar, int frame_height)
{
	return(Rect(sidebar.X, sidebar.Y, sidebar.Width, SidebarClass::CREDITS_HEIGHT * sidebar.Height / std::max(1, frame_height)));
}


HudLayoutInput Hud_Current_Input(bool player_settings)
{
	HudLayoutInput input;
	input.Width = VisibleRect.Width;
	input.Height = VisibleRect.Height;
	input.Modern = Modern_Interface();
	input.Rows = Hud_Rows();
	Map.Radar_Shape(input.MapWidth, input.MapHeight);
	input.PlayerSettings = player_settings;
	if (Spectator_View_On()) {
		input.Watch = Watch_Hud_Input();
	}
	return(input);
}


HudPlacement Hud_Place(HudElementId id)
{
	HudLayoutClass layout(Hud_Current_Input(true));
	return(layout.Place(id));
}


HudPlacement Hud_Drawn_Place(HudElementId id)
{
	HudLayoutClass layout(Hud_Current_Input(Hud_Framework_On()));
	return(layout.Place(id));
}


HudElementSettings Hud_Drawn_Settings(HudElementId id)
{
	HudLayoutClass layout(Hud_Current_Input(Options.HudFramework));
	return(layout.Applied_Settings(id));
}


namespace
{

// The element's placement when its box holds the point, shown or not. For the build panel with parts out of it, the box is
// the frame that holds the point.
std::optional<HudPlacement> Placement_Holding(HudLayoutClass & layout, HudElementId id, Point2D const & point)
{
	if (id == HUD_BUILD_PANEL && layout.Is_For_Viewer(id) && layout.Moved_Parts() != 0) {
		std::optional<HudPanelFrame> const frame = layout.Panel_Frame_At(point);
		if (!frame) {
			return(std::nullopt);
		}
		HudPlacement placement = layout.Place(id);
		placement.Box = frame->Box;
		return(placement);
	}
	HudPlacement const placement = layout.Place(id);
	if (!placement.Box.Is_Point_Within(point)) {
		return(std::nullopt);
	}
	// The classic credits' document shows the sidebar's top rows, so the sidebar holds no click there.
	HudLayoutInput const & input = layout.Layout_Input();
	if (id == HUD_SIDEBAR && !input.Modern && Hud_Framework_On() && Hud_Classic_Credits_Slot(placement.Box, input.Height).Is_Point_Within(point)) {
		return(std::nullopt);
	}
	return(placement);
}

}


bool Hud_Takes_Click_At(Point2D const & point)
{
	HudLayoutClass layout(Hud_Current_Input(Hud_Framework_On()));
	for (HudElementType const & element : Hud_Elements()) {
		if (element.TakesClicks) {
			std::optional<HudPlacement> const placement = Placement_Holding(layout, element.Id, point);
			if (placement && placement->Visible) {
				return(true);
			}
		}
	}
	return(false);
}


Rect Hud_Tip_Box(HudTip tip, Point2D const & point)
{
	HudLayoutClass layout(Hud_Current_Input(Hud_Framework_On()));
	bool const modern = layout.Layout_Input().Modern;
	for (HudElementType const & element : Hud_Elements()) {
		if (Hud_Placement_Rule(element.Id, modern).Tip == tip) {
			std::optional<HudPlacement> const placement = Placement_Holding(layout, element.Id, point);
			if (placement) {
				return(placement->Box);
			}
		}
	}
	return(Rect(0, 0, 0, 0));
}


HudElementSettings Hud_Default_Settings(HudElementId id)
{
	return(Hud_Mod_Defaults(id).value_or(Default_Settings()));
}


HudElementSettings Hud_Effective_Settings(HudElementId id)
{
	HudElementSettings settings = Options.HudElements[id];
	for (int row = 0; row < SETTING_ROWS; row++) {
		if (Previews[id][row].has_value()) {
			Setting_Set(Setting_Rows[row], settings, *Previews[id][row]);
		}
	}
	return(settings);
}


bool Hud_Settings_At_Default(HudElementId id)
{
	HudElementSettings const settings = Hud_Effective_Settings(id);
	HudElementSettings const & defaults = Default_Settings();
	return(settings.OffsetX == defaults.OffsetX && settings.OffsetY == defaults.OffsetY && settings.Scale == defaults.Scale
		&& settings.Opacity == defaults.Opacity && settings.Visible == defaults.Visible);
}


void Hud_Settings_Reset(HudElementSettings (&settings)[HUD_ELEMENT_COUNT])
{
	for (int id = 0; id < HUD_ELEMENT_COUNT; id++) {
		settings[id] = Hud_Default_Settings(HudElementId(id));
	}
}


void Hud_Settings_Load(INIClass const & ini, HudElementSettings (&settings)[HUD_ELEMENT_COUNT])
{
	GeneratedRowsClass const & generated = Generated_Rows();
	for (int id = 0; id < HUD_ELEMENT_COUNT; id++) {
		settings[id] = Hud_Default_Settings(HudElementId(id));
		Settings_Load(std::span<Setting<HudElementSettings> const>(generated.Rows[id]), ini, settings[id]);
	}
}


void Hud_Settings_Save(INIClass & ini, HudElementSettings const (&settings)[HUD_ELEMENT_COUNT])
{
	GeneratedRowsClass const & generated = Generated_Rows();
	for (int id = 0; id < HUD_ELEMENT_COUNT; id++) {
		std::optional<HudElementSettings> defaults = Hud_Mod_Defaults(HudElementId(id));
		if (!defaults && Hud_Builtin_Elements()[id].Part) {
			defaults = Default_Settings();
		}
		if (!defaults) {
			Settings_Save(std::span<Setting<HudElementSettings> const>(generated.Rows[id]), ini, settings[id]);
			continue;
		}
		// A value a mod gave is left out of the file, so that the mod's default keeps applying while the player does not
		// change it. A key of a build panel part is written only when it differs from the default.
		for (Setting<HudElementSettings> const & row : generated.Rows[id]) {
			if (Setting_Value(row, settings[id]) == Setting_Value(row, *defaults)) {
				ini.Clear(row.Section, row.Key);
			} else {
				Setting_Save(row, ini, settings[id]);
			}
		}
	}
}


void Hud_Log_Layout(void)
{
	HudLayoutClass layout(Hud_Current_Input(true));
	HudLayoutInput const & input = layout.Layout_Input();
	DebugString("AUTOTEST hudlayout frame %dx%d %s rows %d\n", input.Width, input.Height, input.Modern ? "Modern" : "Classic", input.Rows);
	for (HudElementType const & element : Hud_Elements()) {
		if ((element.PartOnly && !Hud_Separate_Parts_On()) || (element.Audience == HudAudience::SPECTATOR && !input.Watch.On)) {
			continue;
		}
		HudPlacement const placement = layout.Place(element.Id);
		char const * kind = Hud_Kind_Name(Hud_Kind(element.Id, input.Modern));
		if (placement.Place != HudPlace::LAYOUT && placement.Place != HudPlace::REPORTED) {
			DebugString("AUTOTEST hudlayout %s %s %s\n", element.Name, kind, Hud_Place_Name(placement.Place));
			continue;
		}
		Rect const & box = placement.Box;
		std::string look;
		if (placement.Opacity != 100) {
			look += " opacity " + std::to_string(placement.Opacity);
		}
		if (!placement.Visible) {
			look += " hidden";
		}
		DebugString("AUTOTEST hudlayout %s %s %d,%d %dx%d%s\n", element.Name, kind, box.X, box.Y, box.Width, box.Height, look.c_str());
	}
}


void Hud_Register_Setting_Previews(void)
{
	UISettingPreview framework;
	framework.Preview = [](int value) {
		FrameworkPreview = (value != 0);
	};
	framework.Revert = []() {
		FrameworkPreview.reset();
	};
	UI_Setting_Preview_Register("HudFramework", framework);

	UISettingPreview parts;
	parts.Preview = [](int value) {
		PartsPreview = (value != 0);
	};
	parts.Revert = []() {
		PartsPreview.reset();
	};
	UI_Setting_Preview_Register("HudSeparateParts", parts);

	UISettingPreview art;
	art.Preview = [](int value) {
		ArtPreview = (value == PANEL_ART_CLASSIC);
	};
	art.Revert = []() {
		ArtPreview.reset();
	};
	UI_Setting_Preview_Register("PanelArt", art);
	UISettingPreview scale;
	scale.Preview = [](int value) {
		ScalePreview = value;
	};
	scale.Revert = []() {
		ScalePreview.reset();
	};
	UI_Setting_Preview_Register("HudScale", scale);
	UISettingPreview message;
	message.Preview = [](int value) {
		MessagePreview = value;
	};
	message.Revert = []() {
		MessagePreview.reset();
	};
	UI_Setting_Preview_Register("MessageSize", message);

	GeneratedRowsClass const & generated = Generated_Rows();
	for (int id = 0; id < HUD_ELEMENT_COUNT; id++) {
		for (size_t index = 0; index < generated.Rows[id].size(); index++) {
			int const row = generated.RowIndex[id][index];
			UISettingPreview preview;
			preview.Preview = [id, row](int value) {
				Previews[id][row] = value;
			};
			preview.Revert = [id, row]() {
				Previews[id][row].reset();
			};
			UI_Setting_Preview_Register(generated.Sections[id] + "." + generated.Rows[id][index].Key, preview);
		}
	}
}
