/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/screens/hudsettings/uihudsettings.h"

#include "ui/rml/rmlsettingpreview.h"
#include "ui/rml/rmlsettingrows.h"
#include "ui/rml/rmlview.h"
#include "ui/uiclamp.h"

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Event.h>
#include <RmlUi/Core/Input.h>

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <utility>


namespace
{

constexpr char const * PAGE = "interface";

// A box snaps to the screen's edges and centre when it is this close, in frame pixels, and to another element's edges
// when it is this close. The second is smaller than the 6 units the built-in layout leaves between elements, so an element
// at its own place does not jump onto its neighbour.
constexpr int SNAP_UNITS = 6;
constexpr int ELEMENT_SNAP_UNITS = 4;

// At least this much of a box stays on the screen, so that it can always be dragged back.
constexpr int KEEP_ON_SCREEN = 16;

constexpr int OFFSET_LIMIT = 4096;

// The mock's area before the view has measured it, in window pixels.
constexpr int MOCK_WIDTH = 360;
constexpr int MOCK_HEIGHT = 240;

// An element nearer the stage's top than this, in dp, shows its name under it, since the name stands clear of the
// corner handle and needs this much room above the element.
constexpr int NAME_ROOM = 34;

// A drag of the corner handle and the + and - keys change the size in steps of this many percent.
constexpr int SCALE_STEP = 5;

// The widths of the page's tab column and panel in dp, as ui/themes/modern/theme.rcss and ui/hudsettings.rcss set them.
constexpr float PAGE_TABS_DP = 225.0f;
constexpr float PAGE_PANEL_DP = 400.0f;
constexpr int MAX_DASHES = 60;

// The marker's sizes in the unit of the shapes that draw it.
struct MarkerStyle
{
	float Thickness;
	float Dash;
	float Gap;
	float Tick;
	float Smallest;	// the least width and height of the marker; a smaller box is marked by one this big around its centre
};


std::string Length_Text(float value, char const * unit)
{
	char text[32];
	std::snprintf(text, sizeof(text), "%.2f%s", value, unit);
	return(text);
}


void Add_Shape(UISettingPreviewScreen & screen, char const * kind, float x, float y, float width, float height, char const * unit)
{
	UISettingPreviewShape shape;
	shape.Classes = std::string("setting-preview-shape ") + kind;
	shape.Left = Length_Text(x, unit);
	shape.Top = Length_Text(y, unit);
	shape.Width = Length_Text(width, unit);
	shape.Height = Length_Text(height, unit);
	screen.Shapes.push_back(shape);
}


// A dashed rectangle with a bracket at each corner. Dashes and brackets are shapes of their own, so the marker reads as
// a shape in any colour.
void Add_Marker(UISettingPreviewScreen & screen, float x, float y, float width, float height, MarkerStyle const & style, char const * unit)
{
	x -= std::max(0.0f, style.Smallest - width) / 2.0f;
	y -= std::max(0.0f, style.Smallest - height) / 2.0f;
	width = std::max(width, style.Smallest);
	height = std::max(height, style.Smallest);
	float const t = style.Thickness;
	auto dashes = [&](bool horizontal, float fixed, float from, float length) {
		float step = style.Dash + style.Gap;
		if (length / step > MAX_DASHES) {
			step = length / MAX_DASHES;
		}
		float const dash = step * style.Dash / (style.Dash + style.Gap);
		for (float at = 0.0f; at < length; at += step) {
			float const run = std::min(dash, length - at);
			if (horizontal) {
				Add_Shape(screen, "mock-dash", from + at, fixed, run, t, unit);
			} else {
				Add_Shape(screen, "mock-dash", fixed, from + at, t, run, unit);
			}
		}
	};
	dashes(true, y, x, width);
	dashes(true, y + height - t, x, width);
	dashes(false, x, y, height);
	dashes(false, x + width - t, y, height);

	float const k = style.Tick;
	float const left = x - t;
	float const top = y - t;
	float const right = x + width + t;
	float const bottom = y + height + t;
	Add_Shape(screen, "mock-tick", left, top, k, 2 * t, unit);
	Add_Shape(screen, "mock-tick", left, top, 2 * t, k, unit);
	Add_Shape(screen, "mock-tick", right - k, top, k, 2 * t, unit);
	Add_Shape(screen, "mock-tick", right - 2 * t, top, 2 * t, k, unit);
	Add_Shape(screen, "mock-tick", left, bottom - 2 * t, k, 2 * t, unit);
	Add_Shape(screen, "mock-tick", left, bottom - k, 2 * t, k, unit);
	Add_Shape(screen, "mock-tick", right - k, bottom - 2 * t, k, 2 * t, unit);
	Add_Shape(screen, "mock-tick", right - 2 * t, bottom - k, 2 * t, k, unit);
}


UIHudBoxType const * Box_Of(UIHudLayoutType const & layout, int id)
{
	for (UIHudBoxType const & box : layout.Boxes) {
		if (box.Id == id) {
			return(&box);
		}
	}
	return(nullptr);
}

}


std::vector<UIHudSnapLine> UI_Hud_Screen_Lines(int extent, bool vertical)
{
	return(std::vector<UIHudSnapLine>{
		{ 0, HudEdge::START, true, vertical ? "the screen's top edge" : "the screen's left edge" },
		{ extent / 2, HudEdge::CENTER, true, "the screen's center" },
		{ extent, HudEdge::END, true, vertical ? "the screen's bottom edge" : "the screen's right edge" },
	});
}


