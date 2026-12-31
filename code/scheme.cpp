/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "autotest.h"
#include "dbgprint.h"

#include "scheme.h"

#include "_palette.h"
#include "_surface.h"
#include "lightcon.h"
#include "playercolor.h"
#include "sun.h"
#include "vector.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

bool _indexes[256] =
{
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	1,	1,	1,	1,	1,	1,	1,	1,	1,	1,
	0,	0,	0,	0,	0,	0,	0,	0,	0,	0,
	0,	0,	0,	0,	0,	1
};

DynamicVectorClass<ColorScheme *> ColorSchemes;


/// <summary>
/// Builds a lighting aware converter for a color scheme's ramp.
/// This routine shades the sixteen entry remap ramp from the color specified and hands back a
/// converter that can draw it at any of the lighting levels requested. Color schemes use this
/// routine for everything the player sees tinted by the map's lighting.
/// </summary>
/// <param name="hsv">The hue, saturation and value that the ramp is shaded from.</param>
/// <param name="base">The palette that the remapped ramp is derived from.</param>
/// <param name="screenpalette">The palette that the converter must remap into.</param>
/// <param name="remapped">Palette to receive the shaded ramp.</param>
/// <param name="typicalsurface">A surface of the pixel format the converter must feed.</param>
/// <param name="intensity_levels">The number of lighting levels the converter must
/// support.</param>
/// <param name="r">The red tint level to shade the converter with.</param>
/// <param name="g">The green tint level to shade the converter with.</param>
/// <param name="b">The blue tint level to shade the converter with.</param>
/// <param name="indexes">Flags marking which palette entries take part in the remap.</param>
/// <returns>Returns with a pointer to the newly created converter.</returns>
ConvertClass *Build_Light_Converter(HSVClass & hsv, const PaletteClass & base, const PaletteClass & screenpalette, PaletteClass * remapped, Surface const & typicalsurface, int intensity_levels, int r, int g, int b, bool *indexes)
{
	*remapped = base;

	for (int i = 0; i < 16; i++) {
		(*remapped)[i + 16] = Player_Ramp_Entry(hsv, i);
	}

	return(new LightConvertClass(*remapped, screenpalette, typicalsurface, r, g, b, false, indexes, intensity_levels));
}


/// <summary>
/// Builds a plain converter for a color scheme's ramp.
/// This routine shades the sixteen entry remap ramp from the color specified and hands back a
/// converter that maps it onto the screen palette. It is the unlit counterpart of
/// Build_Light_Converter.
/// </summary>
/// <param name="hsv">The hue, saturation and value that the ramp is shaded from.</param>
/// <param name="base">The palette that the remapped ramp is derived from.</param>
/// <param name="screenpalette">The palette that the converter must remap into.</param>
/// <param name="typicalsurface">A surface of the pixel format the converter must feed.</param>
/// <param name="remapped">Optional palette to receive the shaded ramp. May be NULL.</param>
/// <returns>Returns with a pointer to the newly created converter.</returns>
ConvertClass *Build_Converter(HSVClass & hsv, const PaletteClass & base, const PaletteClass & screenpalette, Surface const & typicalsurface, PaletteClass *remapped)
{
	PaletteClass pal = base;

	for (int i = 0; i < 16; i++) {
		pal[i + 16] = Player_Ramp_Entry(hsv, i);
	}

	if (remapped != NULL) {
		*remapped = pal;
	}

	return(new ConvertClass(pal, screenpalette, typicalsurface));
}


/// <summary>
/// Constructs a blank color scheme.
/// The scheme has no name and no converter yet; it merely takes its place in the global color
/// scheme list. Use Build_Light_Converters to give it a converter.
/// </summary>
ColorScheme::ColorScheme(void) :
	Name(NULL),
	HSV(0,0,0),
	Converter(NULL),
	IntensityLevels(1)
{
	ColorSchemes.Add(this);
	ID = ColorSchemes.Count();
}


