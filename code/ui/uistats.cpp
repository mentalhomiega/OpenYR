/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/uistats.h"

#include "strutil.h"

#include <algorithm>
#include <cctype>


namespace
{

char const SEPARATOR = '|';

char const * const KIND_KEYS[UI_STATS_KIND_COUNT] = {"Skirmish", "Network", "Campaign"};
char const * const RESULT_KEYS[] = {"won", "lost", "left"};

std::vector<std::string_view> Fields(std::string_view text)
{
	return(Split_Views(text, SEPARATOR));
}

bool Count_Of(std::string_view text, long long & value)
{
	return(UI_User_File_Parse_Count(text, value));
}

// A score is kept as a number, or as a dash when the match has none.
std::string Score_Text(long long score)
{
	return(score < 0 ? std::string("-") : std::to_string(score));
}

bool Score_Of(std::string_view text, long long & score)
{
	if (text == "-") {
		score = -1;
		return(true);
	}
	return(Count_Of(text, score));
}

std::string Match_Text(UIStatsMatchType const & match)
{
	std::string text = KIND_KEYS[match.Kind];
	text += SEPARATOR;
	text += RESULT_KEYS[match.Result];
	for (std::string const & field : {match.Country, match.Map, match.Date}) {
		text += SEPARATOR + field;
	}
	text += SEPARATOR + std::to_string(match.Seconds) + SEPARATOR + Score_Text(match.Score);
	for (long long figure : {match.UnitsDestroyed, match.BuildingsDestroyed, match.UnitsLost, match.BuildingsLost}) {
		text += SEPARATOR + std::to_string(figure);
	}
	return(text);
}

bool Match_From(std::string_view text, UIStatsMatchType & match)
{
	std::vector<std::string_view> const fields = Fields(text);
	if (fields.size() != 11) {
		return(false);
	}

	int kind = 0;
	while (kind < UI_STATS_KIND_COUNT && fields[0] != KIND_KEYS[kind]) {
		kind++;
	}
	int result = 0;
	while (result < 3 && fields[1] != RESULT_KEYS[result]) {
		result++;
	}
	if (kind == UI_STATS_KIND_COUNT || result == 3) {
		return(false);
	}

	match.Kind = (UIStatsKind)kind;
	match.Result = (UIStatsResult)result;
	match.Country = std::string(fields[2]);
	match.Map = std::string(fields[3]);
	match.Date = std::string(fields[4]);
	return(Count_Of(fields[5], match.Seconds) && Score_Of(fields[6], match.Score) && Count_Of(fields[7], match.UnitsDestroyed)
		&& Count_Of(fields[8], match.BuildingsDestroyed) && Count_Of(fields[9], match.UnitsLost) && Count_Of(fields[10], match.BuildingsLost));
}

bool Totals_From(std::string_view text, UIStatsKindTotals & totals)
{
	std::vector<std::string_view> const fields = Fields(text);
	return(fields.size() == 4 && Count_Of(fields[0], totals.Won) && Count_Of(fields[1], totals.Lost) && Count_Of(fields[2], totals.Left)
		&& Count_Of(fields[3], totals.Seconds));
}

std::string Totals_Text(UIStatsKindTotals const & totals)
{
	return(std::to_string(totals.Won) + SEPARATOR + std::to_string(totals.Lost) + SEPARATOR + std::to_string(totals.Left) + SEPARATOR
		+ std::to_string(totals.Seconds));
}

bool Country_From(std::string_view text, UIStatsCountryType & country)
{
	std::vector<std::string_view> const fields = Fields(text);
	if (fields.size() != 3 || fields[0].empty()) {
		return(false);
	}
	country.Name = std::string(fields[0]);
	return(Count_Of(fields[1], country.Played) && Count_Of(fields[2], country.Won));
}

}


long long UIStatsScopeType::Played(void) const
{
	long long total = 0;
	for (UIStatsKindTotals const & kind : Kinds) {
		total += kind.Played();
	}
	return(total);
}


long long UIStatsScopeType::Won(void) const
{
	long long total = 0;
	for (UIStatsKindTotals const & kind : Kinds) {
		total += kind.Won;
	}
	return(total);
}


UIStatsCountryType const * UIStatsScopeType::Favourite(void) const
{
	UIStatsCountryType const * best = nullptr;
	for (UIStatsCountryType const & country : Countries) {
		if (best == nullptr || country.Played > best->Played || (country.Played == best->Played && country.Won > best->Won)) {
			best = &country;
		}
	}
	return(best);
}


void UIStatsClass::Record(std::string_view key, std::string_view name, UIStatsMatchType const & given)
{
	UIStatsMatchType match = given;
	match.Country = UI_Stats_Clean_Text(match.Country);
	match.Map = UI_Stats_Clean_Text(match.Map);
	match.Date = UI_Stats_Clean_Text(match.Date);

	auto place = std::find_if(Scopes.begin(), Scopes.end(), [key](UIStatsScopeType const & scope) {
		return(scope.Key == key);
	});
	if (place == Scopes.end()) {
		Scopes.emplace_back();
		place = Scopes.end() - 1;
		place->Key = std::string(key);
	}
	UIStatsScopeType & scope = *place;
	scope.Name = UI_Stats_Clean_Text(name);

	UIStatsKindTotals & totals = scope.Kinds[match.Kind];
	(match.Result == UI_STATS_WON ? totals.Won : match.Result == UI_STATS_LOST ? totals.Lost : totals.Left)++;
	totals.Seconds += match.Seconds;

	scope.UnitsDestroyed += match.UnitsDestroyed;
	scope.BuildingsDestroyed += match.BuildingsDestroyed;
	scope.UnitsLost += match.UnitsLost;
	scope.BuildingsLost += match.BuildingsLost;

	if (!match.Country.empty()) {
		auto country = std::find_if(scope.Countries.begin(), scope.Countries.end(), [&match](UIStatsCountryType const & known) {
			return(known.Name == match.Country);
		});
		if (country == scope.Countries.end()) {
			scope.Countries.push_back(UIStatsCountryType{match.Country, 0, 0});
			country = scope.Countries.end() - 1;
		}
		country->Played++;
		country->Won += (match.Result == UI_STATS_WON) ? 1 : 0;
	}

	if (match.Score >= 0 && (!scope.HasBest || match.Score > scope.Best.Score)) {
		scope.HasBest = true;
		scope.Best = match;
	}

	scope.Recent.insert(scope.Recent.begin(), match);
	if (scope.Recent.size() > RECENT_MAX) {
		scope.Recent.resize(RECENT_MAX);
	}
}