UIHudAxisMove UI_Hud_Move_Along_Axis(int start, int length, int delta, int extent, std::span<UIHudSnapLine const> lines)
{
	UIHudAxisMove move;
	int position = start + delta;
	int best = INT_MAX;
	int shift = 0;
	HudEdge const edges[3] = { HudEdge::START, HudEdge::CENTER, HudEdge::END };
	int const at[3] = { 0, length / 2, length };
	for (int line = 0; line < (int)lines.size(); line++) {
		for (int edge = 0; edge < 3; edge++) {
			bool const centre = (edges[edge] == HudEdge::CENTER);
			bool const pairs = lines[line].Screen ? (edges[edge] == lines[line].Edge) : (centre == (lines[line].Edge == HudEdge::CENTER));
			int const gap = lines[line].At - (position + at[edge]);
			int const reach = lines[line].Screen ? SNAP_UNITS : ELEMENT_SNAP_UNITS;
			if (pairs && delta != 0 && std::abs(gap) <= reach && std::abs(gap) < best) {
				best = std::abs(gap);
				shift = gap;
				move.Snapped = line;
			}
		}
	}
	position += shift;
	int const keep = std::min(std::max(length, 1), KEEP_ON_SCREEN);
	int const kept = Clamp_Low_Wins(position, keep - length, extent - keep);
	if (kept != position) {
		move.Snapped = -1;
	}
	move.Delta = kept - start;
	return(move);
}


int UI_Hud_Moved_Along_Axis(int start, int length, int delta, int extent, bool snap)
{
	std::vector<UIHudSnapLine> const lines = snap ? UI_Hud_Screen_Lines(extent, false) : std::vector<UIHudSnapLine>();
	return(UI_Hud_Move_Along_Axis(start, length, delta, extent, lines).Delta);
}


UIHudSettingsPresenterClass::UIHudSettingsPresenterClass(UIHudSettingsServiceClass & service, UISettingRow framework, UISettingRow parts, UIHudStyleLink style, UISettingRow size, UISettingRow art, UISettingRow message) :
	Service(service),
	Style(std::move(style)),
	GuideX(INT_MIN),
	GuideY(INT_MIN)
{
	OwnStyle = !(Style.Get && Style.Set);
	if (OwnStyle) {
		std::shared_ptr<bool> const chosen = std::make_shared<bool>(service.Chosen_Modern());
		Style.Get = [chosen]() { return(*chosen); };
		Style.Set = [chosen](bool modern) { *chosen = modern; };
	}
	State.InGame = service.In_Game();
	State.Framework = std::move(framework);
	State.Parts = std::move(parts);
	State.Art = std::move(art);
	State.Size = std::move(size);
	State.Message = std::move(message);
	for (UIHudElementType const & element : service.Elements()) {
		Ids.push_back(element.Id);
		UIHudElementEntry entry;
		entry.ElementId = "element-" + element.Name;
		entry.Label = element.Label;
		entry.Part = element.Part;
		entry.Description = element.Description;
		State.Elements.push_back(entry);
		Saved.push_back(service.Saved(element.Id));
	}
	Pending = Saved;
	PresetTypes = service.Presets();
	for (UIHudPresetType const & preset : PresetTypes) {
		State.Presets.push_back({ "preset-" + preset.Name, preset.Label, preset.Description, false });
	}
	Layout = service.Layout(Shown_Modern());
	Select(Ids.empty() ? -1 : 0);
}


HudElementSettings UIHudSettingsPresenterClass::Pending_Of(int index) const
{
	return(Index_In_Range(index, Pending.size()) ? Pending[index] : HudElementSettings());
}


bool UIHudSettingsPresenterClass::Framework_On(void) const
{
	return(State.Framework.Value != State.Framework.Off);
}


bool UIHudSettingsPresenterClass::Parts_On(void) const
{
	return(!State.Parts.Key.empty() && State.Parts.Value != State.Parts.Off);
}


bool UIHudSettingsPresenterClass::Art_On(void) const
{
	return(!State.Art.Key.empty() && State.Art.Value != State.Art.Off);
}


bool UIHudSettingsPresenterClass::Style_Modern(void) const
{
	return(Style.Get());
}


bool UIHudSettingsPresenterClass::Shown_Modern(void) const
{
	return(State.InGame ? Service.Running_Modern() : Style_Modern());
}


void UIHudSettingsPresenterClass::Select(int index)
{
	// A part that is not listed passes the selection to the entry above it, the build panel.
	while (Index_In_Range(index, Ids.size()) && index > 0 && !State.Elements[index].Listed) {
		index--;
	}
	State.Selected = Index_In_Range(index, Ids.size()) ? index : -1;
	Dragging = DragMode::NONE;
	State.Snap.clear();
	Refresh_Entries();
	Build_Rows();
	Refresh_Presets();
	Update_Preview();
	Changed = true;
}


void UIHudSettingsPresenterClass::Refresh_Entries(void)
{
	// Refreshed together, so that the parts switch, the size and the panel art are greyed while the framework switch they need is off.
	std::vector<UISettingRow> switches = {State.Framework, State.Parts, State.Size, State.Art};
	UI_Setting_Rows_Refresh(switches, [](SettingCondition) { return(true); });
	State.Framework = switches[0];
	State.Parts = switches[1];
	State.Size = switches[2];
	State.Art = switches[3];
	for (std::size_t index = 0; index < Ids.size(); index++) {
		UIHudElementEntry & entry = State.Elements[index];
		entry.Reason = Service.Ignored_Reason(Ids[index], Framework_On(), Shown_Modern());
		entry.Ignored = !entry.Reason.empty();
		entry.Listed = !entry.Part || Parts_On();
	}
	bool const picked = Index_In_Range(State.Selected, State.Elements.size());
	State.Reason = picked ? State.Elements[State.Selected].Reason : std::string();
	State.Description = picked ? State.Elements[State.Selected].Description : std::string();
	State.Name = picked ? State.Elements[State.Selected].Label : std::string();
}


