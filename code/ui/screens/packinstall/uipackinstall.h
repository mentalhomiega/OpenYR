/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "modinstall.h"
#include "ui/uiscreen.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class UIViewClass;


// A choice of the window: a button, or for the games a line of its own.
struct UIPackChoice
{
	int Value = 0;
	std::string Label;

	// The one Enter presses.
	bool Primary = false;
};


struct UIPackInstallState
{
	std::string Title;
	std::string Text;

	// The games to choose from, above the buttons; empty for every other question.
	std::vector<UIChoice> Games;
	std::vector<UIPackChoice> Buttons;

	// The bar shows while the pack is unpacked. Working is set from the look to the end of the install.
	bool Working = false;
	int Percent = 0;
};


/// <summary>
// The engine side: the look into the file, the install and the game that runs.
/// </summary>
class UIPackInstallServiceClass
{
	public:
		virtual ~UIPackInstallServiceClass(void) = default;

		virtual bool Look_Begin(std::string const & path) = 0;
		virtual bool Look_Take(PackLookType & look) = 0;
		virtual void Look_End(void) = 0;
		virtual void Choose_Game(std::string const & folder) = 0;
		virtual std::string Keep_Both(void) = 0;
		virtual std::uint64_t Free_Space(std::string & disk) = 0;
		virtual bool Unpack_Begin(void) = 0;
		virtual void Cancel(void) = 0;
		virtual ModInstallStateType Install_State(void) = 0;
		virtual bool Take_Result(ModInstallResultType & result) = 0;

		// The folder of the total conversion that runs, empty for Yuri's Revenge.
		virtual std::string Running_Game(void) = 0;
};


/// <summary>
// Installs one mission pack from a zip or folder. It asks nothing while the file says everything: it looks, unpacks and closes.
// A question comes up only for what the game cannot know, one at a time.
/// </summary>
class UIPackInstallPresenterClass : public UIPresenterClass
{
	public:
		// With or_mod the caller installs other mods too, so a file without a mission pack closes the window without a word.
		UIPackInstallPresenterClass(UIPackInstallServiceClass & service, std::string const & path, bool or_mod = false);

		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UIPackInstallState State;

		// Set once the pack is installed: its folder name, its name and how many files were left out.
		bool Installed = false;

		// Set when the file holds no mission pack and the caller asked to be told.
		bool NoPack = false;
		std::string Folder;
		std::string Name;
		int LeftOut = 0;

		// The game it is for, and whether the player wants that game started now.
		PackGameChoiceType Game;
		bool ForRunning = true;
		bool Restart = false;

	private:
		enum StepType { LOOKING, WHICH_GAME, GAME_MISSING, EXISTS, NO_SPACE, UNPACKING, OTHER_GAME, FAILED };

		void Settle_Game(void);
		void Use_Game(PackGameChoiceType const & game);
		void Settle_Name(void);
		void Settle_Space(void);
		void Finish(ModInstallResultType const & result);
		void Ask(StepType step, std::string const & title, std::string const & text, std::vector<std::string> const & buttons);
		void Fail(std::string const & text);

		UIPackInstallServiceClass & Service;
		bool OrMod;
		StepType Step = LOOKING;
		PackLookType Look;
		std::vector<PackGameChoiceType> Offered;
};


std::unique_ptr<UIViewClass> UI_Pack_Install_View(UIPackInstallPresenterClass & presenter);
