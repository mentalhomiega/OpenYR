/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ringglow.h"

#include "abuffer.h"
#include "dsurface.h"
#include "gpudraw.h"
#include "rendercheck.h"
#include "surface.h"
#include "zbuffer.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

struct RingGlow {
	int X;
	int Y;
	int Radius;
	int Depth;
	int Red;
	int Green;
	int Blue;
	Rect Clip;
};

std::vector<RingGlow> Glows;

// gamemd's triangle batch holds 0x400 triangles and each glow takes two (0x4A3840).
unsigned const MAX_GLOWS = 512;

int const TEXTURE_SIZE = 256;
unsigned char Texture[TEXTURE_SIZE * TEXTURE_SIZE];
bool TextureBuilt = false;

// The grey glow texture that gamemd fills in at 0x4C16A0: 400 minus three times the distance from the
// center, limited to 0 through 255.
void Build_Texture(void)
{
	if (TextureBuilt) {
		return;
	}
	for (int y = 0; y < TEXTURE_SIZE; y++) {
		for (int x = 0; x < TEXTURE_SIZE; x++) {
			int dx = x - TEXTURE_SIZE / 2;
			int dy = y - TEXTURE_SIZE / 2;
			int value = 400 - (int)(3.0 * std::sqrt((double)(dx * dx + dy * dy)));
			Texture[y * TEXTURE_SIZE + x] = (unsigned char)std::clamp(value, 0, 255);
		}
	}
	TextureBuilt = true;
}

// The brightness curve of one color gun: it rises to 255 at the peak frame and falls to 0 at the end.
int Tent(int elapsed, int peak, int duration)
{
	int value = elapsed < peak ? (elapsed * 256) / peak : ((duration - elapsed) * 256) / (duration - peak);
	return(std::clamp(value, 0, 255));
}

// A color gun of a 16-bit pixel, widened to 8 bits with its top bits repeated, as a display does.
int Widen(int value, int bits)
{
	return((value << (8 - bits)) | (value >> (2 * bits - 8)));
}

}


void Ring_Glow_Add(Point2D const & center, int elapsed, int duration, int depth, Rect const & cliprect)
{
	if (RenderCheck_Capturing) {
		RenderCheck_Capture_Ring_Glow(center, elapsed, duration, depth, cliprect);
		return;
	}

	// The glow is drawn after the objects, from this list and not from the animation's own draw.
	GpuDraw_Note_Unkept();
	if (duration <= 0 || Glows.size() >= MAX_GLOWS) {
		return;
	}

	RingGlow glow;
	glow.X = center.X;
	glow.Y = center.Y;
	glow.Radius = elapsed + 8;
	glow.Depth = depth;
	glow.Red = std::clamp(((duration - elapsed) * 256) / duration, 0, 255);
	glow.Green = Tent(elapsed, duration / 3, duration) * 2 / 3;
	glow.Blue = Tent(elapsed, duration * 2 / 3, duration);
	glow.Clip = cliprect;
	Glows.push_back(glow);
}


unsigned short Ring_Glow_Light(unsigned short pixel, int value, int colour)
{
	int const red_bits = 8 - DSurface::RedLeft;
	int const green_bits = 8 - DSurface::GreenLeft;
	int const blue_bits = 8 - DSurface::BlueLeft;
	int const dest_red = Widen((pixel >> DSurface::RedRight) & ((1 << red_bits) - 1), red_bits);
	int const dest_green = Widen((pixel >> DSurface::GreenRight) & ((1 << green_bits) - 1), green_bits);
	int const dest_blue = Widen((pixel >> DSurface::BlueRight) & ((1 << blue_bits) - 1), blue_bits);

	// The grey texel is a 16-bit one, modulated by the glow's color.
	int const red = std::min(255, dest_red + (Widen(value >> DSurface::RedLeft, red_bits) * (colour >> 16) + 127) / 255);
	int const green = std::min(255, dest_green + (Widen(value >> DSurface::GreenLeft, green_bits) * ((colour >> 8) & 255) + 127) / 255);
	int const blue = std::min(255, dest_blue + (Widen(value >> DSurface::BlueLeft, blue_bits) * (colour & 255) + 127) / 255);
	return((unsigned short)DSurface::Build_Hicolor_Pixel(red, green, blue));
}


