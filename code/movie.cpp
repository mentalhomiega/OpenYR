/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#include "always.h"

#include "movie.h"

#include "_keyboar.h"
#include "_map.h"
#include "_rect.h"
#include "_surface.h"
#include "audio/audioengine.h"
#include "binkmovie.h"
#include "campmovies.h"
#include "ccfile.h"
#include "dbgprint.h"
#include "dsurface.h"
#include "globals.h"
#include "goptions.h"
#include "gscreen.h"
#include "movies.h"
#include "movieskip.h"
#include "session.h"
#include "strutil.h"
#include "theme.h"
#include "vector.h"
#include "vox.h"
#include "vqa.h"

#include "vq.hh"

#include <string>


/// <summary>
/// Completes a half filled interpolated palette table.
/// The interpolation table is symmetric, so only one triangle of it needs to be stored on
/// disk. Use this routine to mirror the stored half across the diagonal after loading.
/// </summary>
/// <param name="interpal">Pointer to the 256 by 256 interpolation table to complete.</param>
void Rebuild_Interpolated_Palette(unsigned char * interpal)
{
	for (int y=0; y<SIZE_OF_PALETTE - 1; y++) {
		for (int x=y+1; x<SIZE_OF_PALETTE; x++) {
			*(interpal + (y*SIZE_OF_PALETTE+x)) = *(interpal + (x*SIZE_OF_PALETTE+y));
		}
	}
}


unsigned char 	* InterpolatedPalettes[100];
BOOL				PalettesRead;
unsigned			PaletteCounter;


/// <summary>
/// Checks that a movie index names an entry of the movie list.
/// A mission can index a movie the list lacks, so an unknown index plays nothing rather than read past the list.
/// </summary>
static bool Movie_Index_Known(VQType vq)
{
	if (vq < 0 || vq >= Movies.Count()) {
		DebugString("Movie %d is not in the movie list of %d names\n", (int)vq, Movies.Count());
		return(false);
	}
	return(true);
}


/// <summary>
/// The file name of a listed movie. A mod's art file can name a movie of any length.
/// </summary>
static std::string Movie_File_Name(VQType vq)
{
	return(std::string(Movies[vq]) + ".VQA");
}


static bool Is_Bink_Name(std::string const & name)
{
	return(Ends_With_No_Case(name, ".BIK"));
}


/// <summary>
/// The file that plays when a movie is asked for by name. Yuri's Revenge ships its movies as Bink files, so a .VQA
/// name with no such file gives the .BIK of the same name. A .BIK name is not looked for.
/// </summary>
/// <returns>The file's name, or an empty text when there is no such movie.</returns>
static std::string Movie_File_To_Play(char const * name)
{
	std::string file(name);
	if (Is_Bink_Name(file) || CCFileClass(name).Is_Available()) {
		return(file);
	}
	std::size_t const dot = Extension_Start(file);
	if (dot != std::string::npos) {
		file.replace(dot, std::string::npos, ".BIK");
		if (CCFileClass(file.c_str()).Is_Available()) {
			return(file);
		}
	}
	return(std::string());
}


// Pauses the music, the sound effects and the unit replies while a full-screen movie plays, as gamemd's Play_Movie
// (0x5BED40) does through 0x406EA0. Music that somebody else paused, or that is to play behind the movie, is left alone.
class MovieSoundHold
{
	public:
		explicit MovieSoundHold(bool music) :
			HoldsMusic(music && !Theme.Is_Paused())
		{
			if (HoldsMusic) {
				Theme.Pause();
			}
			for (AudioGroupType const group : GROUPS) {
				AudioEngine.Events().Pause_Group(group, FADE_MS);
			}
		}

		~MovieSoundHold(void)
		{
			for (AudioGroupType const group : GROUPS) {
				AudioEngine.Events().Resume_Group(group, FADE_MS);
			}
			if (HoldsMusic) {
				Theme.Resume();
			}
		}

		MovieSoundHold(MovieSoundHold const &) = delete;
		MovieSoundHold & operator=(MovieSoundHold const &) = delete;

	private:
		static constexpr AudioGroupType GROUPS[] = {AUDIO_GROUP_SFX, AUDIO_GROUP_UNIT_VOICE};
		static constexpr int FADE_MS = 100;
		bool const HoldsMusic;
};


