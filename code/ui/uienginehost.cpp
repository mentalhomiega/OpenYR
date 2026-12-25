/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/uienginehost.h"

#include "_keyboar.h"
#include "_rules.h"
#include "_ui.h"
#include "_xmouse.h"
#include "audio/audioengine.h"
#include "conquer.h"
#include "data.h"
#include "dbgprint.h"
#include "gamedlg.h"
#include "globals.h"
#include "glyphtruetype.h"
#include "goptions.h"
#include "gscreen.h"
#include "houstype.h"
#include "init.h"
#include "keyboard.h"
#include "csf.h"
#include "language/language.h"
#include "lobbycolor.h"
#include "mainloop.h"
#include "mixfile.h"
#include "mods.h"
#include "movies.h"
#include "msgloop.h"
#include "netshare.h"
#include "rules.h"
#include "sdl/sdlwindow.h"
#include "session.h"
#include "shellmap.h"
#include "side.h"
#include "strutil.h"
#include "ui/hud/uihud.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "ui/uishell.h"
#include "ui/uimodtheme.h"
#include "ui/uitheme.h"
#include "video.h"
#include "voc.h"
#include "wwmouse.h"


std::string UI_Color_Text(COLORREF color)
{
	return(UI_Color_CSS(RGBClass(GetRValue(color), GetGValue(color), GetBValue(color))));
}


static int const UI_STOCK_COLORS[] = {
	TXT_GOLD, TXT_RED, TXT_BLUE, TXT_GREEN, TXT_ORANGE, TXT_SKY_BLUE, TXT_PURPLE, TXT_PINK
};


int UI_Multiplay_House_Count(void)
{
	return((int)HouseTypeClass::Lobby_Countries().size());
}


int UI_Multiplay_House_At(int position)
{
	std::vector<int> const list = HouseTypeClass::Lobby_Countries();
	return(position >= 0 && position < (int)list.size() ? list[position] : -1);
}


char const * UI_House_Name(int house)
{
	return(HouseTypes[house]->Full_Name());
}


std::string UI_House_Tip(int house)
{
	HouseTypeClass const * type = HouseTypes[house];
	return(type->StatusText.empty() ? std::string() : Fetch_String_UTF8(type->StatusText.c_str()));
}


std::string UI_Stock_Color_Label(int index)
{
	std::string name = UI_Stock_Color_Name(index);
	if (name.empty() && index < ARRAY_SIZE(UI_STOCK_COLORS)) {
		name = Sentence_Case(Fetch_String(UI_STOCK_COLORS[index]));
	}
	return(name);
}


std::string UI_Stock_Color_Text(int index)
{
	return(UI_Color_Text(Lobby_Color_Ref(index)));
}


std::vector<std::string> UI_Difficulty_Names(void)
{
	std::vector<std::string> names;
	for (int index = 0; index < OptionsClass::MAX_DIFFICULTY_SETTING; index++) {
		names.push_back(Fetch_String(GameDifficultyNames[index]));
	}
	return(names);
}


class UIEngineHostClass : public UIShellHostClass
{
	public:
		virtual UIFrameRect Frame(void) const override
		{
			VideoScaleInfo const & scale = Video_Get_Scale_Info();
			UIFrameRect frame;
			frame.X = scale.DestX;
			frame.Y = scale.DestY;
			frame.Width = scale.DestWidth;
			frame.Height = scale.DestHeight;
			frame.ScaleX = scale.ScaleX;
			frame.ScaleY = scale.ScaleY;
			return(frame);
		}

		virtual void Mark_Overlay_Dirty(void) override
		{
			Video_Mark_Overlay_Dirty();
		}

		virtual void Present_If_Dirty(void) override
		{
			Video_Present_If_Dirty();
		}

		virtual void Present_Now(void) override
		{
			Video_Present_Now();
		}

		virtual bool Movie_Playing(void) const override
		{
			return(Movie_Is_Playing());
		}

