/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/uimissionprogress.h"

#include "strutil.h"


bool UIMissionProgressClass::Is_Won(std::string_view map) const
{
	return(Won.count(Lower(map)) != 0);
}


int UIMissionProgressClass::Level(std::string_view map) const
{
	auto const found = Won.find(Lower(map));
	return(found == Won.end() ? LEVEL_UNKNOWN : found->second);
}


bool UIMissionProgressClass::Note_Won(std::string_view map, int level)
{
	if (map.empty()) {
		return(false);
	}
	if (level < LEVEL_UNKNOWN || level > LEVEL_MAX) {
		level = LEVEL_UNKNOWN;
	}

	auto const [place, added] = Won.emplace(Lower(map), level);
	if (added) {
		return(true);
	}
	if (level > place->second) {
		place->second = level;
		return(true);
	}
	return(false);
}


void UIMissionProgressClass::Clear(void)
{
	Won.clear();
}


bool UIMissionProgressClass::Load(UIUserFileClass const & file)
{
	Won.clear();
	if (UIUserFileClass::SectionType const * const won = file.Section("Won")) {
		for (auto const & entry : won->Entries) {
			if (!entry.second.empty()) {
				Won.emplace(Lower(entry.second), LEVEL_UNKNOWN);
			}
		}
	}

	if (UIUserFileClass::SectionType const * const levels = file.Section("Difficulty")) {
		for (auto const & entry : levels->Entries) {
			long long level = 0;
			if (!UI_User_File_Parse_Count(entry.second, level) || level > LEVEL_MAX) {
				Won.clear();
				return(false);
			}
			auto const found = Won.find(Lower(entry.first));
			if (found != Won.end()) {
				found->second = (int)level;
			}
		}
	}
	return(true);
}


UIUserFileClass UIMissionProgressClass::Save(void) const
{
	UIUserFileClass file;
	// The Won section stays as the first version wrote it, so an older game reads this file too.
	file.Put("Format", "Version", "2");
	int number = 0;
	for (auto const & mission : Won) {
		file.Put("Won", std::to_string(++number), mission.first);
	}
	for (auto const & mission : Won) {
		if (mission.second != LEVEL_UNKNOWN) {
			file.Put("Difficulty", mission.first, std::to_string(mission.second));
		}
	}
	return(file);
}
