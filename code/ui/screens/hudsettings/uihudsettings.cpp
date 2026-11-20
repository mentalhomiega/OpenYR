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
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>


namespace
{

constexpr char const * PAGE = "interface";

// A box snaps to the screen's edges and centre when it is this close, in frame pixels.
constexpr int SNAP_UNITS = 6;

// At least this much of a box stays on the screen, so that it can always be dragged back.
constexpr int KEEP_ON_SCREEN = 16;

constexpr int OFFSET_LIMIT = 4096;
constexpr int MOCK_WIDTH = 360;

// The widths of the page's tab column and panel in dp, as ui/themes/modern/theme.rcss and ui/hudsettings.rcss set them.
constexpr float PAGE_TABS_DP = 225.0f;
constexpr float PAGE_PANEL_DP = 400.0f;
constexpr int MOCK_CAPTION = 16;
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


void Refresh_Single(UISettingRow & row)
{
	std::vector<UISettingRow> rows(1, row);
	UI_Setting_Rows_Refresh(rows, [](SettingCondition) { return(true); });
	row = rows[0];
}

}


int UI_Hud_Moved_Along_Axis(int start, int length, int delta, int extent, bool snap)
{
	int position = start + delta;
	if (snap) {
		int best = SNAP_UNITS + 1;
		int shift = 0;
		int const edges[3] = { 0, length / 2, length };
		int const targets[3] = { 0, extent / 2, extent };
		for (int index = 0; index < 3; index++) {
			int const gap = targets[index] - (position + edges[index]);
			if (std::abs(gap) < best) {
				best = std::abs(gap);
				shift = gap;
			}
		}
		if (best <= SNAP_UNITS) {
			position += shift;
		}
	}
	int const keep = std::min(std::max(length, 1), KEEP_ON_SCREEN);
	position = Clamp_Low_Wins(position, keep - length, extent - keep);
	return(position - start);
}


