/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/report/uireport.h"

#include "ui/rml/rmlview.h"

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#include <utility>


UIReportPresenterClass::UIReportPresenterClass(UIReportState state, UIReportServiceClass & service) :
	State(std::move(state)),
	Service(service)
{
}


void UIReportPresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "words") {
		if (State.Stage == UIReportStage::Ready) {
			State.Words = intent.Text;
		}
	} else if (intent.Name == "send") {
		if (Can_Send()) {
			bool const queued = Service.Send(State.Words);
			State.Stage = queued ? UIReportStage::Sending : UIReportStage::Ready;
			State.Note = queued ? UIReportNote::None : UIReportNote::SaveFailed;
		}
	} else if (intent.Name == "copy") {
		if (Can_Hand_Over()) {
			State.Note = Service.Copy(State.Words) ? UIReportNote::Copied : UIReportNote::CopyFailed;
		}
	} else if (intent.Name == "folder") {
		if (Can_Hand_Over()) {
			State.Note = Service.Open_Folder(State.Words) ? UIReportNote::None : UIReportNote::FolderFailed;
		}
	} else if (intent.Name == "close" || intent.Name == "cancel") {
		Result = UI_RESULT_CANCELLED;
	} else if (intent.Name == "ok" && State.Stage != UIReportStage::Ready) {
		// Before the report is sent, Enter does nothing: a stray key must neither send it nor lose the text.
		Result = UI_RESULT_ACCEPTED;
	}
}


void UIReportPresenterClass::Refresh(void)
{
	if (State.Stage == UIReportStage::Sending) {
		State.Stage = Service.Outcome().value_or(UIReportStage::Sending);
	}
}


std::string UIReportPresenterClass::Status(void) const
{
	switch (State.Note) {
		case UIReportNote::Copied:			return("Copied");
		case UIReportNote::CopyFailed:		return("Not copied");
		case UIReportNote::FolderFailed:	return("Folder not opened");
		case UIReportNote::SaveFailed:		return("Not saved");
		default:							break;
	}
	switch (State.Stage) {
		case UIReportStage::Sending:		return("Sending");
		case UIReportStage::Sent:			return("Sent");
		case UIReportStage::Waiting:
		case UIReportStage::Refused:		return("Could not be sent");
		default:							return(State.CanSend ? "" : "Sending is off");
	}
}


std::string UIReportPresenterClass::Detail(void) const
{
	switch (State.Note) {
		case UIReportNote::Copied:			return("Ctrl+V in a chat attaches the zip.");
		case UIReportNote::CopyFailed:		return("The zip could not be saved or copied.");
		case UIReportNote::FolderFailed:	return("The Reports folder could not be opened.");
		case UIReportNote::SaveFailed:		return("The Reports folder could not be written.");
		default:							break;
	}
	switch (State.Stage) {
		case UIReportStage::Sending:		return("The game goes on sending if this window is closed.");
		case UIReportStage::Sent:			return("Thank you.");
		case UIReportStage::Waiting:		return("The zip is kept, and the next game start tries again.");
		case UIReportStage::Refused:		return("The zip is kept in the Reports folder.");
		default:							return(State.CanSend ? "" : "Copy or Open Folder gives the zip to pass on.");
	}
}


namespace
{

class UIReportViewClass : public UIRmlViewClass
{
	public:
		explicit UIReportViewClass(UIReportPresenterClass & presenter) :
			UIRmlViewClass(presenter, "report.rml", "report"),
			Data(presenter)
		{
		}

		virtual void Sync(void) override
		{
			Dirty({ "words", "locked", "cansend", "canhandover", "status", "detail" });
		}

		virtual void Placed(void) override
		{
			UIRmlViewClass::Placed();
			if (Focused || Document() == nullptr) {
				return;
			}
			Focused = true;
			Rml::Element * const field = Document()->GetElementById("words");
			if (field != nullptr && !Data.State.Late) {
				field->Focus();
			}
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			UIReportPresenterClass & data = Data;
			return(model.RegisterArray<std::vector<std::string>>()
				&& model.Bind("title", &data.State.Title)
				&& model.Bind("files", &data.State.Files)
				&& model.Bind("words", &data.State.Words)
				&& model.Bind("late", &data.State.Late)
				&& model.BindFunc("locked", [&data](Rml::Variant & out) { out = data.State.Stage != UIReportStage::Ready; })
				&& model.BindFunc("cansend", [&data](Rml::Variant & out) { out = data.Can_Send(); })
				&& model.BindFunc("canhandover", [&data](Rml::Variant & out) { out = data.Can_Hand_Over(); })
				&& model.BindFunc("status", [&data](Rml::Variant & out) { out = data.Status(); })
				&& model.BindFunc("detail", [&data](Rml::Variant & out) { out = data.Detail(); }));
		}

	private:
		UIReportPresenterClass & Data;
		bool Focused = false;
};

}


std::unique_ptr<UIViewClass> UI_Report_View(UIReportPresenterClass & presenter)
{
	return(std::make_unique<UIReportViewClass>(presenter));
}