		virtual void Play_Sample(char const * name, float volume) override
		{
			if (Options.SoundVolume <= 0.0) {
				return;
			}
			AudioEngine.Play_Sample(MixFileClass::Retrieve(name), AUDIO_GROUP_SFX, volume, 255);
		}

		virtual void Play_Click(void) override
		{
			UIModTheme const * theme = UI_Mod_Theme();
			if (theme != nullptr && !theme->ClickSound.empty() && Options.SoundVolume > 0.0) {
				AudioEngine.Open_Stream(theme->ClickSound.c_str(), AUDIO_GROUP_SFX, 0.8f, false);
				return;
			}
			Sound_Effect(Rule->GenericClick);
		}

		virtual void Play_Hover(void) override
		{
			UIModTheme const * theme = UI_Mod_Theme();
			if (theme != nullptr && !theme->HoverSound.empty() && Options.SoundVolume > 0.0) {
				AudioEngine.Open_Stream(theme->HoverSound.c_str(), AUDIO_GROUP_SFX, 0.5f, false);
			}
		}

		virtual UIModTheme const * Mod_Theme(void) const override
		{
			return(UI_Mod_Theme());
		}

		virtual bool Animate_Screens(void) const override
		{
			return(true);
		}

		virtual int Art_Magnification(void) const override
		{
			if (Options.ScaleMode != VIDEO_SCALE_PIXELART) {
				return(1);
			}

			UIFrameRect frame = Frame();
			float ratio = frame.ScaleX < frame.ScaleY ? frame.ScaleX : frame.ScaleY;
			if (ratio <= 1.0f) {
				return(1);
			}

			int factor = (int)ratio;
			if ((float)factor < ratio - 0.001f) {
				factor++;
			}
			return(factor);
		}

		virtual bool Bitmap_System_Font(void) const override
		{
			return(Options.BitmapSystemFont);
		}

		virtual bool Developer_Keys_Armed(void) const override
		{
			return(Debug_Flag);
		}

		virtual void Clear_Keyboard_Queue(void) override
		{
			Keyboard->Clear();
		}

		virtual void Focus_Main_Window(void) override
		{
			Main_Window_Take_Focus();
		}

		virtual bool Take_Capture(void) override
		{
			if (Main_Window_Mouse_Captured()) {
				return(false);
			}
			Main_Window_Capture_Mouse(true);
			return(Main_Window_Mouse_Captured());
		}

		virtual void Release_Capture(void) override
		{
			Main_Window_Capture_Mouse(false);
		}

		virtual bool Key_Down(int virtualkey) const override
		{
			return(Main_Window_Key_Down(virtualkey));
		}

		virtual bool Key_Toggled(int virtualkey) const override
		{
			return(Main_Window_Key_Toggled(virtualkey));
		}

		virtual std::string System_Font_Path(char const * face) const override
		{
			return(System_Font_File_Path(face));
		}

		// Looked up per screen, since a saved game mounts archives before the side list exists.
		virtual std::string Side_Name(int side) const override
		{
			if (side < 0 || side >= Sides.Count() || Sides[side] == NULL) {
				return(std::string());
			}
			return(std::string(Sides[side]->Name()));
		}

		virtual void Apply_Cursor(UICursor cursor) override
		{
			Main_Window_Set_Cursor(Main_Window_System_Cursor(cursor));
		}

		virtual void Restore_Game_Cursor(void) override
		{
			WWMouseClass * mouse = (WWMouseClass *)MouseCursor;
			if (mouse != NULL) {
				mouse->Refresh_Pointer_Scale();
			}
			if (mouse == NULL || !mouse->Show_Game_Pointer()) {
				Main_Window_Set_Cursor(Main_Window_System_Cursor(UI_CURSOR_ARROW));
			}
		}

		virtual std::string Clipboard_Text(void) const override
		{
			return(Main_Window_Clipboard_Text());
		}