void UIHudSettingsPresenterClass::Refresh_Presets(void)
{
	bool defaults = true;
	for (std::size_t index = 0; index < Ids.size() && defaults; index++) {
		HudElementSettings const & pending = Pending[index];
		HudElementSettings const wanted = Service.Defaults(Ids[index]);
		defaults = pending.OffsetX == wanted.OffsetX && pending.OffsetY == wanted.OffsetY && pending.Scale == wanted.Scale
			&& pending.Opacity == wanted.Opacity && pending.Visible == wanted.Visible;
	}

	bool const modern = Style_Modern();
	// A match keeps the style it started with, so another one is chosen but not in use until the match ends.
	bool const waits = State.InGame && modern != Service.Running_Modern();
	State.PresetState = waits ? "Chosen" : "In use";
	std::string note = State.PresetState + ": your own layout, in the " + (modern ? "modern" : "classic") + " interface style.";
	for (std::size_t index = 0; index < PresetTypes.size(); index++) {
		State.Presets[index].Current = defaults && PresetTypes[index].Modern == modern;
		if (State.Presets[index].Current) {
			note = State.PresetState + ": " + PresetTypes[index].Label + ".";
		}
	}
	State.PresetNote = note;
	State.StyleNote.clear();
	if (waits) {
		State.StyleNote = modern ? "The modern interface takes over when you return to the main menu." : "The classic sidebar takes over when you return to the main menu.";
	}
}


// The position rows fold away under the controls a player uses most, so the page leads with dragging.
void UIHudSettingsPresenterClass::Build_Rows(void)
{
	State.Rows.clear();
	if (!Index_In_Range(State.Selected, Ids.size())) {
		return;
	}

	int const index = State.Selected;
	std::vector<UISettingRow> const rows = UI_Setting_Rows(Service.Setting_Rows(Ids[index]), PAGE, [this, index](Setting<HudElementSettings> const & setting) {
		return(Setting_Value(setting, Pending[index]));
	});
	std::vector<UISettingRow> folded;
	for (UISettingRow row : rows) {
		if (row.Kind == UISettingRowKind::HEADING) {
			continue;
		}
		if (row.Kind == UISettingRowKind::FOLD) {
			row.Value = PositionOpen ? 1 : 0;
		} else {
			row.Locked = State.Elements[index].Ignored;
		}
		if (Layout.Width > 0 && (row.Key == "OffsetX" || row.Key == "OffsetY")) {
			int const extent = (row.Key == "OffsetX") ? Layout.Width : Layout.Height;
			row.Min = -extent;
			row.Max = extent;
		}
		bool const fold = (row.Kind == UISettingRowKind::FOLD || !row.Fold.empty());
		(fold ? folded : State.Rows).push_back(row);
	}
	State.Rows.insert(State.Rows.end(), folded.begin(), folded.end());
	UI_Setting_Rows_Refresh(State.Rows, [](SettingCondition) { return(true); });
}


void UIHudSettingsPresenterClass::Store_Rows(void)
{
	int const index = State.Selected;
	if (Index_In_Range(index, Ids.size())) {
		UI_Setting_Rows_Apply(Service.Setting_Rows(Ids[index]), State.Rows, Pending[index]);
	}
	for (UISettingRow const & row : State.Rows) {
		if (row.Kind == UISettingRowKind::FOLD) {
			PositionOpen = (row.Value != 0);
		}
	}
}


void UIHudSettingsPresenterClass::Preview_Element(int index)
{
	for (Setting<HudElementSettings> const & setting : Service.Setting_Rows(Ids[index])) {
		UI_Setting_Preview_Show(std::string(setting.Section) + "." + setting.Key, Setting_Value(setting, Pending[index]));
	}
}


void UIHudSettingsPresenterClass::Reset_Element(int index)
{
	HudElementSettings const defaults = Service.Defaults(Ids[index]);
	for (Setting<HudElementSettings> const & row : Service.Setting_Rows(Ids[index])) {
		Setting_Set(row, Pending[index], Setting_Value(row, defaults));
	}
	Preview_Element(index);
}


// Puts back the defaults of all the page shows, and leaves alone what it hides while the movable HUD is off.
void UIHudSettingsPresenterClass::Reset_Page(void)
{
	auto const reset = [](UISettingRow & row) {
		if (!row.Key.empty() && !row.Locked) {
			row.Value = row.Default;
			UI_Setting_Preview_Show(row.Key, row.Value);
		}
	};
	Dragging = DragMode::NONE;
	if (Framework_On()) {
		for (std::size_t index = 0; index < Ids.size(); index++) {
			Reset_Element((int)index);
		}
		reset(State.Parts);
		reset(State.Size);
		reset(State.Art);
	}
	reset(State.Message);
	reset(State.Framework);
	constexpr bool MODERN_BY_DEFAULT = true;
	if (Style_Modern() != MODERN_BY_DEFAULT) {
		Style.Set(MODERN_BY_DEFAULT);
	}
	Select(State.Selected);
}


// After a change of the picked element's settings: shows it, and brings the rows, the presets and the stage up to date.
void UIHudSettingsPresenterClass::Changed_Element(void)
{
	if (Index_In_Range(State.Selected, Ids.size())) {
		Preview_Element(State.Selected);
	}
	Build_Rows();
	Refresh_Presets();
	Update_Preview();
	Changed = true;
}


void UIHudSettingsPresenterClass::Apply_Preset(int index)
{
	if (!Index_In_Range(index, PresetTypes.size())) {
		return;
	}
	if (PresetTypes[index].Modern != Style_Modern()) {
		Style.Set(PresetTypes[index].Modern);
	}
	for (std::size_t each = 0; each < Ids.size(); each++) {
		Reset_Element((int)each);
	}
	Select(State.Selected);
}


