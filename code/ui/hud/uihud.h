/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "dialog.hh"
#include "_surface.h"
#include "hud.h"
#include "hudlayout.h"
#include "ui/rml/rmlview.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class UIRmlSurfaceElementClass;


// The picture the HUD is laid out for: its size in window pixels, and how many window pixels one pixel of the
// game's own frame covers (the interface scale). A document sizes its text and margins from Scale so that it
// matches what the code-drawn HUD draws at the same screen size.
struct UIHudFrameType
{
	int Width = 0;
	int Height = 0;
	float Scale = 1.0f;

	bool operator==(UIHudFrameType const &) const = default;
};


// One HUD element: an RmlUi document and the data model it shows. Adding an element means writing a subclass that
// binds its data, listing it in the Entries table of uihud.cpp, and writing the document. The element is also an entry
// of the HUD element table (hudlayout.h), which places it.
class UIHudElementClass : public UIRmlViewClass
{
	public:
		UIHudElementClass(UIPresenterClass & presenter, HudElementId id, char const * document, char const * model);

		HudElementId Id(void) const {return(ElementId);}

		// Reads the game and sets the model variables whose value changed, placing the document where the layout puts
		// the element. Returns true when any changed, which is the only thing that makes the overlay draw again.
		virtual bool Update(UIHudFrameType const & frame, HudLayoutClass & layout) = 0;

		// Shows or hides the document and sets its opacity in percent. Returns true when either changed.
		bool Set_Look(bool visible, int opacity);

		// Acts on an intent the document queued, such as the click of a button. Returns true when the element took it.
		virtual bool Handle(UIIntent const &) {return(false);}

		// Reads what the game drew this frame, such as a part of the sidebar surface the document shows. Called from the
		// draw after the game's drawing, before the overlay is presented. Returns true when the document changed.
		virtual bool Drawn(void) {return(false);}

		// Sets the HUD text font the document uses (ui/hud.rcss names it): the game's own bitmap font when bitmap is true,
		// the interface font otherwise. Returns true when that changed.
		bool Set_Font(bool bitmap);

		// Puts the document over the others, as a document shown last stands.
		void Raise(void);

		// A HUD document never takes the keyboard focus from the game.
		virtual void Show(bool modal) override;
		virtual void Sync(void) override {}

		// A shown element that the table marks as taking clicks gets the pointer where its document has something under
		// it; the document's own rules (pointer-events) say where.
		virtual bool Takes_Pointer(void) const override;

	protected:
		virtual void Loaded(void) override;

		// The document's surface element with that id, or null.
		UIRmlSurfaceElementClass * Surface_Element(char const * id);

		// Stores value in field and marks the model variable changed, unless it holds that value already.
		template<class T>
		bool Assign(T & field, T const & value, char const * variable)
		{
			if (field == value) {
				return(false);
			}
			field = value;
			Dirty({variable});
			return(true);
		}

		// Stores a box of HUD pixels as the left, top, width and height variables in window pixels at the frame's scale, the
		// size rounded so that neighbouring boxes meet on a pixel edge. Returns whether any of them changed.
		bool Assign_Box(std::string & left, std::string & top, std::string & width, std::string & height, Rect const & box, float scale);

	private:
		HudElementId ElementId;
		bool LookVisible = true;
		int LookOpacity = 100;
};


// Tells whether the game drew on a surface since the pictures taken from it were last read, so that a frame where it did not
// costs no comparison. The surface is the sidebar's unless the variable that holds it is given.
class UIHudSurfaceWatchClass
{
	public:
		explicit UIHudSurfaceWatchClass(Surface * const * source = &SidebarSurface) : Source(source) {}

		bool Unchanged(void) const {return(Known && Hud_Surface_Changes(*Source) == Seen);}

		// Takes the count after the pictures were read, since reading counts as a draw.
		void Record(void)
		{
			Seen = Hud_Surface_Changes(*Source);
			Known = true;
		}

		// The next frame reads the pictures whatever was drawn, as after a change of what the pictures are made with.
		void Forget(void) {Known = false;}

	private:
		Surface * const * Source;
		unsigned Seen = 0;
		bool Known = false;
};


// A picture the game draws at the size of the element that shows it: given that size in window pixels, the surface that
// holds the picture at that size, or null while there is none yet. A size of 0 by 0 says the element shows it no more.
using HudScreenPicture = Surface * (*)(int width, int height);


// A part of the sidebar surface, or of another surface the game draws on, that a document shows in one of its surface
// elements, stretched over the element's box. A picture with a screen source shows that source instead, pixel for pixel, once
// the game draws it at the element's size, and the part until then.
class UIHudPictureClass
{
	public:
		UIHudPictureClass(char const * id, HudPictureType type, Surface * const * source = &SidebarSurface) : Id(id), Type(type), Source(source) {}
		UIHudPictureClass(char const * id, HudPictureType type, HudScreenPicture screen) : Id(id), Type(type), Source(&SidebarSurface), Screen(screen) {}
		~UIHudPictureClass(void);

		// Shows the picture in that element of a document just loaded, or in none.
		void Attach(UIRmlSurfaceElementClass * surface);

		// Sends the part's pixels to the element when they changed since they were last sent, only the rows that changed.
		// Returns true when sent.
		bool Show(Rect const & part);

