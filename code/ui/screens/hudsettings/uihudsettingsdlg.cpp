/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "globals.h"
#include "goptions.h"
#include "hudlayout.h"
#include "hudsettings.h"
#include "optionsettings.h"
#include "ui/screens/hudsettings/uihudsettings.h"
#include "ui/uienginehost.h"
#include "ui/uitheme.h"
#include "ui/uiview.h"
#include "video.h"

#include <algorithm>
#include <utility>


namespace
{

// An element that takes settings is drawn at least this big in the outline and the mock, so that one with nothing to
// show now, such as the timers with none running, can still be found.
constexpr int MIN_BOX_WIDTH = 48;
constexpr int MIN_BOX_HEIGHT = 14;

class UIHudSettingsEngineServiceClass : public UIHudSettingsServiceClass
{
	public:
		virtual bool In_Game(void) override
		{
			return(GameActive);
		}

		virtual std::vector<UIHudElementType> Elements(void) override
		{
			std::vector<UIHudElementType> elements;
			for (HudElementId id : Hud_Settable_Elements()) {
				HudElementType const & element = Hud_Element(id);
				elements.push_back({ (int)id, element.Name, Hud_Element_Label(id), element.Part, (element.Description != nullptr) ? element.Description : "" });
			}
			return(elements);
		}

		virtual std::span<Setting<HudElementSettings> const> Setting_Rows(int id) override
		{
			return(Hud_Setting_Rows((HudElementId)id));
		}

		virtual HudElementSettings Saved(int id) override
		{
			return(Options.HudElements[id]);
		}

		virtual HudElementSettings Defaults(int id) override
		{
			return(Hud_Default_Settings((HudElementId)id));
		}

		virtual std::string Ignored_Reason(int id, bool framework, bool modern) override
		{
			return(Hud_Settings_Ignored_Reason((HudElementId)id, modern, framework));
		}

		virtual UIHudLayoutType Layout(bool modern) override
		{
			HudLayoutInput shown = Hud_Current_Input(true);
			shown.Modern = modern;
			HudLayoutClass layout(shown);
			HudLayoutInput const & input = layout.Layout_Input();
			UIHudLayoutType result;
			result.Width = input.Width;
			result.Height = input.Height;
			float const scale = (float)Video_Get_Scale_Info().ScaleX;
			result.Scale = (scale > 0.0f) ? scale : 1.0f;
			float const reference_width = UI_Theme_Reference_Width();
			float const reference_height = UI_Theme_Reference_Height();
			if (!Options.IsClassicMenus && reference_width > 0.0f && reference_height > 0.0f && input.Width > 0 && input.Height > 0) {
				result.PageRatio = std::min(input.Width * result.Scale / reference_width, input.Height * result.Scale / reference_height);
			}

			for (HudElementType const & element : Hud_Elements()) {
				bool const settable = Hud_Takes_Settings(element.Id, input.Modern) && (!element.Part || Hud_Separate_Parts_On());
				if (!settable && element.Id != HUD_BUILD_PANEL && element.Id != HUD_SIDEBAR) {
					continue;
				}
				HudPlacement const placement = layout.Place(element.Id);
				if (placement.Place != HudPlace::LAYOUT && placement.Place != HudPlace::REPORTED) {
					continue;
				}

				// A part of the build panel is outlined and dragged by its frame, so that the frame snaps to the screen's edges.
				Rect box = (element.Part && input.Modern) ? layout.Part_Frame(element.Id) : placement.Box;
				if (settable) {
					Grow_To_Minimum(box, Hud_Placement_Rule(element.Id, input.Modern));
				}
				if (box.Width > 0 && box.Height > 0) {
					HudPlacementRule const & rule = Hud_Placement_Rule(element.Id, input.Modern);
					result.Boxes.push_back({ (int)element.Id, box.X, box.Y, box.Width, box.Height, settable, rule.X.Edge, rule.Y.Edge });
				}
			}
			return(result);
		}

