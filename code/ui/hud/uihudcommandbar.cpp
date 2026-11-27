/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The command bar of the modern interface (docs/INGAME_UI.md): the buttons of the [AdvancedCommandBar] list in a frame in
// the bottom left corner. The buttons come from TabClass, which also runs a button's command.

#include "always.h"

#include "ui/hud/uihud.h"

#include "hud.h"
#include "rgb.h"
#include "tab.h"
#include "hudart.h"
#include "ui/rml/rmlsurface.h"
#include "ui/screens/colorpick/uicolorpick.h"

#include <cmath>


namespace
{

// One button as the document shows it. Left and Top are in the bar's own box and Size is its side, in CSS lengths of window
// pixels.
struct UIHudButton
{
	int Index = 0;
	std::string Name;
	std::string Icon;
	std::string Up;
	std::string Down;
	std::string Dim;
	std::string Left;
	std::string Top;
	std::string Size;
	bool Disabled = false;

	bool operator==(UIHudButton const &) const = default;
};


struct UIHudCommandBarState
{
	std::vector<UIHudButton> Buttons;
	std::string Left;
	std::string Top;
	std::string Width;
	std::string Height;
	std::string Unit;		// One pixel of the game's frame, at the element's scale: the width of the frame's lines.
	std::string Fill;
	std::string Border;
	std::string Shade;
	std::string Ring;
	bool Art = false;		// The classic panel art stands in place of the code-drawn frame.
};

class UIHudCommandBarClass : public UIHudElementClass
{
	public:
		explicit UIHudCommandBarClass(UIPresenterClass & presenter) :
			UIHudElementClass(presenter, HUD_COMMAND_BAR, "hudcommandbar.rml", "hudcommandbar")
		{
		}

		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass & layout) override
		{
			float const scale = frame.Scale;
			Rect const box = layout.Box(HUD_COMMAND_BAR);
			float const unit = layout.Applied_Settings(HUD_COMMAND_BAR).Scale / 100.0f;

			bool const art = Show_Art(box, unit);
			std::vector<UIHudButton> buttons;
			for (TabClass::CommandBarButton const & button : TabClass::Command_Bar_Buttons()) {
				UIHudButton entry;
				entry.Index = button.Index;
				entry.Name = button.Name;
				// The sheet is resized to the button's size on the screen, so each of its pixels is a window pixel.
				int const size = std::max(1, (int)std::lround(button.Box.Width * scale));
				std::string const frame_size = " 0 " + std::to_string(size) + " " + std::to_string(size);
				entry.Icon = Hud_Icon_File(button.Code, "png", ((art ? "-classic~H" : "~H") + std::to_string(size)).c_str());
				entry.Up = "0" + frame_size;
				entry.Down = std::to_string(size) + frame_size;
				entry.Dim = std::to_string(size * 2) + frame_size;
				entry.Left = UI_Hud_Pixels((float)(button.Box.X - box.X), scale);
				entry.Top = UI_Hud_Pixels((float)(button.Box.Y - box.Y), scale);
				entry.Size = std::to_string(size) + "px";
				entry.Disabled = button.Disabled;
				buttons.push_back(entry);
			}

			RGBClass border;
			RGBClass shade;
			Hud_Frame_Colors(border, shade);

			bool changed = Assign(State.Art, art, "art");
			changed |= Assign(State.Buttons, buttons, "buttons");
			changed |= Assign(State.Left, UI_Hud_Pixels((float)box.X, scale), "left");
			changed |= Assign(State.Top, UI_Hud_Pixels((float)box.Y, scale), "top");
			changed |= Assign(State.Width, UI_Hud_Pixels((float)box.Width, scale), "width");
			changed |= Assign(State.Height, UI_Hud_Pixels((float)box.Height, scale), "height");
			changed |= Assign(State.Unit, UI_Hud_Unit(unit * scale), "unit");
			changed |= Assign(State.Fill, UI_Color_CSS(Hud_Fill_Color()), "fill");
			changed |= Assign(State.Border, UI_Color_CSS(border), "border");
			changed |= Assign(State.Shade, UI_Color_CSS(shade), "shade");
			changed |= Assign(State.Ring, UI_Color_CSS(Hud_Active_Color()), "ring");
			return(changed);
		}

		// A click on a button runs its command through the same call as the gadget's click does.
		virtual bool Handle(UIIntent const & intent) override
		{
			if (intent.Name != "command") {
				return(false);
			}
			TabClass::Press_Command_Button(intent.Value);
			return(true);
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIHudButton> button = model.RegisterStruct<UIHudButton>();
			if (!button) {
				return(false);
			}
			button.RegisterMember("index", &UIHudButton::Index);
			button.RegisterMember("name", &UIHudButton::Name);
			button.RegisterMember("icon", &UIHudButton::Icon);
			button.RegisterMember("up", &UIHudButton::Up);
			button.RegisterMember("down", &UIHudButton::Down);
			button.RegisterMember("dim", &UIHudButton::Dim);
			button.RegisterMember("left", &UIHudButton::Left);
			button.RegisterMember("top", &UIHudButton::Top);
			button.RegisterMember("size", &UIHudButton::Size);
			button.RegisterMember("disabled", &UIHudButton::Disabled);

			return(model.RegisterArray<std::vector<UIHudButton>>()
				&& model.Bind("buttons", &State.Buttons)
				&& model.Bind("left", &State.Left)
				&& model.Bind("top", &State.Top)
				&& model.Bind("width", &State.Width)
				&& model.Bind("height", &State.Height)
				&& model.Bind("unit", &State.Unit)
				&& model.Bind("fill", &State.Fill)
				&& model.Bind("border", &State.Border)
				&& model.Bind("shade", &State.Shade)
				&& model.Bind("ring", &State.Ring)
				&& model.Bind("art", &State.Art));
		}

	protected:
		virtual void Loaded(void) override
		{
			UIHudElementClass::Loaded();
			ArtSet = HudArtSet();
			ArtWidth = 0;
			ArtHeight = 0;
		}

	private:
		// Gives the document's art element the classic plate at the bar's size, and says whether the plate stands.
		// The plate is made at the bar's natural size and the document stretches it over the box, so a HUD size shows its pixels
		// as the cameos', not a thinner bevel.
		bool Show_Art(Rect const & box, float unit)
		{
			UIRmlSurfaceElementClass * element = Surface_Element("art");
			if (!Hud_Classic_Panel_Art() || element == nullptr) {
				return(false);
			}
			if (ArtSet.Pieces.empty() || ArtSet.Archive != Hud_Art_Archive()) {
				ArtSet = Hud_Art_Load();
				ArtWidth = 0;
			}
			int const natural_width = (int)std::lround(box.Width / unit);
			int const natural_height = (int)std::lround(box.Height / unit);
			if (ArtWidth != natural_width || ArtHeight != natural_height) {
				HudArtImage const plate = Hud_Art_Command_Bar(ArtSet, natural_width, natural_height);
				if (plate.Empty()) {
					return(false);
				}
				element->Set_Stretched(true);
				element->Set_Image(plate.Width, plate.Height, plate.Rgba);
				ArtWidth = natural_width;
				ArtHeight = natural_height;
			}
			return(true);
		}

		UIHudCommandBarState State;
		HudArtSet ArtSet;
		int ArtWidth = 0;
		int ArtHeight = 0;
};

}


bool UI_Hud_Command_Bar_Wanted(void)
{
	return(TabClass::Command_Bar_Uses_Icons());
}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Command_Bar(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudCommandBarClass>(presenter));
}