/// <summary>
/// Builds a named color scheme.
/// This routine creates the scheme's remapped palette and light converter from the color
/// supplied, fills in the default user interface colors, and adds the scheme to the global
/// color scheme list.
/// </summary>
/// <param name="name">The name that this scheme will be looked up by.</param>
/// <param name="hsv">The hue, saturation and value that the scheme's color ramp is shaded
/// from.</param>
/// <param name="base">The palette that the scheme's remapped ramp is derived from.</param>
/// <param name="screenpalette">The palette that the converter must remap into.</param>
/// <param name="intensity_levels">The number of lighting levels to build the converter
/// with.</param>
ColorScheme::ColorScheme(const char *name, HSVClass &hsv, const PaletteClass & base, const PaletteClass & screenpalette, int intensity_levels) :
	Name(strdup(name)),
	HSV(hsv),
	Converter(NULL),
	IntensityLevels(intensity_levels),
	Color(16),
	BrightColor(15),
	Shadow(25),
	Background(24),
	Corners(22),
	Highlight(16),
	Box(19),
	Bright(16),
	Underline(16),
	Bar(21)

{
	ScreenPalette = screenpalette;
	Converter = (LightConvertClass *)Build_Light_Converter(HSV, base, screenpalette, &Palette, *VisibleSurface, intensity_levels, NORMAL_LIGHT, NORMAL_LIGHT, NORMAL_LIGHT, _indexes);

	ColorSchemes.Add(this);
	ID = ColorSchemes.Count();
}


static void Free_Converters(ColorScheme & scheme)
{
	for (ColorScheme::TintedConverterEntry & entry : scheme.TintedConverters) {
		delete entry.Converter;
		delete entry.Palette;
	}
	scheme.TintedConverters.clear();

	delete scheme.Converter;
	scheme.Converter = NULL;
}


/// <summary>
/// Rebuilds the scheme's light converter with a new tint.
/// Use this routine when the ambient lighting changes; any converter built earlier is thrown
/// away first.
/// </summary>
/// <param name="base">The palette that the scheme's remapped ramp is derived from.</param>
/// <param name="screenpalette">The palette that the converter must remap into.</param>
/// <param name="r">The red tint level to shade the converter with.</param>
/// <param name="g">The green tint level to shade the converter with.</param>
/// <param name="b">The blue tint level to shade the converter with.</param>
void ColorScheme::Build_Light_Converters(const PaletteClass & base, const PaletteClass & screenpalette, int r, int g, int b)
{
	ScreenPalette = screenpalette;
	Free_Converters(*this);

	Converter = (LightConvertClass *)Build_Light_Converter(HSV, base, screenpalette, &Palette, *VisibleSurface, IntensityLevels, r, g, b, _indexes);
}


/// <summary>
/// Adds an amount to the red, green and blue of every entry of a palette, each gun held at 255.
/// </summary>
/// <param name="palette">The palette to change.</param>
/// <param name="red">The amount added to each entry's red, in 8-bit palette units.</param>
/// <param name="green">The amount added to each entry's green, in 8-bit palette units.</param>
/// <param name="blue">The amount added to each entry's blue, in 8-bit palette units.</param>
void Add_To_Palette(PaletteClass & palette, int red, int green, int blue)
{
	for (int index = 0; index < PaletteClass::COLOR_COUNT; index++) {
		RGBClass & color = palette[index];
		color.Set_Red((unsigned char)std::min(color.Get_Red() + red, 255));
		color.Set_Green((unsigned char)std::min(color.Get_Green() + green, 255));
		color.Set_Blue((unsigned char)std::min(color.Get_Blue() + blue, 255));
	}
}