		// Asks the screen source for the picture at the element's size. True when the game drew on that picture since it was
		// last sent, or the picture came or went, so the next Show sends it even when the sidebar surface did not change.
		bool Due(void);

		// Sends the part again at the next Show, as after a change of the look the picture is made with.
		void Resend(void) {Last.clear();}

		char const * Id;

	private:
		bool Show_From(Surface * source, Rect const & part);

		HudPictureType Type;
		Surface * const * Source;
		HudScreenPicture Screen = nullptr;
		Surface * ScreenSource = nullptr;	// What the screen source gave at the last Due, null for the part.
		bool ScreenSent = false;
		unsigned ScreenSeen = 0;
		UIRmlSurfaceElementClass * Element = nullptr;
		std::vector<unsigned short> Last;
		std::vector<std::uint8_t> Rgba;
};


// A CSS length in window pixels for a length in frames, rounded to a whole pixel.
std::string UI_Hud_Pixels(float frames, float scale);

// The CSS length of the chrome's unit at a scale: one pixel of the game's frame in whole window pixels, at least one. A
// half rounds down, so the lines stay thin at a HUD size of 150 percent.
std::string UI_Hud_Unit(float scale);

// The height of a line of text the code-drawn HUD prints in the font of a print style, in pixels of the game's frame. A
// document sets its text this high, times the frame's scale and the element's own scale, so that it stands as tall as
// that drawing at every size.
int UI_Hud_Text_Height(TextPrintType font);


// A named box of a document, in frame pixels.
struct UIHudPart
{
	std::string Name;
	Rect Box;
};


class UIHudClass
{
	public:
		// Shows or hides the elements for the state of the game, and updates their data. Called before each interface
		// pass.
		void Update(void);

		// Lets each element read what the game drew, then marks the overlay changed when an element's value changed
		// since the last call. The draw calls it, so the present that shows the change is the draw's own. A mark made
		// earlier in the frame lets the message pump present the old picture first, and that extra present waits for the
		// display.
		void Present_Changes(void);

		// Is the element's document up, so that the code that drew the same thing leaves it out?
		bool Replaces(char const * name) const;

		// How many elements are on the screen now.
		int Shown_Count(void) const;

		// The elements of the debug console's document that have an id, with their boxes in frame pixels, for the autotest
		// steps that click them. Empty while the window is down.
		std::vector<UIHudPart> Debug_Console_Parts(void) const;

		// Gives an intent a document queued to the element that takes it.
		void Execute(UIIntent const & intent);

		void Shutdown(void);

		// Takes every element off the screen while a full-screen screen such as the mission score stands over the game,
		// and puts them back when it is lifted. Calls nest.
		void Suspend(bool suspended);
		bool Is_Suspended(void) const;

	private:
		// Takes every document down, the debug console's too. The next Update puts back the wanted ones.
		void Hide_All(void);

		bool Changed = false;
};

extern UIHudClass UIHud;

// Suspends the HUD for as long as it lives.
class UIHudSuspendClass
{
	public:
		UIHudSuspendClass(void) {UIHud.Suspend(true);}
		~UIHudSuspendClass(void) {UIHud.Suspend(false);}
		UIHudSuspendClass(UIHudSuspendClass const &) = delete;
		UIHudSuspendClass & operator=(UIHudSuspendClass const &) = delete;
};

std::unique_ptr<UIHudElementClass> UI_Hud_Make_Timers(UIPresenterClass & presenter);
std::unique_ptr<UIHudElementClass> UI_Hud_Make_Messages(UIPresenterClass & presenter);

// The width of a character in the message document, in pixels of the list at 100 percent, or 0 while the document is not up.
float UI_Hud_Message_Char_Width(char32_t code);

std::unique_ptr<UIHudElementClass> UI_Hud_Make_Fps(UIPresenterClass & presenter);
std::unique_ptr<UIHudElementClass> UI_Hud_Make_Command_Bar(UIPresenterClass & presenter);
std::unique_ptr<UIHudElementClass> UI_Hud_Make_Panel(UIPresenterClass & presenter);
std::unique_ptr<UIHudElementClass> UI_Hud_Make_Sidebar(UIPresenterClass & presenter);
std::unique_ptr<UIHudElementClass> UI_Hud_Make_Command_Strip(UIPresenterClass & presenter);
std::unique_ptr<UIHudElementClass> UI_Hud_Make_Credits(UIPresenterClass & presenter);
std::unique_ptr<UIHudElementClass> UI_Hud_Make_Tooltip(UIPresenterClass & presenter);
std::unique_ptr<UIHudElementClass> UI_Hud_Make_Replay(UIPresenterClass & presenter);
std::unique_ptr<UIHudElementClass> UI_Hud_Make_Watch(UIPresenterClass & presenter);
std::unique_ptr<UIHudElementClass> UI_Hud_Make_Debug_Console(UIPresenterClass & presenter);
bool UI_Hud_Fps_Wanted(void);
bool UI_Hud_Replay_Wanted(void);
bool UI_Hud_Command_Bar_Wanted(void);
bool UI_Hud_Command_Strip_Wanted(void);
bool UI_Hud_Credits_Wanted(void);
bool UI_Hud_Panel_Wanted(void);
