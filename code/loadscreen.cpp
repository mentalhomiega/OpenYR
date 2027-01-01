/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"
#include "_deploymentconfig.h"
#include "deploymentconfig.h"

#include "loadscreen.h"

#include "loadscreennative.h"

#include "_map.h"
#include "_mixfile.h"
#include "_pk.h"
#include "_tactica.h"
#include "armortypes.h"
#include "campaign.h"
#include "ccfile.h"
#include "cell.h"
#include "ccini.h"
#include "convert.h"
#include "csf.h"
#include "data.h"
#include "dbgprint.h"
#include "dialog.h"
#include "draw.h"
#include "dsurface.h"
#include "autotest.h"
#include "font.h"
#include "gamedirs.h"
#include "globals.h"
#include "goptions.h"
#include "gscreen.h"
#include "house.h"
#include "houstype.h"
#include "lightcon.h"
#include "loadscreenrules.h"
#include "map.h"
#include "mixfile.h"
#include "mods.h"
#include "rawfile.h"
#include "mpmode.h"
#include "palette.h"
#include "pcx.h"
#include "playerdisplay.h"
#include "preview.h"
#include "progress.h"
#include "scenario.h"
#include "scheme.h"
#include "session.h"
#include "shapeset.h"
#include "side.h"
#include "strutil.h"
#include "tactical.h"
#include "theme.h"
#include "truecolour.h"
#include "options.h"
#include "utf8.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <cstdio>
#include <numeric>
#include <string>
#include <vector>

#define STBI_NO_STDIO
#include <stb_image.h>


LoadScreenClass LoadScreen;


// A picture held with 8 bits for each colour, which the 16-bit screen is drawn from with dithering, so that smooth art shows no bands.
// Rgb holds three bytes for each pixel, row after row.
struct RgbPictureType {
	int Width = 0;
	int Height = 0;
	std::vector<unsigned char> Rgb;
};

// The layout's pixels that are not plain picture, for the part of the layout the high-resolution picture covers, kept as the colour
// of each pixel times its opacity, and the opacity, so that they can be enlarged smoothly with the picture drawn behind them.
// Pixels holds four numbers for each pixel of Region, row after row: red, green and blue from 0 to 255, then the opacity from 0 to 1.
struct LayoutOverlayType {
	Rect Region;
	Point2D Origin;
	double XScale = 1.0;
	double YScale = 1.0;
	std::vector<float> Pixels;
};


