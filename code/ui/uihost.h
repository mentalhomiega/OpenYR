/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uiinput.h"
#include "ui/uimodtheme.h"
#include "ui/uitheme.h"
#include "win.h"

#include <string>


struct UIFrameRect
{
	int X;
	int Y;
	int Width;
	int Height;
	float ScaleX;
	float ScaleY;
};


class UIShellHostClass
{
	public:
		virtual ~UIShellHostClass(void) = default;
		virtual UIFrameRect Frame(void) const = 0;
		virtual void Mark_Overlay_Dirty(void) = 0;
		virtual void Present_If_Dirty(void) = 0;
		virtual void Present_Now(void) = 0;
		virtual bool Movie_Playing(void) const = 0;

		virtual void Play_Sample(char const * name, float volume) = 0;
		virtual void Play_Click(void) = 0;
		virtual bool Animate_Screens(void) const = 0;
		virtual int Art_Magnification(void) const = 0;
		virtual bool Bitmap_System_Font(void) const = 0;
		virtual bool Developer_Keys_Armed(void) const = 0;
		virtual void Clear_Keyboard_Queue(void) = 0;
		virtual void Focus_Main_Window(void) = 0;
		virtual bool Take_Capture(void) = 0;
		virtual void Release_Capture(void) = 0;

		virtual bool Key_Down(int virtualkey) const = 0;
		virtual bool Key_Toggled(int virtualkey) const = 0;
		virtual std::string System_Font_Path(char const * face) const = 0;
		virtual std::string Side_Name(int side) const = 0;
		virtual void Apply_Cursor(UICursor cursor) = 0;
		virtual void Restore_Game_Cursor(void) = 0;
		virtual std::string Clipboard_Text(void) const = 0;
		virtual void Set_Clipboard_Text(std::string const & text) = 0;

		virtual char const * String(int id) const = 0;
		virtual void Log(char const * text) = 0;
		virtual int Milliseconds(void) const = 0;

		// The screen size the menus are laid out for; zero leaves them at the game's own scale.
		virtual float Menu_Reference_Width(void) const { return(0.0f); }
		virtual float Menu_Reference_Height(void) const { return(0.0f); }

		// Is a game in progress behind the menus?
		virtual bool Game_Running(void) const { return(false); }

		// The faction tint the modern menus are coloured with, and the tints there are to choose from.
		virtual UIMenuTintType Menu_Tint(void) const { return(UI_TINT_ALLIED); }
		virtual int Menu_Tint_Count(void) const { return(UI_TINT_BUILTIN_COUNT); }
		virtual UIMenuTint const & Menu_Tint_Info(UIMenuTintType tint) const { return(UI_Theme_Builtin_Tint(tint)); }

		// The menu theme of the mod in force, or null for none.
		virtual UIModTheme const * Mod_Theme(void) const { return(nullptr); }

		// Plays the theme's hover sound when it has one.
		virtual void Play_Hover(void) {}

		// Is the menu battle drawn behind the menus, in place of the title art?
		virtual bool Live_Background(void) const { return(false); }

		// Has the title picture no art, so the classic style must not cut its column and bar from it?
		virtual bool Title_Art_Missing(void) const { return(false); }

		// The name the classic style prints in the title art's place when the art is missing: the mod in force, else the game's.
		virtual std::string Title_Art_Name(void) const { return(std::string()); }

		// The mod theme's logo picture, which the classic style draws in the title art's place when the art is missing; empty when there is none.
		virtual std::string Title_Art_Logo(void) const { return(std::string()); }

		// Brings the data of the HUD documents up to date before an interface pass.
		virtual void Update_Hud(void) {}
};
