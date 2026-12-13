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

#include "_deploymentconfig.h"
#include "ccfile.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "globals.h"
#include "goptions.h"
#include "pcx.h"
#include "strutil.h"
#include "surface.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <filesystem>
#include <memory>
#include <random>

namespace {

std::string Directory;

// The tint Random drew for this run, or -1 before the first draw.
int Random_Tint = -1;

// The tint UI_Theme_Force_Tint put in force, or -1.
int Forced_Tint = -1;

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


namespace {

// The tints a mod can name without describing them: a name and the accent colour, which a mod's own [MenuTint.<name>]
// section may change. Epsilon is amber and Foehn teal, apart from the purple, blue and red of the game's own.
struct KnownTint
{
	char const * Id;
	unsigned Accent;
};

KnownTint const KNOWN_TINTS[] = {
	{"Epsilon", 0xe0a21a},
	{"Foehn", 0x27c4b0}
};

// The recipe tools/uitheme/make_tokens.py writes: the saturation, lightness and alpha of each token for a hue, and how much
// darker a red hue's bright tokens are.
struct TokenRecipe
{
	char const * Name;
	float Saturation;
	float Lightness;
	float Alpha;
	float RedLightness;
};

TokenRecipe const RECIPE[] = {
#include "ui/uitinttable.inc"
};

float Hue_To_Channel(float p, float q, float t)
{
	t -= std::floor(t);
	if (t < 1.0f / 6.0f) {
		return(p + (q - p) * 6.0f * t);
	}
	if (t < 0.5f) {
		return(q);
	}
	if (t < 2.0f / 3.0f) {
		return(p + (q - p) * (2.0f / 3.0f - t) * 6.0f);
	}
	return(p);
}

// The hue of a colour, in degrees.
float Hue_Of(unsigned colour)
{
	float const red = (float)((colour >> 16) & 0xff) / 255.0f;
	float const green = (float)((colour >> 8) & 0xff) / 255.0f;
	float const blue = (float)(colour & 0xff) / 255.0f;
	float const high = std::max({red, green, blue});
	float const low = std::min({red, green, blue});
	if (high == low) {
		return(0.0f);
	}
	float const spread = high - low;
	float hue = (high == red) ? (green - blue) / spread : (high == green) ? 2.0f + (blue - red) / spread : 4.0f + (red - green) / spread;
	hue *= 60.0f;
	return((hue < 0.0f) ? hue + 360.0f : hue);
}

// One CSS colour of the recipe at a hue, #rrggbb or #rrggbbaa when it is translucent.
std::string Recipe_Colour(float hue, float saturation, float lightness, float alpha)
{
	float const q = (lightness < 0.5f) ? lightness * (1.0f + saturation) : lightness + saturation - lightness * saturation;
	float const p = 2.0f * lightness - q;
	float const h = hue / 360.0f;
	int const red = (int)std::lround(Hue_To_Channel(p, q, h + 1.0f / 3.0f) * 255.0f);
	int const green = (int)std::lround(Hue_To_Channel(p, q, h) * 255.0f);
	int const blue = (int)std::lround(Hue_To_Channel(p, q, h - 1.0f / 3.0f) * 255.0f);
	char text[16];
	if (alpha < 1.0f) {
		std::snprintf(text, sizeof(text), "#%02x%02x%02x%02x", red, green, blue, (int)std::lround(alpha * 255.0f));
	} else {
		std::snprintf(text, sizeof(text), "#%02x%02x%02x", red, green, blue);
	}
	return(text);
}

// Every tint there is, built again when the mods' tints change.
std::vector<UIMenuTint> Tints;
std::size_t Tints_Signature = (std::size_t)-1;

// What the list of tints the mods describe comes to, so that a change of mods builds the registry again.
std::size_t Signature(void)
{
	std::size_t value = DeploymentConfig.MenuTints.size();
	for (DeploymentConfigClass::MenuTintConfig const & tint : DeploymentConfig.MenuTints) {
		value = value * 131 + std::hash<std::string>()(tint.Id + "|" + tint.Name + "|" + tint.Logo) + tint.Accent.value_or(0);
	}
	return(value);
}

void Build_Tints(void)
{
	std::size_t const signature = Signature();
	if (Tints_Signature == signature && !Tints.empty()) {
		return;
	}
	Tints_Signature = signature;

	Tints.clear();
	for (int tint = 0; tint < UI_TINT_BUILTIN_COUNT; tint++) {
		Tints.push_back(UI_Theme_Builtin_Tint(tint));
	}

	for (DeploymentConfigClass::MenuTintConfig const & config : DeploymentConfig.MenuTints) {
		if (UI_Theme_Tint_Find(config.Id) >= 0) {
			DebugString("Menu tint %s: the name is taken, so the tint is not added.\n", config.Id.c_str());
			continue;
		}

		std::optional<unsigned> accent = config.Accent;
		for (KnownTint const & known : KNOWN_TINTS) {
			if (!accent.has_value() && Equals_No_Case(known.Id, config.Id)) {
				accent = known.Accent;
			}
		}
		if (!accent.has_value()) {
			DebugString("Menu tint %s: it has no Accent colour, so the tint is not added.\n", config.Id.c_str());
			continue;
		}

		UIMenuTint tint;
		tint.Id = config.Id;
		tint.Name = config.Name;
		tint.Class = "theme-" + Lower(config.Id);
		tint.Accent = *accent;
		tint.Custom = true;
		tint.Logo = config.Logo;
		tint.Tokens = UI_Theme_Derive_Tokens(*accent);
		Tints.push_back(tint);
		DebugString("Menu tint %s: accent #%06x%s.\n", tint.Id.c_str(), tint.Accent, tint.Logo.empty() ? "" : ", with a logo");
	}
}

}	// namespace


std::vector<std::pair<std::string, std::string>> UI_Theme_Derive_Tokens(unsigned accent)
{
	float const hue = Hue_Of(accent);
	bool const red = hue < 20.0f || hue > 345.0f;
	std::vector<std::pair<std::string, std::string>> tokens;
	for (TokenRecipe const & token : RECIPE) {
		float const lightness = token.Lightness + (red ? token.RedLightness : 0.0f);
		tokens.emplace_back(std::string("--t-") + token.Name, Recipe_Colour(hue, token.Saturation, lightness, token.Alpha));
	}
	return(tokens);
}


int UI_Theme_Tint_Count(void)
{
	Build_Tints();
	return((int)Tints.size());
}


UIMenuTint const & UI_Theme_Tint_Info(UIMenuTintType tint)
{
	Build_Tints();
	return(Tints[std::clamp(tint, 0, (int)Tints.size() - 1)]);
}


UIMenuTintType UI_Theme_Tint_Find(std::string const & id)
{
	Build_Tints();
	for (int tint = 0; tint < (int)Tints.size(); tint++) {
		if (Equals_No_Case(Tints[tint].Id, id)) {
			return(tint);
		}
	}
	return(-1);
}


void UI_Theme_Force_Tint(UIMenuTintType tint)
{
	Forced_Tint = tint;
}


UIMenuTintType UI_Theme_Forced_Tint(void)
{
	return(Forced_Tint >= 0 && Forced_Tint < UI_Theme_Tint_Count() ? Forced_Tint : -1);
}


UIMenuTintType UI_Theme_Tint(void)
{
	if (UI_Theme_Forced_Tint() >= 0) {
		return(Forced_Tint);
	}

	int const named = Options.MenuTheme.empty() ? -1 : UI_Theme_Tint_Find(Options.MenuTheme);
	if (named >= 0) {
		return(named);
	}

	// Random draws among the tints in force the first time, and again if mods change the list so that the draw no longer exists.
	if (Random_Tint < 0 || Random_Tint >= UI_Theme_Tint_Count()) {
		std::random_device device;
		Random_Tint = (int)(device() % (unsigned int)UI_Theme_Tint_Count());
	}
	return(Random_Tint);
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