namespace {

// The height of the title bar above a campaign picture and of the strip below it.
int const STRIP_HEIGHT = 40;

// The width at which a campaign mission's loading briefing wraps.
int const BRIEFING_WIDTH = 400;

// How dark the picture is made behind text, in percent.
unsigned int const TEXT_SHADE = 62;

// The width of the small picture the blurred fill is made from. It is enlarged smoothly to the screen, so the blur is done on few pixels.
int const FILL_WIDTH = 96;

// The largest side of a widescreen picture the game will decode, so that a damaged or hostile file cannot ask for gigabytes.
int const MAX_WIDE_SIDE = 16384;

// The least average brightness, of 255, the blurred fill keeps, and the most it lifts a dark picture to get there. A picture made
// for the dark UI is nearly black after the darkening, and the fill then shows nothing.
float const FILL_MIN_MEAN = 44.0f;
float const FILL_MAX_GAIN = 3.0f;


// The art and text of a match's loading screen for one country, in the stock [Countries] order.
struct CountryArtType {
	char const * Picture;
	char const * Palette;
	char const * Name;
	char const * Special;
	char const * Brief;
};

CountryArtType const COUNTRY_ART[] = {
	{"USTATES", "MPLSU.PAL", "Name:Americans", "Name:Para", "LoadBrief:USA"},
	{"KOREA", "MPLSK.PAL", "Name:Alliance", "Name:BEAGLE", "LoadBrief:Korea"},
	{"FRANCE", "MPLSF.PAL", "Name:French", "Name:GTGCAN", "LoadBrief:French"},
	{"GERMANY", "MPLSG.PAL", "Name:Germans", "Name:TNKD", "LoadBrief:Germans"},
	{"UKINGDOM", "MPLSUK.PAL", "Name:British", "Name:SNIPE", "LoadBrief:British"},
	{"LIBYA", "MPLSL.PAL", "Name:Africans", "Name:DTRUCK", "LoadBrief:Lybia"},
	{"IRAQ", "MPLSI.PAL", "Name:Arabs", "Name:DESO", "LoadBrief:Iraq"},
	{"CUBA", "MPLSC.PAL", "Name:Confederation", "Name:TERROR", "LoadBrief:Cuba"},
	{"RUSSIA", "MPLSR.PAL", "Name:Russians", "Name:TTNK", "LoadBrief:Russia"},
	{"YURI", "MPYLS.PAL", "Name:YuriCountry", "Name:YURI", "LoadBrief:YuriCountry"},
};

CountryArtType const OBSERVER_ART = {"OBS", "MPLSOBS.PAL", "Name:Observer", NULL, NULL};

// The flag a player row shows, for each stock country in [Countries] order.
char const * const FLAGS[] = {
	"USAI.PCX", "JAPI.PCX", "FRAI.PCX", "GERI.PCX", "GBRI.PCX", "DJBI.PCX", "ARBI.PCX", "LATI.PCX", "RUSI.PCX", "YRII.PCX"
};


// A match's layout positions, for the 800x600 and the 640x480 layout.
struct MatchLayoutType {
	Point2D Rows;
	int RowWidth;
	Rect CountryName;
	Point2D Special;
	Rect Brief;
	Point2D Loading;
	Rect Preview;
};

MatchLayoutType const MATCH_800 = {Point2D(16, 321), 406, Rect(540, 310, 200, 20), Point2D(20, 90), Rect(20, 158, 398, 130), Point2D(20, 300), Rect(499, 379, 216, 166)};
MatchLayoutType const MATCH_640 = {Point2D(12, 256), 326, Rect(385, 436, 200, 20), Point2D(16, 72), Rect(16, 126, 318, 104), Point2D(16, 235), Rect(385, 270, 200, 200)};

// Where a campaign's message starts in the title bar: 10 pixels down as in Yuri's Revenge, and in the modern style's bar 6 pixels
// further right than its 10, to clear the bar's accent.
Point2D const TITLE_TEXT_AT(10, 10);
Point2D const NATIVE_TITLE_TEXT_AT(16, 10);

// The top of the country's text in a Cooperative match at the 800 layout, where a campaign's picture is drawn (LoadProgressManager::Draw, 0x553E54).
int const COOP_BRIEF_TOP_800 = 124;


// True when the scenario's [Basic] Player house is on the first side. A missing or unknown house counts as the first side.
bool Campaign_Is_Allied(CCINIClass const * mission)
{
	if (mission == NULL) {
		return(true);
	}
	HousesType const house = mission->Get_HousesType("Basic", "Player", HOUSE_NONE);
	if (house == HOUSE_NONE || house < 0 || house >= HouseTypes.Count()) {
		return(true);
	}
	return(HouseTypes[house]->Side == SIDE_FIRST);
}


std::unique_ptr<MixFileClass> Mount(char const * name)
{
	if (!CCFileClass(name).Is_Available()) {
		return(nullptr);
	}
	return(std::make_unique<MixFileClass>(name, &FastKey));
}


std::unique_ptr<ConvertClass> Load_Drawer(std::string const & name, Surface const & surface)
{
	int const size = PaletteClass::COLOR_COUNT * 3;
	CCFileClass file(name.c_str());
	if (name.empty() || !file.Is_Available() || file.Size() < size) {
		DebugString("The loading screen palette %s is missing.\n", name.c_str());
		return(nullptr);
	}

	PaletteClass six_bit;
	file.Read(&six_bit[0], size);
	PaletteClass const palette = Widen_Six_Bit_Palette(&six_bit[0]);
	return(std::make_unique<ConvertClass>(palette, palette, surface));
}


// The colour a scheme prints text in on the loading screen: the colour it is defined with.
RGBClass Scheme_Text_Color(ColorScheme const * scheme)
{
	if (scheme == NULL) {
		return(RGBClass(255, 255, 255));
	}
	return(RGBClass(scheme->HSV));
}


FontClass const & Text_Font(void)
{
	return(*Font_From_TPF(TPF_EFNT));
}


int Text_Width(std::string const & text)
{
	return(Text_Font().String_Pixel_Width(text.c_str()));
}


// Prints one line of text in a single colour, with no background and no shadow.
void Print_Text(std::string const & text, Surface & surface, Point2D const & point, RGBClass const & color, Rect const & clip)
{
	PaletteClass palette;
	palette[1] = color;
	ConvertClass const drawer(palette, palette, surface);

	static unsigned char const remap[16] = {0, 1};
	Text_Font().Print(text.c_str(), surface, clip, point - clip.Top_Left(), drawer, remap);
}


void Print_Text(std::string const & text, Surface & surface, Point2D const & point, RGBClass const & color)
{
	Print_Text(text, surface, point, color, surface.Get_Rect());
}


// Breaks text into lines at its line breaks, and at the spaces that keep each line within width.
std::vector<std::string> Wrap_Text(std::string const & text, int width)
{
	std::vector<std::string> lines;

	std::size_t start = 0;
	while (start <= text.size()) {
		std::size_t end = text.find_first_of("\r\n", start);
		if (end == std::string::npos) {
			end = text.size();
		}

		std::string line;
		bool begun = false;
		std::size_t word = start;
		while (word <= end) {
			std::size_t space = text.find(' ', word);
			if (space == std::string::npos || space > end) {
				space = end;
			}
			std::string const piece = text.substr(word, space - word);
			std::string const longer = begun ? line + ' ' + piece : piece;
			if (begun && Text_Width(longer) > width) {
				lines.push_back(line);
				line = piece;
			} else {
				line = longer;
			}
			begun = true;
			word = space + 1;
		}
		lines.push_back(line);

		if (end + 1 < text.size() && text[end] == '\r' && text[end + 1] == '\n') {
			end++;
		}
		start = end + 1;
	}
	return(lines);
}


// Darkens the picture behind text in a box reaching four pixels beyond the area given.
Rect Shade_Box(Rect const & area)
{
	return(Rect(area.X - 4, area.Y - 4, area.Width + 8, area.Height + 8));
}


void Shade(Surface & surface, Rect const & area)
{
	surface.Fill_Rect_Trans(Shade_Box(area), RGBClass(0, 0, 0), TEXT_SHADE);
}


void Print_Lines(std::vector<std::string> const & lines, Surface & surface, Point2D const & point, RGBClass const & color)
{
	int const height = Text_Font().Get_Height();
	for (std::size_t index = 0; index < lines.size(); index++) {
		Print_Text(lines[index], surface, point + Point2D(0, height * (int)index), color);
	}
}


int Widest_Line(std::vector<std::string> const & lines)
{
	int width = 0;
	for (std::string const & line : lines) {
		width = std::max(width, Text_Width(line));
	}
	return(width);
}


// Text with its small letters made capitals, among the letters of the Latin-1 range.
std::string Capitals(std::string const & text)
{
	std::string result;
	char const * cursor = text.c_str();
	while (*cursor != '\0') {
		char32_t code = UTF8::Decode(cursor);
		if ((code >= 'a' && code <= 'z') || (code >= 0xE0 && code <= 0xFE)) {
			code -= 0x20;
		}
		char sequence[UTF8::MAX_SEQUENCE];
		result.append(sequence, UTF8::Encode(code, sequence));
	}
	return(result);
}


// True when the modern menu style draws the title bar, progress bars and flags itself, which a mod can turn off.
bool Native_Bars_Wanted(void)
{
	return(!Options.IsClassicMenus && DeploymentConfig.LoadScreenNativeBars);
}


bool Native_Flags_Wanted(void)
{
	return(!Options.IsClassicMenus && DeploymentConfig.LoadScreenNativeFlags);
}


// The tint a loading screen's text colour scheme goes with.
LoadNativeUI::Tint Tint_Of_Scheme(std::string const & scheme)
{
	if (scheme == "AlliedLoad") {
		return(LoadNativeUI::Tint::Allied);
	}
	return(scheme == "YuriLoad" || scheme == "Purple" ? LoadNativeUI::Tint::Yuri : LoadNativeUI::Tint::Soviet);
}


// The box of a progress bar's outline, centred in a row of the height given and 3 pixels wider than the bar all round.
Rect Centred_Bar_Box(Rect const & frame, int left, int row_top, int row_height)
{
	int const top = row_top + (row_height - (frame.Height + 6)) / 2;
	return(Rect(left, top, frame.Width + 6, frame.Height + 6));
}


NativePaint::Colour Native_Colour(RGBClass const & color)
{
	return(NativePaint::Colour{color.Get_Red(), color.Get_Green(), color.Get_Blue()});
}


// A PCX picture with the colour it shows as transparent, magenta.
struct FlagType {
	std::unique_ptr<Surface> Picture;
	PaletteClass Palette;
};


FlagType Load_Flag(char const * name)
{
	FlagType flag;
	if (name != NULL) {
		CCFileClass file(name);
		flag.Picture.reset(Read_PCX_File(file, &flag.Palette));
	}
	return(flag);
}


void Draw_Flag(Surface & dest, Point2D const & point, FlagType const & flag)
{
	Surface const * picture = flag.Picture.get();
	if (picture == NULL || dest.Bytes_Per_Pixel() != 2) {
		return;
	}

	int const magenta = DSurface::Build_Hicolor_Pixel(255, 0, 255);
	SurfaceLock picture_lock(*picture);
	SurfaceLock dest_lock(dest);
	unsigned char const * pixels = picture_lock.As<unsigned char const>();
	char * dpixels = dest_lock.As<char>();
	if (pixels != NULL && dpixels != NULL) {
		for (int y = 0; y < picture->Get_Height(); y++) {
			int const dy = point.Y + y;
			if (dy < 0 || dy >= dest.Get_Height()) {
				continue;
			}
			unsigned short * drow = (unsigned short *)(dpixels + dy * dest.Stride());
			unsigned char const * row = pixels + y * picture->Stride();
			for (int x = 0; x < picture->Get_Width(); x++) {
				int const dx = point.X + x;
				if (dx < 0 || dx >= dest.Get_Width()) {
					continue;
				}
				int pixel;
				if (picture->Bytes_Per_Pixel() == 1) {
					RGBClass const & rgb = flag.Palette[row[x]];
					if (rgb.Get_Red() == 255 && rgb.Get_Green() == 0 && rgb.Get_Blue() == 255) {
						continue;
					}
					pixel = DSurface::Build_Hicolor_Pixel(rgb);
				} else {
					pixel = ((unsigned short const *)row)[x];
				}
				if (pixel != magenta) {
					drow[dx] = (unsigned short)pixel;
				}
			}
		}
	}
}


// The pixels of a 16-bit surface as a picture, clear where they are the pixel value given.
PixelScale::Image Surface_Image(Surface const & surface, int clear_pixel)
{
	PixelScale::Image image = PixelScale::Blank(surface.Get_Width(), surface.Get_Height());
	SurfaceLock lock(surface);
	char const * pixels = lock.As<char const>();
	if (pixels == NULL || surface.Bytes_Per_Pixel() != 2) {
		return(PixelScale::Image());
	}
	for (int y = 0; y < image.Height; y++) {
		unsigned short const * row = (unsigned short const *)(pixels + y * surface.Stride());
		for (int x = 0; x < image.Width; x++) {
			if (row[x] != clear_pixel) {
				RGBClass const rgb = DSurface::Deconstruct_Hicolor_Pixel(row[x]);
				unsigned char * out = &image.Rgba[((std::size_t)y * image.Width + x) * 4];
				out[0] = (unsigned char)rgb.Get_Red();
				out[1] = (unsigned char)rgb.Get_Green();
				out[2] = (unsigned char)rgb.Get_Blue();
				out[3] = 255;
			}
		}
	}
	return(image);
}


// The flag as Draw_Flag draws it, clear where that leaves the ground showing, or an empty picture when it cannot be read.
PixelScale::Image Flag_Image(FlagType const & flag)
{
	if (flag.Picture == nullptr || flag.Picture->Get_Width() <= 0 || flag.Picture->Get_Height() <= 0) {
		return(PixelScale::Image());
	}
	int const magenta = DSurface::Build_Hicolor_Pixel(255, 0, 255);
	DSurface scratch(flag.Picture->Get_Width(), flag.Picture->Get_Height());
	scratch.Fill_Rect(scratch.Get_Rect(), magenta);
	Draw_Flag(scratch, Point2D(0, 0), flag);
	return(Surface_Image(scratch, magenta));
}


// One line of text in the loading screen's font, solid where the letters are.
PixelScale::Image Text_Image(std::string const & text)
{
	int const width = Text_Width(text);
	if (width <= 0) {
		return(PixelScale::Image());
	}
	DSurface scratch(width, Text_Font().Get_Height());
	scratch.Fill_Rect(scratch.Get_Rect(), 0);
	Print_Text(text, scratch, Point2D(0, 0), RGBClass(255, 255, 255));

	// A glyph drawn from a system font has soft edges, which print as grey: how bright a pixel is says how solid it is.
	PixelScale::Image image = Surface_Image(scratch, 0);
	for (std::size_t at = 0; at < image.Rgba.size(); at += 4) {
		image.Rgba[at + 3] = image.Rgba[at + 1];
		image.Rgba[at] = image.Rgba[at + 1] = image.Rgba[at + 2] = 255;
	}
	return(image);
}


// Copies a 16-bit surface into a rectangle of another, each pixel taken from the nearest one.
void Blit_Stretched(Surface & dest, Rect const & to, Surface const & source)
{
	if (!to.Is_Valid() || source.Get_Width() <= 0 || source.Get_Height() <= 0 || source.Bytes_Per_Pixel() != 2 || dest.Bytes_Per_Pixel() != 2) {
		return;
	}

	SurfaceLock source_lock(source);
	SurfaceLock dest_lock(dest);
	char const * spixels = source_lock.As<char const>();
	char * dpixels = dest_lock.As<char>();
	if (spixels != NULL && dpixels != NULL) {
		for (int y = 0; y < to.Height; y++) {
			int const dy = to.Y + y;
			if (dy < 0 || dy >= dest.Get_Height()) {
				continue;
			}
			unsigned short const * srow = (unsigned short const *)(spixels + (y * source.Get_Height() / to.Height) * source.Stride());
			unsigned short * drow = (unsigned short *)(dpixels + dy * dest.Stride());
			for (int x = 0; x < to.Width; x++) {
				int const dx = to.X + x;
				if (dx >= 0 && dx < dest.Get_Width()) {
					drow[dx] = srow[x * source.Get_Width() / to.Width];
				}
			}
		}
	}
}


// Bits a hicolor pixel keeps for one colour, and where they sit in the pixel.
struct ChannelType {
	int Shift;
	int Max;
};


ChannelType Hicolor_Channel(int right, int left)
{
	ChannelType result = {right, (1 << (8 - left)) - 1};
	return(result);
}


// Copies part of a 16-bit surface onto a surface of any size, the whole of source filling dest_size
// pixels at origin, with each pixel blended from the four around it. Only the pixels of dest that
// cover the area given are written.
void Blit_Smooth(Surface & dest, Point2D const & origin, Point2D const & dest_size, Surface const & source, Rect const & area)
{
	if (source.Bytes_Per_Pixel() != 2 || dest.Bytes_Per_Pixel() != 2 || dest_size.X <= 0 || dest_size.Y <= 0) {
		return;
	}

	int const sw = source.Get_Width();
	int const sh = source.Get_Height();
	double const xscale = (double)dest_size.X / sw;
	double const yscale = (double)dest_size.Y / sh;

	// The destination pixels the area reaches, with one more around it for the blending.
	Rect const reach = Intersect(Rect(origin.X + (int)(area.X * xscale) - 1, origin.Y + (int)(area.Y * yscale) - 1, (int)((area.Width + 1) * xscale) + 3, (int)((area.Height + 1) * yscale) + 3),
		Intersect(Rect(origin.X, origin.Y, dest_size.X, dest_size.Y), dest.Get_Rect()));
	if (!reach.Is_Valid()) {
		return;
	}

	ChannelType const channel[3] = {
		Hicolor_Channel(DSurface::RedRight, DSurface::RedLeft),
		Hicolor_Channel(DSurface::GreenRight, DSurface::GreenLeft),
		Hicolor_Channel(DSurface::BlueRight, DSurface::BlueLeft)};

	// The source column each destination column blends from, and by how much (in 256ths).
	std::vector<int> column(reach.Width);
	std::vector<int> column_weight(reach.Width);
	for (int x = 0; x < reach.Width; x++) {
		double const at = std::max(0.0, ((reach.X + x - origin.X) + 0.5) / xscale - 0.5);
		column[x] = std::min((int)at, sw - 1);
		column_weight[x] = (int)((at - column[x]) * 256);
	}

	SurfaceLock source_lock(source);
	SurfaceLock dest_lock(dest);
	char const * spixels = source_lock.As<char const>();
	char * dpixels = dest_lock.As<char>();
	if (spixels != NULL && dpixels != NULL) {
		for (int y = 0; y < reach.Height; y++) {
			double const at = std::max(0.0, ((reach.Y + y - origin.Y) + 0.5) / yscale - 0.5);
			int const top = std::min((int)at, sh - 1);
			int const bottom = std::min(top + 1, sh - 1);
			int const wy = (int)((at - top) * 256);
			unsigned short const * row0 = (unsigned short const *)(spixels + top * source.Stride());
			unsigned short const * row1 = (unsigned short const *)(spixels + bottom * source.Stride());
			unsigned short * drow = (unsigned short *)(dpixels + (reach.Y + y) * dest.Stride()) + reach.X;

			for (int x = 0; x < reach.Width; x++) {
				int const left = column[x];
				int const right = std::min(left + 1, sw - 1);
				int const wx = column_weight[x];
				int pixel = 0;
				for (int index = 0; index < 3; index++) {
					int const shift = channel[index].Shift;
					int const mask = channel[index].Max;
					int const a = (row0[left] >> shift) & mask;
					int const b = (row0[right] >> shift) & mask;
					int const c = (row1[left] >> shift) & mask;
					int const d = (row1[right] >> shift) & mask;
					int const upper = a * (256 - wx) + b * wx;
					int const lower = c * (256 - wx) + d * wx;
					int const value = (upper * (256 - wy) + lower * wy + 32768) >> 16;
					pixel |= std::min(value, mask) << shift;
				}
				drow[x] = (unsigned short)pixel;
			}
		}
	}
}



// Where a picture of the given size goes to cover the whole of a screen: enlarged until it fills the screen both ways, with
// its proportions kept, and centred, so that the part past the screen is cut off.
Rect Cover_Rect(Point2D const & screen, int width, int height)
{
	double const scale = std::max((double)screen.X / width, (double)screen.Y / height);
	int const covered_width = std::max(screen.X, (int)(width * scale + 0.5));
	int const covered_height = std::max(screen.Y, (int)(height * scale + 0.5));
	return(Rect((screen.X - covered_width) / 2, (screen.Y - covered_height) / 2, covered_width, covered_height));
}


// Blurs one colour of a picture held as numbers, with three passes of a box blur that reach the radius given, each way.
// The edges repeat their own pixels.
void Blur_Channel(std::vector<float> & values, int width, int height, int radius)
{
	std::vector<float> line(std::max(width, height));
	float const weight = 1.0f / (2 * radius + 1);

	for (int pass = 0; pass < 6; pass++) {
		bool const across = (pass % 2) == 0;
		int const length = across ? width : height;
		int const lines = across ? height : width;
		int const step = across ? 1 : width;
		int const lead = across ? width : 1;

		for (int index = 0; index < lines; index++) {
			float * first = &values[index * lead];
			for (int at = 0; at < length; at++) {
				float sum = 0;
				for (int offset = -radius; offset <= radius; offset++) {
					sum += first[std::clamp(at + offset, 0, length - 1) * step];
				}
				line[at] = sum * weight;
			}
			for (int at = 0; at < length; at++) {
				first[at * step] = line[at];
			}
		}
	}
}


// Makes a small, blurred and darkened copy of part of a 16-bit surface, to be enlarged behind a loading screen. The blur is the
// distance it spreads each pixel, in percent of the region's width; the brightness is the percent of the picture's own it keeps.
std::unique_ptr<RgbPictureType> Blurred_Copy(Surface const & source, Rect const & region, int blur_percent, int brightness_percent)
{
	if (source.Bytes_Per_Pixel() != 2 || region.Width <= 0 || region.Height <= 0) {
		return(nullptr);
	}

	int const width = FILL_WIDTH;
	int const height = std::max(1, width * region.Height / region.Width);
	ChannelType const channel[3] = {
		Hicolor_Channel(DSurface::RedRight, DSurface::RedLeft),
		Hicolor_Channel(DSurface::GreenRight, DSurface::GreenLeft),
		Hicolor_Channel(DSurface::BlueRight, DSurface::BlueLeft)};

	// Each small pixel is the average of the block of the picture it stands for.
	std::vector<float> colours[3];
	for (std::vector<float> & values : colours) {
		values.assign((std::size_t)width * height, 0.0f);
	}
	{
		SurfaceLock lock(source);
		char const * pixels = lock.As<char const>();
		if (pixels == NULL) {
			return(nullptr);
		}
		for (int y = 0; y < height; y++) {
			int const top = region.Y + y * region.Height / height;
			int const bottom = std::max(top + 1, region.Y + (y + 1) * region.Height / height);
			for (int x = 0; x < width; x++) {
				int const left = region.X + x * region.Width / width;
				int const right = std::max(left + 1, region.X + (x + 1) * region.Width / width);
				int sum[3] = {0, 0, 0};
				for (int sy = top; sy < bottom; sy++) {
					unsigned short const * row = (unsigned short const *)(pixels + sy * source.Stride());
					for (int sx = left; sx < right; sx++) {
						for (int index = 0; index < 3; index++) {
							sum[index] += ((row[sx] >> channel[index].Shift) & channel[index].Max) * 255 / channel[index].Max;
						}
					}
				}
				int const count = (bottom - top) * (right - left);
				for (int index = 0; index < 3; index++) {
					colours[index][(std::size_t)y * width + x] = (float)sum[index] / count;
				}
			}
		}
	}

	int const radius = std::max(1, (blur_percent * width + 50) / 100);
	float brightness = brightness_percent / 100.0f;
	double total = 0;
	for (std::vector<float> const & values : colours) {
		total += std::accumulate(values.begin(), values.end(), 0.0);
	}
	float const mean = (float)(total / (3.0 * width * height)) * brightness;
	if (mean > 0.0f && mean < FILL_MIN_MEAN) {
		brightness *= std::min(FILL_MAX_GAIN, FILL_MIN_MEAN / mean);
	}
	std::unique_ptr<RgbPictureType> copy = std::make_unique<RgbPictureType>();
	copy->Width = width;
	copy->Height = height;
	copy->Rgb.resize((std::size_t)width * height * 3);
	for (int index = 0; index < 3; index++) {
		Blur_Channel(colours[index], width, height, radius);
		for (std::size_t at = 0; at < colours[index].size(); at++) {
			copy->Rgb[at * 3 + index] = (unsigned char)std::min(255.0f, colours[index][at] * brightness + 0.5f);
		}
	}
	return(copy);
}


// A copy of a picture with its sides halved again and again, until another halving would leave it narrower than the width wanted,
// so that a picture drawn much smaller is averaged rather than skipped through. Returns null when the picture is already near that size.
std::unique_ptr<RgbPictureType> Reduced_Picture(RgbPictureType const & picture, int wanted_width)
{
	std::unique_ptr<RgbPictureType> reduced;
	RgbPictureType const * current = &picture;
	while (current->Width / 2 >= std::max(1, wanted_width) && current->Height >= 2) {
		std::unique_ptr<RgbPictureType> half = std::make_unique<RgbPictureType>();
		half->Width = current->Width / 2;
		half->Height = current->Height / 2;
		half->Rgb.resize((std::size_t)half->Width * half->Height * 3);
		for (int y = 0; y < half->Height; y++) {
			for (int x = 0; x < half->Width; x++) {
				for (int index = 0; index < 3; index++) {
					int const sum = current->Rgb[((std::size_t)(y * 2) * current->Width + x * 2) * 3 + index]
						+ current->Rgb[((std::size_t)(y * 2) * current->Width + x * 2 + 1) * 3 + index]
						+ current->Rgb[((std::size_t)(y * 2 + 1) * current->Width + x * 2) * 3 + index]
						+ current->Rgb[((std::size_t)(y * 2 + 1) * current->Width + x * 2 + 1) * 3 + index];
					half->Rgb[((std::size_t)y * half->Width + x) * 3 + index] = (unsigned char)((sum + 2) / 4);
				}
			}
		}
		reduced = std::move(half);
		current = reduced.get();
	}
	return(reduced);
}



// Decodes a PNG or JPEG file read into memory to 24-bit colour. Returns null when it cannot be decoded or is larger than MAX_WIDE_SIDE.
std::unique_ptr<RgbPictureType> Decode_Rgb_Picture(std::vector<unsigned char> const & bytes)
{
	std::unique_ptr<RgbPictureType> result = std::make_unique<RgbPictureType>();
	int channels = 0;
	if (!stbi_info_from_memory(bytes.data(), (int)bytes.size(), &result->Width, &result->Height, &channels)
		|| result->Width <= 0 || result->Height <= 0 || result->Width > MAX_WIDE_SIDE || result->Height > MAX_WIDE_SIDE) {
		return(nullptr);
	}
	unsigned char * pixels = stbi_load_from_memory(bytes.data(), (int)bytes.size(), &result->Width, &result->Height, &channels, 3);
	if (pixels == NULL) {
		return(nullptr);
	}
	result->Rgb.assign(pixels, pixels + (std::size_t)result->Width * result->Height * 3);
	stbi_image_free(pixels);
	return(result);
}


// Refreshes the part of the overlay the area reaches, one layout pixel further out each way for the blending, from the screen as it is
// now: a pixel that is the same as in the plain picture is clear, and any other is opaque.
void Update_Overlay(LayoutOverlayType & overlay, Surface const & screen, Surface const & plain, Rect const & area)
{
	Rect const reach = Intersect(Rect(area.X - 1, area.Y - 1, area.Width + 2, area.Height + 2), overlay.Region);
	if (!reach.Is_Valid() || reach.Width <= 0 || reach.Height <= 0 || screen.Bytes_Per_Pixel() != 2 || plain.Bytes_Per_Pixel() != 2) {
		return;
	}

	ChannelType const channel[3] = {
		Hicolor_Channel(DSurface::RedRight, DSurface::RedLeft),
		Hicolor_Channel(DSurface::GreenRight, DSurface::GreenLeft),
		Hicolor_Channel(DSurface::BlueRight, DSurface::BlueLeft)};
	SurfaceLock screen_lock(screen);
	SurfaceLock plain_lock(plain);
	char const * screen_pixels = screen_lock.As<char const>();
	char const * plain_pixels = plain_lock.As<char const>();
	if (screen_pixels == NULL || plain_pixels == NULL) {
		return;
	}
	for (int y = reach.Y; y < reach.Y + reach.Height; y++) {
		unsigned short const * now = (unsigned short const *)(screen_pixels + y * screen.Stride());
		unsigned short const * before = (unsigned short const *)(plain_pixels + y * plain.Stride());
		for (int x = reach.X; x < reach.X + reach.Width; x++) {
			float * out = &overlay.Pixels[((std::size_t)(y - overlay.Region.Y) * overlay.Region.Width + (x - overlay.Region.X)) * 4];
			bool const changed = now[x] != before[x];
			for (int index = 0; index < 3; index++) {
				out[index] = changed ? (float)(((now[x] >> channel[index].Shift) & channel[index].Max) * 255 / channel[index].Max) : 0.0f;
			}
			out[3] = changed ? 1.0f : 0.0f;
		}
	}
}


// The overlay pixels each screen column (or row) of a stretch blends from, and by how much, the way Blit_Smooth maps the layout onto the screen.
struct OverlayTaps {
	std::vector<int> First;
	std::vector<int> Second;
	std::vector<float> Weight;
};

OverlayTaps Overlay_Taps(int first_screen, int count, int origin, double scale, int region_start, int region_size)
{
	OverlayTaps taps;
	taps.First.resize(count);
	taps.Second.resize(count);
	taps.Weight.resize(count);
	for (int index = 0; index < count; index++) {
		double const at = std::clamp(((first_screen + index) + 0.5 - origin) / scale - 0.5 - region_start, 0.0, region_size - 1.0);
		taps.First[index] = std::min((int)at, region_size - 1);
		taps.Second[index] = std::min(taps.First[index] + 1, region_size - 1);
		taps.Weight[index] = (float)(at - taps.First[index]);
	}
	return(taps);
}


// The folder name and file name a loading picture's converted copy has: the picture's file name without its extension, in lower case,
// with .png, so that LS800A01.SHP is ls800a01.png.
std::string Hires_File_Name(std::string const & picture)
{
	std::string stem = std::filesystem::path(picture).stem().string();
	std::transform(stem.begin(), stem.end(), stem.begin(), [](unsigned char letter) {return((char)std::tolower(letter));});
	return(stem.empty() ? stem : stem + ".png");
}

// Draws a picture enlarged or reduced to the rectangle given, which may reach past the surface, in the part of it within clip. Each
// pixel is blended from the four around it, and the result is dithered to the 16-bit screen so that smooth art shows no bands.
// An overlay, when given, is drawn over the picture, enlarged to the screen the way the layout is: the pixels it holds hide the picture.
void Draw_Picture(Surface & dest, Rect const & cover, Rect const & clip, RgbPictureType const & picture, LayoutOverlayType const * overlay = nullptr)
{
	Rect const reach = Intersect(Intersect(cover, dest.Get_Rect()), clip);
	if (dest.Bytes_Per_Pixel() != 2 || !reach.Is_Valid() || reach.Width <= 0 || reach.Height <= 0 || cover.Width <= 0 || cover.Height <= 0) {
		return;
	}

	// How much of a pixel's value the 16-bit screen drops, for each colour.
	float const step[3] = {(float)(1 << DSurface::RedLeft), (float)(1 << DSurface::GreenLeft), (float)(1 << DSurface::BlueLeft)};
	int const shift[3] = {DSurface::RedRight, DSurface::GreenRight, DSurface::BlueRight};
	int const left[3] = {DSurface::RedLeft, DSurface::GreenLeft, DSurface::BlueLeft};
	static float const BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

	// The picture column each screen column blends from, and by how much.
	std::vector<int> column(reach.Width);
	std::vector<float> column_weight(reach.Width);
	for (int x = 0; x < reach.Width; x++) {
		float const at = std::clamp(((reach.X + x - cover.X) + 0.5f) * picture.Width / cover.Width - 0.5f, 0.0f, picture.Width - 1.0f);
		column[x] = std::min((int)at, picture.Width - 1);
		column_weight[x] = at - column[x];
	}

	// The overlay's pixels each screen column and row blends from.
	OverlayTaps over_columns;
	OverlayTaps over_rows;
	if (overlay != nullptr) {
		over_columns = Overlay_Taps(reach.X, reach.Width, overlay->Origin.X, overlay->XScale, overlay->Region.X, overlay->Region.Width);
		over_rows = Overlay_Taps(reach.Y, reach.Height, overlay->Origin.Y, overlay->YScale, overlay->Region.Y, overlay->Region.Height);
	}

	SurfaceLock lock(dest);
	char * pixels = lock.As<char>();
	if (pixels == NULL) {
		return;
	}
	for (int y = 0; y < reach.Height; y++) {
		float const at = std::clamp(((reach.Y + y - cover.Y) + 0.5f) * picture.Height / cover.Height - 0.5f, 0.0f, picture.Height - 1.0f);
		int const top = std::min((int)at, picture.Height - 1);
		int const bottom = std::min(top + 1, picture.Height - 1);
		float const wy = at - top;
		unsigned char const * upper_row = &picture.Rgb[(std::size_t)top * picture.Width * 3];
		unsigned char const * lower_row = &picture.Rgb[(std::size_t)bottom * picture.Width * 3];
		unsigned short * row = (unsigned short *)(pixels + (reach.Y + y) * dest.Stride()) + reach.X;

		for (int x = 0; x < reach.Width; x++) {
			int const first = column[x] * 3;
			int const second = std::min(column[x] + 1, picture.Width - 1) * 3;
			float const wx = column_weight[x];
			float const dither = (BAYER[(reach.Y + y) & 3][(reach.X + x) & 3] + 0.5f) / 16.0f;

			// The overlay's colour times its opacity, and its opacity, blended from the four layout pixels around.
			float over[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			if (overlay != nullptr) {
				std::size_t const width = overlay->Region.Width;
				float const * const top_left = &overlay->Pixels[((std::size_t)over_rows.First[y] * width + over_columns.First[x]) * 4];
				float const * const top_right = &overlay->Pixels[((std::size_t)over_rows.First[y] * width + over_columns.Second[x]) * 4];
				float const * const bottom_left = &overlay->Pixels[((std::size_t)over_rows.Second[y] * width + over_columns.First[x]) * 4];
				float const * const bottom_right = &overlay->Pixels[((std::size_t)over_rows.Second[y] * width + over_columns.Second[x]) * 4];
				float const ox = over_columns.Weight[x];
				float const oy = over_rows.Weight[y];
				for (int index = 0; index < 4; index++) {
					over[index] = (top_left[index] * (1 - ox) + top_right[index] * ox) * (1 - oy) + (bottom_left[index] * (1 - ox) + bottom_right[index] * ox) * oy;
				}
			}

			int pixel = 0;
			for (int index = 0; index < 3; index++) {
				float const upper = upper_row[first + index] * (1 - wx) + upper_row[second + index] * wx;
				float const lower = lower_row[first + index] * (1 - wx) + lower_row[second + index] * wx;
				float const value = (upper * (1 - wy) + lower * wy) * (1 - over[3]) + over[index];
				int const level = std::min((int)((value + dither * step[index]) / step[index]), (255 >> left[index]));
				pixel |= level << shift[index];
			}
			row[x] = (unsigned short)pixel;
		}
	}
}


}


// A shape file read whole into memory, for art in archives the game does not keep loaded.
class LoadScreenClass::ShapeFile
{
	public:
		explicit ShapeFile(char const * name)
		{
			CCFileClass file(name);
			if (!file.Is_Available()) {
				DebugString("The loading screen shape %s is missing.\n", name);
				return;
			}

			int const size = file.Size();
			Data = Load_Alloc_Data(file);

			// A SHP file starts with a zero word, a size and a frame count, then 24 bytes per frame.
			short const * header = (short const *)Data;
			if (Data != NULL && (size < 8 || header[0] != 0 || header[1] <= 0 || header[2] <= 0 || header[3] <= 0 || size < 8 + header[3] * 24)) {
				DebugString("The loading screen shape %s is not a SHP file.\n", name);
				Release();
			}
		}

