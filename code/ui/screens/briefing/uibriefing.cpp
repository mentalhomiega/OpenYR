/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/briefing/uibriefing.h"

#include "strutil.h"
#include "ui/rml/rmlview.h"
#include "utf8.h"

#include <utility>


namespace
{

// The longest mark an objective starts with, such as "Objective 2 & 3:"; a colon further on belongs to its sentence.
constexpr std::size_t LONGEST_LABEL = 24;


// The length of the number and mark a numbered line starts with, such as "1." or "12)", or zero.
std::size_t Number_Mark_Length(std::string_view line)
{
	std::size_t digits = 0;
	while (digits < line.size() && line[digits] >= '0' && line[digits] <= '9') {
		digits++;
	}
	if (digits == 0 || digits > 2 || digits + 1 >= line.size()) {
		return(0);
	}
	char const mark = line[digits];
	return(((mark == '.' || mark == ')' || mark == ':') && line[digits + 1] == ' ') ? digits + 1 : 0);
}


// Whether the text holds Chinese or Japanese letters, whose lines have no spaces to break at.
bool Is_Unspaced(std::string const & text)
{
	char const * at = text.c_str();
	while (*at != '\0') {
		char32_t const code = UTF8::Decode(at);
		if (code >= 0x3040 && code <= 0x9FFF) {
			return(true);
		}
	}
	return(false);
}


UIBriefingRow Row_Of(std::string_view line)
{
	UIBriefingRow row;
	std::size_t mark = Number_Mark_Length(line);
	row.Objective = mark > 0;
	if (Starts_With_No_Case(line, "Objective")) {
		row.Objective = true;
		std::size_t const colon = line.find(':');
		if (colon < LONGEST_LABEL && colon + 1 < line.size()) {
			mark = colon + 1;
		}
	}
	row.Label = std::string(line.substr(0, mark));
	row.Text = Trimmed(line.substr(mark), TRIM_SPACE_TAB_EOL);
	row.Unspaced = Is_Unspaced(row.Text);
	return(row);
}

}


std::vector<UIBriefingRow> UI_Briefing_Rows(std::string_view text)
{
	std::vector<UIBriefingRow> rows;
	bool opens = false;
	for (std::string_view const part : Split_Views(text, '\n')) {
		for (std::string_view line : Split_Views(part, '@')) {
			line = Trim_Chars(line, TRIM_SPACE_TAB_EOL);
			if (line.empty()) {
				opens = !rows.empty();
				continue;
			}
			rows.push_back(Row_Of(line));
			rows.back().Opens = opens;
			opens = false;
		}
	}
	return(rows);
}


UIBriefingPresenterClass::UIBriefingPresenterClass(UIBriefingState state) :
	State(std::move(state))
{
}


void UIBriefingPresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "ok" || intent.Name == "cancel") {
		Result = UI_RESULT_ACCEPTED;
	} else if (intent.Name == "video" && State.Video) {
		ChoseVideo = true;
		Result = UI_RESULT_ACCEPTED;
	}
}


namespace
{

class UIBriefingViewClass : public UIRmlViewClass
{
	public:
		explicit UIBriefingViewClass(UIBriefingPresenterClass & presenter) :
			UIRmlViewClass(presenter, "briefing.rml", "briefing"),
			Data(presenter)
		{
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIBriefingRow> row = model.RegisterStruct<UIBriefingRow>();
			UIBriefingState & state = Data.State;
			return(row
				&& row.RegisterMember("label", &UIBriefingRow::Label)
				&& row.RegisterMember("text", &UIBriefingRow::Text)
				&& row.RegisterMember("objective", &UIBriefingRow::Objective)
				&& row.RegisterMember("opens", &UIBriefingRow::Opens)
				&& row.RegisterMember("unspaced", &UIBriefingRow::Unspaced)
				&& model.RegisterArray<std::vector<UIBriefingRow>>()
				&& model.Bind("mission", &state.Mission)
				&& model.Bind("rows", &state.Rows)
				&& model.Bind("closecaption", &state.CloseCaption)
				&& model.Bind("closetip", &state.CloseTip)
				&& model.Bind("video", &state.Video));
		}

	private:
		UIBriefingPresenterClass & Data;
};

}


std::unique_ptr<UIViewClass> UI_Briefing_View(UIBriefingPresenterClass & presenter)
{
	return(std::make_unique<UIBriefingViewClass>(presenter));
}
