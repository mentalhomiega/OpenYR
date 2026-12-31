/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "loadscreennative.h"
#include "point.h"
#include "rect.h"

#include <memory>
#include <string>
#include <vector>

class CCINIClass;
class ConvertClass;
class MapPreviewClass;
class MixFileClass;
class ProgressScreenClass;
class ShapeSet;
class Surface;
struct RgbPictureType;
struct LayoutOverlayType;

// The Yuri's Revenge loading screen. A campaign mission shows the picture MISSIONMD.INI names
// for it between a title bar, which holds the mission's loading message, and a strip that holds
// the progress bar, with the mission's loading briefing over the picture. A skirmish or
// multiplayer match shows the local player's country with its name, special unit and
// description, the map's preview, and a row for each player with a progress bar, a flag and a
// name. The screen is laid out at 800x600, or at 640x480 on a screen 640 pixels wide, and is
// drawn centred on the screen, smoothly enlarged to fill its height at any resolution. On a screen wider than
// that, the bars at its sides show a mod's widescreen picture of the screen, which fills the whole screen with the
// layout over it, or else a blurred and darkened copy of the screen's own picture in the modern menu style, or else black.
class LoadScreenClass
{
	public:
		LoadScreenClass(void);
		~LoadScreenClass(void);

		bool Begin(char const * scenario, CCINIClass const * ini, int players);
		void Draw_Progress(ProgressScreenClass const & progress);
		void Show_Start_Positions(bool mark_houses = true);
		void End(void);

		bool Is_Active(void) const {return(Active);}

		// True when the screen drawn is a match's, with its player rows and map preview, rather than a campaign mission's.
		bool Is_Match(void) const {return(Match);}

		// True when the campaign loading screen drawn by the last Begin printed a mission briefing.
		bool Shows_Campaign_Briefing(void) const {return(CampaignBriefing);}
		void Clear_Campaign_Briefing(void) {CampaignBriefing = false;}
		std::string const & Picture_Name(void) const {return(PictureName);}

		// How the screen's title bar, progress bars and flags are drawn, one line for the autotests.
		std::string Native_Report(void) const;
		// The faction tint of the screen that is up.
		LoadNativeUI::Tint Tint(void) const {return(Native.Shown_Tint());}

		// What fills the screen outside the layout: nothing needed, black, the blurred copy of the picture, or a widescreen picture.
		enum class SidesType {None, Black, Blurred, WidePicture};
		SidesType Fill_Kind(void) const {return(Sides_Kind);}

		// The average colour, each gun from 0 to 255, of what the screen shows in the bar at its left or its right
		// side, outside the layout. False when the screen has no such bar.
		bool Sample_Side(bool left, int & red, int & green, int & blue) const;

		// True when the layout's picture is drawn from a converted high-resolution copy at the screen's own resolution; the
		// file it was read from and its size are given by Hires_File and Hires_Size.
		bool Has_Hires_Picture(void) const {return(HiResPicture != nullptr);}
		std::string const & Hires_File(void) const {return(HiResFile);}
		Point2D Hires_Size(void) const {return(HiResSize);}

		// The average colour of the high-resolution picture near the bottom left or bottom right corner of the layout's picture
		// area, clear of text, each gun from 0 to 255. False when the picture is not drawn from a high-resolution copy.
		bool Sample_Picture(bool left, int & red, int & green, int & blue) const;

		// The folders a loading picture's high-resolution copy is looked for in, best first: the user directory's HiRes/LoadScreens
		// folder inside the folder of each active mod, the last mod first, or the folder itself when no mod is active.
		static std::vector<std::string> Hires_Folders(void);

		// Fills the screen around the older loading screen's PCX picture, which is drawn at its own size in the middle of the hidden
		// surface, the way the layout's sides are filled: with a blurred copy of the picture in the modern menu style, and
		// nothing otherwise. Call right after the picture is drawn.
		void Fill_Around_Picture(char const * picture_file);

		// Mounts the archives the loading art is in. A loading screen mounts them in Begin; anything else that draws
		// the art mounts them here, and End or the destructor releases them.
		void Mount_Art(bool red_alert_2 = false);