// Where an element's name stands so that it stays on the stage: above the element, or under it near the stage's top, or
// inside an element taller than half the screen; and from the element's left edge, or from its right edge in the right half.
std::string UIHudSettingsPresenterClass::Name_Place(UIHudBoxType const & box, float top, float unit) const
{
	std::string place;
	if (box.Height * 2 > Layout.Height) {
		place = " name-inside";
	} else if (top < NAME_ROOM * unit) {
		place = " name-below";
	}
	if ((box.X + box.Width / 2) * 2 > Layout.Width) {
		place += " name-right";
	}
	return(place);
}


float UIHudSettingsPresenterClass::Stage_Scale(void) const
{
	if (State.InGame) {
		return((Layout.Scale > 0.0f) ? Layout.Scale : 1.0f);
	}
	if (Layout.Width <= 0 || Layout.Height <= 0) {
		return(1.0f);
	}
	float const width = (StageWidth > 0) ? (float)StageWidth : (float)MOCK_WIDTH;
	float const height = (StageHeight > 0) ? (float)StageHeight : (float)MOCK_HEIGHT;
	return(std::min(width / Layout.Width, height / Layout.Height));
}


bool UIHudSettingsPresenterClass::Start_Drag(DragMode mode, int x, int y)
{
	int const index = State.Selected;
	Dragging = DragMode::NONE;
	if (!Index_In_Range(index, Ids.size()) || State.Elements[index].Ignored) {
		return(false);
	}
	Layout = Service.Layout(Shown_Modern());
	UIHudBoxType const * box = Box_Of(Layout, Ids[index]);
	if (box == nullptr) {
		return(false);
	}

	Dragging = mode;
	DragBox = *box;
	DragX = x;
	DragY = y;
	DragStart = Pending[index];
	GuideX = INT_MIN;
	GuideY = INT_MIN;
	State.Snap.clear();

	// Elements inside the dragged one move with it, so they are no line to snap to.
	LinesX = UI_Hud_Screen_Lines(Layout.Width, false);
	LinesY = UI_Hud_Screen_Lines(Layout.Height, true);
	for (UIHudBoxType const & other : Layout.Boxes) {
		bool const inside = other.X >= box->X && other.Y >= box->Y && other.X + other.Width <= box->X + box->Width && other.Y + other.Height <= box->Y + box->Height;
		if (other.Id == box->Id || inside) {
			continue;
		}
		auto const found = std::find(Ids.begin(), Ids.end(), other.Id);
		std::string const name = "the " + ((found != Ids.end()) ? State.Elements[found - Ids.begin()].Label : std::string("build panel")) + "'s ";
		LinesX.push_back({ other.X, HudEdge::START, false, name + "left edge" });
		LinesX.push_back({ other.X + other.Width / 2, HudEdge::CENTER, false, name + "center" });
		LinesX.push_back({ other.X + other.Width, HudEdge::END, false, name + "right edge" });
		LinesY.push_back({ other.Y, HudEdge::START, false, name + "top edge" });
		LinesY.push_back({ other.Y + other.Height / 2, HudEdge::CENTER, false, name + "middle" });
		LinesY.push_back({ other.Y + other.Height, HudEdge::END, false, name + "bottom edge" });
	}
	return(true);
}


void UIHudSettingsPresenterClass::Drag_To(int x, int y)
{
	float const scale = Stage_Scale();
	int const dx = (int)std::lround((x - DragX) / scale);
	int const dy = (int)std::lround((y - DragY) / scale);
	if (Dragging == DragMode::MOVE) {
		Move_Selected(dx, dy, true);
	} else if (Dragging == DragMode::RESIZE) {
		Resize_Selected(dx, dy);
	}
}


void UIHudSettingsPresenterClass::Mark_Snap(int line_x, int line_y)
{
	GuideX = (line_x >= 0) ? LinesX[line_x].At : INT_MIN;
	GuideY = (line_y >= 0) ? LinesY[line_y].At : INT_MIN;
	State.Snap.clear();
	if (line_x >= 0) {
		State.Snap = LinesX[line_x].Name;
	}
	if (line_y >= 0) {
		State.Snap += (State.Snap.empty() ? "" : " and ") + LinesY[line_y].Name;
	}
	if (!State.Snap.empty()) {
		State.Snap = "Lined up with " + State.Snap + ".";
	}
}


void UIHudSettingsPresenterClass::Move_Selected(int dx, int dy, bool drag)
{
	int const index = State.Selected;
	if (!Index_In_Range(index, Ids.size()) || State.Elements[index].Ignored) {
		return;
	}

	UIHudBoxType box = DragBox;
	int offset_x = DragStart.OffsetX;
	int offset_y = DragStart.OffsetY;
	std::vector<UIHudSnapLine> const none;
	if (!drag) {
		Layout = Service.Layout(Shown_Modern());
		UIHudBoxType const * found = Box_Of(Layout, Ids[index]);
		if (found == nullptr) {
			return;
		}
		box = *found;
		offset_x = Pending[index].OffsetX;
		offset_y = Pending[index].OffsetY;
	}

	UIHudAxisMove const moved_x = UI_Hud_Move_Along_Axis(box.X, box.Width, dx, Layout.Width, drag ? LinesX : none);
	UIHudAxisMove const moved_y = UI_Hud_Move_Along_Axis(box.Y, box.Height, dy, Layout.Height, drag ? LinesY : none);
	Pending[index].OffsetX = std::clamp(offset_x + moved_x.Delta, -OFFSET_LIMIT, OFFSET_LIMIT);
	Pending[index].OffsetY = std::clamp(offset_y + moved_y.Delta, -OFFSET_LIMIT, OFFSET_LIMIT);
	if (drag) {
		Mark_Snap(moved_x.Snapped, moved_y.Snapped);
	} else {
		State.Snap.clear();
	}
	Changed_Element();
}


