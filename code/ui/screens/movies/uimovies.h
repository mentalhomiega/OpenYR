/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uiscreen.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

class UIViewClass;


struct UIMovieRow
{
	// What the list shows.
	std::string Name;

	// The movie file, extension included.
	std::string File;

	// True for a section heading, which shows its name and cannot be picked.
	bool Header = false;

	// For an epilogue that is a map, not a movie: the campaign that starts the map, which the game plays as a cinematic. -1 for a movie.
	int Campaign = -1;
};


struct UIMoviesState
{
	std::string Title;
	std::string PlayCaption;
	std::string BackCaption;
	std::vector<UIMovieRow> Rows;
	int Selected = 0;
};


class UIMoviesPresenterClass : public UIPresenterClass
{
	public:
		explicit UIMoviesPresenterClass(UIMoviesState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UIMoviesState State;
};


std::unique_ptr<UIViewClass> UI_Movies_View(UIMoviesPresenterClass & presenter);

// Lists the campaign movies and plays the one picked, again and again, until the player goes back. A mod's epilogues follow in a
// section of their own. Picking one that is a map ends the dialog and returns its campaign, for the game to play as a cinematic.
std::optional<int> UI_Movies_Dialog(void);