		// Starts the match's loading theme, once the rules that name it have been read.
		void Play_Theme(void);

		// Starts the LOADING theme as the loading screen comes up, or the one named when a name is given. The name none plays
		// nothing.
		void Play_Start_Theme(std::string const & name);

		// Draws a campaign mission's loading picture with its top left at the point given. False, with nothing drawn, when
		// the picture or its palette cannot be read. Palette is the 800 by 600 palette file; compact picks the side palette.
		static bool Draw_Campaign_Picture(std::string const & picture, std::string const & palette, bool compact, CCINIClass const * mission, Surface & surface, Point2D at);

		// The size of a campaign mission's picture, which fills the loading screen between the title bar and the strip.
		static Point2D Campaign_Picture_Size(bool compact);

	private:
		class ShapeFile;

		bool Begin_Campaign(char const * scenario, CCINIClass const * mission);
		bool Begin_Match(char const * scenario, CCINIClass const * ini, int players);
		void Draw_Preview(void);
		static std::unique_ptr<RgbPictureType> Load_Wide_Picture(std::string const & name, std::string const & palette);
		void Prepare_Sides(Rect const & region, std::string const & wide_picture, std::string const & wide_palette);
		void Draw_Sides(void);
		void Find_Hires_Picture(Rect const & region);
		void Shade_Picture(Rect const & area);
		void Finish_Hires_Picture(void);
		void Draw_Hires_Picture(Rect const & area);
		bool Average_Colour(Rect const & area, int & red, int & green, int & blue) const;
		void Draw_Rows(int players);
		void Draw_Campaign_Progress(ProgressScreenClass const & progress);
		void Draw_Match_Progress(ProgressScreenClass const & progress);
		void Present(Rect const & area);

		bool Active = false;
		bool CampaignBriefing = false;
		bool Match = false;
		std::string PictureName;

		// What fills the screen outside the layout, the picture it is made from, and the part of the screen a widescreen picture covers.
		SidesType Sides_Kind = SidesType::None;
		std::unique_ptr<RgbPictureType> SidesPicture;
		Rect WideCover;

		// The converted high-resolution copy the layout's picture is drawn from at the screen's resolution, when one was found: its
		// file and size, the layout's rectangle it covers, where that is on the screen, the picture as it was before any text was
		// printed on it (what the layout's own pixels are compared with to find the text), the boxes the text darkened, and the
		// layout's pixels that are not plain picture.
		std::unique_ptr<RgbPictureType> HiResPicture;
		std::string HiResFile;
		Point2D HiResSize;
		Rect PictureRegion;
		Rect PictureCover;
		std::unique_ptr<Surface> Plain;
		std::vector<Rect> ShadeBoxes;
		std::unique_ptr<LayoutOverlayType> Overlay;

		// The layout's size, and where and how large it is drawn on the hidden surface.
		int Width = 0;
		int Height = 0;
		Point2D Shown;
		Point2D Origin;

		// The finished screen without any progress, and the screen as it is shown.
		std::unique_ptr<Surface> Backdrop;
		std::unique_ptr<Surface> Screen;

		// The progress bar art, the drawer of a campaign's bar, and where the first bar's row starts.
		std::unique_ptr<ShapeFile> BarShape;
		std::unique_ptr<ConvertClass> BarDrawer;
		Point2D BarPos;

		// The modern style's own drawing of those pieces at the screen's resolution, over the enlarged layout.
		LoadNativeUI Native;

		// A match's player rows: how many, how tall each is, and how wide.
		int Rows = 0;
		int RowHeight = 0;
		int RowWidth = 0;

		// A match's map preview, kept until the start positions are marked, and where it is drawn.
		std::unique_ptr<MapPreviewClass> Preview;
		Rect PreviewBox;
		Rect PreviewArea;

		std::unique_ptr<MixFileClass> LoadMix;
		std::unique_ptr<MixFileClass> BaseLoadMix;
};

extern LoadScreenClass LoadScreen;

// The picture file of a country's flag: its File.Flag, or the stock country's. NULL for a country without one.
char const * Country_Flag_File(int country);
