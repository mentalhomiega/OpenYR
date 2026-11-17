/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// The classic sidebar (docs/INGAME_UI.md, "The classic sidebar"). The game keeps drawing the whole column on the sidebar
// surface, and the document shows that surface where the layout puts the sidebar element. The gadgets stay in the column;
// Hud_Panel_Input_Point turns a point the shown sidebar covers into theirs.

#include "always.h"

#include "ui/hud/uihud.h"

#include "_surface.h"
#include "surface.h"
#include "video.h"

#include <cmath>


namespace
{

class UIHudSidebarClass : public UIHudElementClass
{
	public:
		explicit UIHudSidebarClass(UIPresenterClass & presenter) :
			UIHudElementClass(presenter, HUD_SIDEBAR, "hudsidebar.rml", "hudsidebar")
		{
		}

		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass & layout) override
		{
			Rect const box = layout.Box(HUD_SIDEBAR);
			auto edge = [&](int at) {
				return((int)std::lround(at * frame.Scale));
			};
			int const left = edge(box.X);
			int const top = edge(box.Y);
			bool changed = Assign(Left, std::to_string(left) + "px", "left");
			changed |= Assign(Top, std::to_string(top) + "px", "top");
			changed |= Assign(Width, std::to_string(edge(box.X + box.Width) - left) + "px", "width");
			changed |= Assign(Height, std::to_string(edge(box.Y + box.Height) - top) + "px", "height");
			return(changed);
		}

		virtual bool Drawn(void) override
		{
			// The presenter widens the frame's colours one way or another as a map layer comes and goes.
			bool const replicates = Video_Frame_Replicates_Bits();
			if (replicates != Replicates) {
				Replicates = replicates;
				Picture.Resend();
			}
			return(SidebarSurface != NULL && Picture.Show(SidebarSurface->Get_Rect()));
		}

	protected:
		virtual void Loaded(void) override
		{
			UIHudElementClass::Loaded();
			Picture.Attach(Surface_Element(Picture.Id));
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
		UIHudPictureClass Picture = {"sidebar", HudPictureType::CLASSIC};
		bool Replicates = false;
};

}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Sidebar(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudSidebarClass>(presenter));
}
