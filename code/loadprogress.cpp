/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "loadprogress.h"

#include "_ui.h"
#include "autotest.h"
#include "bitfont.h"
#include "dialog.h"
#include "globals.h"
#include "goptions.h"
#include "loadscreen.h"
#include "startuptrace.h"
#include "ui/rml/rmlfontgame.h"
#include "ui/screens/waitbox/uiwaitbox.h"
#include "ui/uishell.h"
#include "ui/uitheme.h"

#include <memory>


static std::unique_ptr<UIWaitBoxClass> Notice;
static int Depth = 0;
static int Muted = 0;

// The size of the notice's game font text, which wait.rcss sets too.
static float const NOTICE_FONT_DP = 20.0f;


// Gives the menus the game's bitmap font, enlarged to the size the notice prints it at on this window. False when the game has
// no such font.
static bool Notice_Font_Ready(void)
{
	static int loaded = 0;
	int const height = (int)(NOTICE_FONT_DP * UIShell.Pixel_Ratio() + 0.5f);
	if (height != loaded) {
		BitFontClass const * font = dynamic_cast<BitFontClass const *>(Font_From_TPF(TPF_EFNT));
		UIRasterStrike strike;
		loaded = font != nullptr && UI_Game_Font_Strike(*font, strike, UI_SMOOTH_GAME_FONT_FAMILY, height) && UIShell.Load_Game_Font(strike) ? height : 0;
	}
	return(loaded != 0);
}


void Load_Progress_Begin(char const * text, bool backdrop, LoadNoticeKind kind)
{
	if (Depth++ > 0 || Options.IsClassicMenus) {
		return;
	}

	// Over a loading screen the notice takes the screen's tint, as its title bar and progress bars do, whatever tint the menus have.
	if (!backdrop && LoadScreen.Is_Active()) {
		static UIMenuTintType const TINTS[] = {UI_TINT_ALLIED, UI_TINT_SOVIET, UI_TINT_YURI};
		UI_Theme_Force_Tint(TINTS[(int)LoadScreen.Tint()]);
	}

	Notice = std::make_unique<UIWaitBoxClass>();
	// Over a loading picture that draws its own bar the picture shows the progress, so the notice has none: one bar on the screen.
	bool const bar = backdrop || kind == LoadNoticeKind::BarePicture;
	// A notice over a loading picture prints in the game font, as the picture's own text does; over a menu or the game it keeps the menus' font.
	bool const picture = !backdrop && (LoadScreen.Is_Active() || kind != LoadNoticeKind::CampaignPicture);
	if (!Notice->Show(text, bar, !backdrop, !backdrop && kind == LoadNoticeKind::MatchPicture, picture && Notice_Font_Ready())) {
		Notice.reset();
	}
}


void Load_Progress_End(void)
{
	if (Depth == 0 || --Depth > 0) {
		return;
	}

	Notice.reset();
	UI_Theme_Force_Tint(-1);
}


void Load_Progress_Step(char const * text, double fraction)
{
	Startup_Mark("step %s", text);
	if (Notice == nullptr || Muted > 0) {
		return;
	}

	Notice->Set_Step(text, fraction);
	AutoTest_Load_Progress_Shown(text, fraction);
	AutoTest_Load_Notice_Shown(*Notice);
	AutoTest_Load_Pace();
}


LoadProgressMuteClass::LoadProgressMuteClass(bool mute) :
	Muting(mute)
{
	if (Muting) {
		Muted++;
	}
}


LoadProgressMuteClass::~LoadProgressMuteClass(void)
{
	if (Muting) {
		Muted--;
	}
}


LoadProgressScopeClass::LoadProgressScopeClass(char const * text, LoadNoticeKind kind)
{
	Load_Progress_Begin(text, false, kind);
}


LoadProgressScopeClass::~LoadProgressScopeClass(void)
{
	Load_Progress_End();
}