/***********************************************************************************************
 * Play_Movie -- Plays a VQ movie.                                                             *
 *                                                                                             *
 *    Use this routine to play a VQ movie. It will dispatch the specified movie to the         *
 *    VQ player. The routine will not return until the movie has finished playing.             *
 *                                                                                             *
 * INPUT:   name  -- The name of the movie file (sans ".VQA").                                 *
 *                                                                                             *
 *          theme -- The identifier for an optional theme that should be played in the         *
 *                   background while this VQ plays.                                           *
 *                                                                                             *
 *          clrscrn -- 'true' if to clear the screen when the movie is over                    *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/19/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void Play_Movie(char const * name, ThemeType theme, bool clrscrn_after, bool stretch, bool clrscrn_before)
{
	Note_Campaign_Movie(name);

	// Outside a campaign, movies play only when the launch file asked for them.
	if (Session.Type != GAME_NORMAL && !Session.PlayMovies) {
		return;
	}

	// Opened ahead of the file test so the other machines count this movie even if it is missing here.
	MovieSkip::Playback playback(name);

	std::string const file = Movie_File_To_Play(name);
	if (file.empty()) {
		return;
	}
	MovieSoundHold const sound_hold(theme == THEME_NONE);
	if (Is_Bink_Name(file)) {
		Keyboard->Clear();
		Pause_Speech();
		Bink_Play(file.c_str());
		Resume_Speech();
		if (clrscrn_after) {
			HiddenSurface->Fill(0);
			Update_Visible_Surface(HiddenSurface);
		}
		Map.Flag_To_Redraw(GS_REDRAW_ALL);
		Keyboard->Clear();
		return;
	}

	Keyboard->Clear();

	VQHandle * vqa = Movie_Create(name, HiddenSurface, Rect(0,0,0,0), Rect(0,0,0,0), 255, 1);

	if (vqa != NULL) {

		if (vqa->VQA->Get_VQA_Width() < 320 && vqa->VQA->Get_VQA_Height() < 200) {
			Movie_Destroy(vqa);
			delete vqa;
			return;
		}

		bool dostretch = (stretch == true && Options.StretchMovies == true);

		if (DSurface::AllowStretchBlits == true && dostretch == true && vqa->InitialRect.Is_Valid()) {
			double scalex = (double)VisibleRect.Width / (double)vqa->InitialRect.Width;
			double scaley = (double)VisibleRect.Height / (double)vqa->InitialRect.Height;
			double scale = (scalex < scaley) ? scalex : scaley;

			vqa->StretchRect.Width = (int)(vqa->InitialRect.Width * scale);
			vqa->StretchRect.Height = (int)(vqa->InitialRect.Height * scale);
			vqa->StretchRect.X = (VisibleRect.Width - vqa->StretchRect.Width) / 2;
			vqa->StretchRect.Y = (VisibleRect.Height - vqa->StretchRect.Height) / 2;
			DebugString("Stretching movie %dx%d -> %dx%d\n", vqa->InitialRect.Width, vqa->InitialRect.Height, vqa->StretchRect.Width, vqa->StretchRect.Height);
		}

		/*
		**	Prepare to play a movie. First hide the mouse and stop any score that is playing.
		**	While the score (if any) is fading to silence, fade the palette to black as well.
		**	When the palette has finished fading, wait until the score has finished fading
		**	before launching the movie.
		*/
		// The screen around a movie that does not cover the display has to be cleared too.
		if (clrscrn_before || vqa->StretchRect != VisibleRect) {
			HiddenSurface->Fill(0);
			Update_Visible_Surface(HiddenSurface);
		}

		// The other machines wait for this one, so the movie runs on without the window's focus. So does a movie
		// the player or a mod keeps playing in the background.
		if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET || Keep_Movies_Playing_In_Background()) {
			vqa->VQA->Set_Pause_On_Focus_Loss(false);
		}

		Pause_Speech();
		Movie_Play(vqa, true, theme, false);
		Resume_Speech();
		Movie_Destroy(vqa);
		delete vqa;

		/*
		**	Presume that the screen is left in a garbage state as well as the palette
		**	being in an unknown condition. Recover from this by clearing the screen and
		**	forcing the palette to black.
		*/
		if (clrscrn_after == true) {
			HiddenSurface->Fill(0);
			Update_Visible_Surface(HiddenSurface);
		}

		Map.Flag_To_Redraw(GS_REDRAW_ALL);
		Keyboard->Clear();
	}
}