// The handle stands at the corner away from the edges the element is held by, so the box grows towards it. The size follows
// the axis the pointer moved further along, in steps of 5 percent.
void UIHudSettingsPresenterClass::Resize_Selected(int dx, int dy)
{
	int const index = State.Selected;
	if (!Index_In_Range(index, Ids.size()) || State.Elements[index].Ignored) {
		return;
	}
	auto const ratio = [](int length, HudEdge held, int delta) {
		int const sign = (held == HudEdge::END) ? -1 : 1;
		int const sides = (held == HudEdge::CENTER) ? 2 : 1;
		return((float)(std::max(length, 1) + sign * sides * delta) / (float)std::max(length, 1));
	};
	float const across = ratio(DragBox.Width, DragBox.HeldX, dx);
	float const down = ratio(DragBox.Height, DragBox.HeldY, dy);
	float const factor = (std::fabs(across - 1.0f) >= std::fabs(down - 1.0f)) ? across : down;
	Pending[index].Scale = DragStart.Scale;
	Scale_Selected((int)std::lround(DragStart.Scale * factor) - DragStart.Scale);
}


void UIHudSettingsPresenterClass::Scale_Selected(int step)
{
	int const index = State.Selected;
	if (!Index_In_Range(index, Ids.size()) || State.Elements[index].Ignored) {
		return;
	}
	for (Setting<HudElementSettings> const & setting : Service.Setting_Rows(Ids[index])) {
		if (setting.Number == &HudElementSettings::Scale) {
			int const wanted = (int)std::lround((Pending[index].Scale + step) / (float)SCALE_STEP) * SCALE_STEP;
			Pending[index].Scale = std::clamp(wanted, setting.Min, setting.Max);
			State.Snap.clear();
			Changed_Element();
			return;
		}
	}
}


void UIHudSettingsPresenterClass::Apply(void)
{
	for (std::size_t index = 0; index < Ids.size(); index++) {
		Service.Apply(Ids[index], Pending[index]);
	}
	Service.Apply_Framework(Framework_On());
	if (!State.Parts.Key.empty()) {
		Service.Apply_Parts(Parts_On());
	}
	if (!State.Size.Key.empty()) {
		Service.Apply_Size(State.Size.Value);
	}
	if (!State.Art.Key.empty()) {
		Service.Apply_Art(Art_On());
	}
	if (!State.Message.Key.empty()) {
		Service.Apply_Message_Size(State.Message.Value);
	}
	if (OwnStyle) {
		Service.Apply_Style(Style_Modern());
	}
	UI_Setting_Preview_Commit();
}


void UIHudSettingsPresenterClass::Execute(UIIntent const & intent)
{
	int const index = State.Selected;
	int text_x = 0;
	int text_y = 0;
	std::sscanf(intent.Text.c_str(), "%d %d", &text_x, &text_y);

	if (intent.Name == "select") {
		Select(intent.Value);

	} else if (intent.Name == "stage") {
		StageWidth = intent.Value;
		StageHeight = text_x;
		Update_Preview();

	} else if (intent.Name == "hudframework") {
		State.Framework.Value = (intent.Value != 0) ? State.Framework.SwitchOn : State.Framework.Off;
		UI_Setting_Preview_Show("HudFramework", Framework_On() ? 1 : 0);
		Select(State.Selected);

	} else if (intent.Name == "hudparts") {
		if (!State.Parts.Key.empty()) {
			State.Parts.Value = (intent.Value != 0) ? State.Parts.SwitchOn : State.Parts.Off;
			UI_Setting_Preview_Show("HudSeparateParts", Parts_On() ? 1 : 0);
			Refresh_Entries();
			Select(State.Selected);
		}

	} else if (intent.Name == "hudsize") {
		if (!State.Size.Key.empty() && !State.Size.Disabled) {
			State.Size.Value = (State.Size.Min < State.Size.Max) ? std::clamp(intent.Value, State.Size.Min, State.Size.Max) : intent.Value;
			UI_Setting_Preview_Show("HudScale", State.Size.Value);
			Select(State.Selected);
		}

	} else if (intent.Name == "messagesize") {
		if (!State.Message.Key.empty()) {
			State.Message.Value = (intent.Value != 0 && State.Message.Min < State.Message.Max) ? std::clamp(intent.Value, State.Message.Min, State.Message.Max) : intent.Value;
			UI_Setting_Preview_Show("MessageSize", State.Message.Value);
			Select(State.Selected);
		}

	} else if (intent.Name == "panelart") {
		if (!State.Art.Key.empty()) {
			State.Art.Value = (intent.Value != 0) ? State.Art.SwitchOn : State.Art.Off;
			UI_Setting_Preview_Show("PanelArt", Art_On() ? State.Art.SwitchOn : State.Art.Off);
			Refresh_Entries();
			Changed = true;
		}

	} else if (intent.Name == "advanced") {
		State.Advanced = (intent.Value != 0);
		Changed = true;

	} else if (intent.Name == "preset") {
		Apply_Preset(intent.Value);

	} else if (intent.Name == "grab") {
		// A press on an element picks it and starts a drag; the text holds the pointer's x and y.
		if (intent.Value != State.Selected) {
			Select(intent.Value);
		}
		if (Start_Drag(DragMode::MOVE, text_x, text_y)) {
			Update_Preview();
		}

	} else if (intent.Name == "dragstart") {
		Start_Drag(DragMode::MOVE, intent.Value, text_x);

	} else if (intent.Name == "resizestart") {
		Start_Drag(DragMode::RESIZE, intent.Value, text_x);

	} else if (intent.Name == "drag") {
		if (Dragging != DragMode::NONE) {
			Drag_To(intent.Value, text_x);
		}

	} else if (intent.Name == "dragend") {
		Dragging = DragMode::NONE;
		GuideX = INT_MIN;
		GuideY = INT_MIN;
		Update_Preview();
		Changed = true;

	} else if (intent.Name == "nudge") {
		Move_Selected(intent.Value, text_x, false);

	} else if (intent.Name == "scaleby") {
		Scale_Selected(intent.Value);

	} else if (UI_Setting_Row_Execute(State.Rows, intent.Name, intent.Value)) {
		Store_Rows();
		Changed_Element();

	} else if (intent.Name == "resetelement") {
		// A drag that never saw its button released must not carry the old offsets back over the reset.
		Dragging = DragMode::NONE;
		if (Index_In_Range(index, Ids.size()) && !State.Elements[index].Ignored) {
			Reset_Element(index);
			State.Snap.clear();
			Changed_Element();
		}

	} else if (intent.Name == "resetall") {
		Dragging = DragMode::NONE;
		for (std::size_t each = 0; each < Ids.size(); each++) {
			Reset_Element((int)each);
		}
		State.Snap.clear();
		Changed_Element();

	} else if (intent.Name == "reset") {
		Reset_Page();

	} else if (intent.Name == "ok") {
		Apply();
		Result = UI_RESULT_ACCEPTED;

	} else if (intent.Name == "cancel") {
		UI_Setting_Preview_Revert();
		Result = UI_RESULT_CANCELLED;
	}
}