		virtual void Set_Clipboard_Text(std::string const & text) override
		{
			Main_Window_Set_Clipboard_Text(text);
		}

		virtual char const * String(int id) const override
		{
			return(Fetch_String(id));
		}

		virtual int Milliseconds(void) const override
		{
			return((int)GetTickCount64());
		}

		virtual float Menu_Reference_Width(void) const override
		{
			return(UI_Theme_Reference_Width());
		}

		virtual float Menu_Reference_Height(void) const override
		{
			return(UI_Theme_Reference_Height());
		}

		virtual void Update_Hud(void) override
		{
			UIHud.Update();
		}

		virtual bool Game_Running(void) const override
		{
			return(ScenarioActive);
		}

		virtual UIMenuTintType Menu_Tint(void) const override
		{
			return(UI_Theme_Tint());
		}

		virtual int Menu_Tint_Count(void) const override
		{
			return(UI_Theme_Tint_Count());
		}

		virtual UIMenuTint const & Menu_Tint_Info(UIMenuTintType tint) const override
		{
			return(UI_Theme_Tint_Info(tint));
		}

		virtual bool Live_Background(void) const override
		{
			return(Shellmap_Running());
		}

		virtual bool Title_Art_Missing(void) const override
		{
			return(UI_Theme_Title_Art_Missing());
		}

		virtual std::string Title_Art_Name(void) const override
		{
			std::vector<ModClass> const & mods = Active_Mods();
			return(mods.empty() || mods.back().Name.empty() ? std::string("OpenYR") : mods.back().Name);
		}

		virtual std::string Title_Art_Logo(void) const override
		{
			return(UI_Mod_Theme_Logo());
		}

		virtual void Log(char const * text) override
		{
			DebugString("%s", text);
		}
};


UIShellHostClass & UI_Engine_Host(void)
{
	static UIEngineHostClass host;
	return(host);
}


/// <summary>
/// Services the game once while a modal screen is up. A network match keeps running its game
/// loop under the screen, so it stays in step with the other players; otherwise only the
/// maintenance callback runs.
/// </summary>
/// <returns>True once the match has ended, which closes the screen.</returns>
bool UI_Service_Game(void)
{
	static bool inmainloop = false;

	Windows_Message_Handler();

	if (Shellmap_Running()) {
		Call_Back();
		Shellmap_Service();
		return(false);
	}

	// Main_Loop needs the local house, which a launch that was refused before its match started never sets.
	if (PlayerPtr != NULL && Session.Type != GAME_NORMAL && Session.Type != GAME_SKIRMISH && !Session.NetOpen && !Session.Suspended) {
		if (!inmainloop) {
			inmainloop = true;
			bool ended = Main_Loop();
			inmainloop = false;
			return(ended);
		}
	} else {
		Call_Back();
		Redraw_Map_After_Device_Restart();
	}

	return(false);
}


/// <summary>
/// Services the game as UI_Service_Game does, then restores the title screen behind a modal dialog.
/// </summary>
/// <returns>True once the match has ended, which closes the screen.</returns>
bool UI_Service_Title(void)
{
	bool ended = UI_Service_Game();
	Title_Screen_Restore();
	return(ended);
}


/// <summary>
/// Shows a screen modally, servicing the game as the modal screen beneath it does, or with
/// UI_Service_Game when there is none.
/// </summary>
UIResult UI_Run_Modal(UIViewClass & view, bool hideparent)
{
	UIServiceCallback const * running = UIShell.Running_Service();
	if (running != nullptr) {
		return(UIShell.Run_Modal(view, *running, hideparent));
	}
	return(UIShell.Run_Modal(view, UI_Service_Game, hideparent));
}


void UI_Serve_Screen(void)
{
	if (!UIShell.Screen_Shown()) {
		return;
	}

	Windows_Message_Handler();
	UIShell.Serve_Shown_Screen();
}


void UI_On_Archives_Change(int side)
{
	UIShell.On_Archives_Change(side);
}
