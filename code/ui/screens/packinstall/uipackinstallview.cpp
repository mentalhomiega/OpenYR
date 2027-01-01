/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/packinstall/uipackinstall.h"
#include "ui/rml/rmlview.h"


namespace
{

class UIPackInstallViewClass : public UIRmlViewClass
{
	public:
		explicit UIPackInstallViewClass(UIPackInstallPresenterClass & presenter) :
			UIRmlViewClass(presenter, "packinstall.rml", "packinstall"),
			Data(presenter)
		{
		}

		virtual void Sync(void) override
		{
			Model.DirtyAllVariables();
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIPackChoice> button = model.RegisterStruct<UIPackChoice>();
			Rml::StructHandle<UIChoice> game = model.RegisterStruct<UIChoice>();
			if (!button || !game) {
				return(false);
			}
			button.RegisterMember("value", &UIPackChoice::Value);
			button.RegisterMember("label", &UIPackChoice::Label);
			button.RegisterMember("primary", &UIPackChoice::Primary);
			game.RegisterMember("value", &UIChoice::Value);
			game.RegisterMember("label", &UIChoice::Label);

			UIPackInstallState & state = Data.State;
			return(model.RegisterArray<std::vector<UIPackChoice>>()
				&& model.RegisterArray<std::vector<UIChoice>>()
				&& model.Bind("title", &state.Title)
				&& model.Bind("text", &state.Text)
				&& model.Bind("games", &state.Games)
				&& model.Bind("choices", &state.Buttons)
				&& model.Bind("working", &state.Working)
				&& model.Bind("percent", &state.Percent));
		}

	private:
		UIPackInstallPresenterClass & Data;
};

}


std::unique_ptr<UIViewClass> UI_Pack_Install_View(UIPackInstallPresenterClass & presenter)
{
	return(std::make_unique<UIPackInstallViewClass>(presenter));
}
