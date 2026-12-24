/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/credits/uicredits.h"

#include "lobbymodes.h"
#include "strutil.h"
#include "ui/rml/rmlview.h"

#include <utility>


UICreditsPresenterClass::UICreditsPresenterClass(std::vector<UICreditsRow> rows) :
	Rows(std::move(rows))
{
}


void UICreditsPresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "ok" || intent.Name == "cancel") {
		Result = (intent.Name == "ok") ? UI_RESULT_ACCEPTED : UI_RESULT_CANCELLED;

	} else if (intent.Name == "original" && Original && OriginalEnabled) {
		PlayOriginal = true;
		Result = UI_RESULT_ACCEPTED;
	}
}


void UICreditsPresenterClass::Refresh(void)
{
}


static std::vector<std::string> Split_Names(std::string const & list)
{
	std::vector<std::string> names;
	std::size_t start = 0;
	while (start <= list.size()) {
		std::size_t end = list.find(',', start);
		if (end == std::string::npos) {
			end = list.size();
		}
		std::string name = list.substr(start, end - start);
		std::size_t const first = name.find_first_not_of(" \t");
		std::size_t const last = name.find_last_not_of(" \t");
		if (first != std::string::npos) {
			names.push_back(name.substr(first, last - first + 1));
		}
		start = end + 1;
	}
	return(names);
}


std::vector<UICreditsRow> UI_Credits_Parse(std::string_view text)
{
	LobbyIniClass ini;
	ini.Parse(text);

	std::vector<UICreditsRow> rows;
	for (std::string const & name : Split_Names(ini.Get("Credits", "Sections"))) {
		LobbyIniClass::SectionType const * section = ini.Find(name);
		if (section == nullptr) {
			continue;
		}

		if (!rows.empty()) {
			rows.push_back(UICreditsRow{"", false, true});
		}
		for (LobbyIniClass::EntryType const & entry : section->Entries) {
			UICreditsRow row;
			row.Text = entry.Value;
			row.Heading = Equals_No_Case(entry.Key, "Heading");
			row.Gap = entry.Value.empty();
			rows.push_back(std::move(row));
		}
	}
	return(rows);
}


namespace
{

class UICreditsViewClass : public UIRmlViewClass
{
	public:
		explicit UICreditsViewClass(UICreditsPresenterClass & presenter) :
			UIRmlViewClass(presenter, "credits.rml", "credits"),
			Data(presenter)
		{
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UICreditsRow> row = model.RegisterStruct<UICreditsRow>();
			if (!row) {
				return(false);
			}
			row.RegisterMember("text", &UICreditsRow::Text);
			row.RegisterMember("heading", &UICreditsRow::Heading);
			row.RegisterMember("gap", &UICreditsRow::Gap);

			return(model.RegisterArray<std::vector<UICreditsRow>>() && model.Bind("rows", &Data.Rows)
				&& model.Bind("original", &Data.Original) && model.Bind("originalenabled", &Data.OriginalEnabled));
		}

	private:
		UICreditsPresenterClass & Data;
};

}


std::unique_ptr<UIViewClass> UI_Credits_View(UICreditsPresenterClass & presenter)
{
	return(std::make_unique<UICreditsViewClass>(presenter));
}