void UIHudSettingsPresenterClass::Refresh(void)
{
	if (Dragging == DragMode::NONE) {
		Update_Preview();
	}
}


void UIHudSettingsPresenterClass::Update_Preview(void)
{
	Layout = Service.Layout(Shown_Modern());
	// While no part can be moved the stage shows where the parts stand, with none picked, named or taking a press.
	bool const fixed = !Framework_On();
	int const index = (!fixed && Index_In_Range(State.Selected, Ids.size())) ? State.Selected : -1;
	auto const listed = [this](UIHudBoxType const & each) {
		auto const found = std::find(Ids.begin(), Ids.end(), each.Id);
		return(found != Ids.end() && State.Elements[found - Ids.begin()].Listed);
	};
	auto const large = [this](UIHudBoxType const & each) { return(each.Width * each.Height * 4 > Layout.Width * Layout.Height); };
	UIHudBoxType const * box = (index >= 0) ? Box_Of(Layout, Ids[index]) : nullptr;
	float const scale = Stage_Scale();
	float const unit = (Layout.PageRatio > 1.0f) ? Layout.PageRatio : 1.0f;
	bool const mock = !State.InGame;
	float const left = mock ? std::max(0.0f, ((StageWidth > 0 ? StageWidth : MOCK_WIDTH) - Layout.Width * scale) / 2.0f) : 0.0f;
	float const top = 0.0f;

	UISettingPreviewScreen next;
	std::vector<UIHudStageBox> boxes;
	if (mock && Layout.Width > 0 && Layout.Height > 0) {
		next.Caption = ((box != nullptr) ? State.Elements[index].Label + ", " : std::string()) + std::to_string(Layout.Width) + " x " + std::to_string(Layout.Height);
		Add_Shape(next, "mock-screen", left, top, Layout.Width * scale, Layout.Height * scale, "px");
		for (UIHudBoxType const & each : Layout.Boxes) {
			if (!each.Settable || (fixed && listed(each) && !large(each))) {
				Add_Shape(next, each.Settable ? "mock-outline" : "mock-context", left + each.X * scale, top + each.Y * scale, each.Width * scale, each.Height * scale, "px");
			}
		}
	} else if (box != nullptr) {
		next.Caption = State.Elements[index].Label;
	}

	// In table order, where a part follows the panel it belongs to, so that it stands over the panel and takes the press; an
	// element that covers much of the screen goes under the rest. The order stays when an element is picked or resized, so
	// the box that has the keyboard focus keeps standing for the same element.
	std::vector<UIHudBoxType> order;
	for (UIHudBoxType const & each : Layout.Boxes) {
		if (!fixed && each.Settable && listed(each)) {
			order.push_back(each);
		}
	}
	std::stable_partition(order.begin(), order.end(), large);
	for (UIHudBoxType const & each : order) {
		int const at = (int)(std::find(Ids.begin(), Ids.end(), each.Id) - Ids.begin());
		UIHudElementEntry const & entry = State.Elements[at];
		bool const picked = (at == index);
		float const x = left + each.X * scale;
		float const y = top + each.Y * scale;
		UIHudStageBox stage;
		stage.Index = at;
		stage.ElementId = picked ? "outline-hit" : "box-" + entry.ElementId.substr(std::strlen("element-"));
		stage.GripId = picked ? "outline-grip" : "";
		stage.Label = entry.Ignored ? entry.Label + " (locked)" : entry.Label;
		stage.Classes = std::string("hud-box") + (mock ? " mock" : " ingame") + (picked ? " selected" : "") + (entry.Ignored ? " locked" : "")
			+ (large(each) ? " large" : "")
			+ (each.HeldX == HudEdge::END ? " grip-left" : "") + (each.HeldY == HudEdge::END ? " grip-top" : "") + Name_Place(each, y, unit);
		stage.Left = Length_Text(x, "px");
		stage.Top = Length_Text(y, "px");
		stage.Width = Length_Text(each.Width * scale, "px");
		stage.Height = Length_Text(each.Height * scale, "px");
		boxes.push_back(stage);
	}

	if (box != nullptr && !State.Elements[index].Ignored) {
		// The marker stands a few pixels outside the box at the menu, so that a small element is not covered by it.
		float const margin = mock ? 3.0f * unit : 0.0f;
		MarkerStyle const style = mock ? MarkerStyle{ 1.0f * unit, 3.0f * unit, 2.0f * unit, 5.0f * unit, 14.0f * unit }
			: MarkerStyle{ 2.0f * scale, 8.0f * scale, 6.0f * scale, 14.0f * scale, 28.0f * scale };
		Add_Marker(next, left + box->X * scale - margin, top + box->Y * scale - margin, box->Width * scale + 2 * margin, box->Height * scale + 2 * margin, style, "px");
	}

	// A snap shows as a line across the screen, white on a black edge, so it reads without colour.
	float const guide = 2.0f * std::max(unit, mock ? 1.0f : scale);
	if (Dragging == DragMode::MOVE && GuideX != INT_MIN) {
		Add_Shape(next, "mock-guide", left + GuideX * scale - guide / 2, top, guide, Layout.Height * scale, "px");
	}
	if (Dragging == DragMode::MOVE && GuideY != INT_MIN) {
		Add_Shape(next, "mock-guide", left, top + GuideY * scale - guide / 2, Layout.Width * scale, guide, "px");
	}

	std::string status;
	if (box != nullptr) {
		HudElementSettings const & pending = Pending[index];
		status = "Left " + std::to_string(box->X) + ", top " + std::to_string(box->Y) + " of " + std::to_string(Layout.Width) + " x " + std::to_string(Layout.Height)
			+ ", size " + std::to_string(pending.Scale) + "%, opacity " + std::to_string(pending.Opacity) + "%" + (pending.Visible ? "." : ", hidden.");
	} else if (index >= 0) {
		status = "Not on the screen in this interface style.";
	}

	bool dock_right = false;
	bool dock_left = false;
	if (box != nullptr && State.InGame && !State.Elements[index].Ignored && Layout.PageRatio > 0.0f) {
		// The page is a tab column at the left edge and the build panel at the right; where the element stands under one of
		// them, both go to the other side.
		float const ratio = Layout.PageRatio;
		float const box_left = box->X * scale;
		float const box_right = (box->X + box->Width) * scale;
		bool const under_tabs = box_left < PAGE_TABS_DP * ratio;
		bool const under_panel = box_right > Layout.Width * scale - PAGE_PANEL_DP * ratio;
		dock_right = under_tabs && !under_panel;
		dock_left = under_panel && !under_tabs;
	}

	UI_Setting_Preview_Pad(next, State.Preview.Shapes.size());
	if (dock_right != State.DockRight || dock_left != State.DockLeft) {
		State.DockRight = dock_right;
		State.DockLeft = dock_left;
		PreviewChanged = true;
	}
	if (status != State.Status) {
		State.Status = status;
		Changed = true;
	}
	if (next.Caption != State.Preview.Caption || next.Shapes != State.Preview.Shapes || boxes != State.Boxes) {
		State.Preview = std::move(next);
		State.Boxes = std::move(boxes);
		PreviewChanged = true;
	}
}


