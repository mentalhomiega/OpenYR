/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "mapplate.h"

#include "dsurface.h"
#include "hud.h"
#include "surface.h"
#include "video.h"
#include "viewzoom.h"

#include <algorithm>


bool Fill_Map_Plate(Surface & surface, Rect const & box, RGBClass const & color, int opacity, MapPlateType type)
{
	Rect const area = Intersect(box, surface.Get_Rect());
	opacity = std::clamp(opacity, 0, 100);
	if (!area.Is_Valid() || surface.Bytes_Per_Pixel() != 2) {
		return(false);
	}

	int const index = static_cast<int>(type);
	unsigned short const tint = VIDEO_LAYER_TINT_KEYS[index];
	Video_Set_Layer_Tint(index, color.Get_Red(), color.Get_Green(), color.Get_Blue(), opacity);

	SurfaceLock lock(surface);
	if (!lock.Is_Valid()) {
		return(false);
	}
	unsigned short * const pixels = lock.As<unsigned short>();
	int const stride = surface.Stride() / 2;
	auto const mix = [opacity](int beneath, int over) {return((beneath * (100 - opacity) + over * opacity + 50) / 100);};
	bool is_held = true;
	for (int y = area.Y; y < area.Y + area.Height; y++) {
		unsigned short * const row = pixels + y * stride;
		for (int x = area.X; x < area.X + area.Width; x++) {
			if (row[x] == VIDEO_LAYER_KEY) {
				row[x] = tint;
				is_held = false;
				continue;
			}
			RGBClass const under = DSurface::Deconstruct_Hicolor_Pixel(row[x]);
			row[x] = static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(RGBClass(mix(under.Get_Red(), color.Get_Red()),
				mix(under.Get_Green(), color.Get_Green()), mix(under.Get_Blue(), color.Get_Blue()))));
		}
	}
	return(is_held);
}


Rect Uncovered_Map_Area(void)
{
	Rect area = ScreenTacticalRect;
	if (Hud_Draws_Build_Panel()) {
		Rect const panel = Hud_Layout().Panel;
		if (panel.X > area.X && panel.X < area.X + area.Width) {
			area.Width = panel.X - area.X;
		} else if (panel.X <= area.X && panel.X + panel.Width > area.X && panel.X + panel.Width < area.X + area.Width) {
			area.Width -= panel.X + panel.Width - area.X;
			area.X = panel.X + panel.Width;
		}
	}
	return(area);
}
