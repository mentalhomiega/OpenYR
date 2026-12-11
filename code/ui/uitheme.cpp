/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/uitheme.h"

#include "ccfile.h"
#include "dbgprint.h"
#include "globals.h"
#include "goptions.h"
#include "pcx.h"
#include "surface.h"

#include <algorithm>
#include <filesystem>
#include <memory>
#include <random>

namespace {

std::string Directory;

// The tint Random drew for this run, or -1 before the first draw.
int Random_Tint = -1;

}	// namespace


void UI_Theme_Set_Directory(std::string const & directory)
{
	Directory = directory;
}


std::string UI_Theme_Base_Directory(void)
{
	return(Directory);
}


std::string UI_Theme_Directory(void)
{
	char const separator = (char)std::filesystem::path::preferred_separator;
	return(Directory + "themes" + separator + (Options.IsClassicMenus ? "classic" : "modern") + separator);
}


UIMenuTintType UI_Theme_Tint(void)
{
	switch (Options.MenuTheme) {
		case MENU_THEME_ALLIED:
			return(UI_TINT_ALLIED);

		case MENU_THEME_SOVIET:
			return(UI_TINT_SOVIET);

		case MENU_THEME_YURI:
			return(UI_TINT_YURI);

		default:
			break;
	}

	if (Random_Tint < 0) {
		std::random_device device;
		Random_Tint = (int)(device() % (unsigned int)UI_TINT_COUNT);
	}
	return((UIMenuTintType)Random_Tint);
}


// A title picture of which this share of the pixels, in percent, is one colour has no art. A mod's warning screen is such a
// picture, a line of text on black (94%); the stock title picture, whose column is one flat colour, is at 69%.
static const int BLANK_PICTURE_PERCENT = 85;


bool UI_Theme_Title_Art_Missing(void)
{
	static int missing = -1;
	if (missing >= 0) {
		return(missing != 0);
	}

	missing = 0;
	CCFileClass file("Title.PCX");
	std::unique_ptr<Surface> picture(Read_PCX_File(file));
	if (picture != nullptr && picture->Bytes_Per_Pixel() == 1) {
		SurfaceLock const lock(*picture);
		unsigned char const * pixels = lock.As<unsigned char>();
		if (lock.Is_Valid()) {
			int counts[256] = {};
			int const width = picture->Get_Width();
			int const height = picture->Get_Height();
			for (int y = 0; y < height; y++) {
				for (int x = 0; x < width; x++) {
					counts[pixels[y * picture->Stride() + x]]++;
				}
			}
			int const most = *std::max_element(counts, counts + 256);
			missing = ((long long)most * 100 >= (long long)width * height * BLANK_PICTURE_PERCENT) ? 1 : 0;
			DebugString("Title picture Title.PCX: %d%% of it is one colour, so it has %s\n", (int)((long long)most * 100 / (width * height)),
				missing != 0 ? "no art" : "art");
		}
	}
	return(missing != 0);
}


// The modern style is laid out for a 1280x720 screen, so its panels fill a 1080 or 2160-line one
// by the same share; the classic style is laid out for Yuri's Revenge's 800x600.
float UI_Theme_Reference_Width(void)
{
	return(Options.IsClassicMenus ? 800.0f : 1280.0f);
}


float UI_Theme_Reference_Height(void)
{
	return(Options.IsClassicMenus ? 600.0f : 720.0f);
}