/// <summary>
/// Plays a VQ movie with none of the usual trimmings.
/// This is the plain variant of Play_Movie -- the screen is blanked, the movie runs at the
/// default volume, and no stretching is attempted. A missing movie is quietly ignored.
/// </summary>
/// <param name="name">The name of the movie file, including the ".VQA" extension.</param>
/// <param name="theme">The optional theme to play behind the movie.</param>
void _Play_Movie(char const * name, ThemeType theme)
{
	bool notavailable = CCFileClass(name).Is_Available() == false;
	if (!notavailable) {
		HiddenSurface->Fill(0);
		Update_Visible_Surface(HiddenSurface);
		Keyboard->Clear();
		VQHandle * vqa = Movie_Create(name, HiddenSurface, Rect(0,0,0,0), Rect(0,0,0,0), 255, true);
		if (vqa != NULL) {
			Movie_Play(vqa, true, theme, true);
			Movie_Destroy(vqa);
			delete vqa;
			Keyboard->Clear();
		}
	}
}


/// <summary>
/// Plays a VQ movie.
/// This routine is the convenient form that takes a movie identifier rather than a filename.
/// A movie identifier of VQ_NONE is quietly ignored.
/// </summary>
void Play_Movie(VQType vq, ThemeType theme, bool clrscrn, bool stretch)
{
	if (vq != VQ_NONE && Movie_Index_Known(vq)) {
		Play_Movie(Movie_File_Name(vq).c_str(), theme, clrscrn, stretch, true);
	}
}


/// <summary>
/// Plays a movie on the sidebar.
/// This routine queues the movie up to play within the sidebar surface while the game
/// carries on around it. A missing movie leaves a line in the log. A game outside a
/// campaign ignores the call unless the launch file asked for movies.
/// </summary>
/// <param name="name">The name of the movie file, including the ".VQA" extension. A name with no such
/// file plays the Bink movie of the same name.</param>
/// <param name="hold_game">Does a campaign or skirmish game stand still while the movie plays?</param>
static void Play_Ingame_Movie(char const * name, bool hold_game)
{
	if (Session.Type != GAME_NORMAL && !Session.PlayMovies) {
		return;
	}
	std::string const file = Movie_File_To_Play(name);
	if (file.empty()) {
		DebugString("Radar movie %s: there is no such file\n", name);
		return;
	}
	VQHandle * movie = Is_Bink_Name(file) ? Movie_Create_Ingame_Bink(file.c_str())
		: Movie_Create(file.c_str(), SidebarSurface, Rect(0,0,0,0), SidebarSurface->Get_Rect(), 255, false);
	if (movie != NULL) {
		movie->HoldsGame = hold_game;
		Movie_Queue_Ingame(movie);
	}
}


/// <summary>
/// Plays a movie on the sidebar.
/// This routine is the convenient form that takes a movie identifier rather than a filename.
/// A movie identifier of VQ_NONE is quietly ignored.
/// </summary>
/// <param name="hold_game">Does a campaign or skirmish game stand still while the movie plays?</param>
void Play_Ingame_Movie(VQType vq, bool hold_game)
{
	if (vq != VQ_NONE && Movie_Index_Known(vq)) {
		Play_Ingame_Movie(Movie_File_Name(vq).c_str(), hold_game);
	}
}


/// <summary>
/// Shuts down any in game movies that are playing.
/// This routine tears down every queued sidebar movie and releases it. Call it whenever the
/// sidebar is going away or the scenario is ending.
/// </summary>
void Stop_Ingame_Movie(void)
{
	for (int i = 0; i < IngameVQ.Count(); i++) {
		VQHandle * vqa = IngameVQ[i];
		if (vqa != NULL) {
			Movie_Destroy(vqa);
			delete vqa;
		}
	}

	IngameVQ.Clear();
	Map.End_Movies();
}


/// <summary>
/// Suspends or resumes the in game movie.
/// Use this routine when the game itself is being suspended, so that the sidebar movie does
/// not run on while everything else is stopped.
/// </summary>
/// <param name="pause">Should the movie be suspended rather than resumed?</param>
void Pause_Ingame_Movie(bool pause)
{
	if (Has_Ingame_Movies()) {
		VQHandle * vqa = IngameVQ[0];
		if (pause == true) {
			Movie_Pause(vqa);
			DebugString("IngameVQ Pause\n");
		} else {
			Movie_Resume(vqa);
			DebugString("IngameVQ Resume\n");
		}
	}
}


/// <summary>
/// Is there an in game movie playing on the sidebar?
/// </summary>
/// <returns>bool; Is at least one in game movie queued up?</returns>
bool Has_Ingame_Movies(void)
{
	return(IngameVQ.Count() > 0);
}
