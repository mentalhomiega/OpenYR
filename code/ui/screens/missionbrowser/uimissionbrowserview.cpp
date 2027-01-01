/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/missionbrowser/uimissionbrowser.h"

#include "ui/rml/rmlview.h"
#include "ui/uiclamp.h"

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/StringUtilities.h>
#include <memory>
#include <string>
#include <vector>


namespace
{

class UIMissionBrowserViewClass : public UIRmlViewClass
{
	public:
		explicit UIMissionBrowserViewClass(UIMissionBrowserPresenterClass & presenter) :
			UIRmlViewClass(presenter, "missionbrowser.rml", "missionbrowser"),
			Data(presenter),
			Shown(-1)
		{
		}

		virtual void Sync(void) override
		{
			Model.DirtyVariable("rows");
			Model.DirtyVariable("difficulties");
			Model.DirtyVariable("difficulty");
			Model.DirtyVariable("title");
			Model.DirtyVariable("subtitle");
			Model.DirtyVariable("mapname");
			Model.DirtyVariable("briefing");
			Model.DirtyVariable("paragraphs");
			Model.DirtyVariable("showids");
			Model.DirtyVariable("notice");
			Model.DirtyVariable("won");
			Model.DirtyVariable("wonmedal");
			Model.DirtyVariable("playable");
			Model.DirtyVariable("haspreview");
			Model.DirtyVariable("custom");
			Model.DirtyVariable("packchoices");
			Model.DirtyVariable("packchoice");
			Model.DirtyVariable("packcount");
			Model.DirtyVariable("packnote");
			Model.DirtyVariable("onepack");
			Model.DirtyVariable("renaming");
			Model.DirtyVariable("packname");
			Model.DirtyVariable("empty");
			Model.DirtyVariable("emptynote");
			Model.DirtyVariable("hasmission");
			Show_Surface("preview", Shown, Data.State.Preview);
			Show_Pack_Name();
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIBrowserRow> row = model.RegisterStruct<UIBrowserRow>();
			Rml::StructHandle<UIChoice> option = model.RegisterStruct<UIChoice>();
			if (!row || !option) {
				return(false);
			}
			row.RegisterMember("header", &UIBrowserRow::Header);
			row.RegisterMember("collapsed", &UIBrowserRow::Collapsed);
			row.RegisterMember("selected", &UIBrowserRow::Selected);
			row.RegisterMember("disabled", &UIBrowserRow::Disabled);
			row.RegisterMember("index", &UIBrowserRow::Index);
			row.RegisterMember("text", &UIBrowserRow::Text);
			row.RegisterMember("medal", &UIBrowserRow::Medal);
			row.RegisterMember("status", &UIBrowserRow::Status);
			option.RegisterMember("label", &UIChoice::Label);
			option.RegisterMember("value", &UIChoice::Value);

			UIMissionBrowserState & state = Data.State;
			return(model.RegisterArray<std::vector<UIBrowserRow>>()
				&& model.RegisterArray<std::vector<UIChoice>>()
				&& model.RegisterArray<std::vector<std::string>>()
				&& model.Bind("rows", &state.Rows)
				&& model.Bind("difficulties", &state.Difficulties)
				&& model.Bind("difficulty", &state.Difficulty)
				&& model.Bind("title", &state.Title)
				&& model.Bind("subtitle", &state.Subtitle)
				&& model.Bind("mapname", &state.MapName)
				&& model.Bind("briefing", &state.Briefing)
				&& model.Bind("paragraphs", &state.Paragraphs)
				&& model.Bind("showids", &state.ShowIds)
				&& model.Bind("notice", &state.Notice)
				&& model.Bind("won", &state.Won)
				&& model.Bind("wonmedal", &state.WonMedal)
				&& model.Bind("playable", &state.Playable)
				&& model.Bind("haspreview", &state.HasPreview)
				&& model.Bind("custom", &state.Custom)
				&& model.Bind("packchoices", &state.PackChoices)
				&& model.Bind("packchoice", &state.PackChoice)
				&& model.Bind("packcount", &state.PackCount)
				&& model.Bind("packnote", &state.PackNote)
				&& model.Bind("onepack", &state.OnePack)
				&& model.Bind("renaming", &state.Renaming)
				&& model.Bind("packname", &state.PackName)
				&& model.Bind("empty", &state.Empty)
				&& model.Bind("emptynote", &state.EmptyNote)
				&& model.Bind("hasmission", &state.HasMission));
		}

	private:
		/// <summary>
		/// Writes the chosen pack's name into the closed selector. The control copies an option's text only when another option
		/// is chosen, so a renamed pack, or the first one added, would keep the old text.
		/// </summary>
		void Show_Pack_Name(void)
		{
			Rml::Element * const select = Document() != nullptr ? Document()->GetElementById("pack") : nullptr;
			if (select == nullptr || !Index_In_Range(Data.State.PackChoice, Data.State.PackChoices.size())) {
				return;
			}
			std::string const name = Rml::StringUtilities::EncodeRml(Data.State.PackChoices[Data.State.PackChoice].Label);
			for (int index = 0; index < select->GetNumChildren(true); index++) {
				Rml::Element * const child = select->GetChild(index);
				if (child->GetTagName() == "selectvalue" && child->GetInnerRML() != name) {
					child->SetInnerRML(name);
				}
			}
		}

		/// <summary>
		/// Shows the selected mission's picture once per change. An empty picture clears the surface.
		/// </summary>
		UIMissionBrowserPresenterClass & Data;
		int Shown;
};

}


std::unique_ptr<UIViewClass> UI_Mission_Browser_View(UIMissionBrowserPresenterClass & presenter)
{
	return(std::make_unique<UIMissionBrowserViewClass>(presenter));
}
