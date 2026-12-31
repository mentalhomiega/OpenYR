/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uiscreen.h"
#include "ui/uiview.h"

// windowsx.h defines macros with the names of these RmlUi Element methods.
#ifdef GetFirstChild
#undef GetFirstChild
#undef GetNextSibling
#endif

#include <RmlUi/Core/DataModelHandle.h>
#include <RmlUi/Core/DataTypeRegister.h>
#include <RmlUi/Core/EventListener.h>
#include <RmlUi/Core/ID.h>
#include <RmlUi/Core/Types.h>
#include <map>
#include <vector>

namespace Rml
{
	class Context;
	class ElementDocument;
	class ElementFormControlSelect;
	class Event;
}


struct UIMapPreviewImage;


class UIRmlViewClass : public Rml::EventListener, public UIViewClass
{
	public:
		UIRmlViewClass(UIPresenterClass & presenter, char const * document, char const * model);
		virtual ~UIRmlViewClass(void);

		bool Prepare(Rml::Context & context);
		virtual bool Prepare(UIShellClass & shell) override;
		virtual void Show(bool modal) override;
		virtual void Hide(void) override;
		virtual void Release(void) override;
		virtual UIPresenterClass & Presenter(void) const override { return(Owner); }
		Rml::ElementDocument * Document(void) const { return(Doc); }
		char const * Document_Name(void) const { return(DocumentName.c_str()); }
		virtual char const * Name(void) const override { return(DocumentName.c_str()); }
		virtual bool Is_Shown(void) const override;

		virtual float Reveal_Width(void) const override;
		virtual void Reveal_To(float width) override;
		virtual void Reveal_Done(void) override;
		virtual void Placed(void) override;
		virtual void Set_Tab(int tab, std::vector<UISettingsTabEntry> const & bar) override;
		virtual void Sync(void) override {}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) = 0;
		virtual void Loaded(void) {}
		virtual void ProcessEvent(Rml::Event & event) override;
		void Queue(char const * name, int value = 0, char const * text = nullptr);
		// Sends the element's events of the kind to this view until Release. The document outlives the view, so a listener added
		// to an element directly would be called after the view is gone.
		void Listen(Rml::Element & element, Rml::EventId id, bool capture = false);
		// Marks each of the bound variables as changed, so the document redraws what shows them.
		void Dirty(std::initializer_list<char const *> names);
		// Sets the image on the surface element with the id and stores the image's generation in shown. Nothing
		// happens when shown already holds that generation, or when the document or the surface is missing.
		void Show_Surface(char const * id, int & shown, UIMapPreviewImage const & image);
		void Walk_Buttons(void);
		// Lays the element overlay_id over the part of the surface surface_id that the image covers (a surface draws its
		// picture whole, centred in its box), so a child placed by fractions of the overlay lands on the picture. The overlay
		// must be absolutely placed in the surface's parent. last holds what was set, so nothing changes while the box does not.
		void Fit_Overlay(char const * surface_id, char const * overlay_id, UIMapPreviewImage const & image, int (&last)[4]);

		Rml::DataModelHandle Model;

		// Set by a view whose controls take their values from its model: a change a control reports while the shell updates the
		// document, or before the view is shown, is the control clamping a value the model gave it, and is not queued.
		bool IgnoreModelChanges = false;

	private:
		static bool Sounds_A_Click(Rml::Element const * element);
		static bool Takes_Enter(Rml::Element const * element);
		static bool Is_Disabled(Rml::Element const * element);
		static bool Is_Pressable(Rml::Element const * element);
		static Rml::Element * Holder_Of(Rml::Element * list);
		static int Line_Count(Rml::Element * list);
		static Rml::ElementList Rows_Of(Rml::Element * list);
		static int Selected_Row(Rml::ElementList const & rows);
		static Rml::String Row_Text(Rml::Element * row);
		Rml::Element * List_Of(Rml::Element * element) const;
		Rml::Element * Default_List(void) const;
		Rml::ElementFormControlSelect * Open_Select(void) const;
		bool Navigate_List(Rml::Element * list, int key);
		bool Step_Range(Rml::Element * element, int key);
		bool Navigate_Grid(Rml::Element * element, int key);
		bool Enter_Default_Grid(int key);
		bool Type_Ahead(Rml::Element * list, Rml::String const & text);
		void Mark_Keyboard(void);
		// Plays the click and marks the keyboard, as Enter or Space on a button or pressable control does.
		void Click_From_Key(void);
		void Apply_Tabs(void);
		// Fills the frame's tab bar with a button for each tab of ViewBar, unless it holds them already.
		void Build_Tab_Bar(Rml::Element & tabs);
		// The tab this view stands for, as Set_Tab gave it; UI_TAB_NONE when the view is not a page.
		UISettingsTab Tab_Of_View(void) const;
		// The entry of ViewBar for the tab, or nullptr when the bar does not offer it.
		UISettingsTabEntry const * Bar_Entry(int tab) const;
		bool Step_Tab(Rml::Event & event, int key);
		bool Step_Segment(Rml::Event & event, int key);
		void Place_Wallpaper(void);
		void Size_Grips(void);
		static void Show_Row(Rml::Element * list, Rml::Element * row);
		void Follow_Lists(void);
		Rml::Element * Tip_Of(Rml::Element * element) const;
		void Drop_Tip(void);
		void Serve_Tip(void);
		void Serve_Focus_Description(void);
		void Describe_Pointed(Rml::Element * element);

		struct Listened
		{
			Rml::ObserverPtr<Rml::Element> Element;
			Rml::EventId Id;
			bool Capture;
		};

		UIPresenterClass & Owner;
		std::vector<Listened> Listening;
		Rml::Context * Host = nullptr;
		UIShellClass * Shell = nullptr;
		Rml::ElementDocument * Doc = nullptr;
		Rml::UniquePtr<Rml::DataTypeRegister> Types;
		bool ModelCreated = false;
		std::map<Rml::Element *, int> Followed;
		std::map<Rml::Element *, int> Logged;
		Rml::ObserverPtr<Rml::Element> Tipped;	// a refresh can delete the control
		Rml::Vector2f TipAt;
		int TipArmed = 0;
		int TipDropped = 0;
		bool TipUp = false;
		bool FocusMoved = false;	// the text about the focused control is due
		Rml::ObserverPtr<Rml::Element> Described;	// what the pointer was over when the description was last set
		bool IsPointerDescribed = false;	// the description is of what the pointer is over, not of the focused control
		bool IsPointerPressed = false;		// the last press was of the mouse, not of a key
		float Wallpaper = 1.0e9f;
		bool Anchored = false;
		// Set by Set_Tab for a view that is one page of a tabbed Settings screen; UI_TAB_NONE otherwise.
		UISettingsTab ViewTab = UI_TAB_NONE;
		std::vector<UISettingsTabEntry> ViewBar;
		Rml::String DocumentName;
		Rml::String ModelName;
};


bool UI_Apply_Style_Sheet(Rml::ElementDocument & document, Rml::String const & name);
