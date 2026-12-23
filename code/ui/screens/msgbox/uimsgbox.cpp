/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/msgbox/uimsgbox.h"

#include "ui/rml/rmlview.h"

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <utility>


UIMessageBoxPresenterClass::UIMessageBoxPresenterClass(std::string text, std::vector<std::string> captions, int defaultresponse) :
	Text(std::move(text)),
	Default(defaultresponse)
{
	static int const _slots[3][3] = {
		{ 1, 0, 0 },
		{ 0, 2, 0 },
		{ 0, 2, 1 },
	};

	std::vector<UIMessageButton> present;
	for (int index = 0; index < (int)captions.size() && index < 3; index++) {
		if (!captions[index].empty()) {
			UIMessageButton button;
			button.Caption = captions[index];
			button.Index = index;
			present.push_back(button);
		}
	}

	int count = (int)present.size();
	for (UIMessageButton & button : present) {
		button.Slot = _slots[count - 1][button.Index];
	}

	for (int slot = 0; slot < 3; slot++) {
		for (UIMessageButton const & button : present) {
			if (button.Slot == slot) {
				Buttons.push_back(button);
			}
		}
	}
}


void UIMessageBoxPresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "button") {
		Choice = intent.Value;
		Result = UI_RESULT_ACCEPTED;
	} else if (intent.Name == "ok") {
		Choice = Default;
		Result = UI_RESULT_ACCEPTED;
	} else if (intent.Name == "cancel") {
		Choice = 1;
		Result = UI_RESULT_CANCELLED;
	}
}


void UIMessageBoxPresenterClass::Refresh(void)
{
}


namespace
{

class UIMessageBoxViewClass : public UIRmlViewClass
{
	public:
		explicit UIMessageBoxViewClass(UIMessageBoxPresenterClass & presenter) :
			UIRmlViewClass(presenter, "message.rml", "message"),
			Data(presenter)
		{
		}

		virtual void Sync(void) override
		{
			if (!IsFitted) {
				Fit_Text();
			}
			if (Data.Text != Shown) {
				Shown = Data.Text;
				Model.DirtyVariable("text");
			}
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIMessageButton> button = model.RegisterStruct<UIMessageButton>();
			if (!button) {
				return(false);
			}
			button.RegisterMember("caption", &UIMessageButton::Caption);
			button.RegisterMember("index", &UIMessageButton::Index);
			button.RegisterMember("slot", &UIMessageButton::Slot);

			return(model.RegisterArray<std::vector<UIMessageButton>>() && model.Bind("text", &Data.Text) && model.Bind("buttons", &Data.Buttons));
		}

		virtual void Loaded(void) override
		{
			Rml::Element * buttons = Document()->GetElementById("buttons");
			if (buttons != nullptr) {
				buttons->SetClass("alone", Data.Buttons.size() == 1);
				buttons->SetClass("three", Data.Buttons.size() == 3);
			}
			Document()->SetClass("net", Data.Network);
		}

	private:
		// Makes the box taller when the text needs more lines than the style's box holds. The text has a height
		// only once the document has been laid out, so this waits for it.
		void Fit_Text(void)
		{
			Rml::Element * const box = Document()->GetElementById("reveal");
			Rml::Element * const text = Document()->GetElementById("text");
			Rml::Element * const lines = Document()->QuerySelector("#text p");
			if (box == nullptr || text == nullptr || lines == nullptr || lines->GetOffsetHeight() <= 0.0f) {
				return;
			}
			IsFitted = true;
			float const room = Document()->GetClientHeight() - box->GetOffsetHeight();
			float const extra = std::min(lines->GetOffsetHeight() - text->GetClientHeight(), room);
			if (extra <= 0.0f) {
				return;
			}
			float const height = box->GetOffsetHeight() + extra;
			text->SetProperty("height", std::to_string(text->GetClientHeight() + extra) + "px");
			box->SetProperty("height", std::to_string(height) + "px");
			box->SetProperty("margin-top", std::to_string(-height / 2.0f) + "px");
		}

		UIMessageBoxPresenterClass & Data;
		bool IsFitted = false;
		std::string Shown;
};

}


std::unique_ptr<UIViewClass> UI_Message_Box_View(UIMessageBoxPresenterClass & presenter)
{
	return(std::make_unique<UIMessageBoxViewClass>(presenter));
}
