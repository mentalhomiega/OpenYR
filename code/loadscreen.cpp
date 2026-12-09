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

#include "_map.h"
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
#include "font.h"
#include "globals.h"
#include "gscreen.h"
#include "house.h"
#include "houstype.h"
#include "lightcon.h"
#include "loadscreenrules.h"
#include "map.h"
#include "mixfile.h"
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
#include "utf8.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>


LoadScreenClass LoadScreen;


namespace {

// The height of the title bar above a campaign picture and of the strip below it.
int const STRIP_HEIGHT = 40;

// The width at which a campaign mission's loading briefing wraps.
int const BRIEFING_WIDTH = 400;

// How dark the picture is made behind text, in percent.
unsigned int const TEXT_SHADE = 62;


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
void Shade(Surface & surface, Rect const & area)
{
	surface.Fill_Rect_Trans(Rect(area.X - 4, area.Y - 4, area.Width + 8, area.Height + 8), RGBClass(0, 0, 0), TEXT_SHADE);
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

	Screen->Blit_From(*Backdrop);
	HiddenSurface->Fill(0);
	Active = true;
	Present(Screen->Get_Rect());
	return(true);
}


/// <summary>
/// Mounts the loading archives LOADMD.MIX and LOAD.MIX, which hold the loading art, until End releases them.
/// </summary>
void LoadScreenClass::Mount_Art(void)
{
	LoadMix = Mount("LOADMD.MIX");
	BaseLoadMix = Mount("LOAD.MIX");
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


bool LoadScreenClass::Begin_Campaign(char const * scenario, CCINIClass const * mission)
{
	CCFileClass database(DeploymentConfig.MissionFile.c_str());
	if (!database.Is_Available()) {
		return(false);
	}
	CCINIClass ini;
	ini.Load(database, false);

	bool const small = (Width == 640);

	Rect const title(0, 0, Width, STRIP_HEIGHT);
	Rect const art(0, STRIP_HEIGHT, Width, Height - STRIP_HEIGHT * 2);
	Rect const strip(0, Height - STRIP_HEIGHT, Width, STRIP_HEIGHT);

	ShapeFile const title_bar(small ? "TTLBR640.SHP" : "TTLBR800.SHP");
	std::unique_ptr<ConvertClass> const title_drawer = Load_Drawer("LDSCRN.PAL", *Backdrop);
	if (title_bar.Get() != NULL && title_drawer != nullptr) {
		Draw_Shape(*Backdrop, *title_drawer, title_bar.Get(), 0, title.Top_Left(), Backdrop->Get_Rect(), SHAPE_WIN_REL);
	}

	// A mission with no picture returns false here, and Begin then leaves the game's own loading backdrop in place.
	PictureName = ini.Get_String(scenario, small ? "LS640BkgdName" : "LS800BkgdName");
	if (!Draw_Campaign_Picture(PictureName, ini.Get_String(scenario, "LS800BkgdPal"), small, mission, *Backdrop, art.Top_Left())) {
		return(false);
	}

	ShapeFile const strip_art(small ? "SPLDBRS.SHP" : "SPLDBRL.SHP");
	BarDrawer = Load_Drawer("SPLDBR.PAL", *Backdrop);
	if (strip_art.Get() != NULL && BarDrawer != nullptr) {
		Draw_Shape(*Backdrop, *BarDrawer, strip_art.Get(), 0, strip.Top_Left(), Backdrop->Get_Rect(), SHAPE_WIN_REL);
	}
	BarShape = std::make_unique<ShapeFile>("SPLDBR.SHP");
	BarPos = strip.Top_Left() + Point2D(small ? 84 : 164, 7);

	// Only a campaign with CD=0 prints in the Allied colour; the stock campaigns all have CD=2. Under Ares rules the
	// mission ID picks the colour instead, and a LoadScreenText.Color naming a known scheme overrides either.
	bool const allied = Scen->Campaign == CAMPAIGN_NONE || Campaigns[Scen->Campaign]->CDNumber == 0;
	std::string scheme = allied ? "AlliedLoad" : "SovietLoad";
	if (Are_Ares_Rules()) {
		scheme = LoadScreenRules::Ares_Campaign_Scheme(scenario);
		if (scheme == "YuriLoad") {
			scheme = LoadScreenRules::Yuri_Load_Scheme(Fetch_Scheme_Index_By_Name("YuriLoad") >= 0);
		}
	}
	std::string const mission_scheme = ini.Get_String(scenario, "LoadScreenText.Color");
	if (!mission_scheme.empty() && Fetch_Scheme_Index_By_Name(mission_scheme.c_str()) >= 0) {
		scheme = mission_scheme;
	}
	RGBClass const color = Scheme_Text_Color(Fetch_Scheme_By_Name(scheme.c_str()));

	std::string const message = ini.Get_String(scenario, "LSLoadMessage");
	if (!message.empty()) {
		Print_Text(Fetch_String_UTF8(message.c_str()), *Backdrop, title.Top_Left() + Point2D(10, 10), color);
	}

	std::string const briefing = ini.Get_String(scenario, "LSLoadBriefing");
	if (!briefing.empty()) {
		Point2D const at = art.Top_Left() + Point2D(ini.Get_Int(scenario, small ? "LS640BriefLocX" : "LS800BriefLocX"), ini.Get_Int(scenario, small ? "LS640BriefLocY" : "LS800BriefLocY"));
		std::vector<std::string> const lines = Wrap_Text(Fetch_String_UTF8(briefing.c_str()), BRIEFING_WIDTH);
		Shade(*Backdrop, Rect(at.X, at.Y, Widest_Line(lines), Text_Font().Get_Height() * (int)lines.size()));
		Print_Lines(lines, *Backdrop, at, color);
		CampaignBriefing = true;
	}
	return(true);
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
	ThemeType const theme = Theme.From_Name(name.c_str());
	if (theme == THEME_NONE) {
		DebugString("Loading screen: the theme %s is not in the theme list\n", name.c_str());
		return;
	}
	DebugString("Loading screen: playing the theme %s\n", name.c_str());
	Theme.Play_Song(theme);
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

	std::string const name = label(type != NULL ? type->LoadScreenName : std::string(), stock.Name);
	int const name_width = Text_Width(name);
	Point2D const name_at(layout.CountryName.X + layout.CountryName.Width - name_width, layout.CountryName.Y);
	Shade(*Backdrop, Rect(name_at.X, name_at.Y, name_width, Text_Font().Get_Height()));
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
		Shade(*Backdrop, Rect(brief.X, brief.Y, brief.Width, Text_Font().Get_Height() * (int)lines.size()));
		Print_Lines(lines, *Backdrop, brief.Top_Left(), color);
	}

	std::string const loading = Fetch_String_UTF8("GUI:LoadingEx");
	Shade(*Backdrop, Rect(layout.Loading.X, layout.Loading.Y, Text_Width(loading), Text_Font().Get_Height()));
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


static Rect Centred_Bar_Box(Rect const & frame, int left, int row_top, int row_height)
{
	int const top = row_top + (row_height - (frame.Height + 6)) / 2;
	return(Rect(left, top, frame.Width + 6, frame.Height + 6));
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
		Backdrop->Draw_Rect(box, DSurface::Build_Hicolor_Pixel(color));

		char const * flag_name = NULL;
		if (node->Player.IsObserver) {
			flag_name = "OBSI.PCX";
		} else if (node->Player.House >= 0 && node->Player.House < HouseTypes.Count() && !HouseTypes[node->Player.House]->FlagFile.empty()) {
			flag_name = HouseTypes[node->Player.House]->FlagFile.c_str();
		} else if (node->Player.House >= 0 && node->Player.House < (int)ARRAY_SIZE(FLAGS)) {
			flag_name = FLAGS[node->Player.House];
		}
		Point2D const flag_at(BarPos.X + frame.Width + 21, top + (RowHeight - flag_height) / 2);
		Draw_Flag(*Backdrop, flag_at, Load_Flag(flag_name));

		Point2D const name_at(flag_at.X + flag_width + 10, top + (RowHeight - font_height) / 2);
		Rect const clip(0, 0, BarPos.X + RowWidth - 3, Height);
		Print_Text(Session.Shown_Seat_Name(node), *Backdrop, name_at, color, clip);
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
	if (BarDrawer == nullptr) {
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

	Rect const bar(at.X, at.Y, (int)(frame.Width * fraction), frame.Height);
	if (bar.Width > 0) {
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
		if (scheme == NULL || scheme->Converter == NULL) {
			continue;
		}

		double const fraction = Progress_Fraction(progress, index);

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
	Preview.reset();
	Screen.reset();
	Backdrop.reset();
	BaseLoadMix.reset();
	LoadMix.reset();
}


void LoadScreenClass::Present(Rect const & area)
{
	Blit_Smooth(*HiddenSurface, Origin, Shown, *Screen, area);
	Update_Visible_Surface();
}