UIHudSettingsPresenterClass::UIHudSettingsPresenterClass(UIHudSettingsServiceClass & service, UISettingRow framework, UISettingRow parts) :
	Service(service)
{
	State.InGame = service.In_Game();
	State.Framework = std::move(framework);
	State.Parts = std::move(parts);
	for (UIHudElementType const & element : service.Elements()) {
		Ids.push_back(element.Id);
		UIHudElementEntry entry;
		entry.ElementId = "element-" + element.Name;
		entry.Label = element.Label;
		entry.Part = element.Part;
		State.Elements.push_back(entry);
		Saved.push_back(service.Saved(element.Id));
	}
	Pending = Saved;
	Layout = service.Layout();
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


void UIHudSettingsPresenterClass::Select(int index)
{
	// A part that is not listed passes the selection to the entry above it, the build panel.
	while (Index_In_Range(index, Ids.size()) && index > 0 && !State.Elements[index].Listed) {
		index--;
	}
	State.Selected = Index_In_Range(index, Ids.size()) ? index : -1;
	Dragging = false;
	Refresh_Entries();
	Build_Rows();
	Update_Preview();
	Changed = true;
}


void UIHudSettingsPresenterClass::Refresh_Entries(void)
{
	// Refreshed together, so that the parts switch is greyed while the framework switch it needs is off.
	std::vector<UISettingRow> switches = {State.Framework, State.Parts};
	UI_Setting_Rows_Refresh(switches, [](SettingCondition) { return(true); });
	State.Framework = switches[0];
	State.Parts = switches[1];
	for (std::size_t index = 0; index < Ids.size(); index++) {
		UIHudElementEntry & entry = State.Elements[index];
		entry.Reason = Service.Ignored_Reason(Ids[index], Framework_On());
		entry.Ignored = !entry.Reason.empty();
		entry.Listed = !entry.Part || Parts_On();
	}
	State.Reason = Index_In_Range(State.Selected, State.Elements.size()) ? State.Elements[State.Selected].Reason : std::string();
}


void UIHudSettingsPresenterClass::Build_Rows(void)
{
	State.Rows.clear();
	if (!Index_In_Range(State.Selected, Ids.size())) {
		return;
	}

	int const index = State.Selected;
	State.Rows = UI_Setting_Rows(Service.Setting_Rows(Ids[index]), PAGE, [this, index](Setting<HudElementSettings> const & setting) {
		return(Setting_Value(setting, Pending[index]));
	});
	for (UISettingRow & row : State.Rows) {
		if (row.Kind == UISettingRowKind::HEADING) {
			continue;
		}
		row.Locked = State.Elements[index].Ignored;
		if (Layout.Width > 0 && (row.Key == "OffsetX" || row.Key == "OffsetY")) {
			int const extent = (row.Key == "OffsetX") ? Layout.Width : Layout.Height;
			row.Min = -extent;
			row.Max = extent;
		}
	}
	UI_Setting_Rows_Refresh(State.Rows, [](SettingCondition) { return(true); });
}


void UIHudSettingsPresenterClass::Store_Rows(void)
{
	int const index = State.Selected;
	if (Index_In_Range(index, Ids.size())) {
		UI_Setting_Rows_Apply(Service.Setting_Rows(Ids[index]), State.Rows, Pending[index]);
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


void UIHudSettingsPresenterClass::Move_Selected(int dx, int dy, bool drag)
{
	int const index = State.Selected;
	if (!Index_In_Range(index, Ids.size()) || State.Elements[index].Ignored) {
		return;
	}

	UIHudBoxType box = DragBox;
	int offset_x = DragOffsetX;
	int offset_y = DragOffsetY;
	if (!drag) {
		Layout = Service.Layout();
		UIHudBoxType const * found = Box_Of(Layout, Ids[index]);
		if (found == nullptr) {
			return;
		}
		box = *found;
		offset_x = Pending[index].OffsetX;
		offset_y = Pending[index].OffsetY;
	}

	int const moved_x = UI_Hud_Moved_Along_Axis(box.X, box.Width, dx, Layout.Width, drag);
	int const moved_y = UI_Hud_Moved_Along_Axis(box.Y, box.Height, dy, Layout.Height, drag);
	Pending[index].OffsetX = std::clamp(offset_x + moved_x, -OFFSET_LIMIT, OFFSET_LIMIT);
	Pending[index].OffsetY = std::clamp(offset_y + moved_y, -OFFSET_LIMIT, OFFSET_LIMIT);
	Preview_Element(index);
	Build_Rows();
	Update_Preview();
	Changed = true;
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
	UI_Setting_Preview_Commit();
}


void UIHudSettingsPresenterClass::Execute(UIIntent const & intent)
{
	int const index = State.Selected;

	if (intent.Name == "select") {
		Select(intent.Value);

	} else if (intent.Name == "hudframework") {
		State.Framework.Value = (intent.Value != 0) ? State.Framework.SwitchOn : State.Framework.Off;
		UI_Setting_Preview_Show("HudFramework", Framework_On() ? 1 : 0);
		Refresh_Entries();
		Build_Rows();
		Update_Preview();
		Changed = true;

	} else if (intent.Name == "hudparts") {
		if (!State.Parts.Key.empty()) {
			State.Parts.Value = (intent.Value != 0) ? State.Parts.SwitchOn : State.Parts.Off;
			UI_Setting_Preview_Show("HudSeparateParts", Parts_On() ? 1 : 0);
			Refresh_Entries();
			Select(State.Selected);
		}

	} else if (intent.Name == "dragstart") {
		UIHudBoxType const * box = nullptr;
		Layout = Service.Layout();
		if (Index_In_Range(index, Ids.size()) && !State.Elements[index].Ignored) {
			box = Box_Of(Layout, Ids[index]);
		}
		Dragging = (box != nullptr);
		if (Dragging) {
			DragBox = *box;
			DragX = intent.Value;
			DragY = std::atoi(intent.Text.c_str());
			DragOffsetX = Pending[index].OffsetX;
			DragOffsetY = Pending[index].OffsetY;
		}

	} else if (intent.Name == "drag") {
		if (Dragging) {
			float const scale = (Layout.Scale > 0.0f) ? Layout.Scale : 1.0f;
			Move_Selected((int)std::lround((intent.Value - DragX) / scale), (int)std::lround((std::atoi(intent.Text.c_str()) - DragY) / scale), true);
		}

	} else if (intent.Name == "dragend") {
		Dragging = false;

	} else if (intent.Name == "nudge") {
		Move_Selected(intent.Value, std::atoi(intent.Text.c_str()), false);

	} else if (UI_Setting_Row_Execute(State.Rows, intent.Name, intent.Value)) {
		Store_Rows();
		if (Index_In_Range(index, Ids.size())) {
			Preview_Element(index);
		}
		Build_Rows();
		Update_Preview();
		Changed = true;

	} else if (intent.Name == "resetelement") {
		// A drag that never saw its button released must not carry the old offsets back over the reset.
		Dragging = false;
		if (Index_In_Range(index, Ids.size()) && !State.Elements[index].Ignored) {
			Reset_Element(index);
			Build_Rows();
			Update_Preview();
			Changed = true;
		}

	} else if (intent.Name == "resetall") {
		Dragging = false;
		for (std::size_t each = 0; each < Ids.size(); each++) {
			Reset_Element((int)each);
		}
		Build_Rows();
		Update_Preview();
		Changed = true;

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
	if (!Dragging) {
		Update_Preview();
	}
}


void UIHudSettingsPresenterClass::Update_Preview(void)
{
	Layout = Service.Layout();
	int const index = Index_In_Range(State.Selected, Ids.size()) ? State.Selected : -1;
	UIHudBoxType const * box = (index >= 0) ? Box_Of(Layout, Ids[index]) : nullptr;
	std::string const label = (box != nullptr) ? State.Elements[index].Label : std::string();
	float const scale = (Layout.Scale > 0.0f) ? Layout.Scale : 1.0f;

	UISettingPreviewScreen next;
	std::string hit_left = "0px";
	std::string hit_top = "0px";
	std::string hit_width = "0px";
	std::string hit_height = "0px";
	std::string hit_classes = "outline-hit hidden";

	if (box != nullptr && State.InGame) {
		next.Caption = label;
		if (!State.Elements[index].Ignored) {
			MarkerStyle const style = { 2.0f * scale, 8.0f * scale, 6.0f * scale, 14.0f * scale, 28.0f * scale };
			Add_Marker(next, box->X * scale, box->Y * scale, box->Width * scale, box->Height * scale, style, "px");
			hit_left = Length_Text(box->X * scale, "px");
			hit_top = Length_Text(box->Y * scale, "px");
			hit_width = Length_Text(box->Width * scale, "px");
			hit_height = Length_Text(box->Height * scale, "px");
			hit_classes = (box->Y < 28) ? "outline-hit below" : "outline-hit";
		}

	} else if (box != nullptr && Layout.Width > 0 && Layout.Height > 0) {
		float const mock_scale = (float)MOCK_WIDTH / Layout.Width;
		float const mock_height = Layout.Height * mock_scale;
		next.Caption = label + ", " + std::to_string(Layout.Width) + " x " + std::to_string(Layout.Height);
		auto place = [&](char const * kind, UIHudBoxType const & each) {
			float const width = std::max(3.0f, each.Width * mock_scale);
			float const height = std::max(3.0f, each.Height * mock_scale);
			Add_Shape(next, kind, each.X * mock_scale, MOCK_CAPTION + each.Y * mock_scale, width, height, "dp");
		};
		Add_Shape(next, "mock-screen", 0.0f, (float)MOCK_CAPTION, (float)MOCK_WIDTH, mock_height, "dp");
		for (UIHudBoxType const & each : Layout.Boxes) {
			if (each.Id != box->Id) {
				place(each.Settable ? "mock-settable" : "mock-context", each);
			}
		}
		place("mock-selected", *box);
		// The marker stands a few dp outside the box, so that a small element is not covered by it.
		MarkerStyle const style = { 1.0f, 3.0f, 2.0f, 5.0f, 14.0f };
		float const margin = 3.0f;
		Add_Marker(next, box->X * mock_scale - margin, MOCK_CAPTION + box->Y * mock_scale - margin, std::max(3.0f, box->Width * mock_scale) + 2 * margin,
			std::max(3.0f, box->Height * mock_scale) + 2 * margin, style, "dp");
	}

	bool dock_right = false;
	bool dock_left = false;
	if (box != nullptr && State.InGame && !State.Elements[index].Ignored && Layout.PageRatio > 0.0f) {
		// The page is a tab column at the left edge and the build panel at the right; where the element stands under one of
		// them, both go to the other side.
		float const ratio = Layout.PageRatio;
		float const left = box->X * scale;
		float const right = (box->X + box->Width) * scale;
		bool const under_tabs = left < PAGE_TABS_DP * ratio;
		bool const under_panel = right > Layout.Width * scale - PAGE_PANEL_DP * ratio;
		dock_right = under_tabs && !under_panel;
		dock_left = under_panel && !under_tabs;
	}

	UI_Setting_Preview_Pad(next, State.Preview.Shapes.size());
	if (dock_right != State.DockRight || dock_left != State.DockLeft) {
		State.DockRight = dock_right;
		State.DockLeft = dock_left;
		PreviewChanged = true;
	}
	if (next.Caption != State.Preview.Caption || next.Shapes != State.Preview.Shapes || hit_left != State.HitLeft || hit_top != State.HitTop
		|| hit_width != State.HitWidth || hit_height != State.HitHeight || hit_classes != State.HitClasses) {
		State.Preview = std::move(next);
		State.HitLeft = hit_left;
		State.HitTop = hit_top;
		State.HitWidth = hit_width;
		State.HitHeight = hit_height;
		State.HitClasses = hit_classes;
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
			if (Data.Changed) {
				Data.Changed = false;
				Dirty({"settingrows", "framework", "parts", "elements", "selected", "reason"});
			}
			if (Data.PreviewChanged) {
				Data.PreviewChanged = false;
				Dirty({"preview", "hitleft", "hittop", "hitwidth", "hitheight", "hitclasses", "dockright", "dockleft"});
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

			return(model.Bind("elements", &state.Elements)
				&& model.Bind("framework", &state.Framework)
				&& model.Bind("parts", &state.Parts)
				&& model.Bind("selected", &state.Selected)
				&& model.Bind("reason", &state.Reason)
				&& model.Bind("ingame", &state.InGame)
				&& model.Bind("hitleft", &state.HitLeft)
				&& model.Bind("hittop", &state.HitTop)
				&& model.Bind("hitwidth", &state.HitWidth)
				&& model.Bind("hitheight", &state.HitHeight)
				&& model.Bind("hitclasses", &state.HitClasses)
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
			switch (event.GetId()) {
				case Rml::EventId::Mousedown:
					if (event.GetParameter<int>("button", 0) == 0 && On_Outline(event.GetTargetElement())) {
						Dragging = true;
						Queue("dragstart", Mouse(event, "mouse_x"), std::to_string(Mouse(event, "mouse_y")).c_str());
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

				case Rml::EventId::Keydown:
					if (On_Outline(event.GetTargetElement()) && Nudge(event)) {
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

		static bool On_Outline(Rml::Element const * element)
		{
			for (; element != nullptr; element = element->GetParentNode()) {
				if (element->GetId() == "outline-hit") {
					return(true);
				}
			}
			return(false);
		}

		// The arrow keys move the outlined element one unit, ten with Shift.
		bool Nudge(Rml::Event const & event)
		{
			int const step = event.GetParameter<bool>("shift_key", false) ? 10 : 1;
			int dx = 0;
			int dy = 0;
			switch (event.GetParameter<int>("key_identifier", 0)) {
				case Rml::Input::KI_LEFT: dx = -step; break;
				case Rml::Input::KI_RIGHT: dx = step; break;
				case Rml::Input::KI_UP: dy = -step; break;
				case Rml::Input::KI_DOWN: dy = step; break;
				default: return(false);
			}
			Queue("nudge", dx, std::to_string(dy).c_str());
			return(true);
		}

		UIHudSettingsPresenterClass & Data;
		bool Dragging = false;
};

}


std::unique_ptr<UIViewClass> UI_Hud_Settings_View(UIHudSettingsPresenterClass & presenter)
{
	return(std::make_unique<UIHudSettingsViewClass>(presenter));
}