		~ShapeFile(void)
		{
			Release();
		}

		ShapeFile(ShapeFile const &) = delete;
		ShapeFile & operator=(ShapeFile const &) = delete;

		ShapeSet const * Get(void) const {return((ShapeSet const *)Data);}

	private:
		void Release(void)
		{
			if (Data != NULL) {
				TrueColour_Forget_Range(Data, 1);
				delete [] (char *)Data;
				Data = NULL;
			}
		}

		void * Data = NULL;
};


LoadScreenClass::LoadScreenClass(void)
{
}


LoadScreenClass::~LoadScreenClass(void)
{
}


/// <summary>
/// Draws the Yuri's Revenge loading screen for the scenario about to be read and shows it.
/// Call after the progress screen is initialized; the screen stays up until End.
/// </summary>
/// <param name="scenario">The scenario's file name, as MISSIONMD.INI names its section.</param>
/// <param name="ini">The scenario file's contents, for a match's map preview, or NULL.</param>
/// <param name="players">The number of players whose progress is shown.</param>
/// <returns>False, with nothing drawn, when the art for the mission or the local player's
/// country cannot be found.</returns>
bool LoadScreenClass::Begin(char const * scenario, CCINIClass const * ini, int players)
{
	End();

	if (HiddenSurface == NULL) {
		return(false);
	}

	Width = (HiddenSurface->Get_Width() == 640) ? 640 : 800;
	Height = (Width == 640) ? 480 : 600;

	// The layout fills the screen's height, or its width if that is less, at its own proportions.
	double const scale = std::min((double)HiddenSurface->Get_Width() / Width, (double)HiddenSurface->Get_Height() / Height);
	Shown = Point2D(std::max(1, (int)(Width * scale + 0.5)), std::max(1, (int)(Height * scale + 0.5)));
	Origin = Point2D((HiddenSurface->Get_Width() - Shown.X) / 2, (HiddenSurface->Get_Height() - Shown.Y) / 2);

	Mount_Art();

	Backdrop = std::make_unique<DSurface>(Width, Height);
	Screen = std::make_unique<DSurface>(Width, Height);
	Backdrop->Fill(0);

	Match = Session.Type != GAME_NORMAL;
	if (!(Match ? Begin_Match(scenario, ini, players) : Begin_Campaign(scenario, ini))) {
		End();
		return(false);
	}

	Finish_Hires_Picture();
	Screen->Blit_From(*Backdrop);
	HiddenSurface->Fill(0);
	auto const sides_start = std::chrono::steady_clock::now();
	Draw_Sides();
	DebugString("Loading screen: the sides beside the layout are %s, drawn in %d ms\n", Sides_Kind == SidesType::WidePicture ? "a widescreen picture" : Sides_Kind == SidesType::Blurred ? "a blurred copy of the picture" : Sides_Kind == SidesType::Black ? "black" : "not needed",
		(int)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - sides_start).count());
	Active = true;
	Present(Screen->Get_Rect());
	return(true);
}