UIStatsScopeType const * UIStatsClass::Scope(std::string_view key) const
{
	for (UIStatsScopeType const & scope : Scopes) {
		if (scope.Key == key) {
			return(&scope);
		}
	}
	return(nullptr);
}


void UIStatsClass::Reset(std::string_view key)
{
	std::erase_if(Scopes, [key](UIStatsScopeType const & scope) {
		return(scope.Key == key);
	});
}


bool UIStatsClass::Load(UIUserFileClass const & file)
{
	Scopes.clear();
	for (int number = 1; UIUserFileClass::SectionType const * const section = file.Section("Scope" + std::to_string(number)); number++) {
		UIStatsScopeType scope;
		auto const text = [&](char const * key) {
			std::string const * const value = file.Find(section->Name, key);
			return(value == nullptr ? std::string() : *value);
		};
		bool ok = true;

		scope.Key = text("Key");
		scope.Name = text("Name");
		for (int kind = 0; kind < UI_STATS_KIND_COUNT; kind++) {
			ok = ok && Totals_From(text(KIND_KEYS[kind]), scope.Kinds[kind]);
		}
		ok = ok && Count_Of(text("UnitsDestroyed"), scope.UnitsDestroyed) && Count_Of(text("BuildingsDestroyed"), scope.BuildingsDestroyed)
			&& Count_Of(text("UnitsLost"), scope.UnitsLost) && Count_Of(text("BuildingsLost"), scope.BuildingsLost);

		if (std::string const * const best = file.Find(section->Name, "Best")) {
			scope.HasBest = true;
			ok = ok && Match_From(*best, scope.Best);
		}
		for (auto const & entry : section->Entries) {
			if (entry.first.rfind("Country", 0) == 0) {
				UIStatsCountryType country;
				ok = ok && Country_From(entry.second, country);
				scope.Countries.push_back(country);
			} else if (entry.first.rfind("Recent", 0) == 0) {
				UIStatsMatchType match;
				ok = ok && Match_From(entry.second, match);
				scope.Recent.push_back(match);
			}
		}
		if (!ok) {
			Scopes.clear();
			return(false);
		}
		if (scope.Recent.size() > RECENT_MAX) {
			scope.Recent.resize(RECENT_MAX);
		}
		Scopes.push_back(scope);
	}
	return(true);
}


UIUserFileClass UIStatsClass::Save(void) const
{
	UIUserFileClass file;
	file.Put("Format", "Version", "1");
	int number = 0;
	for (UIStatsScopeType const & scope : Scopes) {
		std::string const section = "Scope" + std::to_string(++number);
		file.Put(section, "Key", scope.Key);
		file.Put(section, "Name", scope.Name);
		for (int kind = 0; kind < UI_STATS_KIND_COUNT; kind++) {
			file.Put(section, KIND_KEYS[kind], Totals_Text(scope.Kinds[kind]));
		}
		file.Put(section, "UnitsDestroyed", std::to_string(scope.UnitsDestroyed));
		file.Put(section, "BuildingsDestroyed", std::to_string(scope.BuildingsDestroyed));
		file.Put(section, "UnitsLost", std::to_string(scope.UnitsLost));
		file.Put(section, "BuildingsLost", std::to_string(scope.BuildingsLost));
		if (scope.HasBest) {
			file.Put(section, "Best", Match_Text(scope.Best));
		}
		int index = 0;
		for (UIStatsCountryType const & country : scope.Countries) {
			file.Put(section, "Country" + std::to_string(++index), country.Name + SEPARATOR + std::to_string(country.Played) + SEPARATOR + std::to_string(country.Won));
		}
		index = 0;
		for (UIStatsMatchType const & match : scope.Recent) {
			file.Put(section, "Recent" + std::to_string(++index), Match_Text(match));
		}
	}
	return(file);
}


char const * UI_Stats_Refusal(UIStatsContextType const & context, UIStatsResult result, long long seconds)
{
	if (context.Spectator) {
		return("a spectator's match");
	}
	if (context.Replay) {
		return("a replay");
	}
	if (context.Autotest) {
		return("an autotest run");
	}
	if (context.MenuBackground) {
		return("the menu's background battle");
	}
	if (context.Desynced) {
		return("a match that went out of sync");
	}
	if (result == UI_STATS_LEFT && seconds < UI_STATS_LEFT_MINIMUM) {
		return("a match left too early");
	}
	return(nullptr);
}


bool UI_Stats_Counts(UIStatsContextType const & context, UIStatsResult result, long long seconds)
{
	return(UI_Stats_Refusal(context, result, seconds) == nullptr);
}


std::string UI_Stats_Clean_Text(std::string_view text)
{
	std::string clean(text);
	for (char & letter : clean) {
		if (letter == SEPARATOR || (unsigned char)letter < 0x20) {
			letter = ' ';
		}
	}
	return(std::string(Trim_Chars(clean, TRIM_SPACE_TAB)));
}
