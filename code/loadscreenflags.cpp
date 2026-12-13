/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "loadscreenflags.h"

#include <algorithm>
#include <cmath>

using NativePaint::Colour;
using NativePaint::Hex_Colour;


namespace LoadFlags {

namespace {

// Every flag is designed on a 60 by 30 sheet and scaled to the box it is drawn in.
float const SHEET_WIDTH = 60.0f;
float const SHEET_HEIGHT = 30.0f;

// Each pixel is sampled this many times across and down.
int const SAMPLES = 4;

float const PI = 3.14159265f;

struct Vertex {
	float X;
	float Y;
};

// One filled shape: a polygon, or a disc. Later shapes cover earlier ones.
struct Shape {
	Colour Tone;
	std::vector<Vertex> Corners;
	Vertex Centre = {0, 0};
	float Radius = 0;
	float Left = 0;
	float Top = 0;
	float Right = 0;
	float Bottom = 0;

	bool Covers(float x, float y) const
	{
		if (x < Left || x > Right || y < Top || y > Bottom) {
			return(false);
		}
		if (Corners.empty()) {
			return((x - Centre.X) * (x - Centre.X) + (y - Centre.Y) * (y - Centre.Y) <= Radius * Radius);
		}
		bool inside = false;
		for (std::size_t index = 0, last = Corners.size() - 1; index < Corners.size(); last = index++) {
			Vertex const & a = Corners[index];
			Vertex const & b = Corners[last];
			if ((a.Y > y) != (b.Y > y) && x < (b.X - a.X) * (y - a.Y) / (b.Y - a.Y) + a.X) {
				inside = !inside;
			}
		}
		return(inside);
	}
};

class Sheet
{
	public:
		void Polygon(Colour const & tone, std::vector<Vertex> corners)
		{
			Shape shape;
			shape.Tone = tone;
			shape.Left = shape.Right = corners[0].X;
			shape.Top = shape.Bottom = corners[0].Y;
			for (Vertex const & corner : corners) {
				shape.Left = std::min(shape.Left, corner.X);
				shape.Right = std::max(shape.Right, corner.X);
				shape.Top = std::min(shape.Top, corner.Y);
				shape.Bottom = std::max(shape.Bottom, corner.Y);
			}
			shape.Corners = std::move(corners);
			Shapes.push_back(std::move(shape));
		}

		void Box(Colour const & tone, float left, float top, float right, float bottom)
		{
			Polygon(tone, {{left, top}, {right, top}, {right, bottom}, {left, bottom}});
		}

		void Disc(Colour const & tone, float x, float y, float radius)
		{
			Shape shape;
			shape.Tone = tone;
			shape.Centre = {x, y};
			shape.Radius = radius;
			shape.Left = x - radius;
			shape.Right = x + radius;
			shape.Top = y - radius;
			shape.Bottom = y + radius;
			Shapes.push_back(std::move(shape));
		}

		// A thick line from one point to another, with square ends.
		void Stroke(Colour const & tone, float x0, float y0, float x1, float y1, float width)
		{
			float const length = std::hypot(x1 - x0, y1 - y0);
			float const nx = -(y1 - y0) / length * width / 2;
			float const ny = (x1 - x0) / length * width / 2;
			Polygon(tone, {{x0 + nx, y0 + ny}, {x1 + nx, y1 + ny}, {x1 - nx, y1 - ny}, {x0 - nx, y0 - ny}});
		}

		// A box length by thickness, centred on a point, with its length along the angle (degrees, y points down).
		void Tilted(Colour const & tone, float x, float y, float length, float thickness, float degrees)
		{
			float const radians = degrees * PI / 180.0f;
			float const dx = std::cos(radians) * length / 2;
			float const dy = std::sin(radians) * length / 2;
			Stroke(tone, x - dx, y - dy, x + dx, y + dy, thickness);
		}

		// A five-pointed star with a point at the angle given, its points on the radius.
		void Star(Colour const & tone, float x, float y, float radius, float point_degrees)
		{
			std::vector<Vertex> corners;
			for (int index = 0; index < 10; index++) {
				float const radians = (point_degrees + index * 36.0f) * PI / 180.0f;
				float const reach = (index % 2 == 0) ? radius : radius * 0.381966f;
				corners.push_back({x + std::cos(radians) * reach, y + std::sin(radians) * reach});
			}
			Polygon(tone, std::move(corners));
		}