/// <summary>
/// Loads a picture a mod supplies for a wide screen: a PNG or JPEG picture at 24-bit colour, a PCX picture, or a SHP shape drawn with a
/// palette file.
/// </summary>
/// <param name="name">The picture's file name; its extension picks the kind, and one that is none of .PNG, .JPG, .JPEG and .PCX is a SHP file.</param>
/// <param name="palette">The palette file a SHP picture is drawn with. The other kinds need none.</param>
/// <returns>The picture, or null when the name is empty or the picture or its palette cannot be read.</returns>
std::unique_ptr<RgbPictureType> LoadScreenClass::Load_Wide_Picture(std::string const & name, std::string const & palette)
{
	if (name.empty()) {
		return(nullptr);
	}

	std::unique_ptr<RgbPictureType> result = std::make_unique<RgbPictureType>();
	if (Ends_With_No_Case(name, ".PNG") || Ends_With_No_Case(name, ".JPG") || Ends_With_No_Case(name, ".JPEG")) {
		CCFileClass file(name.c_str());
		std::vector<unsigned char> bytes;
		result = (file.Is_Available() && Read_File_Bytes(file, bytes)) ? Decode_Rgb_Picture(bytes) : nullptr;
	} else {
		// A PCX picture or a SHP shape is read onto a surface, then taken from it as 8 bits for each colour.
		std::unique_ptr<Surface> picture;
		std::unique_ptr<ConvertClass> drawer;
		PaletteClass colours;
		if (Ends_With_No_Case(name, ".PCX")) {
			CCFileClass file(name.c_str());
			picture.reset(Read_PCX_File(file, &colours));
		} else {
			ShapeFile const shape(name.c_str());
			if (shape.Get() != NULL) {
				std::unique_ptr<DSurface> drawn = std::make_unique<DSurface>(shape.Get()->Get_Width(), shape.Get()->Get_Height());
				drawn->Fill(0);
				drawer = Load_Drawer(palette, *drawn);
				if (drawer != nullptr) {
					Draw_Shape(*drawn, *drawer, shape.Get(), 0, Point2D(0, 0), drawn->Get_Rect(), SHAPE_WIN_REL);
					picture = std::move(drawn);
				}
			}
		}

		if (picture != nullptr && picture->Get_Width() > 0 && picture->Get_Height() > 0) {
			result->Width = picture->Get_Width();
			result->Height = picture->Get_Height();
			result->Rgb.resize((std::size_t)result->Width * result->Height * 3);
			ChannelType const channel[3] = {
				Hicolor_Channel(DSurface::RedRight, DSurface::RedLeft),
				Hicolor_Channel(DSurface::GreenRight, DSurface::GreenLeft),
				Hicolor_Channel(DSurface::BlueRight, DSurface::BlueLeft)};
			SurfaceLock lock(*picture);
			unsigned char const * pixels = lock.As<unsigned char const>();
			if (pixels == NULL || (picture->Bytes_Per_Pixel() != 1 && picture->Bytes_Per_Pixel() != 2)) {
				result.reset();
			} else {
				for (int y = 0; y < result->Height; y++) {
					unsigned char const * row = pixels + (std::size_t)y * picture->Stride();
					for (int x = 0; x < result->Width; x++) {
						unsigned char * out = &result->Rgb[((std::size_t)y * result->Width + x) * 3];
						if (picture->Bytes_Per_Pixel() == 1) {
							RGBClass const & rgb = colours[row[x]];
							out[0] = (unsigned char)rgb.Get_Red();
							out[1] = (unsigned char)rgb.Get_Green();
							out[2] = (unsigned char)rgb.Get_Blue();
						} else {
							unsigned short const pixel = ((unsigned short const *)row)[x];
							for (int index = 0; index < 3; index++) {
								out[index] = (unsigned char)(((pixel >> channel[index].Shift) & channel[index].Max) * 255 / channel[index].Max);
							}
						}
					}
				}
			}
		} else {
			result.reset();
		}
	}

	if (result == nullptr) {
		DebugString("The widescreen loading picture %s cannot be read.\n", name.c_str());
	}
	return(result);
}