/// <summary>
/// Returns the scheme's converter with an amount added to every palette entry. It draws a structure
/// that an airstrike designator marks, and a unit wearing an Iron Curtain or berserk tint. A converter
/// is built the first time an amount is asked for and reused after that until Converter is rebuilt.
/// </summary>
/// <param name="red">The amount added to each entry's red, in 8-bit palette units from 0 to 255.</param>
/// <param name="green">The amount added to each entry's green, in 8-bit palette units from 0 to 255.</param>
/// <param name="blue">The amount added to each entry's blue, in 8-bit palette units from 0 to 255.</param>
/// <returns>Returns with the converter to draw with, or NULL when the scheme has no converter yet.</returns>
ConvertClass * ColorScheme::Designated_Converter(int red, int green, int blue)
{
	if (Converter == NULL) return NULL;

	for (TintedConverterEntry const & entry : TintedConverters) {
		if (entry.Red == red && entry.Green == green && entry.Blue == blue) {
			return entry.Converter;
		}
	}

	PaletteClass * tinted = new PaletteClass(Palette);
	Add_To_Palette(*tinted, red, green, blue);

	int tint_red = 1000;
	int tint_green = 1000;
	int tint_blue = 1000;
	Converter->Get_Tint(tint_red, tint_green, tint_blue);
	LightConvertClass * converter = new LightConvertClass(*tinted, ScreenPalette, *VisibleSurface, tint_red, tint_green, tint_blue, false, _indexes, IntensityLevels);
	TintedConverters.push_back(TintedConverterEntry{red, green, blue, tinted, converter});
	AUTOTEST_LOG("airstrike tint built %d,%d,%d\n", red, green, blue);
	return converter;
}


/// <summary>
/// Destroys the color scheme.
/// The scheme's name and light converter are released and the scheme drops itself from the
/// global color scheme list.
/// </summary>
ColorScheme::~ColorScheme(void)
{
	if (Name != NULL) {
		free(Name);
	}
	Name = NULL;

	Free_Converters(*this);

	ColorSchemes.Delete(this);
}


/// <summary>
/// Determines if two color schemes are the same.
/// Schemes are told apart by name alone, and the comparison ignores case.
/// </summary>
/// <returns>bool; Do the two schemes share a name?</returns>
bool ColorScheme::operator==(ColorScheme const & that)
{
	return(stricmp(Name, that.Name) == 0);
}


/// <summary>
/// Determines if two color schemes are different.
/// Schemes are told apart by name alone, and the comparison ignores case.
/// </summary>
/// <returns>bool; Are the two schemes named differently?</returns>
bool ColorScheme::operator!=(ColorScheme const & that)
{
	return(stricmp(Name, that.Name) != 0);
}


/// <summary>
/// Finds a color scheme by name, creating it if it does not exist yet.
/// This routine is used to fetch the house and player color schemes on demand. A scheme that
/// has not been built yet is constructed from the palettes supplied and then looked up again.
/// </summary>
/// <param name="hsv">The hue, saturation and value that the scheme's color ramp is shaded
/// from.</param>
/// <param name="base">The palette that the scheme's remapped ramp is derived from.</param>
/// <param name="screenpalette">The palette that the converter must remap into.</param>
/// <param name="intensity_levels">The number of lighting levels to build the converter
/// with.</param>
/// <returns>Returns with the index into the color scheme list.</returns>
int ColorScheme::Find_Or_Make(char const * name, HSVClass & hsv, const PaletteClass & base, const PaletteClass & screenpalette, int intensity_levels)
{
	while (true) {
		for (int i = 0; i < ColorSchemes.Count(); i++) {
			if (stricmp(name, ColorSchemes[i]->Name) == 0 && ColorSchemes[i]->IntensityLevels == intensity_levels) {
				return(i);
			}
		}
		new ColorScheme(name, hsv, base, screenpalette, intensity_levels);
	}
}


/// <summary>
/// Fetches a named color scheme.
/// This routine is the convenience form of Fetch_Scheme_Index_By_Name for callers that want
/// the scheme itself rather than its index.
/// </summary>
/// <param name="intensity_levels">The number of lighting levels the scheme must have been
/// built with.</param>
/// <returns>Returns with a pointer to the scheme. Otherwise, NULL is returned.</returns>
ColorScheme * Fetch_Scheme_By_Name(char const * name, int intensity_levels)
{
	int id = Fetch_Scheme_Index_By_Name(name, intensity_levels);

	if (id >= 0) {
		return(ColorSchemes[id]);
	}

	return(NULL);
}