namespace
{

class UIHudSettingsViewClass : public UIRmlViewClass
{
	public:
		explicit UIHudSettingsViewClass(UIHudSettingsPresenterClass & presenter) :
			UIRmlViewClass(presenter, "hudsettings.rml", "hudsettings"),
			Data(presenter)
		{
			// The sliders' ranges change with the element picked, so a slider can clamp the value the model gives it and report that.
			IgnoreModelChanges = true;
		}

		virtual void Sync(void) override
		{
			Measure_Stage();
			if (Data.Changed) {
				Data.Changed = false;
				Dirty({"settingrows", "framework", "parts", "hudsize", "messagesize", "art", "elements", "selected", "name", "reason", "description", "status", "snap", "advanced", "presets",
					"presetstate", "presetnote", "stylenote"});
			}
			if (Data.PreviewChanged) {
				Data.PreviewChanged = false;
				Dirty({"preview", "boxes", "dockright", "dockleft"});
			}
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			UIHudSettingsState & state = Data.State;
			if (!UI_Rml_Setting_Rows_Bind(model, "settingrows", state.Rows) || !UI_Rml_Setting_Preview_Bind(model, "preview", state.Preview)) {
				return(false);
			}

			Rml::StructHandle<UIHudElementEntry> entry = model.RegisterStruct<UIHudElementEntry>();
			if (!entry || !model.RegisterArray<std::vector<UIHudElementEntry>>()) {
				return(false);
			}
			entry.RegisterMember("id", &UIHudElementEntry::ElementId);
			entry.RegisterMember("label", &UIHudElementEntry::Label);
			entry.RegisterMember("reason", &UIHudElementEntry::Reason);
			entry.RegisterMember("ignored", &UIHudElementEntry::Ignored);
			entry.RegisterMember("part", &UIHudElementEntry::Part);
			entry.RegisterMember("listed", &UIHudElementEntry::Listed);

			Rml::StructHandle<UIHudStageBox> box = model.RegisterStruct<UIHudStageBox>();
			if (!box || !model.RegisterArray<std::vector<UIHudStageBox>>()) {
				return(false);
			}
			box.RegisterMember("id", &UIHudStageBox::ElementId);
			box.RegisterMember("grip", &UIHudStageBox::GripId);
			box.RegisterMember("label", &UIHudStageBox::Label);
			box.RegisterMember("classes", &UIHudStageBox::Classes);
			box.RegisterMember("left", &UIHudStageBox::Left);
			box.RegisterMember("top", &UIHudStageBox::Top);
			box.RegisterMember("width", &UIHudStageBox::Width);
			box.RegisterMember("height", &UIHudStageBox::Height);
			box.RegisterMember("index", &UIHudStageBox::Index);

			Rml::StructHandle<UIHudPresetEntry> preset = model.RegisterStruct<UIHudPresetEntry>();
			if (!preset || !model.RegisterArray<std::vector<UIHudPresetEntry>>()) {
				return(false);
			}
			preset.RegisterMember("id", &UIHudPresetEntry::ElementId);
			preset.RegisterMember("label", &UIHudPresetEntry::Label);
			preset.RegisterMember("description", &UIHudPresetEntry::Description);
			preset.RegisterMember("current", &UIHudPresetEntry::Current);

			return(model.Bind("elements", &state.Elements)
				&& model.Bind("boxes", &state.Boxes)
				&& model.Bind("presets", &state.Presets)
				&& model.Bind("presetstate", &state.PresetState)
				&& model.Bind("presetnote", &state.PresetNote)
				&& model.Bind("stylenote", &state.StyleNote)
				&& model.Bind("framework", &state.Framework)
				&& model.Bind("parts", &state.Parts)
				&& model.Bind("art", &state.Art)
				&& model.Bind("hudsize", &state.Size)
				&& model.Bind("messagesize", &state.Message)
				&& model.Bind("advanced", &state.Advanced)
				&& model.Bind("selected", &state.Selected)
				&& model.Bind("name", &state.Name)
				&& model.Bind("reason", &state.Reason)
				&& model.Bind("description", &state.Description)
				&& model.Bind("status", &state.Status)
				&& model.Bind("snap", &state.Snap)
				&& model.Bind("ingame", &state.InGame)
				&& model.Bind("dockright", &state.DockRight)
				&& model.Bind("dockleft", &state.DockLeft));
		}