/// <summary>
/// Decides what fills the screen outside the layout, now that the layout's picture is drawn on the backdrop. A mod's widescreen picture,
/// when the screen is wider than the layout and the picture can be read, is drawn under the layout's picture region too, so the
/// two meet. Else, in the modern menu style, a blurred and darkened copy of the picture region is kept to fill the sides; in the
/// classic one the sides stay black.
/// </summary>
/// <param name="region">The layout's picture region, which the widescreen picture replaces and the blurred copy is made from.</param>
/// <param name="wide_picture">The mod's widescreen picture file name, or empty.</param>
/// <param name="wide_palette">The palette file for a SHP widescreen picture.</param>
void LoadScreenClass::Prepare_Sides(Rect const & region, std::string const & wide_picture, std::string const & wide_palette)
{
	SidesPicture.reset();
	Sides_Kind = SidesType::None;
	if (Origin.X <= 0 && Origin.Y <= 0) {
		return;
	}
	Sides_Kind = SidesType::Black;

	// The widescreen picture covers the whole screen; the layout shows the part of it beneath its own picture region. A picture the
	// size of the screen, 16:9, so has the stock 4:3 picture's place in the middle of it, as the layout draws it.
	if (Origin.X > 0) {
		SidesPicture = Load_Wide_Picture(wide_picture, wide_palette);
		if (SidesPicture != nullptr) {
			WideCover = Cover_Rect(Point2D(HiddenSurface->Get_Width(), HiddenSurface->Get_Height()), SidesPicture->Width, SidesPicture->Height);
			double const across = (double)Width / Shown.X;
			double const down = (double)Height / Shown.Y;
			Rect const placed((int)std::lround((WideCover.X - Origin.X) * across), (int)std::lround((WideCover.Y - Origin.Y) * down),
				(int)std::lround(WideCover.Width * across), (int)std::lround(WideCover.Height * down));
			std::unique_ptr<RgbPictureType> const reduced = Reduced_Picture(*SidesPicture, placed.Width);
			Draw_Picture(*Backdrop, placed, region, reduced != nullptr ? *reduced : *SidesPicture);
			Sides_Kind = SidesType::WidePicture;
			return;
		}
	}

	if (DeploymentConfig.LoadScreenSideFill && !Options.IsClassicMenus) {
		auto const blur_start = std::chrono::steady_clock::now();
		SidesPicture = Blurred_Copy(*Backdrop, region, DeploymentConfig.LoadScreenFillBlur, DeploymentConfig.LoadScreenFillBrightness);
		DebugString("Loading screen: the blurred copy was made in %d ms\n", (int)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - blur_start).count());
		if (SidesPicture != nullptr) {
			Sides_Kind = SidesType::Blurred;
		}
	}
}


void LoadScreenClass::Fill_Around_Picture(char const * picture_file)
{
	End();
	int width = 0;
	int height = 0;
	CCFileClass file(picture_file);
	if (HiddenSurface == NULL || !DeploymentConfig.LoadScreenSideFill || Options.IsClassicMenus || !Read_PCX_Size(file, width, height)) {
		return;
	}

	// The picture is centred, as Load_Title_Screen draws it, and the fill goes in the screen around it.
	Rect const picture((HiddenSurface->Get_Width() - width) / 2, (HiddenSurface->Get_Height() - height) / 2, width, height);
	if (picture.X <= 0 && picture.Y <= 0) {
		return;
	}
	Origin = picture.Top_Left();
	Shown = Point2D(width, height);
	SidesPicture = Blurred_Copy(*HiddenSurface, picture, DeploymentConfig.LoadScreenFillBlur, DeploymentConfig.LoadScreenFillBrightness);
	if (SidesPicture != nullptr) {
		Sides_Kind = SidesType::Blurred;
		Draw_Sides();
	}
}


bool LoadScreenClass::Sample_Side(bool left, int & red, int & green, int & blue) const
{
	if (HiddenSurface == NULL) {
		return(false);
	}
	int const first = left ? 0 : Origin.X + Shown.X;
	int const last = left ? Origin.X : HiddenSurface->Get_Width();
	return(last > first && Average_Colour(Rect(first, 0, last - first, HiddenSurface->Get_Height()), red, green, blue));
}


// The average colour of the part of the hidden surface in the area, from every fourth pixel across and down, each gun from 0 to 255.
// False when the area holds no pixel.
bool LoadScreenClass::Average_Colour(Rect const & area, int & red, int & green, int & blue) const
{
	if (HiddenSurface == NULL || HiddenSurface->Bytes_Per_Pixel() != 2) {
		return(false);
	}
	Rect const within = Intersect(area, HiddenSurface->Get_Rect());
	if (!within.Is_Valid() || within.Width <= 0 || within.Height <= 0) {
		return(false);
	}

	ChannelType const channel[3] = {
		Hicolor_Channel(DSurface::RedRight, DSurface::RedLeft),
		Hicolor_Channel(DSurface::GreenRight, DSurface::GreenLeft),
		Hicolor_Channel(DSurface::BlueRight, DSurface::BlueLeft)};
	long long sum[3] = {0, 0, 0};
	int count = 0;
	SurfaceLock lock(*HiddenSurface);
	char const * pixels = lock.As<char const>();
	if (pixels == NULL) {
		return(false);
	}
	for (int y = within.Y; y < within.Y + within.Height; y += 4) {
		unsigned short const * row = (unsigned short const *)(pixels + y * HiddenSurface->Stride());
		for (int x = within.X; x < within.X + within.Width; x += 4) {
			for (int index = 0; index < 3; index++) {
				sum[index] += ((row[x] >> channel[index].Shift) & channel[index].Max) * 255 / channel[index].Max;
			}
			count++;
		}
	}
	red = (int)(sum[0] / count);
	green = (int)(sum[1] / count);
	blue = (int)(sum[2] / count);
	return(true);
}


/// <summary>
/// Names the folders a loading picture's converted high-resolution copy is looked for in, best first. They are folders of
/// the user directory's HiRes/LoadScreens folder, so that a mod's art, which may reuse a stock picture's file name, is never
/// matched with the stock game's copy: the folder named after each active mod, the last mod first, or HiRes/LoadScreens itself
/// when no mod is active.
/// </summary>
std::vector<std::string> LoadScreenClass::Hires_Folders(void)
{
	std::string const base = Hires_Art_Folder("LoadScreens");
	std::vector<std::string> folders;
	std::vector<ModClass> const & mods = Active_Mods();
	for (auto mod = mods.rbegin(); mod != mods.rend(); ++mod) {
		folders.push_back(base + Mod_Folder_Own_Name(mod->Folder) + (char)std::filesystem::path::preferred_separator);
	}
	if (mods.empty()) {
		folders.push_back(base);
	}
	return(folders);
}


/// <summary>
/// Looks for a converted high-resolution copy of the layout's picture, a PNG named after the picture file in a folder Hires_Folders
/// gives, and keeps it to draw over the layout's picture at the screen's own resolution. Call right after the picture is drawn on the
/// backdrop, before any text is printed on it. A mod's widescreen picture is left to cover the area instead, as is a screen
/// hardly larger than the layout, where the copy shows no more.
/// </summary>
/// <param name="region">The part of the layout the picture covers.</param>
void LoadScreenClass::Find_Hires_Picture(Rect const & region)
{
	HiResPicture.reset();
	HiResFile.clear();
	HiResSize = Point2D(0, 0);
	Plain.reset();
	Overlay.reset();
	ShadeBoxes.clear();
	if (!DeploymentConfig.LoadScreenHiRes || Sides_Kind == SidesType::WidePicture || Shown.X * 5 < Width * 6) {
		return;
	}
	std::string const file_name = Hires_File_Name(PictureName);
	if (file_name.empty()) {
		return;
	}

	AutoTestHiresStage const staged;
	for (std::string const & folder : Hires_Folders()) {
		std::string const path = folder + file_name;
		RawFileClass file(path.c_str());
		std::vector<unsigned char> bytes;
		if (!file.Is_Available()) {
			continue;
		}
		std::unique_ptr<RgbPictureType> picture = Read_File_Bytes(file, bytes) ? Decode_Rgb_Picture(bytes) : nullptr;
		if (picture == nullptr) {
			DebugString("Loading screen: the high-resolution picture %s cannot be read.\n", path.c_str());
			continue;
		}

		// The copy has to be the same picture, enlarged, to line up with the layout's text.
		long long const wide = (long long)picture->Width * region.Height;
		long long const tall = (long long)picture->Height * region.Width;
		if (picture->Width < region.Width || std::llabs(wide - tall) * 100 > tall) {
			DebugString("Loading screen: the high-resolution picture %s is %dx%d, which does not fit the layout's %dx%d picture area.\n", path.c_str(), picture->Width, picture->Height, region.Width, region.Height);
			continue;
		}

		HiResFile = path;
		HiResSize = Point2D(picture->Width, picture->Height);
		HiResPicture = std::move(picture);
		PictureRegion = region;
		Plain = std::make_unique<DSurface>(Width, Height);
		Plain->Blit_From(*Backdrop);
		Overlay = std::make_unique<LayoutOverlayType>();
		Overlay->Region = region;
		Overlay->Origin = Origin;
		Overlay->XScale = (double)Shown.X / Width;
		Overlay->YScale = (double)Shown.Y / Height;
		Overlay->Pixels.assign((std::size_t)region.Width * region.Height * 4, 0.0f);
		DebugString("Loading screen: the picture %s is drawn from %s, %dx%d, at the screen's resolution\n", PictureName.c_str(), path.c_str(), HiResSize.X, HiResSize.Y);
		return;
	}
	DebugString("Loading screen: the picture %s has no high-resolution copy named %s\n", PictureName.c_str(), file_name.c_str());
}


/// <summary>
/// Darkens the layout's picture behind text, as Shade does, and, when the picture has a high-resolution copy, the same box
/// of it, so that the copy shows the text as dark a ground as the layout does.
/// </summary>
void LoadScreenClass::Shade_Picture(Rect const & area)
{
	Shade(*Backdrop, area);
	if (Plain != nullptr) {
		Shade(*Plain, area);
		ShadeBoxes.push_back(Shade_Box(area));
	}
}


/// <summary>
/// Gets the high-resolution copy ready to draw, once the layout is finished: sized down to the screen when it is much larger, which
/// averages its pixels rather than skipping through them, and darkened in each box the layout's text darkened.
/// </summary>
void LoadScreenClass::Finish_Hires_Picture(void)
{
	if (HiResPicture == nullptr) {
		return;
	}
	double const xscale = (double)Shown.X / Width;
	double const yscale = (double)Shown.Y / Height;
	PictureCover = Rect(Origin.X + (int)std::lround(PictureRegion.X * xscale), Origin.Y + (int)std::lround(PictureRegion.Y * yscale),
		(int)std::lround(PictureRegion.Width * xscale), (int)std::lround(PictureRegion.Height * yscale));
	std::unique_ptr<RgbPictureType> reduced = Reduced_Picture(*HiResPicture, PictureCover.Width);
	if (reduced != nullptr) {
		HiResPicture = std::move(reduced);
	}

	// A box is darkened the way the surface is: each colour keeps the share the shade leaves.
	unsigned int const keep = 255 - (TEXT_SHADE * 255) / 100;
	RgbPictureType & picture = *HiResPicture;
	for (Rect const & box : ShadeBoxes) {
		Rect const inside = Intersect(box, PictureRegion);
		if (!inside.Is_Valid() || inside.Width <= 0 || inside.Height <= 0) {
			continue;
		}
		int const left = (inside.X - PictureRegion.X) * picture.Width / PictureRegion.Width;
		int const right = std::min(picture.Width, ((inside.X + inside.Width - PictureRegion.X) * picture.Width + PictureRegion.Width - 1) / PictureRegion.Width);
		int const top = (inside.Y - PictureRegion.Y) * picture.Height / PictureRegion.Height;
		int const bottom = std::min(picture.Height, ((inside.Y + inside.Height - PictureRegion.Y) * picture.Height + PictureRegion.Height - 1) / PictureRegion.Height);
		for (int y = top; y < bottom; y++) {
			for (int x = left * 3; x < right * 3; x++) {
				unsigned char & value = picture.Rgb[(std::size_t)y * picture.Width * 3 + x];
				value = (unsigned char)((value * keep) / 255);
			}
		}
	}
	ShadeBoxes.clear();
}