/// <summary>
/// Finds the index of a named color scheme.
/// This routine is used by the dialog and text drawing code to look up a scheme it only
/// knows the name of. The intensity level count is part of the identity, so the same name
/// built for a different number of levels will not match.
/// </summary>
/// <param name="intensity_levels">The number of lighting levels the scheme must have been
/// built with.</param>
/// <returns>Returns with the index into the color scheme list, or -1 if there is no
/// match.</returns>
int Fetch_Scheme_Index_By_Name(char const * name, int intensity_levels)
{
	for (int i = 0; i < ColorSchemes.Count(); i++) {
		if (stricmp(name, ColorSchemes[i]->Name) == 0 && ColorSchemes[i]->IntensityLevels == intensity_levels) {
			return(i);
		}
	}
	return(-1);
}


/// <summary>
/// Fetches the scheme to print text in: the one of the same name that the light of the map, such as a lightning storm's, does not
/// tint. A house keeps the lit scheme its objects are drawn in; its text is as bright as the scheme is defined in every light.
/// </summary>
/// <param name="scheme">The scheme the text is in.</param>
/// <returns>Returns with the unlit scheme, or the scheme itself when there is none.</returns>
ColorScheme * Text_Scheme(ColorScheme * scheme)
{
	if (scheme == NULL || scheme->IntensityLevels <= 1) {
		return(scheme);
	}
	ColorScheme * const unlit = Fetch_Scheme_By_Name(scheme->Name);
	return(unlit != NULL ? unlit : scheme);
}


/// <summary>
/// Finds or builds the color scheme of a custom player color.
/// The scheme is named after its packed value, so every player who picks the same color shares
/// one scheme. A scheme built during a game takes the lighting the stock schemes carry at that
/// time, so it is drawn at the same brightness as they are.
/// </summary>
/// <param name="packed">A packed custom color from Player_Color_Pack.</param>
/// <returns>Returns with the index of the lit scheme, the index a house keeps as its scheme.</returns>
int Custom_Color_Scheme_Index(unsigned int packed)
{
	char name[32];
	std::snprintf(name, sizeof(name), "Custom%06X", packed & 0xFFFFFF);

	int lit = Fetch_Scheme_Index_By_Name(name, NUM_INTENSITY_LEVELS);
	if (lit >= 0) {
		return(lit);
	}

	HSVClass hsv = Player_Color_Unpack(packed);
	ColorScheme::Find_Or_Make(name, hsv, SchemePalette, GamePalette, 1);
	lit = ColorScheme::Find_Or_Make(name, hsv, SchemePalette, GamePalette, NUM_INTENSITY_LEVELS);

	int red = NORMAL_LIGHT;
	int green = NORMAL_LIGHT;
	int blue = NORMAL_LIGHT;
	for (int index = 0; index < ColorSchemes.Count(); index++) {
		ColorScheme const * other = ColorSchemes[index];
		if (index != lit && other->IntensityLevels > 1 && other->Converter != NULL) {
			other->Converter->Get_Tint(red, green, blue);
			break;
		}
	}
	ColorSchemes[lit]->Build_Light_Converters(SchemePalette, GamePalette, red, green, blue);

	return(lit);
}


/// <summary>
/// Gives the color that Custom_Color_Scheme_Index built a scheme for.
/// </summary>
/// <param name="index">The index into the color scheme list.</param>
/// <returns>Returns with the packed color, or zero for a scheme the rules define.</returns>
unsigned int Custom_Color_Of_Scheme(int index)
{
	unsigned int value = 0;
	if (index < 0 || index >= ColorSchemes.Count() || ColorSchemes[index]->Name == NULL
		|| std::sscanf(ColorSchemes[index]->Name, "Custom%6X", &value) != 1) {
		return(0);
	}
	return(PLAYER_COLOR_CUSTOM_FLAG | value);
}
