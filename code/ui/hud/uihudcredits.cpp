/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The classic credits readout (docs/INGAME_UI.md, "The classic credits"). The game draws the readout on a surface of its own
// when the count changes, and the document shows that surface where the layout puts the credits element, over the sidebar's
// document, which leaves out the rows the readout takes.

#include "always.h"

#include "ui/hud/uihud.h"

#include "_surface.h"
#include "surface.h"
#include "video.h"

#include <cmath>


namespace
{

class UIHudCreditsClass : public UIHudElementClass
{
	public:
		explicit UIHudCreditsClass(UIPresenterClass & presenter) :
			UIHudElementClass(presenter, HUD_CREDITS, "hudcredits.rml", "hudcredits")
		{
		}

		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass & layout) override
		{
			Rect const box = layout.Box(HUD_CREDITS);
			if (Placed && box == PlacedBox && frame.Scale == PlacedScale) {
				return(false);
			}
			Placed = true;
			PlacedBox = box;
			PlacedScale = frame.Scale;
			// A window pixel edge of the shown readout.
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
			if (CreditsSurface == NULL) {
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
			bool const changed = Picture.Show(CreditsSurface->Get_Rect());
			Watch.Record();
			return(changed);
		}

	protected:
		virtual void Loaded(void) override
		{
			UIHudElementClass::Loaded();
			Picture.Attach(Surface_Element("credits"));
			Placed = false;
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
		bool Placed = false;
		Rect PlacedBox;
		float PlacedScale = 1.0f;
		std::string Left;
		std::string Top;
		std::string Width;
		std::string Height;
		UIHudPictureClass Picture {nullptr, HudPictureType::CLASSIC, &CreditsSurface};
		UIHudSurfaceWatchClass Watch {&CreditsSurface};
		bool Replicates = false;
};

}


bool UI_Hud_Credits_Wanted(void)
{
	return(!Modern_Interface() && UI_Hud_Panel_Wanted());
}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Credits(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudCreditsClass>(presenter));
}