/// <summary>
/// Draws the high-resolution copy of the layout's picture over the part of the screen the area of the layout reaches, with the layout's
/// own text and marks, the pixels that are not plain picture, enlarged smoothly over it.
/// </summary>
void LoadScreenClass::Draw_Hires_Picture(Rect const & area)
{
	if (HiResPicture == nullptr || Overlay == nullptr || Plain == nullptr) {
		return;
	}
	Rect const part = Intersect(area, PictureRegion);
	if (!part.Is_Valid() || part.Width <= 0 || part.Height <= 0) {
		return;
	}
	Update_Overlay(*Overlay, *Screen, *Plain, part);

	// The same screen pixels Blit_Smooth wrote for the area.
	double const xscale = (double)Shown.X / Width;
	double const yscale = (double)Shown.Y / Height;
	Rect const clip(Origin.X + (int)(part.X * xscale) - 1, Origin.Y + (int)(part.Y * yscale) - 1, (int)((part.Width + 1) * xscale) + 3, (int)((part.Height + 1) * yscale) + 3);
	Draw_Picture(*HiddenSurface, PictureCover, clip, *HiResPicture, Overlay.get());
}


bool LoadScreenClass::Sample_Picture(bool left, int & red, int & green, int & blue) const
{
	if (HiResPicture == nullptr) {
		return(false);
	}

	// A small square near the bottom corner of the picture area, where the layout prints nothing.
	double const xscale = (double)Shown.X / Width;
	double const yscale = (double)Shown.Y / Height;
	int const x = PictureRegion.X + PictureRegion.Width * (left ? 4 : 96) / 100;
	int const y = PictureRegion.Y + PictureRegion.Height * 96 / 100;
	return(Average_Colour(Rect(Origin.X + (int)((x - 12) * xscale), Origin.Y + (int)((y - 12) * yscale), (int)(24 * xscale), (int)(24 * yscale)), red, green, blue));
}


/// <summary>
/// Draws what Prepare_Sides decided on the hidden surface, outside the layout, once for the loading screen.
/// The widescreen picture is drawn over the whole screen, since the layout is drawn over it after.
/// </summary>
void LoadScreenClass::Draw_Sides(void)
{
	if (SidesPicture == nullptr) {
		return;
	}
	Point2D const screen(HiddenSurface->Get_Width(), HiddenSurface->Get_Height());

	if (Sides_Kind == SidesType::WidePicture) {
		std::unique_ptr<RgbPictureType> const reduced = Reduced_Picture(*SidesPicture, WideCover.Width);
		Draw_Picture(*HiddenSurface, WideCover, HiddenSurface->Get_Rect(), reduced != nullptr ? *reduced : *SidesPicture);
		return;
	}
	if (Sides_Kind != SidesType::Blurred) {
		return;
	}

	// The blurred copy is drawn only in the bars, to leave the layout's own area to the layout.
	Rect const cover = Cover_Rect(screen, SidesPicture->Width, SidesPicture->Height);
	Rect const bars[4] = {
		Rect(0, 0, Origin.X, screen.Y),
		Rect(Origin.X + Shown.X, 0, screen.X - (Origin.X + Shown.X), screen.Y),
		Rect(0, 0, screen.X, Origin.Y),
		Rect(0, Origin.Y + Shown.Y, screen.X, screen.Y - (Origin.Y + Shown.Y))};
	for (Rect const & bar : bars) {
		if (bar.Width > 0 && bar.Height > 0) {
			Draw_Picture(*HiddenSurface, cover, bar, *SidesPicture);
		}
	}
}


/// <summary>
/// Mounts the loading archives LOADMD.MIX and LOAD.MIX, which hold the loading art, until End releases them. Both hold
/// pictures of the same names for each game's missions, and the first mounted is searched first.
/// </summary>
/// <param name="red_alert_2">True to find Red Alert 2's pictures ahead of Yuri's Revenge's.</param>
void LoadScreenClass::Mount_Art(bool red_alert_2)
{
	LoadMix = Mount(red_alert_2 ? "LOAD.MIX" : "LOADMD.MIX");
	BaseLoadMix = Mount(red_alert_2 ? "LOADMD.MIX" : "LOAD.MIX");
}


/// <summary>
/// Draws a campaign mission's loading picture. The 640 by 480 picture uses its side's loading palette; the 800 by 600
/// picture uses the palette the mission names.
/// </summary>
/// <param name="picture">The picture's SHP file name, as the mission's entry names it.</param>
/// <param name="palette">The 800 by 600 picture's palette file name.</param>
/// <param name="small">True for the 640 by 480 picture, false for the 800 by 600 one.</param>
/// <param name="mission">The mission's own INI, which picks the 640 by 480 side palette, or NULL.</param>
/// <param name="surface">The surface the picture is drawn upon.</param>
/// <param name="at">Where the picture's top left corner goes on the surface.</param>
/// <returns>Returns with false, and nothing drawn, when the picture name is empty or the picture or its palette cannot be read.</returns>
bool LoadScreenClass::Draw_Campaign_Picture(std::string const & picture, std::string const & palette, bool small, CCINIClass const * mission, Surface & surface, Point2D at)
{
	if (picture.empty()) {
		return(false);
	}

	ShapeFile const shape(picture.c_str());
	std::unique_ptr<ConvertClass> const picture_drawer = small
		? Load_Drawer(Campaign_Is_Allied(mission) ? "LDSCRNA.PAL" : "LDSCRNS.PAL", surface)
		: Load_Drawer(palette, surface);
	if (shape.Get() == NULL || picture_drawer == nullptr) {
		return(false);
	}

	Draw_Shape(surface, *picture_drawer, shape.Get(), 0, at, surface.Get_Rect(), SHAPE_WIN_REL);
	return(true);
}


/// <summary>
/// Gives the size of a campaign mission's picture on the loading screen, which is the screen's width and the height
/// between the title bar and the strip.
/// </summary>
/// <param name="small">True for the 640 by 480 layout, false for the 800 by 600 layout.</param>
/// <returns>Returns with the picture's width and height.</returns>
Point2D LoadScreenClass::Campaign_Picture_Size(bool small)
{
	return(Point2D(small ? 640 : 800, (small ? 480 : 600) - STRIP_HEIGHT * 2));
}


// The section of MISSIONMD.INI whose keys count for every mission that does not set them itself (Phobos).
static char const * const DEFAULTS = "Defaults";

// The name, or the other one when no file has the name.
static std::string Named_File_Or(std::string const & name, std::string const & other)
{
	return(other.empty() || (!name.empty() && CCFileClass(name.c_str()).Is_Available()) ? name : other);
}


bool LoadScreenClass::Begin_Campaign(char const * map, CCINIClass const * mission)
{
	CCFileClass database(DeploymentConfig.MissionFile.c_str());
	if (!database.Is_Available()) {
		return(false);
	}
	CCINIClass ini;
	ini.Load(database, false);
	std::string const section = Mission_Database_Section(ini, map);
	char const * const scenario = section.c_str();

	bool const small = (Width == 640);

	Rect const title(0, 0, Width, STRIP_HEIGHT);
	Rect const art(0, STRIP_HEIGHT, Width, Height - STRIP_HEIGHT * 2);
	Rect const strip(0, Height - STRIP_HEIGHT, Width, STRIP_HEIGHT);

	// The modern style draws the title bar and the strip itself at the screen's resolution, with the message.
	std::string const message = ini.Get_String(scenario, "LSLoadMessage");
	std::string const message_text = message.empty() ? std::string() : Fetch_String_UTF8(message.c_str());
	bool const native_bars = Native_Bars_Wanted();

	if (!native_bars) {
		ShapeFile const title_bar(small ? "TTLBR640.SHP" : "TTLBR800.SHP");
		std::unique_ptr<ConvertClass> const title_drawer = Load_Drawer("LDSCRN.PAL", *Backdrop);
		if (title_bar.Get() != NULL && title_drawer != nullptr) {
			Draw_Shape(*Backdrop, *title_drawer, title_bar.Get(), 0, title.Top_Left(), Backdrop->Get_Rect(), SHAPE_WIN_REL);
		}
	}

	// A mission with no picture returns false here, and Begin then leaves the game's own loading backdrop in place.
	// The [Defaults] section gives a picture and a palette for one that is not named or missing (Phobos).
	PictureName = Named_File_Or(ini.Get_String(scenario, small ? "LS640BkgdName" : "LS800BkgdName"), ini.Get_String(DEFAULTS, small ? "DefaultLS640BkgdName" : "DefaultLS800BkgdName"));
	std::string const palette = Named_File_Or(ini.Get_String(scenario, "LS800BkgdPal"), ini.Get_String(DEFAULTS, "DefaultLS800BkgdPal"));
	if (!Draw_Campaign_Picture(PictureName, palette, small, mission, *Backdrop, art.Top_Left())) {
		return(false);
	}
	Prepare_Sides(art, ini.Get_String(scenario, "LSWideBkgdName"), ini.Get_String(scenario, "LSWideBkgdPal"));
	Find_Hires_Picture(art);

	ShapeFile const strip_art(small ? "SPLDBRS.SHP" : "SPLDBRL.SHP");
	BarDrawer = Load_Drawer("SPLDBR.PAL", *Backdrop);
	if (!native_bars && strip_art.Get() != NULL && BarDrawer != nullptr) {
		Draw_Shape(*Backdrop, *BarDrawer, strip_art.Get(), 0, strip.Top_Left(), Backdrop->Get_Rect(), SHAPE_WIN_REL);
	}
	BarShape = std::make_unique<ShapeFile>("SPLDBR.SHP");
	BarPos = strip.Top_Left() + Point2D(small ? 84 : 164, 7);

	// Only a campaign with CD=0 prints in the Allied colour; the stock campaigns all have CD=2. Under Ares rules the
	// mission ID picks the colour instead, and a LoadScreenText.Color naming a known scheme overrides either.
	bool const allied = Scen->Campaign == CAMPAIGN_NONE || Campaigns[Scen->Campaign]->CDNumber == 0;
	std::string scheme = allied ? "AlliedLoad" : "SovietLoad";
	if (Are_Ares_Rules()) {
		scheme = LoadScreenRules::Ares_Campaign_Scheme(map);
		if (scheme == "YuriLoad") {
			scheme = LoadScreenRules::Yuri_Load_Scheme(Fetch_Scheme_Index_By_Name("YuriLoad") >= 0);
		}
	}
	std::string const mission_scheme = ini.Get_String(scenario, "LoadScreenText.Color");
	if (!mission_scheme.empty() && Fetch_Scheme_Index_By_Name(mission_scheme.c_str()) >= 0) {
		scheme = mission_scheme;
	}
	RGBClass const color = Scheme_Text_Color(Fetch_Scheme_By_Name(scheme.c_str()));

	Native.Begin(Campaign_Is_Allied(mission) ? LoadNativeUI::Tint::Allied : Tint_Of_Scheme(scheme), native_bars, false, Origin, Shown, Point2D(Width, Height), Text_Image);
	if (native_bars) {
		ShapeSet const * bar = BarShape->Get();
		Rect const frame = bar != NULL ? bar->Get_Rect(0) : Rect(0, 0, small ? 376 : 456, 5);
		int const row = std::max(frame.Height + 6, Text_Font().Get_Height()) + 4;
		Native.Set_Title(title, title.Top_Left() + NATIVE_TITLE_TEXT_AT, message_text, Native_Colour(color));
		Native.Set_Strip(strip, Centred_Bar_Box(frame, BarPos.X + 5, BarPos.Y, row));
	} else if (!message_text.empty()) {
		Print_Text(message_text, *Backdrop, title.Top_Left() + TITLE_TEXT_AT, color);
	}

	std::string const briefing = ini.Get_String(scenario, "LSLoadBriefing");
	if (!briefing.empty()) {
		auto const place = [&](std::string const & key) {return(ini.Get_Int(scenario, key.c_str(), ini.Get_Int(DEFAULTS, ("Default" + key).c_str())));};
		std::string const size = small ? "LS640" : "LS800";
		Point2D const at = art.Top_Left() + Point2D(place(size + "BriefLocX"), place(size + "BriefLocY"));
		std::vector<std::string> const lines = Wrap_Text(Fetch_String_UTF8(briefing.c_str()), BRIEFING_WIDTH);
		Shade_Picture(Rect(at.X, at.Y, Widest_Line(lines), Text_Font().Get_Height() * (int)lines.size()));
		Print_Lines(lines, *Backdrop, at, color);
		CampaignBriefing = true;
	}
	return(true);
}


