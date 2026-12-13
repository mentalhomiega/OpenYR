/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks the loading screen's own flags: every flag fills its box, the colours sit where the designs put them, and the sizes
// the screen asks for come out at that size. Run with a file name to write all the flags as one PPM picture. Needs no GPU or game data.

#include "loadscreenflags.h"

#include <cstdio>
#include <cstdlib>
#include <algorithm>

namespace
{

int checks = 0;
int failures = 0;

void Expect_True(char const * name, bool passed)
{
	checks++;
	if (!passed) {
		failures++;
		std::printf("FAIL %s\n", name);
	}
}

// True when the pixel at a share of the flag's width and height is the colour, within a few steps.
bool Pixel_Is(LoadFlags::Image const & image, double across, double down, unsigned rgb)
{
	int const x = (int)(across * image.Width);
	int const y = (int)(down * image.Height);
	unsigned char const * pixel = &image.Rgb[((std::size_t)y * image.Width + x) * 3];
	int const wanted[3] = {(int)((rgb >> 16) & 255), (int)((rgb >> 8) & 255), (int)(rgb & 255)};
	for (int index = 0; index < 3; index++) {
		if (std::abs((int)pixel[index] - wanted[index]) > 6) {
			return(false);
		}
	}
	return(true);
}

LoadFlags::Image Flag(LoadFlags::Kind kind)
{
	return(LoadFlags::Render(kind, 240, 120));
}

}