		// The half of a disc on one side of a line through its centre; the normal points into the half drawn.
		void Half_Disc(Colour const & tone, float x, float y, float radius, float normal_x, float normal_y)
		{
			float const start = std::atan2(normal_y, normal_x) - PI / 2;
			std::vector<Vertex> corners;
			for (int step = 0; step <= 40; step++) {
				float const radians = start + PI * step / 40.0f;
				corners.push_back({x + std::cos(radians) * radius, y + std::sin(radians) * radius});
			}
			Polygon(tone, std::move(corners));
		}

		// A lens: the shape between two arcs that meet at the ends of a line, as an open eye.
		void Lens(Colour const & tone, float x, float y, float half_width, float half_height)
		{
			std::vector<Vertex> corners;
			for (int step = 0; step <= 24; step++) {
				float const across = -1.0f + step / 12.0f;
				corners.push_back({x + across * half_width, y - half_height * std::cos(across * PI / 2)});
			}
			for (int step = 24; step >= 0; step--) {
				float const across = -1.0f + step / 12.0f;
				corners.push_back({x + across * half_width, y + half_height * std::cos(across * PI / 2)});
			}
			Polygon(tone, std::move(corners));
		}

		Colour Sample(float x, float y) const
		{
			for (std::size_t index = Shapes.size(); index-- > 0;) {
				if (Shapes[index].Covers(x, y)) {
					return(Shapes[index].Tone);
				}
			}
			return(Colour());
		}