static void Play_Loading_Theme(char const * name)
{
	ThemeType const theme = Theme.From_Name(name);
	if (theme == THEME_NONE) {
		DebugString("Loading screen: the theme %s is not in the theme list\n", name);
		return;
	}
	DebugString("Loading screen: playing the theme %s\n", name);
	Theme.Play_Song(theme);
}


/// <summary>
/// Plays the loading theme of the local player's country, else of the country's side, while a
/// match's loading screen is up. A match with neither theme, or a player watching, leaves the
/// music as it was.
/// </summary>
void LoadScreenClass::Play_Theme(void)
{
	if (!Active || !Match || Session.Players.Count() == 0 || Session.Players[0]->Player.IsObserver) {
		return;
	}
	int const country = Session.Players[0]->Player.House;
	if (country < 0 || country >= HouseTypes.Count()) {
		return;
	}
	HouseTypeClass const * type = HouseTypes[country];
	std::string name = type->LoadingTheme;
	if (name.empty() && type->Side != SIDE_NONE && type->Side < Sides.Count()) {
		name = Sides[type->Side]->LoadingTheme;
	}
	if (name.empty()) {
		return;
	}
	Play_Loading_Theme(name.c_str());
}


void LoadScreenClass::Play_Start_Theme(std::string const & name)
{
	if (!name.empty()) {
		if (stricmp(name.c_str(), "none") != 0) {
			Play_Loading_Theme(name.c_str());
		}
		return;
	}
	// gamemd plays this theme while any scenario loads (Start_Scenario, 0x683AB0).
	ThemeType const theme = Theme.From_Name("LOADING");
	if (theme != THEME_NONE) {
		Theme.Play_Song(theme);
	}
}


/// Finds the picture a Cooperative match shows on a map that COOPCAMPMD.INI lists, as gamemd does
/// (LoadProgressManager::Draw, 0x553311 to 0x5533C0).
/// </summary>
/// <param name="scenario">The scenario's file name. A listed map name matches when it begins the file name.</param>
/// <param name="picture">Receives the campaign's CampaignLoadScreen.</param>
/// <param name="palette">Receives the campaign's CampaignLoadScreenPallet.</param>
/// <returns>Returns with false when the match is not Cooperative, no campaign lists the map, or the first campaign
/// that lists it leaves either name empty.</returns>
static bool Coop_Picture(char const * scenario, std::string & picture, std::string & palette)
{
	if (scenario == NULL || !MPMode_Has_Current() || MPMode_Current().Kind != MPModeKind::Cooperative) {
		return(false);
	}

	CCFileClass file("COOPCAMPMD.INI");
	if (!file.Is_Available()) {
		return(false);
	}
	CCINIClass ini;
	ini.Load(file, false);

	int const campaigns = ini.Entry_Count("Campaigns");
	for (int index = 0; index < campaigns; index++) {
		std::string const section = ini.Get_String("Campaigns", ini.Get_Entry("Campaigns", index));
		int const maps = ini.Get_Int(section.c_str(), "NumberOfCampaignMaps", 0);
		for (int map = 1; map <= maps; map++) {
			char key[16];
			std::snprintf(key, sizeof(key), "Map%d", map);
			std::string const list = ini.Get_String(section.c_str(), key);

			// Each Map entry holds up to three names, one per difficulty.
			std::vector<std::string> const names = Split_Parts(list, ',');
			for (size_t slot = 0; slot < names.size() && slot < 3; slot++) {
				std::string const & name = names[slot];
				if (!name.empty() && Starts_With_No_Case(scenario, name)) {
					picture = ini.Get_String(section.c_str(), "CampaignLoadScreen");
					palette = ini.Get_String(section.c_str(), "CampaignLoadScreenPallet");
					return(!picture.empty() && !palette.empty());
				}
			}
		}
	}
	return(false);
}


bool LoadScreenClass::Begin_Match(char const * scenario, CCINIClass const * ini, int players)
{
	if (Session.Players.Count() == 0) {
		return(false);
	}

	NodeNameType const * local = Session.Players[0];
	bool const observer = local->Player.IsObserver;
	int const country = local->Player.House;
	HouseTypeClass const * type = (!observer && country >= 0 && country < HouseTypes.Count()) ? HouseTypes[country] : NULL;

	// A country's own File.LoadScreen replaces the stock picture; without one only the stock countries have art.
	bool const custom = type != NULL && !type->LoadScreenFile.empty();
	if (!observer && !custom && (country < 0 || country >= (int)ARRAY_SIZE(COUNTRY_ART))) {
		return(false);
	}
	CountryArtType const & stock = observer ? OBSERVER_ART : COUNTRY_ART[std::clamp(country, 0, (int)ARRAY_SIZE(COUNTRY_ART) - 1)];
	MatchLayoutType const & layout = (Width == 640) ? MATCH_640 : MATCH_800;

	// A Cooperative campaign's picture has one size, which gamemd draws at either screen width.
	std::string palette = stock.Palette;
	if (!Coop_Picture(scenario, PictureName, palette)) {
		if (custom) {
			PictureName = type->LoadScreenFile;
			if (!type->LoadScreenPalette.empty()) {
				palette = type->LoadScreenPalette;
			}
		} else {
			char picture[32];
			std::snprintf(picture, sizeof(picture), "LS%d%s.SHP", Width, stock.Picture);
			PictureName = picture;
		}
	}

	ShapeFile const shape(PictureName.c_str());
	std::unique_ptr<ConvertClass> const drawer = Load_Drawer(palette, *Backdrop);
	if (shape.Get() == NULL || drawer == nullptr) {
		return(false);
	}
	Draw_Shape(*Backdrop, *drawer, shape.Get(), 0, Point2D(0, 0), Backdrop->Get_Rect(), SHAPE_WIN_REL);
	Prepare_Sides(Backdrop->Get_Rect(), type != NULL ? type->LoadScreenWideFile : std::string(), type != NULL ? type->LoadScreenWidePalette : std::string());
	Find_Hires_Picture(Backdrop->Get_Rect());

	PreviewBox = layout.Preview;
	if (ini != NULL && !Scen->IsRandom && ini->Is_Present("Preview")) {
		Preview = std::make_unique<MapPreviewClass>();
		if (Preview->Read_INI(*ini) && Preview->Get_Preview_Surface() != NULL) {
			Draw_Preview();
		} else {
			Preview.reset();
		}
	}

	// Allied countries print in the Allied colour and every other side's in the Soviet one, unless the country names a scheme.
	// Under Ares rules Yuri's side prints in YuriLoad, or Purple when [Colors] has no YuriLoad.
	char const * scheme = "LightGrey";
	if (!observer) {
		scheme = (country < HouseTypes.Count() && HouseTypes[country]->Side == SIDE_FIRST) ? "AlliedLoad" : "SovietLoad";
		if (Are_Ares_Rules() && country >= 0 && country < HouseTypes.Count() && HouseTypes[country]->Side == SIDE_THIRD) {
			scheme = LoadScreenRules::Yuri_Load_Scheme(Fetch_Scheme_Index_By_Name("YuriLoad") >= 0);
		}
		if (type != NULL && !type->LoadScreenColor.empty() && Fetch_Scheme_Index_By_Name(type->LoadScreenColor.c_str()) >= 0) {
			scheme = type->LoadScreenColor.c_str();
		}
	}
	RGBClass const color = Scheme_Text_Color(Fetch_Scheme_By_Name(scheme));

	// A label the country sets replaces the stock one; a country with a picture of its own and no label shows none.
	auto label = [&](std::string const & own, char const * fallback) -> std::string {
		if (!own.empty()) {
			return(Fetch_String_UTF8(own.c_str()));
		}
		return(custom || fallback == NULL ? std::string() : Fetch_String_UTF8(fallback));
	};

	LoadNativeUI::Tint tint = LoadNativeUI::Tint::Allied;
	if (type != NULL && type->Side != SIDE_FIRST) {
		tint = type->Side == SIDE_THIRD ? LoadNativeUI::Tint::Yuri : LoadNativeUI::Tint::Soviet;
	}
	Native.Begin(tint, Native_Bars_Wanted(), Native_Flags_Wanted(), Origin, Shown, Point2D(Width, Height), Text_Image);

	std::string const name = label(type != NULL ? type->LoadScreenName : std::string(), stock.Name);
	int const name_width = Text_Width(name);
	Point2D const name_at(layout.CountryName.X + layout.CountryName.Width - name_width, layout.CountryName.Y);
	Shade_Picture(Rect(name_at.X, name_at.Y, name_width, Text_Font().Get_Height()));
	Print_Text(name, *Backdrop, name_at, color);

	std::string const special = label(type != NULL ? type->LoadScreenSpecialName : std::string(), stock.Special);
	if (!special.empty()) {
		Print_Text(Capitals(special), *Backdrop, layout.Special, RGBClass(0, 0, 0));
	}

	std::string const brief_text = label(type != NULL ? type->LoadScreenBrief : std::string(), stock.Brief);
	if (!brief_text.empty()) {
		// A Cooperative match at the 800 layout starts the country's text higher, to fit the campaign picture.
		Rect brief = layout.Brief;
		if (Width != 640 && MPMode_Is_Cooperative()) {
			brief.Y = COOP_BRIEF_TOP_800;
		}

		std::vector<std::string> const lines = Wrap_Text(brief_text, brief.Width);
		Shade_Picture(Rect(brief.X, brief.Y, brief.Width, Text_Font().Get_Height() * (int)lines.size()));
		Print_Lines(lines, *Backdrop, brief.Top_Left(), color);
	}

	std::string const loading = Fetch_String_UTF8("GUI:LoadingEx");
	Shade_Picture(Rect(layout.Loading.X, layout.Loading.Y, Text_Width(loading), Text_Font().Get_Height()));
	Print_Text(loading, *Backdrop, layout.Loading, color);

	BarShape = std::make_unique<ShapeFile>("PROGBARM.SHP");
	BarPos = layout.Rows;
	RowWidth = layout.RowWidth;
	Draw_Rows(players);
	return(true);
}


