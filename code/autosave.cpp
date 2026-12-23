/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "autosave.h"
#include "strutil.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>


void AutosaveClass::Set_Interval(int frames)
{
	IntervalFrames = frames > 0 ? frames : 0;
}


void AutosaveClass::Set_Interval_Minutes(int minutes)
{
	IntervalSeconds = minutes > 0 ? minutes * 60 : 0;
}


void AutosaveClass::Tick(int frame, double frames_per_second)
{
	if (frame > LastFrame && frames_per_second > 0) {
		PlaySeconds += (frame - LastFrame) / frames_per_second;
	}
	LastFrame = frame;
}


// A minute at the slowest game speed, and four and a half hours at the fastest.
static constexpr int MATCH_INTERVAL_MIN = 600;
static constexpr int MATCH_INTERVAL_MAX = 1000000;


int AutosaveClass::Match_Interval(int minutes, unsigned int frames_per_second)
{
	if (minutes <= 0) {
		return(0);
	}
	return((int)std::clamp<long long>((long long)minutes * 60 * frames_per_second, MATCH_INTERVAL_MIN, MATCH_INTERVAL_MAX));
}


bool AutosaveClass::Match_Interval_Is_Valid(int frames)
{
	return(frames == 0 || (frames >= MATCH_INTERVAL_MIN && frames <= MATCH_INTERVAL_MAX));
}


int AutosaveClass::Minutes_From_Frames(int frames)
{
	if (frames <= 0) {
		return(0);
	}
	double const minutes = double(frames) / NORMAL_FRAMES_PER_SECOND / 60.0;
	int nearest = MINUTE_CHOICES[0];
	for (int choice : MINUTE_CHOICES) {
		if (std::abs(choice - minutes) < std::abs(nearest - minutes)) {
			nearest = choice;
		}
	}
	return(nearest);
}


void AutosaveClass::Seed_Slots(int campaign, int skirmish)
{
	CampaignSlot = Held_Slot(campaign);
	SkirmishSlot = Held_Slot(skirmish);
}


void AutosaveClass::Schedule(int frame)
{
	NextFrame = IntervalFrames > 0 ? frame + IntervalFrames : -1;
	PlaySeconds = 0.0;
	LastFrame = frame;
	IsArmed = false;
}


bool AutosaveClass::Is_Due(int frame) const
{
	if (IntervalSeconds > 0) {
		return(!IsArmed && PlaySeconds >= IntervalSeconds);
	}
	return(Is_Due_On_Frame(frame));
}


bool AutosaveClass::Is_Due_On_Frame(int frame) const
{
	return(!IsArmed && NextFrame >= 0 && frame >= NextFrame);
}


void AutosaveClass::Arm(void)
{
	IsArmed = true;
}


bool AutosaveClass::Take_Armed(void)
{
	bool armed = IsArmed;
	IsArmed = false;
	return(armed);
}


int AutosaveClass::Advance(KindType kind)
{
	int & slot = kind == KindType::Campaign ? CampaignSlot : SkirmishSlot;
	int written = slot;

	slot = (slot + 1) % SLOT_COUNT;

	return(written);
}


static std::string Name_For_Game(std::string const & name, std::string const & game)
{
	return(name + (game.empty() ? "" : "_") + game + ".SAV");
}


/// <summary>
/// The file a slot is written under, counted from one as the client counts it.
/// </summary>
std::string AutosaveClass::File_Name(KindType kind, int slot, std::string const & game)
{
	char const * prefix = kind == KindType::Campaign ? "AUTOSAVE" : "AUTOSAVE_SKIRMISH";

	return(Name_For_Game(prefix + std::to_string(slot + 1), game));
}


int AutosaveClass::Oldest_Slot(std::vector<unsigned long long> const & written)
{
	return((int)(std::min_element(written.begin(), written.end()) - written.begin()));
}


int AutosaveClass::Held_Slot(int slot)
{
	return(slot >= 0 && slot < SLOT_COUNT ? slot : 0);
}


std::string Quick_Save_File_Name(AutosaveClass::KindType kind, std::string const & game)
{
	return(Name_For_Game(kind == AutosaveClass::KindType::Campaign ? "QUICKSAVE" : "QUICKSAVE_SKIRMISH", game));
}


static constexpr char OBJECTIVE_SAVE_PREFIX[] = "OBJECTIVE";


std::string Objective_Save_File_Name(int slot, std::string const & game)
{
	return(Name_For_Game(OBJECTIVE_SAVE_PREFIX + std::to_string(slot + 1), game));
}


bool Is_Objective_Save_File(char const * file_name)
{
	constexpr std::size_t length = sizeof(OBJECTIVE_SAVE_PREFIX) - 1;
	if (!Starts_With_No_Case(file_name, OBJECTIVE_SAVE_PREFIX)) {
		return(false);
	}
	std::size_t digits = 0;
	while (std::isdigit((unsigned char)file_name[length + digits])) {
		digits++;
	}
	char const next = file_name[length + digits];
	return(digits > 0 && (next == '_' || next == '.'));
}


std::string Multiplayer_Save_File_Name(int slot)
{
	char name[24];
	std::snprintf(name, sizeof(name), "SVGM_%03d.NET", slot);
	return(name);
}


int Multiplayer_Save_Slot(char const * file_name)
{
	if (file_name == NULL || std::strlen(file_name) != 12 || !Starts_With_No_Case(file_name, "SVGM_")
		|| _stricmp(file_name + 8, ".NET") != 0) {
		return(-1);
	}

	int slot = 0;
	for (int index = 5; index < 8; index++) {
		if (!std::isdigit(static_cast<unsigned char>(file_name[index]))) {
			return(-1);
		}
		slot = slot * 10 + (file_name[index] - '0');
	}
	return(slot);
}