		virtual void Loaded(void) override
		{
			// Captured, so that a release over a control that stops the event still ends the drag.
			Document()->AddEventListener(Rml::EventId::Mouseup, this, true);
		}

		virtual void ProcessEvent(Rml::Event & event) override
		{
			Rml::Element const * const target = event.GetTargetElement();
			switch (event.GetId()) {
				case Rml::EventId::Mousedown:
					if (event.GetParameter<int>("button", 0) == 0) {
						int const x = Mouse(event, "mouse_x");
						int const y = Mouse(event, "mouse_y");
						if (Has_Ancestor_Id(target, "outline-grip")) {
							Dragging = true;
							Queue("resizestart", x, std::to_string(y).c_str());
						} else if (Rml::Element const * box = Stage_Box(target)) {
							Dragging = true;
							Queue("grab", Box_Index(box), (std::to_string(x) + " " + std::to_string(y)).c_str());
						}
					}
					break;

				case Rml::EventId::Mousemove:
					if (Dragging) {
						Queue("drag", Mouse(event, "mouse_x"), std::to_string(Mouse(event, "mouse_y")).c_str());
					}
					break;

				case Rml::EventId::Mouseup:
					if (Dragging) {
						Dragging = false;
						Queue("dragend");
					}
					break;

				case Rml::EventId::Focus:
					// Tab walks the elements on the stage, and the one that takes the focus is picked.
					if (Rml::Element const * box = Stage_Box(target); box != nullptr && Box_Index(box) != Data.State.Selected) {
						Queue("select", Box_Index(box));
					}
					break;

				case Rml::EventId::Keydown:
					if (Stage_Box(target) != nullptr && Key(event)) {
						event.StopPropagation();
						return;
					}
					break;

				default:
					break;
			}
			UIRmlViewClass::ProcessEvent(event);
		}

	private:
		static int Mouse(Rml::Event const & event, char const * name)
		{
			return((int)std::lround(event.GetParameter<float>(name, 0.0f)));
		}

		static bool Has_Ancestor_Id(Rml::Element const * element, char const * id)
		{
			for (; element != nullptr; element = element->GetParentNode()) {
				if (element->GetId() == id) {
					return(true);
				}
			}
			return(false);
		}

		static Rml::Element const * Stage_Box(Rml::Element const * element)
		{
			for (; element != nullptr; element = element->GetParentNode()) {
				if (element->IsClassSet("hud-box")) {
					return(element);
				}
			}
			return(nullptr);
		}

		static int Box_Index(Rml::Element const * box)
		{
			return(box->GetAttribute<int>("index", -1));
		}

		// Tells the presenter the size of the stage, the screen in a game and the mock's area at the menu, when it changes.
		void Measure_Stage(void)
		{
			Rml::Element * const stage = (Document() != nullptr) ? Document()->GetElementById("stage") : nullptr;
			if (stage == nullptr) {
				return;
			}
			Rml::Vector2f const size = stage->GetBox().GetSize(Rml::BoxArea::Content);
			int const width = (int)std::lround(size.x);
			int const height = (int)std::lround(size.y);
			if (width > 0 && height > 0 && (width != StageWidth || height != StageHeight)) {
				StageWidth = width;
				StageHeight = height;
				Queue("stage", width, std::to_string(height).c_str());
			}
		}

		// The arrow keys move the picked element one unit, ten with Shift; + and - change its size by 5 percent, 25 with Shift.
		bool Key(Rml::Event const & event)
		{
			bool const shift = event.GetParameter<bool>("shift_key", false);
			int const step = shift ? 10 : 1;
			int const size = shift ? 25 : 5;
			int dx = 0;
			int dy = 0;
			switch (event.GetParameter<int>("key_identifier", 0)) {
				case Rml::Input::KI_LEFT: dx = -step; break;
				case Rml::Input::KI_RIGHT: dx = step; break;
				case Rml::Input::KI_UP: dy = -step; break;
				case Rml::Input::KI_DOWN: dy = step; break;
				case Rml::Input::KI_OEM_PLUS:
				case Rml::Input::KI_ADD:
					Queue("scaleby", size);
					return(true);
				case Rml::Input::KI_OEM_MINUS:
				case Rml::Input::KI_SUBTRACT:
					Queue("scaleby", -size);
					return(true);
				default:
					return(false);
			}
			Queue("nudge", dx, std::to_string(dy).c_str());
			return(true);
		}

		UIHudSettingsPresenterClass & Data;
		bool Dragging = false;
		int StageWidth = 0;
		int StageHeight = 0;
};

}


std::unique_ptr<UIViewClass> UI_Hud_Settings_View(UIHudSettingsPresenterClass & presenter)
{
	return(std::make_unique<UIHudSettingsViewClass>(presenter));
}
