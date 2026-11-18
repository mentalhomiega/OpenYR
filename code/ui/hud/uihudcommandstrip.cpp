/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The classic command strip (docs/INGAME_UI.md, "The classic command strip"). The game draws the strip on a surface of its own
// when its content changes, and the document shows that surface where the layout puts the command bar element. The buttons
// stay gadgets at their natural places; Hud_Panel_Input_Point turns a point the shown strip covers into theirs.

#include "always.h"

#include "ui/hud/uihud.h"

#include "_surface.h"
#include "surface.h"
#include "tab.h"
#include "video.h"

#include <cmath>


namespace
{

class UIHudCommandStripClass : public UIHudElementClass
{
	public:
		explicit UIHudCommandStripClass(UIPresenterClass & presenter) :
			UIHudElementClass(presenter, HUD_COMMAND_BAR, "hudcommandstrip.rml", "hudcommandstrip")
		{
		}

		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass & layout) override
		{
			Rect const box = layout.Box(HUD_COMMAND_BAR);
			// A window pixel edge of the shown strip.
			auto edge = [&](int start, int length) {
				return((int)std::lround((double)(start + length) * frame.Scale) - (int)std::lround((double)start * frame.Scale));
			};
			bool changed = Assign(Left, UI_Hud_Pixels((float)box.X, frame.Scale), "left");
			changed |= Assign(Top, UI_Hud_Pixels((float)box.Y, frame.Scale), "top");
			changed |= Assign(Width, std::to_string(edge(box.X, box.Width)) + "px", "width");
			changed |= Assign(Height, std::to_string(edge(box.Y, box.Height)) + "px", "height");
			return(changed);
		}

		virtual bool Drawn(void) override
		{
			if (CommandStripSurface == NULL) {
				return(false);
			}
			// The presenter widens the frame's colours one way or another as a map layer comes and goes.
			bool const replicates = Video_Frame_Replicates_Bits();
			bool const resend = replicates != Replicates;
			Replicates = replicates;
			if (resend) {
				Watch.Forget();
				Picture.Resend();
			}
			if (Watch.Unchanged()) {
				return(false);
			}
			bool const changed = Picture.Show(CommandStripSurface->Get_Rect());
			Watch.Record();
			return(changed);
		}

	protected:
		virtual void Loaded(void) override
		{
			UIHudElementClass::Loaded();
			Picture.Attach(Surface_Element("strip"));
			Watch.Forget();
		}

		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			return(model.Bind("left", &Left)
				&& model.Bind("top", &Top)
				&& model.Bind("width", &Width)
				&& model.Bind("height", &Height));
		}

	private:
		std::string Left;
		std::string Top;
		std::string Width;
		std::string Height;
		UIHudPictureClass Picture {nullptr, HudPictureType::CLASSIC, &CommandStripSurface};
		UIHudSurfaceWatchClass Watch {&CommandStripSurface};
		bool Replicates = false;
};

}


bool UI_Hud_Command_Strip_Wanted(void)
{
	return(!Modern_Interface());
}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Command_Strip(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudCommandStripClass>(presenter));
}
