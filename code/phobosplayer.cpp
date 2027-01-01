/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "phobosplayer.h"

#include "_deploymentconfig.h"
#include "_rules.h"
#include "ccini.h"
#include "deploymentconfig.h"
#include "globals.h"
#include "goptions.h"
#include "keytable.h"
#include "logic.h"
#include "mainloop.h"
#include "mods.h"
#include "rawfile.h"

#include <algorithm>


PhobosPlayerSettings PhobosPlayer;


int Timer_Seconds(int frames)
{
	if (!PhobosPlayer.IsRealTimeTimers) {
		return(frames / TICKS_PER_SECOND);
	}
	if (PhobosPlayer.IsRealTimeAdaptive) {
		return(frames / std::max((int)LastFramesPerSecond, 1));
	}
	return((int)(frames * Game_Frame_Milliseconds() / 1000.0));
}


void PhobosPlayerSettings::Load(void)
{
	char const * const section = "Phobos";

	*this = PhobosPlayerSettings();
	for (ModClass const & mod : Active_Mods()) {
		RawFileClass file((mod.Folder + DeploymentConfig.SettingsFile).c_str());
		CCINIClass ini;
		if (file.Is_Available() && ini.Load(file, false) != 0) {
			KeyTable::Read(*this, ini, section);
		}
	}
	KeyTable::Read(*this, ConfigINI, section);

	MessageOpacity = std::clamp(MessageOpacity, 0, 100);
	MessageLabels = std::max(MessageLabels, 1);
	MessageRecords = std::max(MessageRecords, 4);
	GameTimeOpacity = std::clamp(GameTimeOpacity, 0, 100);
}