// Draws the map's preview on a black box, enlarged or reduced to fit it and centred in it.
void LoadScreenClass::Draw_Preview(void)
{
	Surface const & picture = *Preview->Get_Preview_Surface();
	if (picture.Get_Width() <= 0 || picture.Get_Height() <= 0) {
		return;
	}

	// The scale is kept in thousandths, as Yuri's Revenge keeps it.
	int const scale = std::min(PreviewBox.Width * 1000 / picture.Get_Width(), PreviewBox.Height * 1000 / picture.Get_Height());
	int const width = picture.Get_Width() * scale / 1000;
	int const height = picture.Get_Height() * scale / 1000;
	PreviewArea = Rect(PreviewBox.X + (PreviewBox.Width - width) / 2, PreviewBox.Y + (PreviewBox.Height - height) / 2, width, height);

	Backdrop->Fill_Rect(PreviewBox, 0);
	Blit_Stretched(*Backdrop, PreviewArea, picture);
}


static double Progress_Fraction(ProgressScreenClass const & progress, int index)
{
	double fraction = progress.Get_Current_Progress(index);
	if (!(fraction > 0.0)) {
		fraction = 0.0;
	}
	return(std::min(fraction, 1.0));
}


// Draws each player's row: an outline in the player's colour for the bar, the flag, and the name.
void LoadScreenClass::Draw_Rows(int players)
{
	ShapeSet const * shape = BarShape->Get();
	if (shape == NULL) {
		return;
	}
	Rect const frame = shape->Get_Rect(0);

	// Every row is laid out for the size of the American flag, whatever flag it shows.
	FlagType const reference = Load_Flag(FLAGS[0]);
	int const flag_width = reference.Picture != nullptr ? reference.Picture->Get_Width() : 0;
	int const flag_height = reference.Picture != nullptr ? reference.Picture->Get_Height() : 0;
	int const font_height = Text_Font().Get_Height();

	Rows = std::min(players, Session.Players.Count());
	RowHeight = std::max({frame.Height + 6, flag_height, font_height}) + 4;

	for (int index = 0; index < Rows; index++) {
		NodeNameType const * node = Session.Players[index];
		RGBClass const color = Scheme_Text_Color(Player_Scheme(node));
		int const top = BarPos.Y + RowHeight * index;

		Rect const box = Centred_Bar_Box(frame, BarPos.X + 5, top, RowHeight);
		if (!Native.Draws_Bars()) {
			Backdrop->Draw_Rect(box, DSurface::Build_Hicolor_Pixel(color));
		}

		char const * flag_name = NULL;
		if (node->Player.IsObserver) {
			flag_name = "OBSI.PCX";
		} else {
			flag_name = Country_Flag_File(node->Player.House);
		}
		Point2D const flag_at(BarPos.X + frame.Width + 21, top + (RowHeight - flag_height) / 2);

		// The modern style enlarges the flag's picture itself at the screen's resolution; else it is enlarged with the layout.
		FlagType const flag = Load_Flag(flag_name);
		PixelScale::Image native_flag = Native.Draws_Flags() ? Flag_Image(flag) : PixelScale::Image();
		if (native_flag.Is_Empty()) {
			Draw_Flag(*Backdrop, flag_at, flag);
		}

		Point2D const name_at(flag_at.X + flag_width + 10, top + (RowHeight - font_height) / 2);
		Rect const clip(0, 0, BarPos.X + RowWidth - 3, Height);
		if (!Native.Draws_Bars()) {
			Print_Text(Session.Shown_Seat_Name(node), *Backdrop, name_at, color, clip);
		}
		Native.Add_Row(Rect(BarPos.X, top + 1, RowWidth, RowHeight - 2), box, flag_at, std::move(native_flag),
			Rect(name_at.X, name_at.Y, clip.Width - name_at.X, font_height), Session.Shown_Seat_Name(node), Native_Colour(color));
	}
}


/// <summary>
/// Draws the progress bar for how much of the scenario has been read, or for a match a bar for
/// each player.
/// </summary>
void LoadScreenClass::Draw_Progress(ProgressScreenClass const & progress)
{
	if (!Active || BarShape == nullptr || BarShape->Get() == NULL) {
		return;
	}
	if (Match) {
		Draw_Match_Progress(progress);
	} else {
		Draw_Campaign_Progress(progress);
	}
}


void LoadScreenClass::Draw_Campaign_Progress(ProgressScreenClass const & progress)
{
	if (BarDrawer == nullptr && !Native.Draws_Bars()) {
		return;
	}

	ShapeSet const * shape = BarShape->Get();
	Rect const frame = shape->Get_Rect(0);

	// The bar is centred in a row as tall as the text beside it, though no text is printed.
	int const row = std::max(frame.Height + 6, Text_Font().Get_Height()) + 4;
	Rect const box = Centred_Bar_Box(frame, BarPos.X + 5, BarPos.Y, row);
	Point2D const at(box.X + 3, box.Y + 3);

	double const fraction = Progress_Fraction(progress, 0);

	Rect const strip(0, Height - STRIP_HEIGHT, Width, STRIP_HEIGHT);
	Screen->Blit_From(strip, *Backdrop, strip);

	Native.Set_Fraction(0, fraction);
	Rect const bar(at.X, at.Y, (int)(frame.Width * fraction), frame.Height);
	if (bar.Width > 0 && !Native.Draws_Bars()) {
		Draw_Shape(*Screen, *BarDrawer, shape, 0, Point2D(0, 0), bar, SHAPE_WIN_REL);
	}
	Present(strip);
}


void LoadScreenClass::Draw_Match_Progress(ProgressScreenClass const & progress)
{
	ShapeSet const * shape = BarShape->Get();
	Rect const frame = shape->Get_Rect(0);
	int const rows = std::min({Rows, (int)progress.PlayerCount, Session.Players.Count()});

	Rect const area(BarPos.X, BarPos.Y, RowWidth, RowHeight * Rows);
	Screen->Blit_From(area, *Backdrop, area);

	for (int index = 0; index < rows; index++) {
		ColorScheme const * scheme = Player_Scheme(Session.Players[index]);
		double const fraction = Progress_Fraction(progress, index);
		Native.Set_Fraction(index, fraction);
		if (Native.Draws_Bars() || scheme == NULL || scheme->Converter == NULL) {
			continue;
		}

		Rect const box = Centred_Bar_Box(frame, BarPos.X + 5, BarPos.Y + RowHeight * index, RowHeight);
		Rect const bar(box.X + 3, box.Y + 3, (int)(frame.Width * fraction), frame.Height);
		if (bar.Width > 0) {
			Draw_Shape(*Screen, *scheme->Converter, shape, 0, Point2D(0, 0), bar, SHAPE_WIN_REL);
		}
	}
	Present(area);
}


/// <summary>
/// Marks where each house starts on a match's map preview, in the house's colour. Call once the
/// houses have their start positions. With mark_houses off the preview's own marks are blacked out and none are drawn,
/// so the picture tells nothing of where anyone starts.
/// </summary>
void LoadScreenClass::Show_Start_Positions(bool mark_houses)
{
	if (!Active || Preview == nullptr || TacticalMap == NULL) {
		return;
	}

	// The preview spans the map's radar area: two pixels for each cell across, one down.
	int left = 10000;
	int top = 10000;
	Map.Reset_Iterator();
	for (CellClass * cell = Map.Iterate(); cell != NULL; cell = Map.Iterate()) {
		if (Map.In_Radar(cell->CellID)) {
			int x;
			int y;
			TacticalMap->Lepton_To_Map_Pixel(Coord(cell->CellID).X, Coord(cell->CellID).Y, x, y);
			left = std::min(left, x / ISO_TILE_PIXEL_W);
			top = std::min(top, y / ISO_TILE_PIXEL_H);
		}
	}
	auto preview_pixel = [&](Cell const & cell) {
		int x;
		int y;
		TacticalMap->Lepton_To_Map_Pixel(Coord(cell).X, Coord(cell).Y, x, y);
		return(Point2D((x / ISO_TILE_PIXEL_W - left) * 2, y / ISO_TILE_PIXEL_H - top));
	};

	// The marks a preview carries for the first start positions are blacked out, as Yuri's
	// Revenge does: one for each of the first eight waypoints that is set, counted from 0, so a
	// gap among them leaves the last ones marked.
	Surface & picture = *Preview->Get_Preview_Surface();
	int marked = 0;
	for (int waypoint = 0; waypoint < 8; waypoint++) {
		if (Scen->Is_Valid_Waypoint(waypoint)) {
			marked++;
		}
	}
	for (int waypoint = 0; waypoint < marked; waypoint++) {
		if (Scen->Is_Valid_Waypoint(waypoint)) {
			Point2D const pixel = preview_pixel(Scen->Get_Waypoint_Cell(waypoint));
			picture.Fill_Rect(Rect(pixel.X - 1, pixel.Y - 1, 4, 4), 0);
		}
	}
	Draw_Preview();

	ShapeFile const marker("MMPB.SHP");
	for (int index = 0; mark_houses && index < Houses.Count() && marker.Get() != NULL; index++) {
		HouseClass const * house = Houses[index];
		if (house->IsObserver || house->SpawnWaypoint < 0 || house->Scheme < 0 || house->Scheme >= ColorSchemes.Count()) {
			continue;
		}
		LightConvertClass * drawer = ColorSchemes[House_Display_Scheme(house)]->Converter;
		if (drawer == NULL) {
			continue;
		}

		Point2D const pixel = preview_pixel(Scen->Get_Waypoint_Cell(house->SpawnWaypoint));
		Point2D const at(PreviewArea.X + pixel.X * PreviewArea.Width / picture.Get_Width() - 3, PreviewArea.Y + pixel.Y * PreviewArea.Height / picture.Get_Height() - 2);
		Draw_Shape(*Backdrop, *drawer, marker.Get(), 0, at - PreviewBox.Top_Left(), PreviewBox, SHAPE_WIN_REL);
	}
	Preview.reset();

	Screen->Blit_From(PreviewBox, *Backdrop, PreviewBox);
	Present(PreviewBox);
}


/// <summary>
/// Describes how the screen's bars and flags are drawn, for the autotests: the style, and the rectangles of the pieces at the screen's resolution.
/// </summary>
std::string LoadScreenClass::Native_Report(void) const
{
	return(Active ? (Native.Is_Enabled() ? Native.Describe() : std::string("bars=original flags=original text=bitmap")) : std::string("inactive"));
}


/// <summary>
/// Takes the loading screen down and releases its art. The hidden surface keeps the last picture.
/// </summary>
void LoadScreenClass::End(void)
{
	Active = false;
	Match = false;
	PictureName.clear();
	BarShape.reset();
	BarDrawer.reset();
	Rows = 0;
	Native.Reset();
	Preview.reset();
	SidesPicture.reset();
	Sides_Kind = SidesType::None;
	HiResPicture.reset();
	HiResFile.clear();
	HiResSize = Point2D(0, 0);
	Plain.reset();
	Overlay.reset();
	ShadeBoxes.clear();
	Screen.reset();
	Backdrop.reset();
	BaseLoadMix.reset();
	LoadMix.reset();
}


void LoadScreenClass::Present(Rect const & area)
{
	Blit_Smooth(*HiddenSurface, Origin, Shown, *Screen, area);
	Draw_Hires_Picture(area);
	Native.Draw(*HiddenSurface, area);
	Update_Visible_Surface();
}


char const * Country_Flag_File(int country)
{
	if (country < 0) {
		return(NULL);
	}
	if (country < HouseTypes.Count() && !HouseTypes[country]->FlagFile.empty()) {
		return(HouseTypes[country]->FlagFile.c_str());
	}
	return(country < (int)ARRAY_SIZE(FLAGS) ? FLAGS[country] : NULL);
}