	private:
		std::vector<Shape> Shapes;
};


void Stripes_Across(Sheet & sheet, std::vector<Colour> const & tones)
{
	float const height = SHEET_HEIGHT / tones.size();
	for (std::size_t index = 0; index < tones.size(); index++) {
		sheet.Box(tones[index], 0, index * height, SHEET_WIDTH, (index + 1) * height);
	}
}


void Stripes_Down(Sheet & sheet, std::vector<Colour> const & tones)
{
	float const width = SHEET_WIDTH / tones.size();
	for (std::size_t index = 0; index < tones.size(); index++) {
		sheet.Box(tones[index], index * width, 0, (index + 1) * width, SHEET_HEIGHT);
	}
}


// Thirteen stripes, a canton of fifty stars in nine rows of six and five.
void Make_America(Sheet & sheet)
{
	Colour const red = Hex_Colour(0xB22234);
	Colour const white = Hex_Colour(0xFFFFFF);
	Colour const blue = Hex_Colour(0x3C3B6E);
	float const stripe = SHEET_HEIGHT / 13;
	for (int index = 0; index < 13; index++) {
		sheet.Box(index % 2 == 0 ? red : white, 0, index * stripe, SHEET_WIDTH, (index + 1) * stripe);
	}
	float const canton_width = SHEET_WIDTH * 0.4f;
	float const canton_height = stripe * 7;
	sheet.Box(blue, 0, 0, canton_width, canton_height);
	for (int row = 0; row < 9; row++) {
		bool const long_row = (row % 2 == 0);
		int const count = long_row ? 6 : 5;
		for (int column = 0; column < count; column++) {
			float const x = canton_width * ((long_row ? 1 : 2) + column * 2) / 12.0f;
			sheet.Star(white, x, canton_height * (row + 1) / 10.0f, 1.15f, -90);
		}
	}
}


// A white field, the red and blue disc at its middle and a trigram of bars at each corner.
void Make_Korea(Sheet & sheet)
{
	Colour const red = Hex_Colour(0xCD2E3A);
	Colour const blue = Hex_Colour(0x0047A0);
	Colour const black = Hex_Colour(0x000000);
	sheet.Box(Hex_Colour(0xFFFFFF), 0, 0, SHEET_WIDTH, SHEET_HEIGHT);

	float const cx = SHEET_WIDTH / 2;
	float const cy = SHEET_HEIGHT / 2;
	float const radius = 7.5f;

	// The disc is cut along a line across the flag's diagonal; its red half faces the top left.
	float const norm = std::hypot(SHEET_WIDTH, SHEET_HEIGHT);
	float const nx = -SHEET_WIDTH / norm;
	float const ny = -SHEET_HEIGHT / norm;
	sheet.Disc(blue, cx, cy, radius);
	sheet.Half_Disc(red, cx, cy, radius, nx, ny);
	sheet.Disc(red, cx - ny * radius / 2, cy + nx * radius / 2, radius / 2);
	sheet.Disc(blue, cx + ny * radius / 2, cy - nx * radius / 2, radius / 2);

	// Three bars stacked toward the middle at each corner: all whole at the top left, all broken at the bottom right, and the
	// other two corners hold the whole and broken mixes.
	static bool const BROKEN[4][3] = {{false, false, false}, {true, false, true}, {false, true, false}, {true, true, true}};
	float const spots[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
	for (int corner = 0; corner < 4; corner++) {
		float const x = cx + spots[corner][0] * 20.0f;
		float const y = cy + spots[corner][1] * 9.0f;
		float const radial = std::atan2(y - cy, x - cx);
		float const degrees = radial * 180.0f / PI + 90.0f;
		for (int bar = 0; bar < 3; bar++) {
			float const offset = (bar - 1) * 2.2f;
			float const bx = x + std::cos(radial) * offset;
			float const by = y + std::sin(radial) * offset;
			if (!BROKEN[corner][bar]) {
				sheet.Tilted(black, bx, by, 7.0f, 1.4f, degrees);
			} else {
				float const slide = 2.2f;
				float const tx = std::cos(degrees * PI / 180.0f) * slide;
				float const ty = std::sin(degrees * PI / 180.0f) * slide;
				sheet.Tilted(black, bx - tx, by - ty, 2.9f, 1.4f, degrees);
				sheet.Tilted(black, bx + tx, by + ty, 2.9f, 1.4f, degrees);
			}
		}
	}
}


// The Union Flag: the blue field, the white and red diagonals and the white and red upright cross.
void Make_Britain(Sheet & sheet)
{
	Colour const blue = Hex_Colour(0x012169);
	Colour const white = Hex_Colour(0xFFFFFF);
	Colour const red = Hex_Colour(0xC8102E);
	sheet.Box(blue, 0, 0, SHEET_WIDTH, SHEET_HEIGHT);
	for (int slant = 0; slant < 2; slant++) {
		float const y0 = slant == 0 ? 0 : SHEET_HEIGHT;
		float const y1 = SHEET_HEIGHT - y0;
		sheet.Stroke(white, -4, y0 + (y1 - y0) * (-4 / SHEET_WIDTH), SHEET_WIDTH + 4, y1 + (y1 - y0) * (4 / SHEET_WIDTH), 7.0f);
	}
	for (int slant = 0; slant < 2; slant++) {
		float const y0 = slant == 0 ? 0 : SHEET_HEIGHT;
		float const y1 = SHEET_HEIGHT - y0;
		sheet.Stroke(red, -4, y0 + (y1 - y0) * (-4 / SHEET_WIDTH), SHEET_WIDTH + 4, y1 + (y1 - y0) * (4 / SHEET_WIDTH), 2.6f);
	}
	sheet.Box(white, 0, 10, SHEET_WIDTH, 20);
	sheet.Box(white, 25, 0, 35, SHEET_HEIGHT);
	sheet.Box(red, 0, 12, SHEET_WIDTH, 18);
	sheet.Box(red, 27, 0, 33, SHEET_HEIGHT);
}


// Five blue and white stripes with a red triangle at the hoist, holding a white star.
void Make_Cuba(Sheet & sheet)
{
	Colour const blue = Hex_Colour(0x002A8F);
	Colour const white = Hex_Colour(0xFFFFFF);
	Stripes_Across(sheet, {blue, white, blue, white, blue});
	float const apex = SHEET_HEIGHT * 0.866f;
	sheet.Polygon(Hex_Colour(0xCF142B), {{0, 0}, {apex, SHEET_HEIGHT / 2}, {0, SHEET_HEIGHT}});
	sheet.Star(white, apex / 3, SHEET_HEIGHT / 2, 5.2f, -90);
}


// Red, white and black bands with three green stars in the white one. The script between the stars is left out: it is too fine
// for a flag this small.
void Make_Iraq(Sheet & sheet)
{
	Stripes_Across(sheet, {Hex_Colour(0xCE1126), Hex_Colour(0xFFFFFF), Hex_Colour(0x000000)});
	Colour const green = Hex_Colour(0x007A3D);
	for (int index = 0; index < 3; index++) {
		sheet.Star(green, 14.0f + index * 16.0f, SHEET_HEIGHT / 2, 3.9f, -90);
	}
}


// Our own emblem for Yuri's country: a ring round a Y of three arms, in purple.
void Make_Yuri(Sheet & sheet)
{
	Colour const field = Hex_Colour(0x1D0B30);
	Colour const ring = Hex_Colour(0x9E47EB);
	Colour const arm = Hex_Colour(0xD9AFFD);
	float const cx = SHEET_WIDTH / 2;
	float const cy = SHEET_HEIGHT / 2;
	sheet.Box(field, 0, 0, SHEET_WIDTH, SHEET_HEIGHT);
	sheet.Disc(ring, cx, cy, 12.5f);
	sheet.Disc(field, cx, cy, 10.2f);
	sheet.Stroke(arm, cx, cy + 0.5f, cx, cy + 8.5f, 3.4f);
	sheet.Stroke(arm, cx, cy + 0.5f, cx - 6.3f, cy - 6.5f, 3.4f);
	sheet.Stroke(arm, cx, cy + 0.5f, cx + 6.3f, cy - 6.5f, 3.4f);
	sheet.Box(ring, 0, 0, 6, 2);
	sheet.Box(ring, SHEET_WIDTH - 6, SHEET_HEIGHT - 2, SHEET_WIDTH, SHEET_HEIGHT);
}


// Our own emblem for a player who watches: an open eye on a dark field.
void Make_Observer(Sheet & sheet)
{
	float const cx = SHEET_WIDTH / 2;
	float const cy = SHEET_HEIGHT / 2;
	sheet.Box(Hex_Colour(0x1B2A33), 0, 0, SHEET_WIDTH, SHEET_HEIGHT);
	sheet.Lens(Hex_Colour(0xE8ECF3), cx, cy, 23.0f, 10.5f);
	sheet.Disc(Hex_Colour(0x5AA0C8), cx, cy, 7.4f);
	sheet.Disc(Hex_Colour(0x05080B), cx, cy, 3.6f);
	sheet.Disc(Hex_Colour(0xFFFFFF), cx - 2.6f, cy - 2.6f, 1.4f);
}


Sheet Make_Sheet(Kind kind)
{
	Sheet sheet;
	switch (kind) {
		case Kind::America:
			Make_America(sheet);
			break;
		case Kind::Korea:
			Make_Korea(sheet);
			break;
		case Kind::France:
			Stripes_Down(sheet, {Hex_Colour(0x0055A4), Hex_Colour(0xFFFFFF), Hex_Colour(0xEF4135)});
			break;
		case Kind::Germany:
			Stripes_Across(sheet, {Hex_Colour(0x000000), Hex_Colour(0xDD0000), Hex_Colour(0xFFCE00)});
			break;
		case Kind::Britain:
			Make_Britain(sheet);
			break;
		case Kind::Libya:
			sheet.Box(Hex_Colour(0x239E46), 0, 0, SHEET_WIDTH, SHEET_HEIGHT);
			break;
		case Kind::Iraq:
			Make_Iraq(sheet);
			break;
		case Kind::Cuba:
			Make_Cuba(sheet);
			break;
		case Kind::Russia:
			Stripes_Across(sheet, {Hex_Colour(0xFFFFFF), Hex_Colour(0x0039A6), Hex_Colour(0xD52B1E)});
			break;
		case Kind::Yuri:
			Make_Yuri(sheet);
			break;
		default:
			Make_Observer(sheet);
			break;
	}
	return(sheet);
}

}


Kind Kind_Of_Country(int country)
{
	// The stock [Countries] order is America, Korea, France, Germany, Britain, Libya, Iraq, Cuba, Russia, Yuri.
	return(country >= 0 && country < (int)Kind::Observer ? (Kind)country : Kind::Count);
}


char const * Name(Kind kind)
{
	static char const * const NAMES[] = {"america", "korea", "france", "germany", "britain", "libya", "iraq", "cuba", "russia", "yuri", "observer"};
	return((int)kind >= 0 && (int)kind < (int)Kind::Count ? NAMES[(int)kind] : "none");
}


Image Render(Kind kind, int width, int height)
{
	Image image;
	if (kind == Kind::Count || width <= 0 || height <= 0) {
		return(image);
	}
	image.Width = width;
	image.Height = height;
	image.Rgb.resize((std::size_t)width * height * 3);

	Sheet const sheet = Make_Sheet(kind);
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			int sum[3] = {0, 0, 0};
			for (int sy = 0; sy < SAMPLES; sy++) {
				for (int sx = 0; sx < SAMPLES; sx++) {
					Colour const tone = sheet.Sample((x + (sx + 0.5f) / SAMPLES) * SHEET_WIDTH / width, (y + (sy + 0.5f) / SAMPLES) * SHEET_HEIGHT / height);
					sum[0] += tone.Red;
					sum[1] += tone.Green;
					sum[2] += tone.Blue;
				}
			}
			unsigned char * pixel = &image.Rgb[((std::size_t)y * width + x) * 3];
			for (int index = 0; index < 3; index++) {
				pixel[index] = (unsigned char)(sum[index] / (SAMPLES * SAMPLES));
			}
		}
	}
	return(image);
}

}
