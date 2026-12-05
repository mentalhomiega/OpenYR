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
#include "sidebar.h"
#include "surface.h"
#include "video.h"

#include <cmath>
#include <cstdio>


namespace
{

// The surface is shown in bands, one above the other, so that a change such as a cameo's countdown sends only its band.
constexpr int BANDS = 8;


struct UIHudBandBox
{
	std::string Top;
	std::string Height;

	bool operator==(UIHudBandBox const &) const = default;
};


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
			int const rows = Surface_Rows();
			int const first = First_Row();
			// A window pixel edge of the shown sidebar, for a column or a row of the surface.
			auto across = [&](int column) {
				return((int)std::lround((box.X + (double)column * box.Width / (double)SidebarClass::SIDE_WIDTH) * frame.Scale));
			};
			auto down = [&](int row) {
				return((int)std::lround((box.Y + (double)row * box.Height / std::max(1, rows)) * frame.Scale));
			};

			std::vector<UIHudBandBox> bands;
			for (int band = 0; band < BANDS; band++) {
				Rect const part = Band_Rect(band, first, rows);
				int const top = down(part.Y);
				bands.push_back({std::to_string(top) + "px", std::to_string(down(part.Y + part.Height) - top) + "px"});
			}
			int const left = across(0);
			bool changed = Assign(Left, std::to_string(left) + "px", "left");
			changed |= Assign(Width, std::to_string(across(SidebarClass::SIDE_WIDTH) - left) + "px", "width");
			changed |= Assign(Bands, bands, "bands");
			return(changed);
		}

		virtual bool Drawn(void) override
		{
			if (SidebarSurface == NULL) {
				return(false);
			}
			// The presenter widens the frame's colours one way or another as a map layer comes and goes.
			bool const replicates = Video_Frame_Replicates_Bits();
			bool const resend = replicates != Replicates;
			Replicates = replicates;
			// The bands cover other rows once the credits' document takes the top ones.
			int const first = First_Row();
			if (resend || first != ShownFirst) {
				ShownFirst = first;
				Watch.Forget();
			}
			if (Watch.Unchanged()) {
				return(false);
			}
			bool changed = false;
			for (int band = 0; band < BANDS; band++) {
				if (resend) {
					Pictures[band].Resend();
				}
				changed |= Pictures[band].Show(Band_Rect(band, first, Surface_Rows()));
			}
			Watch.Record();
			return(changed);
		}

	protected:
		virtual void Loaded(void) override
		{
			UIHudElementClass::Loaded();
			for (int band = 0; band < BANDS; band++) {
				char id[16];
				std::snprintf(id, sizeof(id), "band%d", band);
				Pictures[band].Attach(Surface_Element(id));
			}
			Watch.Forget();
		}

		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIHudBandBox> band = model.RegisterStruct<UIHudBandBox>();
			if (!band) {
				return(false);
			}
			band.RegisterMember("top", &UIHudBandBox::Top);
			band.RegisterMember("height", &UIHudBandBox::Height);
			return(model.RegisterArray<std::vector<UIHudBandBox>>()
				&& model.Bind("left", &Left)
				&& model.Bind("width", &Width)
				&& model.Bind("bands", &Bands));
		}

	private:
		static int Surface_Rows(void)
		{
			return(SidebarSurface != NULL ? SidebarSurface->Get_Height() : 0);
		}

		// The first row of the sidebar surface the bands show: the credits' document shows the rows above it.
		static int First_Row(void)
		{
			return(UIHud.Replaces("credits") ? SidebarClass::CREDITS_HEIGHT : 0);
		}

		// The rows of the sidebar surface that a band shows, of those from first on.
		static Rect Band_Rect(int band, int first, int rows)
		{
			int const top = first + (rows - first) * band / BANDS;
			int const bottom = first + (rows - first) * (band + 1) / BANDS;
			return(Rect(0, top, SidebarClass::SIDE_WIDTH, bottom - top));
		}

		std::string Left;
		std::string Width;
		std::vector<UIHudBandBox> Bands;
		std::vector<UIHudPictureClass> Pictures = std::vector<UIHudPictureClass>(BANDS, UIHudPictureClass(nullptr, HudPictureType::CLASSIC));
		UIHudSurfaceWatchClass Watch;
		bool Replicates = false;
		int ShownFirst = 0;
};

}


std::unique_ptr<UIHudElementClass> UI_Hud_Make_Sidebar(UIPresenterClass & presenter)
{
	return(std::make_unique<UIHudSidebarClass>(presenter));
}
