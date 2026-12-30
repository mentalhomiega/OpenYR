/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include <algorithm>

#include "_ui.h"
#include "abstype.h"
#include "audio/audioengine.h"
#include "globals.h"
#include "goptions.h"
#include "incdec.h"
#include "theme.h"
#include "voc.h"
#include "ui/screens/sound/uisound.h"
#include "ui/uilobbysounds.h"
#include "ui/uienginehost.h"
#include "ui/uishell.h"
#include "ui/uiview.h"

#include <cstdio>


namespace
{

class UISoundEngineServiceClass : public UISoundServiceClass
{
	public:
		virtual void Set_Score_Volume(float volume, bool feedback) override
		{
			Options.Set_Score_Volume(volume, feedback);
		}

		virtual void Set_Sound_Volume(float volume, bool feedback) override
		{
			Options.Set_Sound_Volume(volume, feedback);
		}

		virtual void Set_Voice_Volume(float volume, bool feedback) override
		{
			Options.Set_Voice_Volume(volume, feedback);
		}

		virtual void Set_Unit_Voice_Volume(float volume, bool feedback) override
		{
			Options.Set_Unit_Voice_Volume(volume, feedback);
		}

		virtual void Set_Movie_Volume(float volume, bool feedback) override
		{
			Options.Set_Movie_Volume(volume, feedback);
		}

		virtual void Set_Master_Volume(float volume, bool feedback) override
		{
			Options.Set_Master_Volume(volume, feedback);
		}

		virtual void Set_Mute(bool on) override
		{
			Options.Set_Mute(on);
		}

		virtual void Set_Shuffle(bool on) override
		{
			Options.Set_Shuffle(on);
		}

		virtual void Set_Repeat(bool on) override
		{
			Options.Set_Repeat(on);
		}

		virtual void Set_Custom_Music(int mode) override
		{
			Options.Set_Custom_Music((CustomMusicModeType)mode);
		}

		virtual void Set_Duck_Effects(bool on) override
		{
			Options.DuckEffects = on;
			Apply_Sound_Mix();
		}

		virtual void Set_Lobby_Alerts(int mode) override
		{
			Options.LobbyAlerts = mode;
		}

		virtual std::vector<UISoundTrack> Tracks(void) override
		{
			std::vector<UISoundTrack> tracks;
			int visible = 1;
			// The game waits for this list, so the player's own tracks are measured for a short time only. The rest show no length
			// until the list is made again.
			unsigned const MEASURE_MS = 50;
			unsigned const begun = timeGetTime();
			for (ThemeType index = THEME_FIRST; index < Theme.Max_Themes(); index++) {
				if (!Theme.Is_Allowed(index)) {
					continue;
				}

				char const * fullname = Theme.Full_Name(index);
				// The Name= of a track is a string table label (0x00720480); a name without a string stays as it is written.
				std::string text;
				if (fullname != NULL && !Theme.Is_Custom(index)) {
					char const * const label = AbstractTypeClass::Label_Text(fullname, text);
					fullname = (label != NULL) ? label : fullname;
				}
				char buffer[100];
				if (!Theme.Is_Custom(index) || Theme.Is_Length_Known(index) || timeGetTime() - begun < MEASURE_MS) {
					int const length = Theme.Track_Length(index);
					std::snprintf(buffer, sizeof(buffer), "%02d - %s [%d:%02d]", visible, (fullname != NULL) ? fullname : "", length / 60, length % 60);
				} else {
					std::snprintf(buffer, sizeof(buffer), "%02d - %s", visible, (fullname != NULL) ? fullname : "");
				}
				visible++;

				UISoundTrack track;
				track.Label = buffer;
				track.Theme = index;
				tracks.push_back(track);
			}
			return(tracks);
		}

		virtual void Play(int theme) override
		{
			Theme.Stop();
			Theme.Queue_Song((ThemeType)theme);
		}

		virtual void Stop(void) override
		{
			Theme.Queue_Song(THEME_QUIET);
		}
};

UISoundEngineServiceClass _Service;

}


UISoundServiceClass & UI_Sound_Service(void)
{
	return(_Service);
}


void UI_Sound_State(UISoundState & state)
{
	state = UISoundState();

	state.Master = UISoundPresenterClass::Level_Of(Options.MasterVolume);
	state.Muted = Options.IsMuted;
	state.Score = UISoundPresenterClass::Level_Of(Options.ScoreVolume);
	state.Sound = UISoundPresenterClass::Level_Of(Options.SoundVolume);
	state.Voice = UISoundPresenterClass::Level_Of(Options.VoiceVolume);
	state.Unit = UISoundPresenterClass::Level_Of(Options.UnitVoiceVolume);
	state.Movie = UISoundPresenterClass::Level_Of(Options.MovieVolume);
	state.Shuffle = Options.IsScoreShuffle;
	state.Repeat = Options.IsScoreRepeat;
	state.CustomMusic = (int)Options.CustomMusic;
	state.DuckEffects = Speech_Duck_In_Force();
	state.DuckEffectsLocked = Speech_Duck_Forced();
	state.LobbyAlerts = std::clamp(Options.LobbyAlerts, 0, 2);
	state.LobbyAlertChoices = { { "On" }, { "Sound Only" }, { "Off" } };
	state.CustomMusics = { { "All tracks" }, { "Stock tracks" }, { "Custom tracks" } };
	state.Enabled = AudioEngine.Is_Available();
	state.InGame = GameActive;

	if (!GameActive) {
		return;
	}

	state.Tracks = _Service.Tracks();
	for (int index = 0; index < (int)state.Tracks.size(); index++) {
		if (Theme.What_Is_Playing() == state.Tracks[index].Theme) {
			state.Selected = index;
		}
	}

	if (state.Selected < 0 && !state.Tracks.empty()) {
		state.Selected = 0;
	}
}


std::unique_ptr<UISoundPresenterClass> UI_Sound_New_Presenter(void)
{
	UISoundState state;
	UI_Sound_State(state);
	return(std::make_unique<UISoundPresenterClass>(UI_Sound_Service(), state));
}


void UI_Sound_Dialog(void)
{
	std::unique_ptr<UISoundPresenterClass> presenter = UI_Sound_New_Presenter();
	std::unique_ptr<UIViewClass> view = UI_Sound_View(*presenter);

	UI_Run_Modal(*view);
}