int main(int argc, char ** argv)
{
	using LoadFlags::Kind;

	Expect_True("country order", LoadFlags::Kind_Of_Country(0) == Kind::America && LoadFlags::Kind_Of_Country(1) == Kind::Korea && LoadFlags::Kind_Of_Country(9) == Kind::Yuri);
	Expect_True("a country with no flag of ours", LoadFlags::Kind_Of_Country(10) == Kind::Count && LoadFlags::Kind_Of_Country(-1) == Kind::Count);

	LoadFlags::Image const small = LoadFlags::Render(Kind::France, 47, 23);
	Expect_True("size asked for", small.Width == 47 && small.Height == 23 && small.Rgb.size() == 47 * 23 * 3);
	Expect_True("no size", LoadFlags::Render(Kind::France, 0, 23).Rgb.empty() && LoadFlags::Render(Kind::Count, 47, 23).Rgb.empty());

	LoadFlags::Image const america = Flag(Kind::America);
	Expect_True("america top stripe red", Pixel_Is(america, 0.8, 0.02, 0xB22234));
	Expect_True("america second stripe white", Pixel_Is(america, 0.8, 0.115, 0xFFFFFF));
	Expect_True("america canton blue", Pixel_Is(america, 0.01, 0.02, 0x3C3B6E));
	Expect_True("america last stripe red", Pixel_Is(america, 0.5, 0.99, 0xB22234));

	LoadFlags::Image const france = Flag(Kind::France);
	Expect_True("france blue white red", Pixel_Is(france, 0.1, 0.5, 0x0055A4) && Pixel_Is(france, 0.5, 0.5, 0xFFFFFF) && Pixel_Is(france, 0.9, 0.5, 0xEF4135));

	LoadFlags::Image const germany = Flag(Kind::Germany);
	Expect_True("germany black red gold", Pixel_Is(germany, 0.5, 0.1, 0x000000) && Pixel_Is(germany, 0.5, 0.5, 0xDD0000) && Pixel_Is(germany, 0.5, 0.9, 0xFFCE00));

	LoadFlags::Image const russia = Flag(Kind::Russia);
	Expect_True("russia white blue red", Pixel_Is(russia, 0.5, 0.1, 0xFFFFFF) && Pixel_Is(russia, 0.5, 0.5, 0x0039A6) && Pixel_Is(russia, 0.5, 0.9, 0xD52B1E));

	LoadFlags::Image const britain = Flag(Kind::Britain);
	Expect_True("britain red cross on white", Pixel_Is(britain, 0.5, 0.5, 0xC8102E) && Pixel_Is(britain, 0.3, 0.35, 0xFFFFFF));
	Expect_True("britain blue field", Pixel_Is(britain, 0.4, 0.2, 0x012169));

	LoadFlags::Image const cuba = Flag(Kind::Cuba);
	Expect_True("cuba stripes and triangle", Pixel_Is(cuba, 0.9, 0.05, 0x002A8F) && Pixel_Is(cuba, 0.9, 0.3, 0xFFFFFF) && Pixel_Is(cuba, 0.03, 0.5, 0xCF142B));

	LoadFlags::Image const libya = Flag(Kind::Libya);
	Expect_True("libya plain green", Pixel_Is(libya, 0.1, 0.1, 0x239E46) && Pixel_Is(libya, 0.9, 0.9, 0x239E46) && Pixel_Is(libya, 0.5, 0.5, 0x239E46));

	LoadFlags::Image const iraq = Flag(Kind::Iraq);
	Expect_True("iraq bands and star", Pixel_Is(iraq, 0.05, 0.1, 0xCE1126) && Pixel_Is(iraq, 0.05, 0.9, 0x000000) && Pixel_Is(iraq, 0.5, 0.5, 0x007A3D));

	LoadFlags::Image const korea = Flag(Kind::Korea);
	Expect_True("korea white field and black bar", Pixel_Is(korea, 0.02, 0.5, 0xFFFFFF) && Pixel_Is(korea, 0.5, 0.2, 0xFFFFFF));

	LoadFlags::Image const yuri = Flag(Kind::Yuri);
	Expect_True("yuri field", Pixel_Is(yuri, 0.2, 0.9, 0x1D0B30));
	LoadFlags::Image const observer = Flag(Kind::Observer);
	Expect_True("observer field and eye", Pixel_Is(observer, 0.03, 0.05, 0x1B2A33) && Pixel_Is(observer, 0.5, 0.5, 0x05080B));

	// Every flag is something other than one flat colour, but Libya's.
	for (int index = 0; index < (int)Kind::Count; index++) {
		LoadFlags::Image const image = Flag((Kind)index);
		bool varied = false;
		for (std::size_t at = 3; at < image.Rgb.size() && !varied; at += 3) {
			varied = image.Rgb[at] != image.Rgb[0] || image.Rgb[at + 1] != image.Rgb[1] || image.Rgb[at + 2] != image.Rgb[2];
		}
		Expect_True(LoadFlags::Name((Kind)index), varied == ((Kind)index != Kind::Libya));
	}

	if (argc > 1) {
		int const flag_w = 188;
		int const flag_h = 92;
		int const columns = 4;
		int const rows = ((int)Kind::Count + columns - 1) / columns;
		int const gap = 12;
		int const width = columns * (flag_w + gap) + gap;
		int const height = rows * (flag_h + gap) + gap;
		std::vector<unsigned char> sheet((std::size_t)width * height * 3, 24);
		for (int index = 0; index < (int)Kind::Count; index++) {
			LoadFlags::Image const image = LoadFlags::Render((Kind)index, flag_w, flag_h);
			int const left = gap + (index % columns) * (flag_w + gap);
			int const top = gap + (index / columns) * (flag_h + gap);
			for (int y = 0; y < flag_h; y++) {
				for (int x = 0; x < flag_w; x++) {
					std::copy_n(&image.Rgb[((std::size_t)y * flag_w + x) * 3], 3, &sheet[((std::size_t)(top + y) * width + left + x) * 3]);
				}
			}
		}
		if (FILE * file = std::fopen(argv[1], "wb")) {
			std::fprintf(file, "P6\n%d %d\n255\n", width, height);
			std::fwrite(sheet.data(), 1, sheet.size(), file);
			std::fclose(file);
		}
	}

	std::printf("%d checks, %d failed\n", checks, failures);
	return(failures == 0 ? 0 : 1);
}