void Ring_Glow_Flush(Surface & surface)
{
	if (Glows.empty()) {
		return;
	}
	if (DepthBuffer == NULL || AlphaBuffer == NULL || surface.Bytes_Per_Pixel() != 2) {
		Glows.clear();
		return;
	}

	Build_Texture();

	Rect const surfacerect = surface.Get_Rect();
	std::vector<int> columns;
	static std::vector<unsigned char> values;

	for (RingGlow const & glow : Glows) {
		int const width = 4 * glow.Radius;
		int const height = 2 * glow.Radius;
		int const left = glow.X - 2 * glow.Radius;
		int const top = glow.Y - glow.Radius;

		// The ring covers the depth buffer's rows only, as gamemd's depth copy does.
		Rect area = Intersect(Intersect(Rect(left, top, width, height), glow.Clip), Intersect(surfacerect, DepthBuffer->Bounds));
		if (!area.Is_Valid()) {
			continue;
		}

		// gamemd sets a linear filter for magnification only (0x4A378F), so a rectangle that shrinks the
		// texture in either direction takes the nearest texel.
		bool const bilinear = width >= TEXTURE_SIZE && height >= TEXTURE_SIZE;
		columns.assign(area.Width, 0);
		for (int index = 0; index < area.Width; index++) {
			columns[index] = std::clamp((area.X + index - left) * TEXTURE_SIZE / width, 0, TEXTURE_SIZE - 1);
		}

		SurfaceLock dest_lock(surface, Point2D(area.X, area.Y));
		unsigned char * dest = dest_lock.As<unsigned char>();
		if (dest == NULL) {
			continue;
		}
		values.resize((std::size_t)area.Width * area.Height);
		for (int row = 0; row < area.Height; row++) {
			int const y = area.Y + row;
			unsigned short const z = (unsigned short)(glow.Depth + glow.Y - y);
			unsigned short * abuffer = AlphaBuffer->Get_Buffer_Offset(Point2D(area.X - AlphaBuffer->Bounds.X, y - AlphaBuffer->Bounds.Y));
			int const texel_y = std::clamp((y - top) * TEXTURE_SIZE / height, 0, TEXTURE_SIZE - 1);
			unsigned char const * texture_row = Texture + texel_y * TEXTURE_SIZE;
			unsigned char * const shown = &values[(std::size_t)row * area.Width];

			for (int index = 0; index < area.Width; index++) {
				int value;
				if (bilinear) {
					int const fx = (area.X + index - left) * TEXTURE_SIZE * 16 / width - 8;
					int const fy = (y - top) * TEXTURE_SIZE * 16 / height - 8;
					int const x0 = std::clamp(fx >> 4, 0, TEXTURE_SIZE - 1);
					int const y0 = std::clamp(fy >> 4, 0, TEXTURE_SIZE - 1);
					int const x1 = std::min(x0 + 1, TEXTURE_SIZE - 1);
					int const y1 = std::min(y0 + 1, TEXTURE_SIZE - 1);
					int const wx = std::clamp(fx - (x0 << 4), 0, 16);
					int const wy = std::clamp(fy - (y0 << 4), 0, 16);
					int const top_mix = Texture[y0 * TEXTURE_SIZE + x0] * (16 - wx) + Texture[y0 * TEXTURE_SIZE + x1] * wx;
					int const bottom_mix = Texture[y1 * TEXTURE_SIZE + x0] * (16 - wx) + Texture[y1 * TEXTURE_SIZE + x1] * wx;
					value = (top_mix * (16 - wy) + bottom_mix * wy) / 256;
				} else {
					value = texture_row[columns[index]];
				}
				// Where the alpha buffer holds almost nothing, gamemd's depth copy stores 0, which only a depth of 0 passes.
				shown[index] = *abuffer < 8 && z != 0 ? 0 : (unsigned char)value;
				abuffer = AlphaBuffer->Wrap_Overflow(abuffer + 1);
			}
		}

		// The ground plane's depth falls by one for each row down the screen.
		int const colour = (glow.Red << 16) | (glow.Green << 8) | glow.Blue;
		unsigned short const depth = (unsigned short)(glow.Depth + glow.Y - area.Y);
		if (GpuDraw_Ring_Glow(surface, area, values.data(), colour, depth)) {
			continue;
		}

		for (int row = 0; row < area.Height; row++) {
			unsigned short const z = (unsigned short)(depth - row);
			unsigned short * zbuffer = DepthBuffer->Get_Buffer_Offset(Point2D(area.X, area.Y + row - DepthBuffer->Bounds.Y));
			unsigned short * const pixel = (unsigned short *)(dest + row * surface.Stride());
			unsigned char const * const shown = &values[(std::size_t)row * area.Width];
			for (int index = 0; index < area.Width; index++) {
				if (shown[index] != 0 && z <= *zbuffer) {
					pixel[index] = Ring_Glow_Light(pixel[index], shown[index], colour);
				}
				zbuffer = DepthBuffer->Wrap_Overflow(zbuffer + 1);
			}
		}
	}

	Glows.clear();
}
