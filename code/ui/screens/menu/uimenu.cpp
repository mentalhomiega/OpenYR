/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/menu/uimenu.h"

#include "ui/rml/rmlview.h"
#include "updatecheck.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <string>
#include <utility>


UIMenuPresenterClass::UIMenuPresenterClass(UIMenuState state) :
	State(std::move(state))
{
}


void UIMenuPresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "pick") {
		if (intent.Value < 0 || (std::size_t)intent.Value >= State.Items.size()) {
			return;
		}

		UIMenuItemType const & item = State.Items[(std::size_t)intent.Value];
		if (!item.Enabled) {
			return;
		}

		Choice = item.Choice;
		Result = UI_RESULT_ACCEPTED;

	} else if (intent.Name == "update_notes") {
		Update_Open_Notes();

	} else if (intent.Name == "update_later") {
		Update_Later();

	} else if (intent.Name == "update_now") {
		if (Update_Now()) {
			Choice = State.UpdateExitChoice;
			Result = UI_RESULT_ACCEPTED;
		}

	} else if (intent.Name == "cancel") {
		Choice = 0;
		Result = UI_RESULT_CANCELLED;
	}
}


void UIMenuPresenterClass::Refresh(void)
{
}


namespace
{

char const * Class_For(UIMenuKindType kind)
{
	switch (kind) {
		case UI_MENU_MULTIPLAYER:
		case UI_MENU_MULTIPLAYER_FIRESTORM: return("multiplayer");
		case UI_MENU_GAME_TYPE: return("gametype");
		case UI_MENU_SINGLE_PLAYER: return("singleplayer");
		case UI_MENU_MOVIES: return("movies");
		case UI_MENU_TITLE_MULTIPLAYER: return("netplay");
		default: return("main");
	}
}


class UIMenuViewClass : public UIRmlViewClass
{
	public:
		explicit UIMenuViewClass(UIMenuPresenterClass & presenter) :
			UIRmlViewClass(presenter, "menu.rml", "menu"),
			Data(presenter)
		{
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIMenuItemType> item = model.RegisterStruct<UIMenuItemType>();
			if (!item) {
				return(false);
			}
			item.RegisterMember("label", &UIMenuItemType::Label);
			item.RegisterMember("enabled", &UIMenuItemType::Enabled);
			item.RegisterMember("hint", &UIMenuItemType::Hint);

			return(model.RegisterArray<std::vector<UIMenuItemType>>()
				&& model.Bind("title", &Data.State.Title)
				&& model.Bind("wide", &Data.State.Wide)
				&& model.Bind("items", &Data.State.Items));
		}

		virtual void Loaded(void) override
		{
			Document()->SetClass(Class_For(Data.State.Kind), true);
			Walk_Buttons();
			// The menus of the title screen share one place and one look in each menu style.
			if (Data.State.Kind == UI_MENU_MAIN || Data.State.Kind == UI_MENU_SINGLE_PLAYER || Data.State.Kind == UI_MENU_MOVIES || Data.State.Kind == UI_MENU_TITLE_MULTIPLAYER) {
				Document()->SetClass("titlemenu", true);
				Document()->SetClass("count-" + std::to_string(Data.State.Items.size()), true);
				if (!Data.State.Slide) {
					Document()->SetAttribute("reveal", Rml::String("none"));
				}
			}
			if (Data.State.Kind == UI_MENU_MULTIPLAYER_FIRESTORM) {
				Document()->SetClass("firestorm", true);
			}

			if (!Data.State.Stamp.empty()) {
				Rml::ElementPtr stamp = Document()->CreateElement("div");
				stamp->SetId("stamp");
				for (std::string const & line : Data.State.Stamp) {
					Rml::ElementPtr row = Document()->CreateElement("p");
					row->AppendChild(Document()->CreateTextNode(line));
					stamp->AppendChild(std::move(row));
				}
				Document()->AppendChild(std::move(stamp));
			}

			if (!Data.State.Version.empty()) {
				Rml::Element * version = Document()->GetElementById("badge-version");
				if (version != nullptr) {
					version->AppendChild(Document()->CreateTextNode(Data.State.Version));
				}
			}

			if (!Data.State.Profile.empty()) {
				Rml::Element * name = Document()->GetElementById("profile-name");
				if (name != nullptr) {
					name->AppendChild(Document()->CreateTextNode(Data.State.Profile));
				}
			}

			Rml::Element * dialog = Document()->GetElementById("reveal");
			if (dialog == nullptr || Data.State.Top < 0) {
				return;
			}

			dialog->SetProperty("top", std::to_string(Data.State.Top) + "dp");
			dialog->SetProperty("margin-top", "0dp");
		}

		// Shows the update offer on the title menus once the check has found a newer beta.
		virtual void Sync(void) override
		{
			UpdateOfferType const offer = Update_Offer();
			if (Document() == nullptr || offer.Visible == OfferShown && offer.Page == PageShown && offer.Error == ErrorShown && offer.Note == NoteShown && offer.InstalledExperimental == ExperimentalShown) {
				return;
			}
			OfferShown = offer.Visible;
			PageShown = offer.Page;
			ErrorShown = offer.Error;
			NoteShown = offer.Note;
			ExperimentalShown = offer.InstalledExperimental;

			Document()->SetClass("update-offer", offer.Visible);
			Set_Text("update-title", offer.Title);
			Set_Text("update-line", offer.Line);
			Set_Text("update-note", offer.Note);
			Set_Text("update-error", offer.Error);
			Rml::Element * notes = Document()->GetElementById("update-notes");
			if (notes != nullptr) {
				notes->SetClass("shown", !offer.Page.empty());
			}
			Rml::Element * note = Document()->GetElementById("update-note");
			if (note != nullptr) {
				note->SetClass("shown", !offer.Note.empty());
			}
			Rml::Element * badge = Document()->GetElementById("badge-experimental");
			if (badge != nullptr) {
				badge->SetClass("shown", offer.InstalledExperimental);
			}
			Rml::Element * error = Document()->GetElementById("update-error");
			if (error != nullptr) {
				error->SetClass("shown", !offer.Error.empty());
			}
		}

	private:
		void Set_Text(char const * id, std::string const & text)
		{
			Rml::Element * element = Document()->GetElementById(id);
			if (element != nullptr) {
				element->SetInnerRML(text);
			}
		}

		UIMenuPresenterClass & Data;
		bool OfferShown = false;
		std::string PageShown;
		std::string ErrorShown;
		std::string NoteShown;
		bool ExperimentalShown = false;
};

}


std::unique_ptr<UIViewClass> UI_Menu_View(UIMenuPresenterClass & presenter)
{
	return(std::make_unique<UIMenuViewClass>(presenter));
}