		virtual void Apply(int id, HudElementSettings const & settings) override
		{
			Hud_Settings_Set((HudElementId)id, settings);
		}

		virtual void Apply_Framework(bool on) override
		{
			Hud_Framework_Set(on);
		}

		virtual void Apply_Parts(bool on) override
		{
			Hud_Separate_Parts_Set(on);
		}

		virtual void Apply_Art(bool classic) override
		{
			Hud_Panel_Art_Set(classic);
		}

		virtual void Apply_Size(int percent) override
		{
			Hud_Scale_Set(percent);
		}

		virtual void Apply_Message_Size(int percent) override
		{
			Hud_Message_Size_Set(percent);
		}

		virtual std::vector<UIHudPresetType> Presets(void) override
		{
			std::vector<UIHudPresetType> presets;
			for (HudLayoutPreset const & preset : Hud_Layout_Presets()) {
				presets.push_back({ preset.Name, preset.Label, preset.Description, preset.Modern });
			}
			return(presets);
		}

		virtual bool Running_Modern(void) override
		{
			return(Options.ModernInterface);
		}

		virtual bool Chosen_Modern(void) override
		{
			return(Options.IsModernInterfaceChosen);
		}

		virtual void Apply_Style(bool modern) override
		{
			Options.IsModernInterfaceChosen = modern;
		}

	private:
		// Grows an empty or tiny box away from the edge the element is held by, so that the box stays where the element is.
		static void Grow_To_Minimum(Rect & box, HudPlacementRule const & rule)
		{
			Grow_Axis(box.X, box.Width, MIN_BOX_WIDTH, rule.X.Edge);
			Grow_Axis(box.Y, box.Height, MIN_BOX_HEIGHT, rule.Y.Edge);
		}

		static void Grow_Axis(int & start, int & length, int minimum, HudEdge held)
		{
			if (length >= minimum) {
				return;
			}
			switch (held) {
				case HudEdge::START: break;
				case HudEdge::CENTER: start -= (minimum - length) / 2; break;
				case HudEdge::END: start -= minimum - length; break;
			}
			length = minimum;
		}
};

UIHudSettingsEngineServiceClass _Service;


std::unique_ptr<UIHudSettingsPresenterClass> New_Presenter(UIHudStyleLink style)
{
	std::vector<UISettingRow> const rows = UI_Setting_Rows(Option_Settings(), "interface", [](Setting<OptionsClass> const & setting) {
		return(Setting_Value(setting, Options));
	});
	UISettingRow framework;
	UISettingRow parts;
	UISettingRow art;
	UISettingRow size;
	UISettingRow message;
	for (UISettingRow const & row : rows) {
		if (row.Kind != UISettingRowKind::HEADING && row.Key == "HudFramework") {
			framework = row;
		}
		if (row.Kind != UISettingRowKind::HEADING && row.Key == "HudSeparateParts") {
			parts = row;
		}
		if (row.Kind != UISettingRowKind::HEADING && row.Key == "HudScale") {
			size = row;
		}
		if (row.Kind != UISettingRowKind::HEADING && row.Key == "PanelArt") {
			art = row;
		}
		if (row.Kind != UISettingRowKind::HEADING && row.Key == "MessageSize") {
			message = row;
		}
	}
	return(std::make_unique<UIHudSettingsPresenterClass>(_Service, framework, parts, std::move(style), size, std::move(art), std::move(message)));
}

}


std::unique_ptr<UIHudSettingsPresenterClass> UI_Hud_Settings_New_Presenter(UIHudStyleLink style)
{
	return(New_Presenter(std::move(style)));
}


void UI_Hud_Settings_Dialog(void)
{
	std::unique_ptr<UIHudSettingsPresenterClass> presenter = New_Presenter(UIHudStyleLink());
	std::unique_ptr<UIViewClass> view = UI_Hud_Settings_View(*presenter);
	UI_Run_Modal(*view);
	Options.Save_Settings();
}
