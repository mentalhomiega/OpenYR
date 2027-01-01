/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/uishell.h"
#include "testscratch.h"

#include "ui/rml/rmlfontfallback.h"
#include "ui/rml/rmlfontfon.h"
#include "ui/rml/rmlimage.h"
#include "ui/rml/rmlkeys.h"
#include "ui/rml/rmlrender.h"
#include "ui/rml/rmlrendermath.h"
#include "ui/rml/rmlsurface.h"
#include "ui/rml/rmlsystem.h"
#include "ui/rml/rmlview.h"
#include "ui/screens/classicopt/uiclassicopt.h"
#include "ui/screens/credits/uicredits.h"
#include "optionsettings.h"
#include "bgfxbackend.h"
#include "ui/screens/display/uidisplay.h"
#include "ui/screens/gamectrl/uigamectrl.h"
#include "ui/screens/gameopt/uigameopt.h"
#include "ui/screens/keys/uikeys.h"
#include "ui/screens/players/uiplayers.h"
#include "ui/screens/keyboard/uikeyboard.h"
#include "keybindings.h"
#include "ui/uisettingshost.h"
#include "ui/screens/mainopt/uimainopt.h"
#include "ui/screens/mapgen/uimapgen.h"
#include "ui/screens/missionsel/uimissionsel.h"
#include "ui/screens/menu/uimenu.h"
#include "ui/screens/mods/uimods.h"
#include "ui/screens/movies/uimovies.h"
#include "ui/screens/msgbox/uimsgbox.h"
#include "ui/screens/report/uireport.h"
#include "ui/screens/netlobby/uinetlobby.h"
#include "ui/screens/reconnect/uireconnect.h"
#include "ui/screens/briefing/uibriefing.h"
#include "ui/screens/restate/uirestate.h"
#include "ui/screens/savegame/uisavegame.h"
#include "ui/screens/scenario/uiscenario.h"
#include "ui/screens/missionscore/uimissionscore.h"
#include "ui/screens/score/uiscore.h"
#include "ui/screens/skirmish/uiskirmish.h"
#include "ui/screens/hudsettings/uihudsettings.h"
#include "ui/screens/settingspage/uisettingspage.h"
#include "ui/screens/sound/uisound.h"
#include "ui/screens/version/uiversion.h"
#include "ui/screens/waitbox/uiwaitbox.h"
#include "ui/uihost.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"
#include "ui/uiview.h"
#include "windowevent.hh"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <map>
#include <string>
#include <thread>
#include <vector>

#undef GetFirstChild
#undef GetNextSibling

#include <RmlUi/Core.h>
#include <RmlUi/Core/Elements/ElementFormControlInput.h>
#include <RmlUi/Core/Elements/ElementFormControlSelect.h>
#include <RmlUi/Core/Elements/ElementFormControlTextArea.h>
#include <RmlUi/Core/Elements/ElementProgress.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include "opents_strings.h"

#include <imgui.h>

extern int UITestSheetLookups;

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


class RecordingRenderInterfaceClass : public UIRmlRenderClass
{
	public:
		int Compiled = 0;
		int Rendered = 0;
		int ReleasedGeometry = 0;
		int Loaded = 0;
		int Generated = 0;
		int ReleasedTextures = 0;
		int Unsupported = 0;
		int Invalid = 0;
		int Frames = 0;
		int Transforms = 0;
		int ClipMasks = 0;
		bool ClipMaskEnabled = false;
		bool ScissorOn = false;
		int Unclipped = 0;
		std::vector<Rml::Rectanglei> Scissors;
		std::function<void(void)> OnRender;

		virtual bool Init(void) override
		{
			return(true);
		}

		virtual void Shutdown(void) override
		{
		}

		virtual void Begin_Frame(int, int, int, int) override
		{
			Frames++;
		}

		virtual void Begin_Dev_Frame(int, int, int, int) override
		{
		}

		virtual void Render_ImGui(ImDrawData *) override
		{
		}

		virtual void Destroy_ImGui_Textures(void) override
		{
		}

		virtual int Texture_Limit(void) const override
		{
			return(4096);
		}

		virtual void Log_Resource_Counts(char const *) const override
		{
		}

		virtual Rml::CompiledGeometryHandle CompileGeometry(Rml::Span<const Rml::Vertex> vertices, Rml::Span<const int> indices) override
		{
			Compiled++;

			std::uint32_t bytes = 0;
			bool finite = std::all_of(vertices.begin(), vertices.end(), [](Rml::Vertex const & vertex) {
				return(std::isfinite(vertex.position.x) && std::isfinite(vertex.position.y) && std::isfinite(vertex.tex_coord.x) && std::isfinite(vertex.tex_coord.y));
			});
			if (!UI_Render_Index_Range(std::span<int const>(indices.data(), indices.size()), vertices.size())
				|| vertices.size() > 65536 || !UI_Render_Byte_Count(vertices.size(), sizeof(Rml::Vertex), bytes) || !finite) {
				Invalid++;
			}

			return((Rml::CompiledGeometryHandle)Compiled);
		}

		virtual void RenderGeometry(Rml::CompiledGeometryHandle, Rml::Vector2f, Rml::TextureHandle) override
		{
			Rendered++;
			if (!ScissorOn) {
				Unclipped++;
			}
			if (OnRender) {
				OnRender();
			}
		}

		virtual void ReleaseGeometry(Rml::CompiledGeometryHandle) override
		{
			ReleasedGeometry++;
		}

		virtual Rml::TextureHandle LoadTexture(Rml::Vector2i & dimensions, Rml::String const &) override
		{
			Loaded++;
			dimensions = Rml::Vector2i(1, 1);
			return((Rml::TextureHandle)(Loaded + Generated));
		}

		virtual Rml::TextureHandle GenerateTexture(Rml::Span<const Rml::byte>, Rml::Vector2i) override
		{
			Generated++;
			return((Rml::TextureHandle)(Loaded + Generated));
		}

		virtual void ReleaseTexture(Rml::TextureHandle) override
		{
			ReleasedTextures++;
		}

		virtual void EnableScissorRegion(bool enable) override
		{
			ScissorOn = enable;
		}

		virtual void SetScissorRegion(Rml::Rectanglei region) override
		{
			Scissors.push_back(region);
		}

		virtual void EnableClipMask(bool enable) override
		{
			ClipMaskEnabled = enable;
		}

		virtual void RenderToClipMask(Rml::ClipMaskOperation, Rml::CompiledGeometryHandle, Rml::Vector2f) override
		{
			ClipMasks++;
		}

		virtual void SetTransform(Rml::Matrix4f const * transform) override
		{
			if (transform != nullptr) {
				Transforms++;
			}
		}

		virtual Rml::LayerHandle PushLayer(void) override
		{
			Unsupported++;
			return(0);
		}

		virtual void CompositeLayers(Rml::LayerHandle, Rml::LayerHandle, Rml::BlendMode, Rml::Span<const Rml::CompiledFilterHandle>) override
		{
			Unsupported++;
		}

		virtual void PopLayer(void) override
		{
			Unsupported++;
		}

		virtual Rml::TextureHandle SaveLayerAsTexture(void) override
		{
			Unsupported++;
			return(0);
		}

		virtual Rml::CompiledFilterHandle SaveLayerAsMaskImage(void) override
		{
			Unsupported++;
			return(0);
		}

		virtual Rml::CompiledFilterHandle CompileFilter(Rml::String const &, Rml::Dictionary const &) override
		{
			Unsupported++;
			return(0);
		}

		virtual void ReleaseFilter(Rml::CompiledFilterHandle) override
		{
		}

		virtual Rml::CompiledShaderHandle CompileShader(Rml::String const &, Rml::Dictionary const &) override
		{
			Unsupported++;
			return(0);
		}

		virtual void RenderShader(Rml::CompiledShaderHandle, Rml::CompiledGeometryHandle, Rml::Vector2f, Rml::TextureHandle) override
		{
			Unsupported++;
		}

		virtual void ReleaseShader(Rml::CompiledShaderHandle) override
		{
		}
};


class CountingSystemInterfaceClass : public Rml::SystemInterface
{
	public:
		int Problems = 0;

		virtual bool LogMessage(Rml::Log::Type type, Rml::String const & message) override
		{
			if (type == Rml::Log::LT_ERROR || type == Rml::Log::LT_ASSERT || type == Rml::Log::LT_WARNING) {
				Problems++;
				std::printf("  RmlUi: %s\n", message.c_str());
			}
			return(true);
		}
};


class TestHostClass : public UIShellHostClass
{
	public:
		UIFrameRect Rect = { 0, 0, 1280, 800, 1.0f, 1.0f };
		bool Captured = false;
		bool Down[256] = {};
		bool Toggled[256] = {};
		int Presents = 0;
		int PresentsNow = 0;
		int Clears = 0;
		int Focuses = 0;
		int Now = 0;
		bool Held = false;
		UIShellClass * Shell = nullptr;
		std::function<void(void)> OnClear;

		virtual bool Key_Down(int virtualkey) const override
		{
			return(Down[virtualkey & 0xFF]);
		}

		virtual bool Key_Toggled(int virtualkey) const override
		{
			return(Toggled[virtualkey & 0xFF]);
		}

		virtual std::string System_Font_Path(char const *) const override
		{
			return(std::string());
		}

		std::string SideName;

		virtual std::string Side_Name(int) const override
		{
			return(SideName);
		}

		std::vector<std::string> Samples;
		int Clicks = 0;

		virtual void Play_Sample(char const * name, float) override
		{
			Samples.push_back(name);
		}

		virtual void Play_Click(void) override
		{
			Clicks++;
		}

		bool Animate = false;

		virtual bool Animate_Screens(void) const override
		{
			return(Animate);
		}

		int Magnification = 1;

		virtual int Art_Magnification(void) const override
		{
			return(Magnification);
		}

		virtual bool Bitmap_System_Font(void) const override
		{
			return(true);
		}

		int Applied = 0;
		int Restored = 0;
		UICursor LastCursor = UI_CURSOR_ARROW;

		virtual void Apply_Cursor(UICursor cursor) override
		{
			Applied++;
			LastCursor = cursor;
		}

		virtual void Restore_Game_Cursor(void) override
		{
			Restored++;
			LastCursor = UI_CURSOR_ARROW;
		}

		std::string Clipboard;

		virtual std::string Clipboard_Text(void) const override
		{
			return(Clipboard);
		}

		virtual void Set_Clipboard_Text(std::string const & text) override
		{
			Clipboard = text;
		}

		virtual UIFrameRect Frame(void) const override
		{
			return(Rect);
		}

		virtual void Mark_Overlay_Dirty(void) override
		{
		}

		virtual void Present_If_Dirty(void) override
		{
			Presents++;
			if (Shell != nullptr) {
				Shell->Render_Overlay();
			}
		}

		virtual void Present_Now(void) override
		{
			Presents++;
			PresentsNow++;
			if (Shell != nullptr) {
				Shell->Render_Overlay();
			}
		}

		virtual bool Movie_Playing(void) const override
		{
			return(false);
		}

		virtual bool Developer_Keys_Armed(void) const override
		{
			return(false);
		}

		virtual void Clear_Keyboard_Queue(void) override
		{
			Clears++;
			if (OnClear) {
				OnClear();
			}
		}

		virtual void Focus_Main_Window(void) override
		{
			Focuses++;
		}

		virtual bool Take_Capture(void) override
		{
			bool took = !Captured;
			Captured = true;
			return(took);
		}

		virtual void Release_Capture(void) override
		{
			Captured = false;
		}

		virtual char const * String(int) const override
		{
			return("string");
		}

		virtual void Log(char const * text) override
		{
			std::printf("  shell: %s", text);
		}

		virtual int Milliseconds(void) const override
		{
			return(Held ? Now : (int)GetTickCount64());
		}
};


class CountingSystemClass : public UIRmlSystemClass
{
	public:
		int Problems = 0;

		explicit CountingSystemClass(UIShellHostClass & host) :
			UIRmlSystemClass(host)
		{
		}

		virtual bool LogMessage(Rml::Log::Type type, Rml::String const & message) override
		{
			if (type == Rml::Log::LT_ERROR || type == Rml::Log::LT_ASSERT || type == Rml::Log::LT_WARNING) {
				Problems++;
			}
			return(UIRmlSystemClass::LogMessage(type, message));
		}
};


struct ShellFixtureType
{
	TestHostClass Host;
	RecordingRenderInterfaceClass * Render;
	CountingSystemClass * System;
	UIShellClass Shell;

	ShellFixtureType(void) :
		Render(new RecordingRenderInterfaceClass()),
		System(new CountingSystemClass(Host)),
		Shell(Host, std::unique_ptr<UIRmlSystemClass>(System), nullptr, std::unique_ptr<UIRmlRenderClass>(Render))
	{
		Host.Shell = &Shell;
	}
};


struct PointType
{
	int X;
	int Y;
};


bool Send(UIShellClass & shell, WindowEvent const & event)
{
	return(shell.Handle_Window_Event(event));
}


bool Move(UIShellClass & shell, PointType at)
{
	WindowEvent event;
	event.Type = WINDOW_EVENT_MOUSE_MOVE;
	event.X = at.X;
	event.Y = at.Y;
	return(Send(shell, event));
}


bool Press(UIShellClass & shell, WindowMouseButton button, PointType at)
{
	WindowEvent event;
	event.Type = WINDOW_EVENT_MOUSE_DOWN;
	event.Button = button;
	event.X = at.X;
	event.Y = at.Y;
	return(Send(shell, event));
}


bool Release(UIShellClass & shell, WindowMouseButton button, PointType at)
{
	WindowEvent event;
	event.Type = WINDOW_EVENT_MOUSE_UP;
	event.Button = button;
	event.X = at.X;
	event.Y = at.Y;
	return(Send(shell, event));
}


bool Wheel(UIShellClass & shell, PointType at, float notches, bool horizontal)
{
	WindowEvent event;
	event.Type = WINDOW_EVENT_MOUSE_WHEEL;
	event.X = at.X;
	event.Y = at.Y;
	event.Wheel = notches;
	event.Horizontal = horizontal;
	return(Send(shell, event));
}


bool Key_Down(UIShellClass & shell, int virtualkey, int modifiers = 0)
{
	WindowEvent event;
	event.Type = WINDOW_EVENT_KEY_DOWN;
	event.VirtualKey = virtualkey;
	event.Modifiers = modifiers;
	return(Send(shell, event));
}


bool Key_Up(UIShellClass & shell, int virtualkey, int modifiers = 0)
{
	WindowEvent event;
	event.Type = WINDOW_EVENT_KEY_UP;
	event.VirtualKey = virtualkey;
	event.Modifiers = modifiers;
	return(Send(shell, event));
}


bool Text(UIShellClass & shell, char32_t code)
{
	WindowEvent event;
	event.Type = WINDOW_EVENT_TEXT;
	event.Text = code;
	return(Send(shell, event));
}


bool Focus(UIShellClass & shell, bool focused)
{
	WindowEvent event;
	event.Type = focused ? WINDOW_EVENT_FOCUS_GAINED : WINDOW_EVENT_FOCUS_LOST;
	return(Send(shell, event));
}


bool Capture_Lost(UIShellClass & shell)
{
	WindowEvent event;
	event.Type = WINDOW_EVENT_CAPTURE_LOST;
	return(Send(shell, event));
}


Rml::Vector2f Center_Of(Rml::Element * element)
{
	return(element->GetAbsoluteOffset(Rml::BoxArea::Border) + element->GetBox().GetSize(Rml::BoxArea::Border) * 0.5f);
}


PointType Element_Point(TestHostClass const & host, Rml::Element * element)
{
	Rml::Vector2f center = Center_Of(element);
	return(PointType{ (int)center.x + host.Rect.X, (int)center.y + host.Rect.Y });
}


void Click_Through_Hook(UIShellClass & shell, TestHostClass & host, Rml::Element * element)
{
	PointType at = Element_Point(host, element);

	Move(shell, at);
	host.Down[VK_LBUTTON] = true;
	Press(shell, WINDOW_BUTTON_LEFT, at);
	host.Down[VK_LBUTTON] = false;
	Release(shell, WINDOW_BUTTON_LEFT, at);
}


bool Slider_Parts(Rml::Element * slider, Rml::Element * & bar, Rml::Element * & track)
{
	bar = nullptr;
	track = nullptr;

	for (int index = 0; index < slider->GetNumChildren(true); index++) {
		Rml::Element * child = slider->GetChild(index);
		if (child->GetTagName() == "sliderbar") {
			bar = child;
		} else if (child->GetTagName() == "slidertrack") {
			track = child;
		}
	}

	return(bar != nullptr && track != nullptr);
}


PointType Past_Track_End(TestHostClass const & host, Rml::Element * bar, Rml::Element * track)
{
	int const y = (int)Center_Of(bar).y + host.Rect.Y;
	int const past = (int)(track->GetAbsoluteOffset(Rml::BoxArea::Border).x + track->GetBox().GetSize(Rml::BoxArea::Border).x) + host.Rect.X + 40;
	return(PointType{ past, y });
}


bool Drag_Slider_To_End(UIShellClass & shell, TestHostClass & host, Rml::Element * slider)
{
	Rml::Element * bar = nullptr;
	Rml::Element * track = nullptr;
	if (!Slider_Parts(slider, bar, track)) {
		return(false);
	}

	PointType const start = Element_Point(host, bar);
	PointType const end = Past_Track_End(host, bar, track);

	bool consumed = Move(shell, start);
	host.Down[VK_LBUTTON] = true;
	consumed = Press(shell, WINDOW_BUTTON_LEFT, start) && consumed;
	consumed = Move(shell, end) && consumed;
	host.Down[VK_LBUTTON] = false;
	consumed = Release(shell, WINDOW_BUTTON_LEFT, end) && consumed;
	return(consumed);
}


std::string Read_Text(std::filesystem::path const & path)
{
	std::ifstream stream(path, std::ios::binary);
	return(std::string((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>()));
}


bool References_Are_Bare(std::string const & text)
{
	static char const * const openers[] = { "href=\"", "src=\"", "url(" };

	for (char const * opener : openers) {
		size_t at = text.find(opener);
		while (at != std::string::npos) {
			size_t start = at + std::strlen(opener);
			size_t end = text.find_first_of("\")", start);
			if (end == std::string::npos) {
				return(false);
			}
			std::string reference = text.substr(start, end - start);
			if (reference.find_first_of("/\\") != std::string::npos) {
				std::printf("  %s is not a bare name\n", reference.c_str());
				return(false);
			}
			at = text.find(opener, end);
		}
	}

	return(true);
}


void Test_FreeType(void)
{
	FT_Library library = nullptr;
	Check(FT_Init_FreeType(&library) == 0 && library != nullptr, "FreeType initializes a library");

	if (library != nullptr) {
		FT_Int major = 0;
		FT_Int minor = 0;
		FT_Int patch = 0;
		FT_Library_Version(library, &major, &minor, &patch);
		std::printf("  FreeType %d.%d.%d\n", major, minor, patch);
		Check(major == 2, "FreeType reports the 2.x API");

		FT_Done_FreeType(library);
	}
}


void Draw_ImGui_Test_Window(void)
{
	ImGui::SetNextWindowSize(ImVec2(400.0f, 300.0f), ImGuiCond_Always);
	ImGui::Begin("Test window");
	ImGui::TextUnformatted("A frame drawn without a renderer.");
	if (ImGui::BeginTable("rows", 3, ImGuiTableFlags_Borders)) {
		ImGui::TableSetupColumn("Process");
		ImGui::TableSetupColumn("Frame %");
		ImGui::TableSetupColumn("Average");
		ImGui::TableHeadersRow();
		for (int row = 0; row < 3; row++) {
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Row %d", row);
			ImGui::TableNextColumn();
			ImGui::Text("%.1f", row * 10.0f);
			ImGui::TableNextColumn();
			ImGui::Text("%d", row * 100);
		}
		ImGui::EndTable();
	}
	ImGui::End();
}


void Test_ImGui(void)
{
	Check(IMGUI_CHECKVERSION(), "ImGui header and library agree on structure layouts");

	ImGuiContext * context = ImGui::CreateContext();
	Check(context != nullptr, "ImGui creates a context");
	std::printf("  Dear ImGui %s\n", ImGui::GetVersion());
	if (context == nullptr) {
		return;
	}

	ImGuiIO & io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.LogFilename = nullptr;
	io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_RendererHasVtxOffset;
	io.DisplaySize = ImVec2(1280.0f, 800.0f);
	io.DeltaTime = 1.0f / 60.0f;

	ImGui::NewFrame();
	Draw_ImGui_Test_Window();
	ImGui::Render();

	ImDrawData * data = ImGui::GetDrawData();
	Check(data != nullptr && data->Valid, "the first ImGui frame produces draw data");
	Check(data != nullptr && data->CmdLists.Size > 0 && data->TotalVtxCount > 0, "the first ImGui frame draws geometry");

	ImTextureData * atlas = nullptr;
	if (data != nullptr && data->Textures != nullptr && data->Textures->Size == 1) {
		atlas = (*data->Textures)[0];
	}
	Check(atlas != nullptr, "the first ImGui frame lists one texture, the font atlas");
	Check(atlas != nullptr && atlas->Status == ImTextureStatus_WantCreate, "the font atlas asks to be created");
	Check(atlas != nullptr && atlas->Format == ImTextureFormat_RGBA32 && atlas->Width > 0 && atlas->Height > 0, "the font atlas is RGBA32 with a size");

	if (atlas != nullptr) {
		atlas->SetTexID((ImTextureID)1);
		atlas->SetStatus(ImTextureStatus_OK);
	}

	ImGui::NewFrame();
	Draw_ImGui_Test_Window();
	ImGui::Render();
	data = ImGui::GetDrawData();

	bool acknowledged = data != nullptr && data->Textures != nullptr;
	if (acknowledged) {
		for (ImTextureData * texture : *data->Textures) {
			if (texture->Status != ImTextureStatus_OK) {
				acknowledged = false;
			}
		}
	}
	Check(acknowledged, "the second ImGui frame leaves every texture acknowledged");

	bool textured = data != nullptr;
	if (textured) {
		for (ImDrawList const * list : data->CmdLists) {
			for (ImDrawCmd const & command : list->CmdBuffer) {
				if (command.UserCallback == nullptr && command.ElemCount > 0 && command.GetTexID() == ImTextureID_Invalid) {
					textured = false;
				}
			}
		}
	}
	Check(textured, "every ImGui draw command carries a texture id");

	ImGui::DestroyContext(context);
}


void Test_Coordinates(void)
{
	UIPointerPosition position = UI_Client_To_Overlay(0, 0, 640, 480, 100, 200);
	Check(position.Inside && position.X == 100 && position.Y == 200, "an unscaled frame maps client pixels to itself");

	position = UI_Client_To_Overlay(160, 0, 960, 720, 160, 0);
	Check(position.Inside && position.X == 0 && position.Y == 0, "the top left corner of the frame is inside at the origin");
	position = UI_Client_To_Overlay(160, 0, 960, 720, 159, 10);
	Check(!position.Inside && position.X == -1, "a point on the left bar is outside and keeps its offset");
	position = UI_Client_To_Overlay(160, 0, 960, 720, 1119, 719);
	Check(position.Inside && position.X == 959 && position.Y == 719, "the last pixel of the frame is inside");
	position = UI_Client_To_Overlay(160, 0, 960, 720, 1120, 719);
	Check(!position.Inside && position.X == 960, "the right edge is exclusive");

	position = UI_Client_To_Overlay(0, 0, 960, 720, 959, 719);
	Check(position.Inside, "a fractional scale keeps its last pixel inside");
	position = UI_Client_To_Overlay(0, 0, 960, 720, 960, 0);
	Check(!position.Inside, "a fractional scale keeps the edge exclusive");

	position = UI_Client_To_Overlay(0, 0, 960, 720, -5, 3);
	Check(!position.Inside && position.X == -5, "a negative client position is outside with its offset kept");
}


class RecordingSoundServiceClass : public UISoundServiceClass
{
	public:
		std::vector<std::string> Calls;

		virtual void Set_Score_Volume(float volume, bool feedback) override { Record("score", volume, feedback); }
		virtual void Set_Sound_Volume(float volume, bool feedback) override { Record("sound", volume, feedback); }
		virtual void Set_Voice_Volume(float volume, bool feedback) override { Record("voice", volume, feedback); }
		virtual void Set_Unit_Voice_Volume(float volume, bool feedback) override { Record("unit", volume, feedback); }
		virtual void Set_Movie_Volume(float volume, bool feedback) override { Record("movie", volume, feedback); }
		virtual void Set_Master_Volume(float volume, bool feedback) override { Record("master", volume, feedback); }
		virtual void Set_Mute(bool on) override { Calls.push_back(on ? "mute on" : "mute off"); }
		virtual void Set_Shuffle(bool on) override { Calls.push_back(on ? "shuffle on" : "shuffle off"); }
		virtual void Set_Repeat(bool on) override { Calls.push_back(on ? "repeat on" : "repeat off"); }
		virtual void Set_Custom_Music(int mode) override { Calls.push_back("custom music " + std::to_string(mode)); }
		virtual void Set_Duck_Effects(bool on) override { Calls.push_back(on ? "duck on" : "duck off"); }
		virtual std::vector<UISoundTrack> Tracks(void) override { return(ListedTracks); }
		virtual void Play(int theme) override { Calls.push_back("play " + std::to_string(theme)); }
		virtual void Stop(void) override { Calls.push_back("stop"); }

		// What the music list offers after the playlist source changes.
		std::vector<UISoundTrack> ListedTracks;

		std::string Joined(void) const
		{
			std::string all;
			for (std::string const & call : Calls) {
				all += (all.empty() ? "" : "; ") + call;
			}
			return(all);
		}

	private:
		void Record(char const * what, float volume, bool feedback)
		{
			char text[64];
			std::snprintf(text, sizeof(text), "%s %.1f%s", what, volume, feedback ? " feedback" : "");
			Calls.push_back(text);
		}
};


void Drive(UISoundPresenterClass & presenter, char const * name, int value = 0)
{
	UIIntent intent;
	intent.Name = name;
	intent.Value = value;
	presenter.Queue(intent);
	presenter.Drain();
}


void Drive(UIPresenterClass & presenter, char const * name, int value = 0)
{
	UIIntent intent;
	intent.Name = name;
	intent.Value = value;
	presenter.Queue(intent);
	presenter.Drain();
}


void Drive(UIPresenterClass & presenter, char const * name, int value, char const * text)
{
	UIIntent intent;
	intent.Name = name;
	intent.Value = value;
	intent.Text = text;
	presenter.Queue(intent);
	presenter.Drain();
}


class RecordingDisplayServiceClass : public UIDisplayServiceClass
{
	public:
		std::vector<std::string> Calls;

		virtual void Set_Stretch_Movies(bool on) override { Calls.push_back(on ? "stretch on" : "stretch off"); }
		virtual void Set_System_Cursor(bool on) override { Calls.push_back(on ? "system cursor on" : "system cursor off"); }
		virtual void Set_Classic_Menus(bool on) override { Calls.push_back(on ? "classic menus on" : "classic menus off"); }
		virtual void Set_Modern_Interface(bool on) override { Calls.push_back(on ? "modern interface on" : "modern interface off"); }
		virtual void Set_Sidebar_Rows(int rows) override { Calls.push_back("sidebar rows " + std::to_string(rows)); }
		virtual void Set_Sidebar_Opacity(int percent) override { Calls.push_back("sidebar opacity " + std::to_string(percent)); }
		virtual void Set_Bitmap_System_Font(bool on) override { Calls.push_back(on ? "bitmap font on" : "bitmap font off"); }
		virtual void Set_Show_FPS(bool on) override { Calls.push_back(on ? "fps on" : "fps off"); }
		virtual void Set_Frame_Limit(int limit) override { Calls.push_back("frame limit " + std::to_string(limit)); }
		virtual void Set_Window_Size(int width, int height) override { Calls.push_back("window " + std::to_string(width) + " x " + std::to_string(height)); }
		virtual void Set_Interface_Scale(float scale) override { Calls.push_back("scale " + std::to_string((int)(scale * 10.0f))); }
		virtual void Set_Fullscreen(bool on) override { Calls.push_back(on ? "fullscreen on" : "fullscreen off"); }
		virtual void Set_VSync(bool on) override { Calls.push_back(on ? "vsync on" : "vsync off"); }
		virtual void Set_Integer_Scaling(bool on) override { Calls.push_back(on ? "integer scaling on" : "integer scaling off"); }
		virtual void Set_Declared_Settings(std::vector<UISettingRow> const & rows) override
		{
			std::string text = "declared settings ";
			for (UISettingRow const & row : rows) {
				if (row.Kind == UISettingRowKind::SWITCH) {
					text += (row.Value != row.Off) ? "1" : "0";
				}
			}
			Calls.push_back(text);
		}
		virtual void Set_Filter(int mode) override { Calls.push_back("filter " + std::to_string(mode)); }
		virtual void Set_Frame_Rate(int rate) override { Calls.push_back("frame rate " + std::to_string(rate)); }
		virtual void Set_Cursor_Scale(int scale) override { Calls.push_back("cursor scale " + std::to_string(scale)); }
		virtual void Set_Menu_Theme(int theme) override { Calls.push_back("menu theme " + std::to_string(theme)); }
		virtual void Set_Renderer(int renderer) override { Calls.push_back("renderer " + std::to_string(renderer)); }
		virtual void Set_HDR_Output(int mode) override { Calls.push_back("hdr output " + std::to_string(mode)); }
		virtual void Set_HDR_Paper_White(int nits) override { Calls.push_back("hdr paper white " + std::to_string(nits)); }
		virtual void Set_HDR_Peak_Brightness(int nits) override { Calls.push_back("hdr peak " + std::to_string(nits)); }
		virtual void Set_HDR_Highlights(int highlights) override { Calls.push_back("hdr highlights " + std::to_string(highlights)); }
		virtual void Set_Colour_Blind(int mode, int strength) override { Calls.push_back("colour blind " + std::to_string(mode) + " " + std::to_string(strength)); }
		virtual void Set_Brightness_Gamma(int brightness, int gamma) override { Calls.push_back("brightness gamma " + std::to_string(brightness) + " " + std::to_string(gamma)); }
		virtual void Set_Player_Colors(int view) override { Calls.push_back("player colors " + std::to_string(view)); }
		virtual void Set_Screen_Shake(bool on) override { Calls.push_back(on ? "shake on" : "shake off"); }
		virtual void Set_Reduce_Motion(bool on) override { Calls.push_back(on ? "reduce motion on" : "reduce motion off"); }
		virtual void Preview_Colour(int mode, int strength, int brightness, int gamma) override
		{
			Calls.push_back("preview " + std::to_string(mode) + " " + std::to_string(strength) + " " + std::to_string(brightness) + " " + std::to_string(gamma));
		}

		// A whole interface scale divides the screen into a frame, as the engine does; automatic is 1 here.
		virtual void Frame_Size(int width, int height, float scale, int & frame_width, int & frame_height) override
		{
			int const factor = (scale >= 1.0f) ? (int)scale : 1;
			frame_width = width / factor;
			frame_height = height / factor;
		}

		// Ten rows at most, and one more for every hundred lines of frame.
		virtual std::vector<int> Sidebar_Row_Counts(int frame_height) override
		{
			std::vector<int> counts;
			for (int rows = 1; rows <= 10 && rows <= frame_height / 100; rows++) {
				counts.push_back(rows);
			}
			return(counts);
		}
};


class FakeClockClass : public UIClockClass
{
	public:
		int Now = 0;

		virtual int Milliseconds(void) override { return(Now); }
};


UIDisplayState Display_Fixture(void)
{
	UIDisplayState state;
	state.Modes = { { 640, 400, "640 x 400" }, { 1280, 800, "1280 x 800" }, { 1920, 1080, "1920 x 1080" } };
	state.Selected = 1;
	state.Scales = { { 0.0f, "Auto" }, { 1.0f, "1" }, { 1.5f, "1.5" }, { 2.0f, "2" }, { 2.5f, "2.5" }, { 3.0f, "3" } };
	state.Scale = 0;
	state.Fullscreen = true;
	state.Filters = { { 2, "Pixel art" }, { 0, "Sharp" }, { 1, "Smooth" } };
	state.FrameRates = { { 0, "Off" }, { 60, "60" }, { 144, "144" } };
	state.CursorScales = { { 0, "Auto" }, { 1, "1x" }, { 2, "2x" } };
	state.Renderers = { { 0, "Auto" }, { 1, "Direct3D 11" } };
	state.HDROutputs = { { 0, "Automatic" }, { 1, "Off" }, { 2, "On (testing)" } };
	state.HDROutput = 0;
	state.PaperWhite = 200;
	state.PeakBrightness = 1000;
	return(state);
}


void Test_Display_Presenter(void)
{
	{
		auto offers = [](int current, bool debugmode) {
			std::vector<UIChoice> list;
			int const index = UI_Display_Fill_Renderers(list, current, debugmode);
			bool vulkan = false;
			for (UIChoice const & choice : list) {
				vulkan = vulkan || choice.Value == BACKEND_RENDERER_VULKAN;
			}
			Check(index >= 0 && list[index].Value == current, "the graphics list shows the saved interface");
			return(vulkan);
		};
		Check(!offers(BACKEND_RENDERER_AUTO, false), "Vulkan is not offered to a player");
		Check(offers(BACKEND_RENDERER_AUTO, true), "Debug mode offers Vulkan");
		Check(offers(BACKEND_RENDERER_VULKAN, false), "a saved Vulkan choice stays listed");
	}

	{
		std::vector<UIDisplayMode> modes = Display_Fixture().Modes;
		Check(UI_Display_Select_Mode(modes, 1280, 800) == 1 && modes.size() == 3, "a listed size is selected where it is");
		Check(UI_Display_Select_Mode(modes, 1024, 768) == 1 && modes.size() == 4 && modes[1].Label == "1024 x 768",
			"a size the display does not list is added in its place");
		Check(UI_Display_Select_Mode(modes, 5120, 1440) == 4 && modes.size() == 5 && modes[4].Width == 5120,
			"a size wider than every listed one is added last");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		Drive(presenter, "select", 2);
		Drive(presenter, "stretch", 1);
		Drive(presenter, "systemcursor", 1);
		Check(presenter.State.Selected == 2 && presenter.State.StretchMovies && presenter.State.SystemCursor && service.Calls.empty() && !presenter.Picked.has_value(), "display edits are held until the player accepts");

		Drive(presenter, "ok");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && service.Calls == std::vector<std::string>{ "stretch on", "system cursor on", "classic menus off", "modern interface off" }, "accepting the display options applies the switches");
		Check(presenter.Picked.has_value() && presenter.Picked->Width == 1920 && presenter.Picked->Height == 1080, "accepting with a new row hands the caller that mode to try");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.ColorBlindModes = { {0, "Off"}, {1, "Protanopia"}, {2, "Deuteranopia"}, {3, "Tritanopia"} };
		UIDisplayPresenterClass presenter(service, state);
		Drive(presenter, "colorblindmode", 2);
		Drive(presenter, "colorblindstrength", 40);
		Drive(presenter, "brightness", 120);
		Drive(presenter, "gamma", 80);
		Check(service.Calls.empty(), "colour-blind edits are held until the player accepts");
		Drive(presenter, "ok");
		std::string joined;
		for (std::string const & call : service.Calls) {
			joined += call + ";";
		}
		std::size_t const first = joined.find("colour blind 2 40");
		Check(first != std::string::npos && joined.find("colour blind", first + 1) == std::string::npos, "accepting the colour-blind mode and strength applies them once");
		Check(joined.find("brightness gamma 120 80;") != std::string::npos, "accepting the brightness and gamma applies them");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.SidebarOpacity = 80;
		UIDisplayPresenterClass presenter(service, state);
		Drive(presenter, "sidebaropacity", 60);
		Check(presenter.State.SidebarOpacity == 60 && service.Calls.empty(), "the sidebar opacity is held until the player accepts");
		Drive(presenter, "ok");
		int opacity_calls = 0;
		for (std::string const & call : service.Calls) {
			opacity_calls += (call == "sidebar opacity 60") ? 1 : 0;
		}
		Check(opacity_calls == 1, "accepting a new sidebar opacity applies it once");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		Drive(presenter, "select", 2);
		Drive(presenter, "select", 1);
		Drive(presenter, "ok");
		Check(presenter.Result.has_value() && !presenter.Picked.has_value() && service.Calls == std::vector<std::string>{ "stretch off", "system cursor off", "classic menus off", "modern interface off" }, "accepting on the starting row applies the switches and tries no mode");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		Drive(presenter, "classicmenus", 1);
		Check(presenter.State.ClassicMenus && service.Calls.empty(), "the menu style switch is held until the player accepts");
		Drive(presenter, "ok");
		Check(service.Calls == std::vector<std::string>{ "stretch off", "system cursor off", "classic menus on", "modern interface off" }, "accepting applies the classic menu style");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		Drive(presenter, "moderninterface", 1);
		Check(presenter.State.ModernInterface && service.Calls.empty(), "the interface style switch is held until the player accepts");
		Drive(presenter, "ok");
		Check(service.Calls == std::vector<std::string>{ "stretch off", "system cursor off", "classic menus off", "modern interface on" }, "accepting applies the modern interface style");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		Drive(presenter, "scale", 3);
		Check(presenter.State.Scale == 3 && service.Calls.empty(), "the interface scale is held until the player accepts");
		Drive(presenter, "ok");
		Check(service.Calls == std::vector<std::string>{ "stretch off", "system cursor off", "classic menus off", "modern interface off", "scale 20" } && presenter.ScaleChanged && !presenter.Picked.has_value(), "accepting applies the interface scale and flags it for a reset");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		Drive(presenter, "fullscreen", 0);
		Drive(presenter, "vsync", 1);
		Drive(presenter, "integerscaling", 1);
		Drive(presenter, "filter", 2);
		Drive(presenter, "framerate", 2);
		Drive(presenter, "cursorscale", 2);
		Drive(presenter, "renderer", 1);
		Check(!presenter.State.Fullscreen && presenter.State.VSync && presenter.State.IntegerScaling && presenter.State.Filter == 2 && presenter.State.FrameRate == 2 && presenter.State.CursorScale == 2 && presenter.State.Renderer == 1 && service.Calls.empty(), "the window and renderer settings are held until the player accepts");
		Drive(presenter, "ok");
		Check(service.Calls == std::vector<std::string>{ "stretch off", "system cursor off", "classic menus off", "modern interface off", "fullscreen off", "vsync on", "integer scaling on", "filter 1", "frame rate 144", "cursor scale 2", "renderer 1" } && !presenter.Picked.has_value() && !presenter.ScaleChanged, "accepting applies each changed window and renderer setting by value");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		Drive(presenter, "filter", 9);
		Drive(presenter, "framerate", -1);
		Drive(presenter, "fullscreen", 0);
		Drive(presenter, "fullscreen", 1);
		Drive(presenter, "ok");
		Check(presenter.State.Filter == 0 && presenter.State.FrameRate == 0 && service.Calls == std::vector<std::string>{ "stretch off", "system cursor off", "classic menus off", "modern interface off" }, "an out-of-range choice keeps the starting one and unchanged settings are not applied");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		Drive(presenter, "scale", 3);
		Drive(presenter, "scale", 0);
		Drive(presenter, "ok");
		Check(!presenter.ScaleChanged && service.Calls == std::vector<std::string>{ "stretch off", "system cursor off", "classic menus off", "modern interface off" }, "putting the scale back to its start applies nothing");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		Drive(presenter, "select", 0);
		Drive(presenter, "scale", 2);
		Drive(presenter, "stretch", 1);
		Drive(presenter, "systemcursor", 1);
		Drive(presenter, "cancel");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && service.Calls.empty() && !presenter.Picked.has_value() && !presenter.ScaleChanged, "cancelling the display options applies nothing");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		Drive(presenter, "select", 7);
		Check(presenter.State.Selected == -1, "a row outside the list selects nothing");
		Drive(presenter, "ok");
		Check(presenter.Result.has_value() && !presenter.Picked.has_value(), "accepting with no row selected tries no mode");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.Selected = -1;
		UIDisplayPresenterClass presenter(service, state);
		Drive(presenter, "select", 0);
		Drive(presenter, "ok");
		Check(presenter.Picked.has_value() && presenter.Picked->Width == 640 && presenter.Picked->Height == 400, "a pick with no starting row is a mode to try");
	}

	{
		FakeClockClass clock;
		UIConfirmModePresenterClass presenter(clock);
		Check(presenter.Seconds == 10, "the confirmation starts with the full ten seconds");

		clock.Now = 5000;
		presenter.Refresh();
		Check(presenter.Seconds == 10 && !presenter.Result.has_value(), "the clock starts at the first refresh");

		clock.Now = 5000 + 8100;
		presenter.Refresh();
		Check(presenter.Seconds == 2 && !presenter.Result.has_value(), "the seconds left count down");

		clock.Now = 5000 + 10000;
		presenter.Refresh();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && presenter.TimedOut && presenter.Seconds == 0, "silence cancels the confirmation when the timeout passes");
	}

	{
		FakeClockClass clock;
		UIConfirmModePresenterClass presenter(clock);
		presenter.Refresh();
		Drive(presenter, "ok");
		clock.Now = 20000;
		presenter.Refresh();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && !presenter.TimedOut, "OK keeps the mode and a later refresh does not overturn it");
	}

	{
		FakeClockClass clock;
		UIConfirmModePresenterClass presenter(clock);
		presenter.Refresh();
		Drive(presenter, "cancel");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && !presenter.TimedOut, "Cancel refuses the mode before the timeout");
	}
}


class RecordingKeyboardServiceClass : public UIKeyboardServiceClass
{
	public:
		std::vector<std::string> Calls;
		bool ConfirmAnswer = true;
		std::vector<HotkeyEntry> DefaultTable;

		virtual std::string Key_Name(int key) override
		{
			return("K" + std::to_string(key));
		}

		virtual bool Confirm(void) override
		{
			Calls.push_back("confirm");
			return(ConfirmAnswer);
		}

		virtual std::vector<HotkeyEntry> Defaults(int scheme) override
		{
			Calls.push_back("defaults " + std::to_string(scheme));
			return(DefaultTable);
		}

		HotkeyFile Shared;
		std::string SharedProblem;

		virtual std::string Export(HotkeyFile const & keys) override
		{
			Shared = keys;
			return("exported");
		}

		virtual std::string Import(HotkeyFile & keys) override
		{
			if (SharedProblem.empty()) {
				keys = Shared;
			}
			return(SharedProblem);
		}

		virtual void Save(HotkeyFile const & keys, bool minimap_right_click) override
		{
			std::vector<std::string> lines;
			for (HotkeyEntry const & entry : keys.Entries) {
				lines.push_back(entry.Command + "/" + std::to_string(entry.Slot) + "=" + std::to_string(entry.Key) + "@" + std::to_string((int)entry.Trigger));
			}
			std::sort(lines.begin(), lines.end());
			std::string call = "save " + std::to_string((int)keys.Scheme) + (minimap_right_click ? " minimap" : "");
			for (std::string const & line : lines) {
				call += " " + line;
			}
			Calls.push_back(call);
		}
};


UIKeyboardState Keyboard_Fixture(void)
{
	UIKeyboardState state;
	state.Commands = {
		{ "TypeSelect", "Select same type", "Selects the units of one type", (int)HOTKEY_CATEGORY_SELECTION },
		{ "ToggleRepair", "Toggle repair", "Toggles repair mode", (int)HOTKEY_CATEGORY_COMMANDS },
		{ "ScatterObject", "Scatter", "Scatters the selection", (int)HOTKEY_CATEGORY_COMMANDS },
		{ "ToggleSell", "Toggle sell", "Toggles sell mode", (int)HOTKEY_CATEGORY_COMMANDS },
	};
	state.Categories.push_back("All");
	for (int category = 0; category < HOTKEY_CATEGORY_COUNT; category++) {
		state.Categories.push_back(Hotkey_Category_Name((HotkeyCategory)category));
	}
	state.Bindings = {
		{ "TypeSelect", 84, 0, HOTKEY_PRESS },
		{ "ToggleRepair", 75, 0, HOTKEY_PRESS },
		{ "ScatterObject", 88, 0, HOTKEY_PRESS },
		{ "ToggleSell", 76, 0, HOTKEY_PRESS },
	};
	return(state);
}


// The key of the command's first slot in the bindings, or 0 when it has none.
int Key_Of_Name(std::vector<HotkeyEntry> const & bindings, std::string const & command)
{
	int const index = Hotkey_Find(bindings, command, 0);
	return((index >= 0) ? bindings[index].Key : 0);
}


std::vector<int> Visible_Commands(UIKeyboardState const & state)
{
	std::vector<int> commands;
	for (UIHotkeyRow const & row : state.Rows) {
		commands.push_back(row.Command);
	}
	return(commands);
}


void Test_Keys(void)
{
	Check(UI_Key_Identifier(0x41) == Rml::Input::KI_A && UI_Key_Identifier(0x39) == Rml::Input::KI_9 && UI_Key_Identifier(0x70) == Rml::Input::KI_F1, "letters, digits and function keys map to their identifiers");
	Check(UI_Key_Identifier(0x1B) == Rml::Input::KI_ESCAPE && UI_Key_Identifier(0x07) == Rml::Input::KI_UNKNOWN, "named keys map and an unassigned code stays unknown");

	bool roundtrip = true;
	for (int code = 0; code < 256; code++) {
		Rml::Input::KeyIdentifier key = UI_Key_Identifier(code);
		if (key != Rml::Input::KI_UNKNOWN && UI_Key_Identifier(UI_Virtual_Key(key)) != key) {
			roundtrip = false;
		}
	}
	Check(roundtrip, "every identifier maps back to a virtual key that maps to it");
	Check(UI_Virtual_Key(Rml::Input::KI_UNKNOWN) == 0, "the unknown identifier has no virtual key");

	Check(UI_Key_Number(Rml::Input::KI_A, false, true, false) == 577, "Control and A make the KEYBOARD.INI number 577");
	Check(UI_Key_Number(Rml::Input::KI_R, true, false, false) == 338 && UI_Key_Number(Rml::Input::KI_X, false, false, false) == 88, "Shift adds 256 and a bare key is its virtual key");
	Check(UI_Key_Number(Rml::Input::KI_F5, false, false, true) == (0x74 | 0x400), "Alt adds 1024");
	Check(UI_Key_Number(Rml::Input::KI_LSHIFT, true, false, false) == 0 && UI_Key_Number(Rml::Input::KI_RCONTROL, false, true, false) == 0 && UI_Key_Number(Rml::Input::KI_LMENU, false, false, true) == 0, "a modifier on its own is no key");
	Check(UI_Key_Number(Rml::Input::KI_UNKNOWN, false, false, false) == 0, "an unknown key is no key");
}


void Drive_Text(UIPresenterClass & presenter, char const * name, std::string const & text)
{
	UIIntent intent;
	intent.Name = name;
	intent.Text = text;
	presenter.Queue(intent);
	presenter.Drain();
}


// The text of a row's slot, found by the command's index.
std::string Slot_Text_Of(UIKeyboardState const & state, int command, int slot)
{
	for (UIHotkeyRow const & row : state.Rows) {
		if (row.Command == command) {
			return(slot == 0 ? row.Slot0 : row.Slot1);
		}
	}
	return("<no row>");
}


void Test_Keyboard_Presenter(void)
{
	RecordingKeyboardServiceClass service;
	UIKeyboardPresenterClass presenter(service, Keyboard_Fixture());

	Check(Visible_Commands(presenter.State) == std::vector<int>{ 0, 1, 2, 3 } && presenter.State.Selected == -1, "the All filter lists every command with none selected");

	Drive(presenter, "category", 3);
	Check(Visible_Commands(presenter.State) == std::vector<int>{ 1, 2, 3 }, "the Commands category lists its own commands");
	Drive(presenter, "category", 2);
	Check(Visible_Commands(presenter.State) == std::vector<int>{ 0 }, "the Selection category lists its own commands");
	Drive(presenter, "category", 0);

	Drive_Text(presenter, "search", "scatter");
	Check(Visible_Commands(presenter.State) == std::vector<int>{ 2 }, "a search matches the display name");
	Drive_Text(presenter, "search", "TOGGLE");
	Check(Visible_Commands(presenter.State) == std::vector<int>{ 1, 3 }, "a search ignores case");
	Drive_Text(presenter, "search", "");
	Check(Visible_Commands(presenter.State).size() == 4, "an empty search lists every command again");

	Drive(presenter, "pick", 1 * HOTKEY_SLOT_COUNT);
	Check(presenter.State.Selected == 1 && presenter.State.SelectedSlot == 0 && presenter.State.Trigger == HOTKEY_PRESS, "picking a slot selects its command with its trigger");
	Check(presenter.State.Description == "Toggles repair mode" && presenter.State.SelectedName == "Toggle repair", "a picked command shows its name and description");
	Check(Slot_Text_Of(presenter.State, 1, 0) == "K75" && Slot_Text_Of(presenter.State, 1, 1).empty(), "a row shows the key of each slot, and an empty slot is blank");

	Drive(presenter, "capture", 88);
	Check(presenter.State.CapturedName == "K88" && presenter.State.ConflictCommand == 2 && !presenter.State.Conflict.empty(), "a press of a key another press uses warns of the conflict");

	Drive(presenter, "assign");
	Check(Key_Of_Name(presenter.State.Bindings, "ToggleRepair") == 75 && !presenter.State.Conflict.empty(), "assigning a conflicting key changes nothing until the player chooses");

	Drive(presenter, "dismiss");
	Check(presenter.State.Captured == 0 && presenter.State.Conflict.empty(), "Cancel drops the capture and the warning");

	Drive(presenter, "capture", 88);
	Drive(presenter, "trigger", HOTKEY_DOUBLE);
	Check(presenter.State.Conflict.empty(), "a double press of a key a press uses does not conflict");
	Drive(presenter, "assign");
	Check(Hotkey_Find(presenter.State.Bindings, "ToggleRepair", 0) >= 0 && presenter.State.Bindings[Hotkey_Find(presenter.State.Bindings, "ToggleRepair", 0)].Trigger == HOTKEY_DOUBLE, "the double press is assigned to the slot");
	Check(Slot_Text_Of(presenter.State, 1, 0) == "2x K88", "a double press shows the 2x prefix in the slot");
	Check(Hotkey_Bindings_Valid(presenter.State.Bindings), "the list stays valid after the assignment");

	Drive(presenter, "pick", 3 * HOTKEY_SLOT_COUNT);
	Drive(presenter, "trigger", HOTKEY_PRESS);
	Drive(presenter, "capture", 88);
	Check(presenter.State.ConflictCommand == 2, "the conflict names the command that holds the key");
	Drive(presenter, "swap");
	Check(Key_Of_Name(presenter.State.Bindings, "ToggleSell") == 88 && Key_Of_Name(presenter.State.Bindings, "ScatterObject") == 76, "swapping gives the other command the key the slot had");
	Check(presenter.State.Captured == 0 && presenter.State.Conflict.empty() && presenter.State.Notice == "Moved the key from ScatterObject.", "a swap clears the capture and names the command it moved");

	Drive(presenter, "pick", 1 * HOTKEY_SLOT_COUNT);
	Drive(presenter, "clear");
	Check(Hotkey_Find(presenter.State.Bindings, "ToggleRepair", 0) < 0, "clearing a slot removes its binding");

	Drive(presenter, "pick", 0);
	Drive(presenter, "trigger", HOTKEY_HOLD);
	Drive(presenter, "capture", 84);
	Drive(presenter, "assign");
	Check(Hotkey_Find(presenter.State.Bindings, "TypeSelect", 0) >= 0 && presenter.State.Bindings[Hotkey_Find(presenter.State.Bindings, "TypeSelect", 0)].Trigger == HOTKEY_HOLD, "a key bound to its own command keeps the trigger picked");

	// The scheme switch and the resets ask first, and change nothing when declined.
	service.DefaultTable = { { "ScatterObject", 88 }, { "ToggleRepair", 75 } };
	service.ConfirmAnswer = false;
	Drive(presenter, "scheme", 1);
	Check(presenter.State.Scheme == 0 && Hotkey_Find(presenter.State.Bindings, "TypeSelect", 0) >= 0, "a declined scheme change keeps the bindings");

	service.ConfirmAnswer = true;
	Drive(presenter, "scheme", 1);
	Check(presenter.State.Scheme == 1 && presenter.State.Bindings.size() == 2 && Key_Of_Name(presenter.State.Bindings, "ScatterObject") == 88, "a confirmed scheme change replaces every binding with the scheme's defaults");

	Drive(presenter, "category", 3);
	service.ConfirmAnswer = false;
	Drive(presenter, "resetcategory");
	Check(presenter.State.Bindings.size() == 2, "a declined category reset keeps the bindings");

	service.ConfirmAnswer = true;
	service.DefaultTable = { { "ScatterObject", 88 }, { "ToggleRepair", 75 } };
	Drive(presenter, "resetcategory");
	Check(Key_Of_Name(presenter.State.Bindings, "ToggleRepair") == 75 && Key_Of_Name(presenter.State.Bindings, "ScatterObject") == 88, "a confirmed category reset restores the defaults of the category");

	Drive(presenter, "category", 0);
	Drive(presenter, "resetall");
	Check(presenter.State.Bindings.size() == 2 && Hotkey_Bindings_Valid(presenter.State.Bindings), "reset all restores the scheme's defaults");

	Drive(presenter, "ok");
	Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && !service.Calls.empty() && service.Calls.back().rfind("save 1 ", 0) == 0, "OK saves the bindings with their scheme");

	{
		RecordingKeyboardServiceClass quiet;
		UIKeyboardPresenterClass cancelled(quiet, Keyboard_Fixture());
		Drive(cancelled, "pick", 3 * HOTKEY_SLOT_COUNT);
		Drive(cancelled, "capture", 70);
		Drive(cancelled, "assign");
		Drive(cancelled, "cancel");
		Check(cancelled.Result.has_value() && *cancelled.Result == UI_RESULT_CANCELLED && quiet.Calls.empty(), "Cancel drops the edits without a call");
	}
}


void Test_Keyboard_Shared_File(void)
{
	RecordingKeyboardServiceClass service;
	service.DefaultTable = Keyboard_Fixture().Bindings;
	UIKeyboardPresenterClass presenter(service, Keyboard_Fixture());
	Drive(presenter, "export");
	Check(presenter.State.Notice == "exported" && service.Shared.Entries.size() == 4 && service.Shared.Scheme == KEYBOARD_SCHEME_CLASSIC, "Export writes the bindings the page shows");

	service.SharedProblem = "It holds no key bindings.";
	Drive(presenter, "import");
	Check(presenter.State.Notice == "KeyBindings.ini was not imported. It holds no key bindings." && presenter.State.Bindings.size() == 4, "a refused file changes nothing and the notice says why");

	service.SharedProblem.clear();
	service.Shared.Entries = { { "ToggleSell", 90, 1, HOTKEY_HOLD } };
	service.Shared.Scheme = KEYBOARD_SCHEME_MODERN;
	service.Shared.HoldMs = 600;
	Drive(presenter, "import");
	Check(presenter.State.Bindings.size() == 1 && presenter.State.Scheme == 1 && presenter.State.HoldMs == 600 && Slot_Text_Of(presenter.State, 0, 0).empty(), "Import replaces the bindings, the scheme and the timings");
	Check(service.Calls.empty(), "and saves nothing before OK");

	Drive(presenter, "minimapclick", 1);
	Drive(presenter, "ok");
	Check(service.Calls.size() == 1 && service.Calls[0] == "save 1 minimap ToggleSell/1=90@2", "OK saves the imported keys and the minimap switch");
}


// The fixture with Attack move added and bound to Mouse 5, a key the Classic scheme does not give it.
UIKeyboardState Attack_Move_Fixture(void)
{
	UIKeyboardState state = Keyboard_Fixture();
	state.Commands.push_back({ "AttackMove", "Attack move", "Arms an attack-move order", (int)HOTKEY_CATEGORY_COMMANDS });
	state.Bindings.push_back({ "AttackMove", 6, 0, HOTKEY_PRESS });
	return(state);
}


void Drive_Refusal(UIPresenterClass & presenter, int reason, char const * name)
{
	UIIntent intent;
	intent.Name = "refuse";
	intent.Value = reason;
	intent.Text = name;
	presenter.Queue(intent);
	presenter.Drain();
}


void Test_Keyboard_Refusals(void)
{
	RecordingKeyboardServiceClass service;
	UIKeyboardPresenterClass presenter(service, Attack_Move_Fixture());
	Drive(presenter, "pick", 4 * HOTKEY_SLOT_COUNT);

	// Holding Ctrl and Shift says what releasing them binds; released with no key, they are captured alone.
	Drive(presenter, "chord", 0x300);
	Check(presenter.State.Notice == "K768 held. Release the keys to bind them alone, or press a key with them.", "holding Ctrl and Shift says what releasing them binds");
	Drive(presenter, "capture", 0x300);
	Check(presenter.State.CapturedName == "K768" && presenter.State.Notice.empty() && Key_Of_Name(presenter.State.Bindings, "AttackMove") == 6, "a modifier-only capture on attack move is kept and binds nothing yet");
	Drive(presenter, "capture", 0x300 | 88);
	Check(presenter.State.CapturedName == "K856", "a key pressed with Ctrl and Shift is captured with both");

	// A command that needs a key press refuses a modifier-only capture, and keeps no capture.
	Drive(presenter, "pick", 1 * HOTKEY_SLOT_COUNT);
	Drive(presenter, "capture", 0x300);
	Check(presenter.State.Captured == 0 && presenter.State.CapturedName.empty() && presenter.State.Notice == "Toggle repair needs a key press. K768 alone works only for held-key commands, such as Attack move.", "a command that needs a press refuses Ctrl and Shift alone");
	Drive(presenter, "capture", 0x300 | 88);
	Check(presenter.State.CapturedName == "K856" && presenter.State.Notice.empty(), "a command that needs a press takes a key pressed with modifiers");

	Drive_Refusal(presenter, UI_KEYBOARD_REFUSE_MOUSE, "");
	Check(presenter.State.Notice == "The left and right mouse buttons cannot be bound here. Use the middle button, a side button or the wheel.", "a left or right click says the buttons cannot be bound");

	Drive_Refusal(presenter, UI_KEYBOARD_REFUSE_UNMAPPED, "");
	Check(presenter.State.Notice == "That key cannot be bound.", "a key the screen cannot name says so");

	Drive(presenter, "capture", 65);
	Check(presenter.State.Notice.empty() && presenter.State.CapturedName == "K65", "a key that can be bound clears the notice");
}


void Test_Keyboard_Reset_Notice(void)
{
	RecordingKeyboardServiceClass service;

	// The scheme gives Attack move no key, so the reset unbinds the Mouse 5 binding and says so.
	UIKeyboardPresenterClass classic(service, Attack_Move_Fixture());
	service.DefaultTable = { { "TypeSelect", 84 }, { "ToggleRepair", 75 }, { "ScatterObject", 88 }, { "ToggleSell", 76 } };
	Drive(classic, "resetall");
	Check(Hotkey_Find(classic.State.Bindings, "AttackMove", 0) < 0 && classic.State.Notice == "Attack move has no default key in the Classic scheme, so it is now unbound.", "a reset with no default for a bound command unbinds it and names it");

	// The scheme gives the key back, so the reset restores it without a notice.
	UIKeyboardPresenterClass modern(service, Attack_Move_Fixture());
	service.DefaultTable = { { "AttackMove", 65 }, { "TypeSelect", 84 }, { "ToggleRepair", 75 }, { "ScatterObject", 88 }, { "ToggleSell", 76 } };
	Drive(modern, "resetall");
	Check(Key_Of_Name(modern.State.Bindings, "AttackMove") == 65 && modern.State.Notice.empty(), "a reset restores the scheme's key with no notice");

	// A category reset names only the commands of its category.
	UIKeyboardPresenterClass category(service, Attack_Move_Fixture());
	Drive(category, "category", HOTKEY_CATEGORY_COMMANDS + 1);
	service.DefaultTable = { { "ToggleRepair", 75 }, { "ScatterObject", 88 }, { "ToggleSell", 76 } };
	Drive(category, "resetcategory");
	Check(category.State.Notice == "Attack move has no default key in the Classic scheme, so it is now unbound." && Key_Of_Name(category.State.Bindings, "TypeSelect") == 84, "a category reset names the unbound commands of its category and keeps the others");

	// A scheme change names the bound commands that the new scheme leaves unbound.
	UIKeyboardPresenterClass switched(service, Attack_Move_Fixture());
	service.DefaultTable = { { "TypeSelect", 84 }, { "ToggleRepair", 75 }, { "ScatterObject", 88 }, { "ToggleSell", 76 } };
	Drive(switched, "scheme", 1);
	Check(switched.State.Scheme == 1 && switched.State.Notice == "Attack move has no default key in the Modern scheme, so it is now unbound.", "a scheme change names the commands it unbinds");
}


class RecordingModsServiceClass : public UIModsServiceClass
{
	public:
		std::vector<std::string> Saved;
		bool Writable = true;

		virtual bool Save(std::string const & list) override { Saved.push_back(list); return(Writable); }
		virtual std::string File_Name(void) override { return("D:\\Users\\Player\\RA2MD.INI"); }
		virtual bool Open_Content(void) override { ContentOpened++; return(ContentWorks); }

		virtual std::string Dropped_File(void) override { return(std::exchange(Dropped, std::string())); }
		virtual ModPackResultType Install_Pack(std::string const & path) override { return(Packs[path]); }
		virtual bool Remove_Pack(std::string const &, std::string const &, std::string & text) override { RemovedPacks++; text = RemovePacks ? "Gone." : ""; return(RemovePacks); }
		std::string Dropped;
		std::map<std::string, ModPackResultType> Packs;
		int RemovedPacks = 0;
		bool RemovePacks = false;

		virtual std::vector<ModChoiceType> Found(void) override { return(OnDisk); }
		virtual std::vector<ModOfferType> Offers(void) override { return(Known); }
		virtual bool Open_Page(std::string const & id) override { Pages.push_back(id); return(true); }
		virtual std::string Pick_Source(bool folder) override { PickedFolder = folder; return(Picked); }
		virtual ModSourceType Identify_Source(std::string const & path, std::string const & preferred) override { Preferred = preferred; ModSourceType source = Source; source.Path = path; return(source); }
		virtual bool Install_From(std::string const & path, std::string const &, bool add) override { Installs.push_back(add ? "add " + path : path); Install.Busy = true; return(true); }
		virtual bool Install_Download(std::string const & id) override { Installs.push_back("download " + id); Install.Busy = true; return(true); }
		virtual void Cancel_Install(void) override { Cancels++; }
		virtual ModInstallStateType Install_State(void) override { return(Install); }
		virtual bool Take_Install_Result(ModInstallResultType & result) override
		{
			if (Install.Busy || !Ended) {
				return(false);
			}
			Ended = false;
			result = Outcome;
			return(true);
		}

		virtual void List_Begin(void) override { ListBegun++; }
		virtual ModListViewType List(std::string const & search) override
		{
			Searches.push_back(search);
			ModListViewType view = Listed;
			view.Entries.clear();
			for (ModListEntryType const & entry : Listed.Entries) {
				if (search.empty() || entry.Name.find(search) != std::string::npos) {
					view.Entries.push_back(entry);
				}
			}
			return(view);
		}
		virtual bool List_Open(std::string const & id, bool website) override { Opened.push_back(id + (website ? " site" : " page")); return(true); }
		virtual bool Install_Listed(std::string const & id) override { Installs.push_back("listed " + id); Install.Busy = true; return(true); }
		virtual void Downloads_Begin(void) override { Watching = true; }
		virtual void Downloads_End(void) override { Watching = false; }
		virtual ModDownloadType Downloads_Poll(void) override { return(Watching ? Download : ModDownloadType()); }
		virtual void Downloads_Dismiss(std::string const & path) override { Dismissed.push_back(path); Download = ModDownloadType(); }

		ModListViewType Listed;
		ModDownloadType Download;
		std::vector<std::string> Searches;
		std::vector<std::string> Opened;
		std::vector<std::string> Dismissed;
		bool Watching = false;
		int ListBegun = 0;

		// Ends the running install with this result.
		void End_Install(ModInstallResultType const & result) { Install = ModInstallStateType(); Outcome = result; Ended = true; }

		std::vector<ModChoiceType> OnDisk;
		std::vector<ModOfferType> Known;
		std::vector<std::string> Pages;
		std::vector<std::string> Installs;
		std::string Picked;
		std::string Preferred;
		bool PickedFolder = false;
		ModSourceType Source;
		ModInstallStateType Install;
		ModInstallResultType Outcome;
		bool Ended = false;
		int Cancels = 0;

		int ContentOpened = 0;
		bool ContentWorks = true;
};


ModChoiceType Mod_Fixture(char const * entry, char const * name, char const * description, bool found = true)
{
	ModChoiceType mod;
	mod.Entry = entry;
	mod.Folder = std::string("D:\\Game\\Mods\\") + entry + "\\";
	mod.Name = name;
	mod.Description = description;
	mod.Found = found;
	return(mod);
}


/*
 * High Tech and a missing folder are listed, Map Pack comes from the command line, and Extra
 * Units and a folder whose name Mods= cannot hold are found but off.
 */
ModChoiceClass Mods_Fixture(void)
{
	ModChoiceType const tech = Mod_Fixture("HighTech", "High Tech", "Adds a laser tank.");
	ModChoiceType const gone = Mod_Fixture("Gone", "Gone", "", false);
	ModChoiceType const maps = Mod_Fixture("MapPack", "Map Pack", "");
	ModChoiceType const extra = Mod_Fixture("Extra", "Extra Units", "Two more tanks.");
	ModChoiceType const odd = Mod_Fixture("A;B", "A;B", "");
	return(ModChoiceClass({ tech, gone }, { maps }, { extra, tech, maps, odd }));
}


std::vector<std::string> Mod_Row_Names(UIModsState const & state)
{
	std::vector<std::string> names;
	for (UIModRow const & row : state.Rows) {
		names.push_back(row.Name);
	}
	return(names);
}


ModOfferType Offer_Fixture(char const * id, char const * name, bool installed)
{
	ModOfferType offer;
	offer.Id = id;
	offer.Name = name;
	offer.Description = std::string(name) + " is a big mod.";
	offer.Folder = id;
	offer.Note = "Not installed. Get it from its page.";
	offer.Installed = installed;
	offer.HasPage = true;
	return(offer);
}


char const * const ModsHint = "Each mod overrides the ones above it. Changes take effect after a restart.";


void Test_Mods_Presenter(void)
{
	{
		RecordingModsServiceClass service;
		UIModsPresenterClass presenter(service, Mods_Fixture());
		UIModsState const & state = presenter.State;

		Check(Mod_Row_Names(state) == std::vector<std::string>{ "High Tech", "Gone", "Map Pack", "A;B", "Extra Units" }, "the mods screen lists the list's mods, the command line's, then the rest");
		Check(state.Rows.size() == 5 && state.Rows[0].Place == "1" && state.Rows[1].Place.empty() && state.Rows[2].Place == "2" && state.Rows[4].Place.empty(), "the mods the game reads are numbered in its order");
		Check(state.Rows.size() == 5 && state.Rows[0].On && state.Rows[1].On && state.Rows[2].On && !state.Rows[3].On && !state.Rows[4].On, "the listed and command line mods are on");
		Check(state.Rows.size() == 5 && state.Rows[1].Note == "Not found" && state.Rows[2].Note == "Command line" && state.Rows[2].Locked && !state.Rows[0].Locked, "a missing folder and a command line mod say so");
		Check(state.Selected == state.Rows[0].Id && state.Description == "Adds a laser tank." && state.Folder == "D:\\Game\\Mods\\HighTech\\", "the first mod starts selected with its description and folder");
		Check(state.ToggleCaption == "Turn Off" && state.CanToggle && !state.CanRaise && state.CanLower && state.Status == ModsHint, "a listed mod can be turned off and moved down");

		int const maps = state.Rows[2].Id;
		int const extra = state.Rows[4].Id;
		int const odd = state.Rows[3].Id;

		Drive(presenter, "select", maps);
		Check(!state.CanToggle && !state.CanRaise && !state.CanLower && state.ToggleCaption == "Turn Off" && state.Description == "This mod has no description.", "a command line mod can be neither turned off nor moved");
		Check(state.Status.find("command line") != std::string::npos, "and the screen says why");

		Drive(presenter, "toggle", maps);
		Check(presenter.Choice.List() == "HighTech,Gone" && state.Rows[2].On, "toggling it changes nothing");

		Drive(presenter, "toggle", extra);
		Check(state.Selected == extra && Mod_Row_Names(state) == std::vector<std::string>{ "High Tech", "Gone", "Extra Units", "Map Pack", "A;B" }, "a mod turned on is selected and joins the end of the list");
		Check(state.Rows[2].Place == "2" && state.Rows[3].Place == "3" && state.ToggleCaption == "Turn Off" && state.CanRaise && !state.CanLower, "it is read before the command line's mods and can move up");

		Drive(presenter, "move", -1);
		Check(presenter.Choice.List() == "HighTech,Extra,Gone" && state.Rows[1].Id == extra && state.Selected == extra, "Move Up moves the selected mod up one place");

		Drive(presenter, "select", odd);
		Check(!state.CanToggle && state.ToggleCaption == "Turn On" && state.Status.find("comma") != std::string::npos, "a folder Mods= cannot list cannot be turned on, and the screen says why");
		Drive(presenter, "toggle", odd);
		Check(presenter.Choice.List() == "HighTech,Extra,Gone", "toggling it changes nothing");

		Drive(presenter, "select", 999);
		Check(state.Selected == odd, "selecting no mod keeps the selection");

		Check(service.Saved.empty() && !presenter.Result.has_value(), "nothing is saved before OK");
		Drive(presenter, "ok");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.Saved && service.Saved == std::vector<std::string>{ "HighTech,Extra,Gone" }, "OK saves the changed list");
	}

	{
		RecordingModsServiceClass service;
		UIModsPresenterClass presenter(service, Mods_Fixture());
		Drive(presenter, "toggle", presenter.State.Rows[4].Id);
		Drive(presenter, "toggle", presenter.State.Rows[2].Id);
		Drive(presenter, "ok");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && !presenter.Saved && service.Saved.empty(), "OK on a list turned back to how it was saves nothing");
	}

	{
		RecordingModsServiceClass service;
		UIModsPresenterClass presenter(service, Mods_Fixture());
		Drive(presenter, "toggle", presenter.State.Rows[0].Id);
		Drive(presenter, "cancel");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && !presenter.Saved && service.Saved.empty(), "Cancel drops the changes");
	}

	{
		RecordingModsServiceClass service;
		service.Writable = false;
		UIModsPresenterClass presenter(service, Mods_Fixture());
		Drive(presenter, "toggle", presenter.State.Rows[0].Id);
		Drive(presenter, "ok");
		Check(!presenter.Result.has_value() && !presenter.Saved && presenter.State.Problem && service.Saved == std::vector<std::string>{ "Gone" }, "a list that cannot be saved keeps the screen open");
		Check(presenter.State.Status == "The list could not be saved to D:\\Users\\Player\\RA2MD.INI.", "and names the file");
		Drive(presenter, "select", presenter.State.Rows[0].Id);
		Check(!presenter.State.Problem && presenter.State.Status != "The list could not be saved to D:\\Users\\Player\\RA2MD.INI.", "the next step clears the message");
	}

	{
		RecordingModsServiceClass service;
		UIModsPresenterClass presenter(service, ModChoiceClass());
		Check(presenter.State.Rows.empty() && presenter.State.Selected == 0 && !presenter.State.CanToggle && presenter.State.Description.empty(), "with no mods the screen lists nothing and selects nothing");
		Drive(presenter, "toggle", 0);
		Drive(presenter, "move", 1);
		Drive(presenter, "ok");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && service.Saved.empty(), "and OK leaves");
	}

	{
		RecordingModsServiceClass service;
		UIModsPresenterClass presenter(service, Mods_Fixture());
		Drive(presenter, "content");
		Check(service.ContentOpened == 1 && !presenter.Result.has_value() && presenter.State.Status.find("window is open") != std::string::npos, "Game files starts the launcher and keeps the screen open");
		Drive(presenter, "toggle", presenter.State.Selected);
		Check(presenter.State.Status.find("window is open") == std::string::npos, "the note goes with the next action");
		service.ContentWorks = false;
		Drive(presenter, "content");
		Check(presenter.State.Problem && presenter.State.Status.find("could not start") != std::string::npos, "a launcher that cannot start is reported");
	}
}


void Test_Mods_Packs(void)
{
	RecordingModsServiceClass service;
	ModChoiceType pack;
	pack.Folder = "Mods\\Pack\\";
	pack.Entry = "Pack";
	pack.Name = "The Pack";
	pack.Kind = ModKindType::MISSIONS;
	pack.Declared = true;
	pack.Found = true;
	service.OnDisk = { pack };
	service.Packs["pack.zip"] = ModPackResultType{ true, true, "Pack", "The Pack was added." };
	UIModsPresenterClass presenter(service, Mods_Fixture());
	UIModsState const & state = presenter.State;

	service.Dropped = "pack.zip";
	presenter.Refresh();
	UIModRow const * row = nullptr;
	for (UIModRow const & each : state.Rows) {
		row = each.Name == "The Pack" ? &each : row;
	}
	Check(row != nullptr && row->Id == state.Selected && row->Pack && row->Note == "In mission list" && row->Place.empty(), "a dropped pack is installed and listed without a check box");
	Check(state.Status == "The Pack was added." && !presenter.Choice.Is_Changed(), "nothing has to be turned on");
	int const id = state.Selected;
	Drive(presenter, "select", id);
	Check(state.ToggleCaption == "Remove" && state.CanToggle && !state.CanRaise && !state.CanLower && state.Status.find("under Custom") != std::string::npos, "its button removes it, and the line says where its missions are");

	Drive(presenter, "toggle", id);
	Check(service.RemovedPacks == 0, "the box of a row never removes a pack");
	Drive(presenter, "act", id);
	Check(presenter.Choice.Find(id) != nullptr && service.RemovedPacks == 1, "a pack the player keeps stays");
	service.RemovePacks = true;
	Drive(presenter, "act", id);
	Check(presenter.Choice.Find(id) == nullptr && state.Status == "Gone." && !presenter.Choice.Is_Changed(), "a removed pack leaves the list");
}


void Test_Mods_Install(void)
{
	RecordingModsServiceClass service;
	service.Known = { Offer_Fixture("HighTech", "High Tech", true), Offer_Fixture("MentalOmega", "Mental Omega", false) };
	service.Known[0].Update = true;
	UIModsPresenterClass presenter(service, Mods_Fixture());
	UIModsState const & state = presenter.State;

	Check(state.Rows.size() == 6 && state.Rows[0].Note == "Update available", "a known mod with a newer version says so on its row");
	Check(state.Rows.size() == 6 && state.Rows[5].Name == "Mental Omega" && state.Rows[5].Note == "Not installed" && state.Rows[5].Missing && state.Rows[5].Id < 0 && state.Rows[5].Key == "get-MentalOmega", "a known mod that is not installed comes last");
	Check(state.CanGet && state.GetCaption == "Open page...", "a mod with an update offers its page");

	int const missing = state.Rows[5].Id;
	Drive(presenter, "select", missing);
	Check(state.Selected == missing && !state.CanToggle && !state.CanRaise && !state.CanLower && state.CanGet, "a mod that is not installed can be selected and got, and not turned on");
	Check(state.Description == "Mental Omega is a big mod." && state.Status == "Not installed. Get it from its page.", "its description and how to get it show");
	Drive(presenter, "toggle", missing);
	Check(presenter.Choice.List() == "HighTech,Gone", "toggling it changes nothing");

	Drive(presenter, "get");
	Check(service.Pages == std::vector<std::string>{ "MentalOmega" } && service.Installs.empty() && state.Status.find("browser") != std::string::npos, "getting a mod with no download opens its page and says what comes next");

	Drive(presenter, "fromzip");
	Check(service.Installs.empty() && !state.Installing && !service.PickedFolder, "a cancelled file dialog does nothing");

	service.Picked = "D:\\Downloads\\readme.zip";
	service.Source.Error = "That does not look like a mod.";
	Drive(presenter, "fromzip");
	Check(service.Installs.empty() && state.Problem && state.Status == "That does not look like a mod.", "a file that is not a mod is refused with the reason");

	service.Picked = "D:\\Downloads\\mo.zip";
	service.Source = ModSourceType();
	service.Source.Name = "Mental Omega";
	Drive(presenter, "fromfolder");
	Check(service.PickedFolder && service.Preferred == "MentalOmega" && service.Installs == std::vector<std::string>{ "D:\\Downloads\\mo.zip" } && state.Installing, "a mod installs at once, with the selected mod as the one to look for");

	Drive(presenter, "fromzip");
	Check(service.Installs.size() == 1, "a second install does not start while one runs");
	service.Install.Stage = "Unpacking Mental Omega";
	service.Install.Percent = 40;
	presenter.Refresh();
	Check(state.Installing && state.InstallPercent == 40 && state.InstallText == "Unpacking Mental Omega (40%)", "the progress shows");
	Drive(presenter, "stop");
	Check(service.Cancels == 1 && state.Installing, "Stop asks the install to end and waits for it");

	ModInstallResultType result;
	result.Name = "Mental Omega";
	result.Folder = "MentalOmega";
	result.Result = ModInstallResultType::CANCELLED;
	service.End_Install(result);
	presenter.Refresh();
	Check(!state.Installing && state.Selected == missing && state.Status.find("canceled") != std::string::npos && !state.Problem, "a cancelled install leaves the list as it was");

	Drive(presenter, "toggle", state.Rows[4].Id);
	std::string const list = presenter.Choice.List();
	Drive(presenter, "select", missing);
	Drive(presenter, "fromzip");
	result.Result = ModInstallResultType::DONE;
	service.Known[1].Installed = true;
	service.OnDisk = { Mod_Fixture("HighTech", "High Tech", "Adds a laser tank."), Mod_Fixture("MentalOmega", "Mental Omega", "The mod.") };
	service.End_Install(result);
	presenter.Refresh();
	ModChoiceType const * const installed = presenter.Choice.Find(state.Selected);
	Check(installed != nullptr && installed->Entry == "MentalOmega" && state.CanToggle && state.ToggleCaption == "Turn On" && state.Rows.size() == 6, "the installed mod is listed once, selected and ready to turn on");
	Check(presenter.Choice.List() == list && presenter.Choice.Is_Changed(), "the changes made before stay");
	Check(state.Status.find("Turn it on") != std::string::npos, "and the screen says what to do next");

	service.Source.Replaces = true;
	Drive(presenter, "fromzip");
	Check(state.Asking && service.Installs.size() == 2 && state.Status.find("Replace installs this copy") != std::string::npos, "a mod that is installed is not replaced without asking");
	Drive(presenter, "keep");
	Check(!state.Asking && service.Installs.size() == 2, "Keep leaves it");
	Drive(presenter, "replace");
	Check(service.Installs.size() == 2, "Replace without a question does nothing");
	Drive(presenter, "fromzip");
	Drive(presenter, "replace");
	Check(!state.Asking && service.Installs.size() == 3 && state.Installing, "Replace installs it");

	UIModsPresenterClass adding(service, Mods_Fixture());
	service.Install.Busy = false;
	adding.Refresh();
	Drive(adding, "fromzip");
	Drive(adding, "addfiles");
	Check(service.Installs.size() == 4 && service.Installs.back() == "add " + service.Picked && !adding.State.Asking, "Add files installs it on top of the mod");
	service.Installs.pop_back();

	result.Result = ModInstallResultType::FAILED;
	result.Error = "The disk is full.";
	service.End_Install(result);
	presenter.Refresh();
	Check(state.Problem && state.Status == "Mental Omega was not installed. The disk is full.", "a failed install gives the reason");

	service.Known[1].Installed = false;
	service.Known[1].CanDownload = true;
	UIModsPresenterClass downloads(service, Mods_Fixture());
	Drive(downloads, "select", -2);
	Check(downloads.State.GetCaption == "Download", "a mod with a download offers it");
	Drive(downloads, "get");
	Check(service.Installs.back() == "download MentalOmega" && downloads.State.Installing, "and it starts at once");

	UIModsPresenterClass again(service, Mods_Fixture());
	Check(again.State.Installing, "a page opened while a mod installs shows it");
	service.End_Install(result);
	again.Refresh();
	Check(!again.State.Installing, "and takes its result");
}


ModListEntryType List_Entry_Fixture(char const * id, char const * name, bool tested, bool installed)
{
	ModListEntryType entry;
	entry.Id = id;
	entry.Name = name;
	entry.Author = "A. Author";
	entry.Version = "2.0";
	entry.Size = "3.0 MB";
	entry.Links = "Website, ModDB";
	entry.Description = std::string(name) + " changes everything.";
	entry.Tested = tested;
	entry.Installed = installed;
	entry.HasPage = true;
	entry.HasWebsite = true;
	return(entry);
}


ModDownloadType Download_Fixture(ModDownloadType::KindType kind, char const * name)
{
	ModDownloadType download;
	download.Kind = kind;
	download.Name = name;
	download.Path = std::string("D:\\Downloads\\") + name;
	download.Size = "12.0 MB";
	return(download);
}


void Test_Mods_Browse(void)
{
	RecordingModsServiceClass service;
	service.Listed.Total = 3;
	service.Listed.Loading = true;
	service.Listed.Entries = { List_Entry_Fixture("Alpha", "Alpha Mod", true, false), List_Entry_Fixture("Beta", "Beta Mod", false, true), List_Entry_Fixture("Gamma", "Gamma Mod", false, true) };
	service.Listed.Entries[2].Update = true;
	UIModsPresenterClass presenter(service, Mods_Fixture());
	UIModsState const & state = presenter.State;

	Drive(presenter, "browse");
	Check(state.Browsing && service.ListBegun == 1 && state.BrowseRows.size() == 3 && state.Status == "Loading the mod list...", "Browse opens the list and says it is loading");
	Check(state.BrowseRows[0].Status.empty() && state.BrowseRows[1].Status == "Installed" && state.BrowseRows[2].Status == "Update available", "installed mods and updates are named in words");
	Check(state.BrowseSelected == 0 && state.BrowseTested == "Tested with OpenYR" && state.BrowseLinks == "Links: Website, ModDB" && state.CanGet && state.CanWebsite && state.GetCaption == "Open page...", "the first entry is selected with its facts and a Get button");
	Check(state.BrowseFacts == "By A. Author  |  Version 2.0  |  3.0 MB", "author, version and size show");

	service.Listed.Loading = false;
	service.Listed.Source = "online list, version 3";
	service.Listed.Problem = "Could not reach the online list.";
	for (int frame = 0; frame < 15; frame++) {
		presenter.Refresh();
	}
	Check(state.Status == "Showing the online list, version 3. Could not reach the online list.", "the line under the list names the copy shown and any problem");
	Drive(presenter, "bselect", 1);
	Check(state.BrowseSelected == 1 && state.BrowseTested == "Not tested yet" && !state.CanGet && state.Status.find("Could not reach") != std::string::npos, "an installed mod has no Get and a problem with the online copy is shown");
	Drive(presenter, "bselect", 2);
	Check(state.CanGet, "a mod with an update can be got");

	Drive(presenter, "search", 0, "Alp");
	Check(state.BrowseRows.size() == 1 && state.BrowseRows[0].Name == "Alpha Mod" && service.Searches.back() == "Alp", "the search narrows the list");
	Drive(presenter, "search", 0, "zzz");
	Check(state.BrowseRows.empty() && state.Description == "No mod matches the search.", "a search with no match says so");
	Drive(presenter, "search", 0, "");

	Drive(presenter, "bselect", 0);
	Drive(presenter, "bget");
	Check(service.Opened == std::vector<std::string>{ "Alpha page" } && state.Waiting && service.Watching && state.Status.find("Waiting for the download") == 0 && service.Installs.empty(), "Get opens the page and waits for the download");

	// Nothing is offered until a finished file shows up.
	presenter.Refresh();
	Check(state.Waiting && !state.Offering, "nothing is offered before a file is there");
	service.Download = Download_Fixture(ModDownloadType::ZIP, "alpha.zip");
	presenter.Refresh();
	Check(state.Offering && state.Status == "Found alpha.zip (12.0 MB) in your Downloads folder. Install it?" && service.Installs.empty(), "a finished zip is offered by name and size, and nothing installs by itself");
	Drive(presenter, "offerno");
	Check(!state.Offering && state.Waiting && service.Dismissed == std::vector<std::string>{ "D:\\Downloads\\alpha.zip" } && service.Installs.empty(), "Not now leaves the file alone and keeps waiting");

	service.Download = Download_Fixture(ModDownloadType::PACKED, "alpha.7z");
	presenter.Refresh();
	Check(!state.Offering && state.Problem && state.Status.find("Install from folder") != std::string::npos && service.Installs.empty(), "a packed file is explained, not installed");
	service.Download = Download_Fixture(ModDownloadType::INSTALLER, "alpha-setup.exe");
	presenter.Refresh();
	Check(!state.Offering && state.Problem && state.Status.find("never runs installers") != std::string::npos && service.Installs.empty(), "an installer is never run");

	service.Download = Download_Fixture(ModDownloadType::ZIP, "alpha2.zip");
	presenter.Refresh();
	service.Source.Name = "Alpha Mod";
	Drive(presenter, "offeryes");
	Check(service.Installs == std::vector<std::string>{ "D:\\Downloads\\alpha2.zip" } && service.Preferred == "Alpha" && state.Installing && !state.Waiting && !service.Watching, "Install takes the file and looks for the selected mod");

	ModInstallResultType result;
	result.Name = "Alpha Mod";
	result.Folder = "Alpha";
	result.Result = ModInstallResultType::DONE;
	service.End_Install(result);
	presenter.Refresh();
	Check(!state.Installing && state.Browsing, "the install ends and Browse stays open");

	Drive(presenter, "bselect", 0);
	Drive(presenter, "bget");
	Drive(presenter, "bwait");
	Check(!state.Waiting && !service.Watching && state.Status == "Stopped waiting for the download.", "Stop ends the watch");
	Drive(presenter, "bsite");
	Check(service.Opened.back() == "Alpha site", "Website opens the website");

	service.Listed.Entries[0].CanDownload = true;
	Drive(presenter, "search", 0, "");
	Drive(presenter, "bselect", 0);
	Check(state.GetCaption == "Download", "an entry with a direct download says Download");
	Drive(presenter, "bget");
	Check(service.Installs.back() == "listed Alpha" && state.Installing, "and it starts the download at once");

	Drive(presenter, "back");
	Check(!state.Browsing && !state.Waiting, "Back returns to the installed mods");
}

void Test_Sound_Presenter(void)
{
	Check(UISoundPresenterClass::Level_Of(0.7f) == 7 && UISoundPresenterClass::Level_Of(0.04f) == 0 && UISoundPresenterClass::Level_Of(1.0f) == 10, "volumes round to slider levels the way the dialog did");

	RecordingSoundServiceClass service;
	UISoundState state;
	state.Score = 7;
	state.Sound = 5;
	state.Voice = 10;
	state.Unit = 4;
	state.Movie = 7;
	state.Enabled = true;
	state.InGame = true;
	state.Tracks.push_back({ "01 - First [3:00]", 5 });
	state.Tracks.push_back({ "02 - Second [2:30]", 6 });
	state.Tracks.push_back({ "03 - Third [4:05]", 9 });
	state.Selected = 1;

	UISoundPresenterClass presenter(service, state);

	Drive(presenter, "score", 7);
	Drive(presenter, "sound", 5);
	Drive(presenter, "voice", 10);
	Drive(presenter, "unit", 4);
	Drive(presenter, "movie", 7);
	Check(service.Calls.empty(), "a slider reporting the level it already holds previews nothing");

	Drive(presenter, "score", 4);
	Check(presenter.State.Score == 4 && service.Joined() == "score 0.4 feedback", "a music slider move previews the new volume at once");
	service.Calls.clear();

	Drive(presenter, "voice", 2);
	service.Calls.clear();
	Drive(presenter, "voice", 14);
	Check(presenter.State.Voice == 10 && service.Joined() == "voice 1.0 feedback", "a slider level is clamped to the top step");
	service.Calls.clear();

	Drive(presenter, "unit", 3);
	Check(presenter.State.Unit == 3 && service.Joined() == "unit 0.3 feedback", "a unit voice slider move previews the new volume at once");
	service.Calls.clear();

	Drive(presenter, "movie", 0);
	Check(presenter.State.Movie == 0 && service.Joined() == "movie 0.0 feedback", "a movie slider can go silent");
	service.Calls.clear();

	Drive(presenter, "shuffle", 1);
	Check(presenter.State.Shuffle && !presenter.State.Repeat && service.Joined() == "shuffle on; repeat off", "turning shuffle on turns repeat off");
	service.Calls.clear();

	Drive(presenter, "repeat", 1);
	Check(presenter.State.Repeat && !presenter.State.Shuffle && service.Joined() == "repeat on; shuffle off", "turning repeat on turns shuffle off");
	service.Calls.clear();

	Drive(presenter, "repeat", 0);
	Check(!presenter.State.Repeat && service.Joined() == "repeat off", "turning repeat off leaves shuffle alone");
	service.Calls.clear();

	Drive(presenter, "play");
	Check(service.Joined() == "play 6", "play starts the selected track");
	service.Calls.clear();

	Drive(presenter, "select", 2);
	Drive(presenter, "play");
	Check(presenter.State.Selected == 2 && service.Joined() == "play 9", "play starts a newly selected track");
	service.Calls.clear();

	Drive(presenter, "select", 7);
	Drive(presenter, "play");
	Check(presenter.State.Selected == -1 && service.Calls.empty(), "a row outside the list selects nothing and plays nothing");

	Drive(presenter, "stop");
	Check(service.Joined() == "stop", "stop fades the music out");
	service.Calls.clear();

	service.ListedTracks.push_back({ "01 - Custom [1:00]", 30 });
	Drive(presenter, "custommusic", 2);
	Check(presenter.State.CustomMusic == 2 && service.Joined() == "custom music 2", "choosing custom music only changes the playlist source");
	Check(presenter.State.Tracks.size() == 1 && presenter.State.Tracks[0].Theme == 30 && presenter.State.Selected == 0, "the music list is read again after the source changes");
	service.Calls.clear();

	Drive(presenter, "custommusic", 2);
	Drive(presenter, "custommusic", 3);
	Drive(presenter, "custommusic", -1);
	Check(presenter.State.CustomMusic == 2 && service.Calls.empty(), "an unchanged or unknown playlist source does nothing");

	Drive(presenter, "duckeffects", 0);
	Check(!presenter.State.DuckEffects && service.Joined() == "duck off", "the duck switch applies at once");
	service.Calls.clear();
	Drive(presenter, "duckeffects", 1);
	service.Calls.clear();

	Drive(presenter, "master", 6);
	Check(presenter.State.Master == 6 && service.Joined() == "master 0.6 feedback", "the master slider previews the new volume at once");
	service.Calls.clear();

	Drive(presenter, "mute", 1);
	Check(presenter.State.Muted && presenter.State.Master == 6 && service.Joined() == "mute on", "mute keeps the master level");
	service.Calls.clear();

	{
		UISoundPresenterClass other(service, state);
		Drive(other, "master", 3);
		Drive(other, "mute", 1);
		service.Calls.clear();
		Drive(other, "cancel");
		Check(service.Joined().starts_with("master 1.0;") && service.Joined().ends_with("mute off"), "Cancel puts the master volume and the mute switch back");
		service.Calls.clear();

		UISoundPresenterClass reset(service, state);
		Drive(reset, "master", 3);
		Drive(reset, "mute", 1);
		Drive(reset, "reset");
		Check(reset.State.Master == 10 && !reset.State.Muted, "Reset to defaults gives the full master volume and no mute");
		service.Calls.clear();
	}

	Drive(presenter, "ok");
	Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && service.Joined() == "master 0.6; score 0.4; sound 0.5; voice 1.0; unit 0.3; movie 0.0", "OK re-applies the levels without feedback and closes");
}


class RecordingGameControlsServiceClass : public UIGameControlsServiceClass
{
	public:
		std::vector<std::string> Calls;

		virtual void Set_Game_Speed(int speed) override { Calls.push_back("speed " + std::to_string(speed)); }
		virtual void Set_Scroll_Rate(int rate) override { Calls.push_back("scroll " + std::to_string(rate)); }
		virtual void Set_Detail_Level(int level) override { Calls.push_back("detail " + std::to_string(level)); }
		virtual void Set_Action_Lines(bool on) override { Calls.push_back(on ? "lines on" : "lines off"); }
		virtual void Set_Tool_Tips(bool on) override { Calls.push_back(on ? "tooltips on" : "tooltips off"); }
		virtual void Set_Scroll_Coasting(bool on) override { Calls.push_back(on ? "coasting on" : "coasting off"); }
		virtual void Set_Show_Hidden(bool on) override { Calls.push_back(on ? "hidden on" : "hidden off"); }
		virtual void Set_Scripted_Camera_Zoom(bool on) override { Calls.push_back(on ? "scripted zoom on" : "scripted zoom off"); }
		virtual void Set_Edge_Scroll(bool on) override { Calls.push_back(on ? "edge on" : "edge off"); }
		virtual void Set_Difficulty(int difficulty) override { Calls.push_back("difficulty " + std::to_string(difficulty)); }
		virtual void Set_Simulate_Unfocused(bool on) override { Calls.push_back(on ? "background on" : "background off"); }
		virtual void Set_Record_Replays(bool on) override { Calls.push_back(on ? "replays on" : "replays off"); }
		virtual void Set_Classic_Game_Speeds(bool on) override { Calls.push_back(on ? "classic speeds on" : "classic speeds off"); }
		virtual void Set_Aircraft_Body_Pick(bool on) override { Calls.push_back(on ? "airpick on" : "airpick off"); }
		virtual void Set_Show_Sidebar_Counters(bool on) override { Calls.push_back(on ? "sidebar counters on" : "sidebar counters off"); }
		virtual void Set_Objective_Saves(bool on) override { Calls.push_back(on ? "objective saves on" : "objective saves off"); }
		virtual void Set_Autosave_Interval(int minutes) override { Calls.push_back("autosave " + std::to_string(minutes)); }
		virtual void Set_Debug_Mode(bool on) override { Calls.push_back(on ? "debug mode on" : "debug mode off"); }
		virtual void Save(void) override { Calls.push_back("save"); }

		std::string Joined(void) const
		{
			std::string all;
			for (std::string const & call : Calls) {
				all += (all.empty() ? "" : "; ") + call;
			}
			return(all);
		}
};


void Drive(UIGameControlsPresenterClass & presenter, char const * name, int value = 0)
{
	UIIntent intent;
	intent.Name = name;
	intent.Value = value;
	presenter.Queue(intent);
	presenter.Drain();
}


void Test_Game_Controls_Presenter(void)
{
	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		state.Speed = 3;
		state.Scroll = 3;
		state.Detail = 2;
		state.Difficulty = 1;
		state.InGame = false;
		state.HasSpeed = true;
		state.HasDifficulty = true;
		state.SpeedNames = { "Slowest", "Slower", "Slow", "Medium", "Fast", "Faster", "Fastest" };
		state.DetailNames = { "Low", "Medium", "High" };

		UIGameControlsPresenterClass presenter(service, state);
		Check(presenter.State.SpeedName == "Medium" && presenter.State.DetailName == "High" && presenter.State.ScrollName.empty(), "the presenter names the starting slider positions it has names for");

		Drive(presenter, "speed", 5);
		Drive(presenter, "detail", 9);
		Drive(presenter, "edge", 1);
		Drive(presenter, "difficulty", 2);
		Check(presenter.State.Speed == 5 && presenter.State.Detail == 2 && presenter.State.EdgeScroll, "edits are held in the state and clamped");
		Check(presenter.State.SpeedName == "Slower" && presenter.State.DetailName == "High", "an edit renames the slider position, the speed by how far along the slider it lies");
		Check(service.Calls.empty(), "nothing is applied before the player accepts");

		Drive(presenter, "ok");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED, "OK accepts the game controls");
		Check(service.Joined() == "speed 5; scroll 3; detail 2; lines off; tooltips off; coasting off; edge on; hidden off; difficulty 2; save", "OK applies the settings in the accept path's order and saves");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		state.InGame = true;
		state.HasSpeed = false;
		state.HasDifficulty = false;

		UIGameControlsPresenterClass presenter(service, state);
		Drive(presenter, "sound");
		Check(!presenter.Result.has_value() && service.Calls.empty(), "the Sound button does nothing without an audio device");

		presenter.State.SoundEnabled = true;
		Drive(presenter, "sound");
		Check(presenter.Result.has_value() && presenter.Next == UIGameControlsPresenterClass::NEXT_SOUND, "the Sound button accepts and names the sound options next");
		Check(service.Joined() == "scroll 0; detail 0; lines off; tooltips off; coasting off; edge off; hidden off; save", "an Internet game applies no game speed and no difficulty");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		UIGameControlsPresenterClass presenter(service, state);
		Drive(presenter, "scroll", 1);
		Drive(presenter, "cancel");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && service.Calls.empty(),
			"Escape leaves the game controls with nothing applied");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		state.HasSpeed = false;
		state.HasDifficulty = false;
		state.Autosaves = { { 0, "Off" }, { 5, "5 minutes" }, { 10, "10 minutes" } };
		state.Autosave = 2;
		UIGameControlsPresenterClass presenter(service, state);
		Drive(presenter, "background", 1);
		Drive(presenter, "autosave", 0);
		Drive(presenter, "ok");
		Check(service.Joined() == "scroll 0; detail 0; lines off; tooltips off; coasting off; edge off; hidden off; background on; autosave 0; save",
			"accepting applies the changed background and autosave settings");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		UIGameControlsPresenterClass presenter(service, state);
		Check(presenter.State.ScriptedCameraZoom, "the cinematic zoom starts on");
		Drive(presenter, "scriptedzoom", 0);
		Check(!presenter.State.ScriptedCameraZoom && service.Calls.empty(), "the cinematic zoom switch is held until the player accepts");
		Drive(presenter, "ok");
		Check(service.Joined().find("scripted zoom off") != std::string::npos, "accepting applies the cinematic zoom switch");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		state.ScriptedCameraZoom = false;
		UIGameControlsPresenterClass presenter(service, state);
		Drive(presenter, "reset");
		Check(presenter.State.ScriptedCameraZoom, "reset to defaults turns the cinematic zoom on");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		UIGameControlsPresenterClass presenter(service, state);
		Check(!presenter.State.ShowSidebarCounters, "the sidebar counters start off");
		Drive(presenter, "sidebarcounters", 1);
		Check(presenter.State.ShowSidebarCounters && service.Calls.empty(), "the sidebar counters switch is held until the player accepts");
		Drive(presenter, "ok");
		Check(service.Joined().find("sidebar counters on; save") != std::string::npos, "accepting applies the sidebar counters switch");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		UIGameControlsPresenterClass presenter(service, state);
		Check(presenter.State.ObjectiveSaves, "the objective saves start on");
		Drive(presenter, "objectivesaves", 0);
		Check(!presenter.State.ObjectiveSaves && service.Calls.empty(), "the objective saves switch is held until the player accepts");
		Drive(presenter, "ok");
		Check(service.Joined().find("objective saves off; save") != std::string::npos, "accepting applies the objective saves switch");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		state.ObjectiveSaves = false;
		UIGameControlsPresenterClass presenter(service, state);
		Drive(presenter, "reset");
		Check(presenter.State.ObjectiveSaves, "reset to defaults turns the objective saves on");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		state.ShowSidebarCounters = true;
		UIGameControlsPresenterClass presenter(service, state);
		Drive(presenter, "reset");
		Check(!presenter.State.ShowSidebarCounters, "reset to defaults turns the sidebar counters off");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		UIGameControlsPresenterClass presenter(service, state);
		Drive(presenter, "debugmode", 1);
		Check(presenter.State.DebugMode && service.Calls.empty(), "the debug mode switch is held until the player accepts");
		Drive(presenter, "ok");
		Check(service.Joined().find("debug mode on; save") != std::string::npos, "accepting applies the debug mode switch");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		state.HasSpeed = false;
		state.HasDifficulty = false;
		state.Autosaves = { { 0, "Off" }, { 10, "10 minutes" } };
		state.Autosave = 1;
		UIGameControlsPresenterClass presenter(service, state);
		Drive(presenter, "autosave", 7);
		Drive(presenter, "ok");
		Check(presenter.State.Autosave == 1 && service.Joined() == "scroll 0; detail 0; lines off; tooltips off; coasting off; edge off; hidden off; save",
			"unchanged extra settings are not applied and an unknown autosave choice keeps the starting one");
	}

	{
		// A campaign has its speed slider unless the classic speeds are on, which give it one fixed speed.
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		state.InGame = true;
		state.Campaign = true;
		state.HasSpeed = true;
		state.HasDifficulty = false;
		UIGameControlsPresenterClass presenter(service, state);
		Drive(presenter, "classicspeeds", 1);
		Check(presenter.State.ClassicSpeeds && !presenter.State.HasSpeed, "the classic speeds take the speed slider away in a campaign");
		Drive(presenter, "classicspeeds", 0);
		Check(!presenter.State.ClassicSpeeds && presenter.State.HasSpeed, "the slider is back with the classic speeds off");
		Drive(presenter, "classicspeeds", 1);
		Drive(presenter, "reset");
		Check(!presenter.State.ClassicSpeeds && presenter.State.HasSpeed, "reset puts the classic speeds off");
		Drive(presenter, "classicspeeds", 1);
		Drive(presenter, "ok");
		Check(service.Joined().find("classic speeds on") != std::string::npos && service.Joined().find("speed ") == std::string::npos, "accepting applies the switch, and a fixed campaign speed applies no game speed");
	}

	{
		// A watcher has no slider whatever the switch says.
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		state.SpeedAllowed = false;
		state.HasSpeed = false;
		UIGameControlsPresenterClass presenter(service, state);
		Drive(presenter, "classicspeeds", 0);
		Check(!presenter.State.HasSpeed, "a house that cannot set the speed never gets the slider back");
	}
}


class RecordingMapGenServiceClass : public UIMapGenServiceClass
{
	public:
		UIMapGenState Settings;
		std::vector<std::string> Calls;

		RecordingMapGenServiceClass(void)
		{
			Settings.Cliffs.Value = 50;
			Settings.Cliffs.Maximum = 80;
		}

		virtual void Read(UIMapGenState & state) override { state = Settings; }
		virtual void Set(char const * name, int value) override
		{
			Calls.push_back(std::string(name) + " " + std::to_string(value));
			if (std::strcmp(name, "cliffs") == 0) {
				Settings.Cliffs.Value = std::clamp(value, Settings.Cliffs.Minimum, Settings.Cliffs.Maximum);
			}
		}
		virtual void Preview(void) override { Calls.push_back("preview"); }
		virtual void Surprise(void) override { Calls.push_back("surprise"); }
		virtual void Save(void) override { Calls.push_back("save"); }
		virtual void Load(void) override { Calls.push_back("load"); }
		virtual void Delete(void) override { Calls.push_back("delete"); }
};


void Test_Map_Generator_Presenter(void)
{
	RecordingMapGenServiceClass service;
	UIMapGenPresenterClass presenter(service);
	Check(presenter.State.Cliffs.Value == 50, "the generator screen opens on the generator's settings");

	Drive(presenter, "cliffs", 70);
	Check(presenter.State.Cliffs.Value == 70 && service.Calls.size() == 1 && service.Calls[0] == "cliffs 70", "a slider move reaches the generator and the model follows it at once");

	Drive(presenter, "cliffs", 100);
	Check(presenter.State.Cliffs.Value == 80, "a reading past the generator's bound comes back as the bound");

	std::vector<UIMapGenOption> biomes = {
		{ "Tundra", 0 }, { "Taiga", 1 }, { "Temperate", 2 }, { "Desert", 3 }, { "Mutated", 4 },
	};
	UI_Sort_Map_Gen_Options(biomes);
	Check(biomes.front().Label == "Desert" && biomes.front().Value == 3
		&& biomes.back().Label == "Tundra" && biomes.back().Value == 0, "the environments read alphabetically, each keeping the generator's number");

	Check(UI_Map_Gen_Option_Value(biomes, 2) == 2, "a setting the generator holds is kept through the sort");
	Check(UI_Map_Gen_Option_Value(biomes, 9) == 3, "and one it does not falls back to the first option shown");
}


void Test_Mission_Select_Presenter(void)
{
	UIMissionSelState state;
	state.Missions = {
		UIMissionEntry{ "Operation: Time Lapse", "ALL01UMD.MAP", 3, true },
		UIMissionEntry{ "SOV03UMD.MAP", "SOV03UMD.MAP", 9, false },
	};
	state.AlliedRows = { UIMissionRow{ "Operation: Time Lapse", 0 } };
	state.SovietRows = { UIMissionRow{ "SOV03UMD.MAP", 1 } };
	state.DifficultyNames = { "Hard", "Medium", "Easy" };
	state.Difficulty = 1;

	UIMissionSelPresenterClass presenter(state);
	Check(presenter.State.DifficultyName == "Medium" && presenter.State.Selected == -1, "the screen opens with no mission selected at the difficulty it was given");

	Drive(presenter, "ok");
	Check(!presenter.Result.has_value() && !presenter.Picked.has_value(), "Start does nothing until a mission is picked");

	Drive(presenter, "select", 7);
	Check(presenter.State.Selected == -1 && presenter.State.MapName.empty(), "a row outside the list selects nothing");

	Drive(presenter, "select", 1);
	Check(presenter.State.Selected == 1 && presenter.State.MapName == "SOV03UMD.MAP", "a picked row selects its mission and shows its map");

	Drive(presenter, "difficulty", 5);
	Check(presenter.State.Difficulty == 1, "a difficulty outside the list is refused");

	Drive(presenter, "difficulty", 0);
	Check(presenter.State.Difficulty == 0 && presenter.State.DifficultyName == "Hard", "the difficulty follows the slider");

	Drive(presenter, "ok");
	Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.Picked.has_value() && presenter.Picked->Campaign == 9,
		"Start accepts the mission picked");

	UIMissionSelPresenterClass cancelled(state);
	Drive(cancelled, "select", 0);
	Drive(cancelled, "cancel");
	Check(cancelled.Result.has_value() && *cancelled.Result == UI_RESULT_CANCELLED && !cancelled.Picked.has_value(), "Back cancels without picking a mission");
}


void Test_Reconnect_Presenter(void)
{
	UIReconnectPresenterClass presenter;
	presenter.State.Players.push_back({ "Host", 1.0f, "" });
	presenter.State.Players.push_back({ "Guest", 0.5f, "" });
	Check(!presenter.Cancelled && presenter.Take_Kick_Vote() == -1, "the notice opens with nothing asked for");

	Drive(presenter, "kick", 1);
	Check(presenter.Take_Kick_Vote() == 1 && presenter.Take_Kick_Vote() == -1, "a kick vote is handed over once");

	Drive(presenter, "kick", 5);
	Check(presenter.Take_Kick_Vote() == -1, "a kick must name a seat the notice shows");

	Drive(presenter, "cancel");
	Check(presenter.Cancelled, "cancel asks to leave the game");
}


class RecordingRestateServiceClass : public UIRestateServiceClass
{
	public:
		int Bleeps = 0;

		virtual void Bleep(void) override { Bleeps++; }
};


int Ten_Per_Character(std::string const & text)
{
	return((int)text.size() * 10);
}


std::vector<int> Restate_Frames(UIRestatePresenterClass const & presenter)
{
	std::vector<int> frames;
	for (int line = 0; line < (int)presenter.Lines().size(); line++) {
		frames.push_back(presenter.Frame_Of(line));
	}
	return(frames);
}


std::string Restate_Lines(int count)
{
	std::string text;
	for (int line = 0; line < count; line++) {
		text += (line == 0 ? "" : "@") + std::string("Line ") + std::to_string(line + 1);
	}
	return(text);
}


void Test_Restate_Presenter(void)
{
	{
		RecordingRestateServiceClass service;
		FakeClockClass clock;
		UIRestatePresenterClass presenter(service, clock, "Alpha beta gamma@   Delta@@Epsilon\nZeta Supercalifragilistic@", false);
		presenter.Lay_Out(Ten_Per_Character, 120, 14);
		std::vector<std::string> const expected = { "Alpha beta", "gamma", "Delta", "", "Epsilon", "Zeta", "Supercalifr", "agilistic" };
		Check(presenter.Pages.size() == 1 && presenter.Pages[0] == expected,
			"the briefing breaks at @ and newlines, drops the spaces after a break, and wraps whole words");

		UIRestatePresenterClass edge(service, clock, "abcd efghi jk", false);
		edge.Lay_Out(Ten_Per_Character, 100, 14);
		Check(edge.Pages.size() == 1 && edge.Pages[0] == std::vector<std::string>({ "abcd efghi", "jk" }),
			"a word stays on its line when only its last letter crosses the width");
	}

	{
		RecordingRestateServiceClass service;
		FakeClockClass clock;
		UIRestatePresenterClass presenter(service, clock, Restate_Lines(30), false);
		presenter.Lay_Out(Ten_Per_Character, 400, 14);
		Check(presenter.Pages.size() == 3 && presenter.Pages[0].size() == 14 && presenter.Pages[1].size() == 14 && presenter.Pages[2].size() == 2,
			"a long briefing is cut into pages of the lines the box holds");
	}

	{
		RecordingRestateServiceClass service;
		FakeClockClass clock;
		UIRestatePresenterClass presenter(service, clock, "One@Two", false);
		Drive(presenter, "next");
		Check(!presenter.Result.has_value() && !presenter.Typing, "the screen ignores keys until its text is laid out");

		presenter.Lay_Out(Ten_Per_Character, 400, 14);
		presenter.Refresh();
		clock.Now = 143;
		presenter.Refresh();
		Check(presenter.Typing && Restate_Frames(presenter) == std::vector<int>({ -1, -1 }), "no line shows before the page's opening delay");

		std::vector<std::vector<int>> const stages = { { 0, -1 }, { 1, -1 }, { 2, -1 }, { 2, 0 }, { 2, 1 }, { 2, 2 } };
		std::vector<int> const bleeps = { 0, 0, 1, 1, 1, 1 };
		bool timed = true;
		for (std::size_t step = 0; step < stages.size(); step++) {
			clock.Now = 144 + 64 * (int)step;
			presenter.Refresh();
			timed = timed && Restate_Frames(presenter) == stages[step] && service.Bleeps == bleeps[step] && presenter.Typing;
		}
		Check(timed, "each line fades in over three steps of 64 ms and sounds as it settles");

		clock.Now = 144 + 64 * 6;
		presenter.Refresh();
		Check(!presenter.Typing && presenter.Done && !presenter.More && service.Bleeps == 2,
			"the last line sounds one step later, as the page ends and the buttons come up");
	}

	{
		RecordingRestateServiceClass service;
		FakeClockClass clock;
		UIRestatePresenterClass presenter(service, clock, "One@Two", false);
		presenter.Lay_Out(Ten_Per_Character, 400, 14);
		presenter.Refresh();
		clock.Now = 5000;
		presenter.Refresh();
		presenter.Refresh();
		Check(Restate_Frames(presenter) == std::vector<int>({ 0, -1 }), "a late pass takes one step, not the steps it missed");
	}

	{
		RecordingRestateServiceClass service;
		FakeClockClass clock;
		UIRestatePresenterClass presenter(service, clock, Restate_Lines(30), false);
		presenter.Lay_Out(Ten_Per_Character, 400, 14);
		presenter.Refresh();
		clock.Now = 144;
		presenter.Refresh();

		Drive(presenter, "skip");
		Check(!presenter.Typing && presenter.More && service.Bleeps == 1
			&& Restate_Frames(presenter) == std::vector<int>(14, 2), "a click during the fade settles the page with one bleep and offers More");

		Drive(presenter, "resume");
		Check(presenter.More && !presenter.Result.has_value(), "resume does nothing while More is showing");

		Drive(presenter, "next");
		Check(presenter.Page == 1 && presenter.Typing && Restate_Frames(presenter) == std::vector<int>(14, -1), "Space shows the next page, which fades in afresh");

		presenter.Refresh();
		clock.Now = 144 + 143;
		presenter.Refresh();
		Check(Restate_Frames(presenter)[0] == -1, "and waits its own opening delay");

		Drive(presenter, "ok");
		Drive(presenter, "more");
		Check(presenter.Page == 2 && presenter.Typing, "Enter settles a page and More moves on");

		Drive(presenter, "cancel");
		Check(presenter.Done && !presenter.More, "Escape settles the last page");

		Drive(presenter, "more");
		Drive(presenter, "video");
		Check(!presenter.Result.has_value(), "neither More nor a video the mission lacks answers at the end");

		Drive(presenter, "next");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && !presenter.ChoseVideo, "Space at the end resumes the mission");
	}

	{
		RecordingRestateServiceClass service;
		FakeClockClass clock;
		UIRestatePresenterClass presenter(service, clock, "One", true);
		presenter.Lay_Out(Ten_Per_Character, 400, 14);
		Drive(presenter, "next");
		Drive(presenter, "video");
		Check(presenter.Result.has_value() && presenter.ChoseVideo, "Video at the end asks for the briefing movie");
	}

	{
		RecordingRestateServiceClass service;
		FakeClockClass clock;
		UIRestatePresenterClass presenter(service, clock, "", false);
		presenter.Lay_Out(Ten_Per_Character, 400, 14);
		Check(presenter.Done && !presenter.Typing && presenter.Pages.empty() && service.Bleeps == 0, "an empty briefing goes straight to the buttons, silently");

		Drive(presenter, "resume");
		Check(presenter.Result.has_value() && !presenter.ChoseVideo, "and Resume closes it");
	}
}


void Test_Briefing_Rows(void)
{
	std::vector<UIBriefingRow> const rows = UI_Briefing_Rows(
		"\r\n Story, line one. \n Line two.@@ Objective 1: Hold: the line \n Objective 2 & 3: Win\n1. First\n12) Second\n1995 was a year.\n2.5 tanks\nThe objective: none\nObjectives");
	std::string shape;
	for (UIBriefingRow const & row : rows) {
		shape += (row.Opens ? "|" : "") + std::string(row.Objective ? "*" : "") + "[" + row.Label + "]" + row.Text + ";";
	}
	Check(shape == "[]Story, line one.;[]Line two.;|*[Objective 1:]Hold: the line;*[Objective 2 & 3:]Win;*[1.]First;*[12)]Second;[]1995 was a year.;[]2.5 tanks;[]The objective: none;*[]Objectives;",
		"a briefing splits at its breaks, and only lines marked as objectives are taken for them");
	Check(UI_Briefing_Rows(" \n@ ").empty(), "a blank briefing has no rows");

	std::vector<UIBriefingRow> const chinese = UI_Briefing_Rows("\xE4\xBD\xA0\xE5\xA5\xBD\nna\xC3\xAFve \xD0\xBC\xD0\xB8\xD1\x80");
	Check(chinese.size() == 2 && chinese[0].Unspaced && !chinese[1].Unspaced, "Chinese text may break anywhere, accented and Cyrillic text between words");
}


void Test_Strings(void)
{
	int entries = (int)(sizeof(OpenTSStringNames) / sizeof(OpenTSStringNames[0]));
	Check(OpenTSStringNameCount == entries, "the string table's count matches its entries");
	Check(OpenTSStringNameCount > 700, "the string table carries the language header's identifiers");

	int ok = -1;
	for (OpenTSStringName const & entry : OpenTSStringNames) {
		if (std::strcmp(entry.Name, "TXT_OK") == 0) {
			ok = entry.Id;
		}
	}
	Check(ok == 10, "TXT_OK maps to its identifier");

	std::filesystem::path directory(OPENTS_UI_DIR);
	int references = 0;
	bool resolved = true;

	for (std::filesystem::directory_entry const & entry : std::filesystem::directory_iterator(directory)) {
		std::filesystem::path path = entry.path();
		if (path.extension().string() != ".rml") {
			continue;
		}

		std::string text = Read_Text(path);
		size_t from = 0;
		while (true) {
			size_t open = text.find("[[", from);
			size_t close = (open == std::string::npos) ? std::string::npos : text.find("]]", open + 2);
			if (close == std::string::npos) {
				break;
			}

			std::string name = text.substr(open + 2, close - open - 2);
			bool known = false;
			for (OpenTSStringName const & known_entry : OpenTSStringNames) {
				if (name == known_entry.Name) {
					known = true;
				}
			}
			if (!known) {
				std::printf("  %s names %s, which the table does not know\n", path.filename().string().c_str(), name.c_str());
				resolved = false;
			}

			references++;
			from = close + 2;
		}
	}

	Check(resolved, "every string a document names exists in the table");
	std::printf("  %d string references in the shipped documents\n", references);
}


std::string Data_Model_Name(std::string const & text)
{
	size_t start = text.find("data-model=\"");
	if (start == std::string::npos) {
		return("");
	}
	start += std::strlen("data-model=\"");
	size_t end = text.find('"', start);
	return(end == std::string::npos ? "" : text.substr(start, end - start));
}


static UIRmlViewClass & Rml(UIViewClass & view)
{
	return(static_cast<UIRmlViewClass &>(view));
}


class MissingViewClass : public UIRmlViewClass
{
	public:
		explicit MissingViewClass(UIPresenterClass & presenter) :
			UIRmlViewClass(presenter, "missing.rml", "missing")
		{
		}

		virtual void Sync(void) override
		{
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor &) override
		{
			return(true);
		}
};


void Test_Credits_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	std::ifstream file(std::filesystem::path(OPENTS_UI_DIR) / "credits.ini", std::ios::binary);
	std::string const text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	Check(!text.empty(), "ui/credits.ini is shipped");

	std::vector<UICreditsRow> ordered = UI_Credits_Parse("[Credits]\nSections=B,A\n[A]\nHeading=First\n1=one\n[B]\nHeading=Second\n1=\n[C]\nHeading=Unlisted\n");
	Check(ordered.size() == 5 && ordered[0].Text == "Second" && ordered[0].Heading && ordered[1].Gap && ordered[2].Gap && ordered[3].Text == "First",
		"credits sections follow Sections=, an empty value is a gap and an unlisted section is left out");

	int problems = system.Problems;
	{
		UICreditsPresenterClass offered(ordered);
		offered.Original = true;
		offered.OriginalEnabled = false;
		offered.Queue(UIIntent{ "original", 0, "" });
		offered.Drain();
		Check(!offered.PlayOriginal && !offered.Result.has_value(), "a disabled Original Credits button plays nothing");
		offered.OriginalEnabled = true;
		offered.Queue(UIIntent{ "original", 0, "" });
		offered.Drain();
		Check(offered.PlayOriginal && offered.Result.has_value(), "Original Credits leaves the screen for the game's own roll");
	}

	UICreditsPresenterClass presenter(ordered);
	std::unique_ptr<UIViewClass> view = UI_Credits_View(presenter);
	Check(Rml(*view).Prepare(context), "the credits view prepares against the test context");
	view->Show(true);
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the credits screen raises no RmlUi warning or error");

	Rml::ElementDocument * document = Rml(*view).Document();
	Rml::Element * back = (document != nullptr) ? document->GetElementById("back") : nullptr;
	Check(back != nullptr, "the credits screen has its OK button");
	if (back != nullptr) {
		Rml::Vector2f at = Center_Of(back);
		context.ProcessMouseMove((int)at.x, (int)at.y, 0);
		context.Update();
		context.ProcessMouseButtonDown(0, 0);
		context.ProcessMouseButtonUp(0, 0);
		context.Update();
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED, "OK leaves the credits screen");
	}
	view->Show(false);
}


void Test_Version_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	{
		UIVersionPresenterClass presenter({ "Line 1", "Line 2" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);

		Check(Rml(*view).Prepare(context), "the version view prepares against the test context");
		view->Show(true);
		context.Update();
		context.Render();
		Check(system.Problems == problems, "the version screen raises no RmlUi warning or error");
		Check(view->Is_Shown(), "the version screen is shown");

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * lines = (document != nullptr) ? document->GetElementById("lines") : nullptr;

		Rml::Element * rows = (lines != nullptr && lines->GetNumChildren() > 0) ? lines->GetChild(0) : nullptr;
		int visible = 0;
		for (int index = 0; rows != nullptr && index < rows->GetNumChildren(); index++) {
			if (rows->GetChild(index)->IsVisible()) {
				visible++;
			}
		}
		Check(rows != nullptr && visible == 2, "the version screen lists one paragraph per line");

		Rml::Element * ok = (document != nullptr) ? document->GetElementById("ok") : nullptr;
		Check(ok != nullptr, "the version screen has its OK button");

		if (ok != nullptr) {
			Rml::Vector2f at = Center_Of(ok);
			context.ProcessMouseMove((int)at.x, (int)at.y, 0);
			context.Update();
			Check(!context.ProcessMouseButtonDown(0, 0), "a press on OK interacts with the document");
			context.ProcessMouseButtonUp(0, 0);
			Check(!presenter.Result.has_value() && presenter.Has_Pending(), "the click queues an intent and does not act");
			context.Update();
			presenter.Drain();
			Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED, "draining the click accepts the screen");
		}

		UIIntent late;
		late.Name = "cancel";
		presenter.Queue(late);
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && !presenter.Has_Pending(), "an intent after the result is dropped");

		view->Release();
		context.Update();
	}

	for (int pass = 0; pass < 2; pass++) {
		bool escape = (pass == 0);
		UIVersionPresenterClass presenter({ "Line" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);

		Check(Rml(*view).Prepare(context), escape ? "the version view prepares for the Escape pass" : "the version view prepares for the Enter pass");
		view->Show(true);
		context.Update();
		context.ProcessKeyDown(escape ? Rml::Input::KI_ESCAPE : Rml::Input::KI_RETURN, 0);
		context.ProcessKeyUp(escape ? Rml::Input::KI_ESCAPE : Rml::Input::KI_RETURN, 0);
		context.Update();
		presenter.Drain();

		UIResult expected = escape ? UI_RESULT_CANCELLED : UI_RESULT_ACCEPTED;
		Check(presenter.Result.has_value() && *presenter.Result == expected, escape ? "Escape cancels the version screen" : "Enter accepts the version screen");

		view->Release();
		context.Update();
	}

	{
		UIVersionPresenterClass presenter({});
		UIIntent intent;
		intent.Name = "ok";
		presenter.Queue(intent);
		Check(presenter.Has_Pending(), "a queued intent is pending until drained");
		presenter.Discard();
		Check(!presenter.Has_Pending() && !presenter.Result.has_value(), "discarding drops queued intents without a result");
	}

	{
		UIVersionPresenterClass presenter({});
		MissingViewClass view(presenter);
		int before = system.Problems;

		Check(!view.Prepare(context), "a missing document fails preparation");
		Check(system.Problems > before, "a failed preparation is reported");
		Check(!context.GetDataModel("missing"), "a failed preparation leaves no data model behind");
		context.Update();
	}
}


std::vector<Rml::Element *> Visible_Buttons(Rml::ElementDocument * document)
{
	std::vector<Rml::Element *> buttons;
	if (document == nullptr) {
		return(buttons);
	}

	Rml::ElementList all;
	document->GetElementsByTagName(all, "button");
	for (Rml::Element * element : all) {
		// A button inside a hidden block, such as the settings footer on other pages, is not shown.
		bool shown = element->IsVisible() && element->GetComputedValues().display() != Rml::Style::Display::None;
		for (Rml::Element * step = element->GetParentNode(); shown && step != nullptr; step = step->GetParentNode()) {
			shown = step->GetComputedValues().display() != Rml::Style::Display::None;
		}
		if (shown) {
			buttons.push_back(element);
		}
	}

	std::sort(buttons.begin(), buttons.end(), [](Rml::Element * a, Rml::Element * b) {
		return(a->GetAbsoluteOffset(Rml::BoxArea::Border).x < b->GetAbsoluteOffset(Rml::BoxArea::Border).x);
	});
	return(buttons);
}


void Click(Rml::Context & context, Rml::Element * element)
{
	Rml::Vector2f at = Center_Of(element);
	context.ProcessMouseMove((int)at.x, (int)at.y, 0);
	context.Update();
	context.ProcessMouseButtonDown(0, 0);
	context.ProcessMouseButtonUp(0, 0);
	context.Update();
}


void Test_Message_Box_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	{
		UIMessageBoxPresenterClass presenter("Do you want to abort the mission?", { "First", "Second", "Third" }, 0);
		Check(presenter.Button_Count() == 3, "three captions make three buttons");

		std::unique_ptr<UIViewClass> view = UI_Message_Box_View(presenter);
		Check(Rml(*view).Prepare(context), "the message box view prepares against the test context");
		view->Show(true);
		context.Update();
		context.Render();
		Check(system.Problems == problems, "the message box raises no RmlUi warning or error");

		std::vector<Rml::Element *> buttons = Visible_Buttons(Rml(*view).Document());
		Check(buttons.size() == 3, "three buttons are visible");
		bool ordered = buttons.size() == 3 && buttons[0]->GetInnerRML() == "First" && buttons[1]->GetInnerRML() == "Third" && buttons[2]->GetInnerRML() == "Second";
		Check(ordered, "the buttons read first, third, second from left to right");

		if (buttons.size() == 3) {
			Click(context, buttons[1]);
			presenter.Drain();
			Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.Choice == 2, "a click on the middle button answers with the third button");
		}

		view->Release();
		context.Update();
	}

	{
		UIMessageBoxPresenterClass presenter("Two buttons", { "OK", "Cancel", "" }, 0);
		std::unique_ptr<UIViewClass> view = UI_Message_Box_View(presenter);
		Check(Rml(*view).Prepare(context), "a two-button box prepares");
		view->Show(true);
		context.Update();

		std::vector<Rml::Element *> buttons = Visible_Buttons(Rml(*view).Document());
		Check(buttons.size() == 2, "two buttons are visible");
		if (buttons.size() == 2) {
			float panel = Rml(*view).Document()->GetElementById("chrome")->GetAbsoluteOffset(Rml::BoxArea::Border).x;
			float left = buttons[0]->GetAbsoluteOffset(Rml::BoxArea::Border).x - panel;
			float right = buttons[1]->GetAbsoluteOffset(Rml::BoxArea::Border).x - panel;
			Check(left < 60.0f && right > 250.0f, "two buttons take the outer slots");
		}

		context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
		context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
		context.Update();
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && presenter.Choice == 1, "Escape answers with the second button");

		view->Release();
		context.Update();
	}

	{
		UIMessageBoxPresenterClass presenter("One button", { "OK", "", "" }, 0);
		std::unique_ptr<UIViewClass> view = UI_Message_Box_View(presenter);
		Check(Rml(*view).Prepare(context), "a one-button box prepares");
		view->Show(true);
		context.Update();

		std::vector<Rml::Element *> buttons = Visible_Buttons(Rml(*view).Document());
		Check(buttons.size() == 1, "one button is visible");
		if (buttons.size() == 1) {
			float panel = Rml(*view).Document()->GetElementById("chrome")->GetAbsoluteOffset(Rml::BoxArea::Border).x;
			float left = buttons[0]->GetAbsoluteOffset(Rml::BoxArea::Border).x - panel;
			Check(left > 100.0f && left < 200.0f, "a lone button takes the middle slot");
		}

		view->Release();
		context.Update();
	}

	{
		UIMessageBoxPresenterClass presenter("Network", { "OK", "", "" }, 0);
		presenter.Network = true;
		std::unique_ptr<UIViewClass> view = UI_Message_Box_View(presenter);
		Check(Rml(*view).Prepare(context), "the network box prepares");
		view->Show(true);
		context.Update();

		Rml::Element * dialog = Rml(*view).Document()->GetElementById("reveal");
		Check(dialog != nullptr && dialog->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(436.0f, 147.0f), "the network box is the size its template comes to");

		std::vector<Rml::Element *> buttons = Visible_Buttons(Rml(*view).Document());
		Check(buttons.size() == 1, "the network box shows its lone button");
		if (buttons.size() == 1) {
			float panel = Rml(*view).Document()->GetElementById("chrome")->GetAbsoluteOffset(Rml::BoxArea::Border).x;
			float left = buttons[0]->GetAbsoluteOffset(Rml::BoxArea::Border).x - panel;
			Check(left == 180.0f, "a lone button stands where the template puts OK");
		}

		view->Release();
		context.Update();
	}

	{
		UIMessageBoxPresenterClass presenter("Default", { "Yes", "No", "Maybe" }, 2);
		std::unique_ptr<UIViewClass> view = UI_Message_Box_View(presenter);
		Check(Rml(*view).Prepare(context), "a box with a default prepares");
		view->Show(true);
		context.Update();
		context.ProcessKeyDown(Rml::Input::KI_RETURN, 0);
		context.ProcessKeyUp(Rml::Input::KI_RETURN, 0);
		context.Update();
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.Choice == 2, "Enter answers with the default button");

		view->Release();
		context.Update();
	}

	{
		UIMessageBoxPresenterClass presenter("Nothing", { "", "", "" }, 0);
		Check(presenter.Button_Count() == 0, "empty captions make no buttons");
	}
}


// A report window's service that notes what the buttons asked for and answers as told.
class TestReportServiceClass : public UIReportServiceClass
{
	public:
		virtual bool Send(std::string const & words) override { Asked.push_back("send " + words); return(Works); }
		virtual bool Copy(std::string const & words) override { Asked.push_back("copy " + words); return(Works); }
		virtual bool Open_Folder(std::string const & words) override { Asked.push_back("folder " + words); return(Works); }
		virtual std::optional<UIReportStage> Outcome(void) override { return(Result); }

		bool Works = true;
		std::optional<UIReportStage> Result;
		std::vector<std::string> Asked;
};


std::string Button_Labels(Rml::ElementDocument * document)
{
	std::string labels;
	for (Rml::Element * button : Visible_Buttons(document)) {
		labels += (labels.empty() ? "" : "|") + std::string(button->GetInnerRML());
	}
	return(labels);
}


void Test_Report_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int const problems = system.Problems;
	UIReportState state;
	state.Title = "Report Problem";
	state.Files = { "DEBUG_1.LOG  12 KB", "Total: 12 KB, 3 KB zipped" };

	{
		TestReportServiceClass service;
		UIReportPresenterClass presenter(state, service);
		std::unique_ptr<UIViewClass> view = UI_Report_View(presenter);
		Check(Rml(*view).Prepare(context), "the report window prepares");
		view->Show(true);
		view->Placed();
		auto const step = [&]() {
			presenter.Drain();
			presenter.Refresh();
			view->Sync();
			context.Update();
		};
		step();
		context.Render();
		Rml::ElementDocument * const document = Rml(*view).Document();
		Check(system.Problems == problems, "the report window raises no RmlUi warning or error");
		Check(Button_Labels(document) == "Close|Open Folder|Copy|Send", "the report window offers all four, Send at the right");

		context.ProcessTextInput("Stuck");
		step();
		Check(presenter.State.Words == "Stuck", "the player can type what went wrong at once");
		context.ProcessKeyDown(Rml::Input::KI_RETURN, 0);
		context.ProcessKeyUp(Rml::Input::KI_RETURN, 0);
		step();
		Check(service.Asked.empty() && !presenter.Result, "Enter in the text field neither sends nor closes");

		Click(context, document->GetElementById("copy"));
		step();
		Check(service.Asked == std::vector<std::string>{ "copy Stuck" } && presenter.Status() == "Copied", "Copy hands over the zip and says so");

		Click(context, document->GetElementById("send"));
		step();
		Check(service.Asked.back() == "send Stuck" && presenter.Status() == "Sending", "Send hands the text to the sender");
		Check(Button_Labels(document) == "Close", "while it sends the window can only be closed");
		Check(document->GetElementById("words")->HasAttribute("disabled"), "and the text is locked");

		service.Result = UIReportStage::Waiting;
		step();
		Check(presenter.Status() == "Could not be sent" && Button_Labels(document) == "Close|Open Folder|Copy", "a report that did not go offers Copy and Open Folder");
		Click(context, document->GetElementById("folder"));
		step();
		Check(service.Asked.back() == "folder Stuck", "Open Folder asks for the folder");
		context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
		context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
		context.Update();
		presenter.Drain();
		Check(presenter.Result.has_value(), "Escape closes the window");
		view->Release();
		context.Update();
	}

	{
		TestReportServiceClass service;
		UIReportPresenterClass presenter(state, service);
		service.Works = false;
		presenter.Execute(UIIntent{ "send" });
		Check(presenter.State.Stage == UIReportStage::Ready && presenter.Status() == "Not saved", "a report that cannot be saved can be sent again");
		service.Works = true;
		service.Result = UIReportStage::Sent;
		presenter.Execute(UIIntent{ "send" });
		presenter.Refresh();
		Check(presenter.Status() == "Sent" && !presenter.Can_Hand_Over(), "a sent report leaves only Close");
	}

	{
		TestReportServiceClass service;
		state.CanSend = false;
		UIReportPresenterClass presenter(state, service);
		presenter.Execute(UIIntent{ "send" });
		Check(service.Asked.empty() && presenter.Can_Hand_Over() && presenter.Status() == "Sending is off", "with sending off the zip can still be handed over");
	}

	{
		TestReportServiceClass service;
		state.Late = true;
		state.Stage = UIReportStage::Refused;
		UIReportPresenterClass presenter(state, service);
		std::unique_ptr<UIViewClass> view = UI_Report_View(presenter);
		Check(Rml(*view).Prepare(context), "the window for a late result prepares");
		view->Show(true);
		view->Placed();
		context.Update();
		Check(Button_Labels(Rml(*view).Document()) == "Close|Open Folder|Copy" && !Rml(*view).Document()->GetElementById("words")->IsVisible(),
			"a late result offers Copy and Open Folder and no text field");
		view->Release();
		context.Update();
	}
	Check(system.Problems == problems, "no state of the report window raises an RmlUi warning or error");
}


std::vector<Rml::Element *> Visible_Of_Class(Rml::ElementDocument * document, char const * name)
{
	std::vector<Rml::Element *> found;
	if (document == nullptr) {
		return(found);
	}

	Rml::ElementList all;
	document->GetElementsByClassName(all, name);
	for (Rml::Element * element : all) {
		if (element->IsVisible() && element->GetComputedValues().display() != Rml::Style::Display::None) {
			found.push_back(element);
		}
	}
	return(found);
}


std::vector<Rml::Element *> Keyboard_Rows(Rml::ElementDocument * document);


std::vector<Rml::Element *> Visible_Rows(Rml::ElementDocument * document, char const * listid)
{
	std::vector<Rml::Element *> found;
	Rml::Element * list = document != nullptr ? document->GetElementById(listid) : nullptr;
	if (list == nullptr) {
		return(found);
	}

	Rml::Element * rows = list->GetNumChildren() > 0 && list->GetChild(0)->IsClassSet("rows") ? list->GetChild(0) : list;
	for (int index = 0; index < rows->GetNumChildren(); index++) {
		Rml::Element * row = rows->GetChild(index);
		if (row->IsClassSet("item") && row->IsVisible() && row->GetComputedValues().display() != Rml::Style::Display::None) {
			found.push_back(row);
		}
	}
	return(found);
}


std::vector<Rml::Element *> Keyboard_Rows(Rml::ElementDocument * document)
{
	std::vector<Rml::Element *> rows;
	Rml::ElementFormControlSelect * categories = document != nullptr ? rmlui_dynamic_cast<Rml::ElementFormControlSelect *>(document->GetElementById("categories")) : nullptr;
	if (categories != nullptr) {
		for (int index = 0; index < categories->GetNumOptions(); index++) {
			Rml::Element * option = categories->GetOption(index);
			if (!option->HasAttribute("data-for")) {
				rows.push_back(option);
			}
		}
	}

	std::vector<Rml::Element *> commands = Visible_Rows(document, "commands");
	rows.insert(rows.end(), commands.begin(), commands.end());
	return(rows);
}


void Pick_Category(Rml::ElementDocument * document, int index)
{
	Rml::ElementFormControlSelect * categories = document != nullptr ? rmlui_dynamic_cast<Rml::ElementFormControlSelect *>(document->GetElementById("categories")) : nullptr;
	if (categories != nullptr) {
		categories->SetSelection(index);
	}
}


void Test_Sound_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	{
		RecordingSoundServiceClass service;
		UISoundState state;
		state.Score = 7;
		state.Sound = 5;
		state.Voice = 10;
		state.Enabled = true;
		state.InGame = true;
		state.Tracks.push_back({ "01 - First [3:00]", 5 });
		state.Tracks.push_back({ "02 - Second [2:30]", 6 });
		state.Tracks.push_back({ "03 - Third [4:05]", 9 });
		state.Selected = 1;
		state.CustomMusics = { { "All tracks" }, { "Stock tracks" }, { "Custom tracks" } };
		state.LobbyAlertChoices = { { "On" }, { "Sound Only" }, { "Off" } };

		UISoundPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Sound_View(presenter);

		Check(Rml(*view).Prepare(context), "the sound view prepares against the test context");
		view->Show(true);
		context.Update();
		context.Render();
		Check(system.Problems == problems, "the sound screen raises no RmlUi warning or error");

		presenter.Drain();
		Check(presenter.State.Score == 7 && presenter.State.Sound == 5 && presenter.State.Voice == 10 && service.Calls.empty(), "opening the sound screen plays no feedback");

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::ElementList inputs;
		document->GetElementsByTagName(inputs, "input");
		int sliders = 0;
		for (Rml::Element * input : inputs) {
			if (input->GetAttribute<Rml::String>("type", "") == "range") {
				sliders++;
			}
		}
		Check(sliders == 6, "the sound screen has six sliders");

		Rml::ElementList selects;
		document->GetElementsByTagName(selects, "select");
		Check(selects.size() == 2 && selects[0]->GetId() == "custommusic" && selects[1]->GetId() == "lobbyalerts", "the sound screen has the custom music and lobby alerts choices");

		Rml::Element * score = document->GetElementById("score");
		Check(score != nullptr && score->GetAttribute<int>("value", -1) == 7, "the music slider starts at the music level");

		std::vector<Rml::Element *> rows = Visible_Of_Class(document, "track");
		Check(rows.size() == 3, "the track list shows one row per allowed track");
		Check(rows.size() == 3 && rows[1]->IsClassSet("selected") && !rows[0]->IsClassSet("selected"), "the playing track's row is marked selected");

		if (rows.size() == 3) {
			Click(context, rows[2]);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.Selected == 2 && rows[2]->IsClassSet("selected") && !rows[1]->IsClassSet("selected"), "a click on a row selects it");
		}

		Rml::Element * play = document->GetElementById("play");
		if (play != nullptr) {
			service.Calls.clear();
			Click(context, play);
			presenter.Drain();
			Check(service.Joined() == "play 9", "the Play button plays the selected track");
		}

		Rml::Element * shuffle = document->GetElementById("shuffle");
		if (shuffle != nullptr) {
			service.Calls.clear();
			Click(context, shuffle);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.Shuffle && service.Joined() == "shuffle on; repeat off" && shuffle->HasAttribute("checked"), "the shuffle switch turns shuffle on and shows it");
		}

		if (score != nullptr) {
			service.Calls.clear();
			Rml::Dictionary parameters;
			parameters["value"] = Rml::Variant(3.0f);
			score->DispatchEvent(Rml::EventId::Change, parameters);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.Score == 3 && service.Joined() == "score 0.3 feedback" && score->GetAttribute<int>("value", -1) == 3, "a slider change previews the level and the slider follows the model");
		}

		Rml::ElementFormControlSelect * custom = rmlui_dynamic_cast<Rml::ElementFormControlSelect *>(document->GetElementById("custommusic"));
		if (custom != nullptr) {
			service.Calls.clear();
			custom->SetSelection(2);
			context.Update();
			presenter.Drain();
			Check(!service.Calls.empty() && service.Calls.front() == "custom music 2", "a custom music pick from the drop-down reaches the game");
		}

		context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
		context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
		context.Update();
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED, "Escape closes the sound screen and puts back its levels");

		view->Release();
		context.Update();
	}

	{
		RecordingSoundServiceClass service;
		UISoundState state;
		state.Enabled = true;
		state.InGame = false;

		UISoundPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Sound_View(presenter);

		Check(Rml(*view).Prepare(context), "the frontend sound view prepares");
		view->Show(true);
		context.Update();

		Rml::Element * music = Rml(*view).Document()->GetElementById("music");
		Check(music != nullptr && !music->IsVisible(), "the frontend sound screen hides the music half");
		Check(Visible_Of_Class(Rml(*view).Document(), "track").empty(), "the frontend sound screen lists no tracks");

		view->Release();
		context.Update();
	}
}


int Visible_Sliders(Rml::ElementDocument * document)
{
	int sliders = 0;
	Rml::ElementList inputs;
	document->GetElementsByTagName(inputs, "input");
	for (Rml::Element * input : inputs) {
		if (input->GetAttribute<Rml::String>("type", "") == "range" && input->IsVisible(true)) {
			sliders++;
		}
	}
	return(sliders);
}


UIGameControlsState Game_Controls_Fixture(void)
{
	UIGameControlsState state;
	state.Speed = 4;
	state.Scroll = 2;
	state.Detail = 1;
	state.Difficulty = 2;
	state.ToolTips = true;
	state.SpeedNames = { "Slowest", "Slower", "Slow", "Medium", "Fast", "Faster", "Fastest" };
	state.ScrollNames = state.SpeedNames;
	state.DetailNames = { "Low", "Medium", "High" };
	state.DifficultyNames = { "Easy", "Normal", "Hard" };
	return(state);
}


void Test_Game_Controls_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state = Game_Controls_Fixture();
		state.InGame = true;
		state.HasSpeed = true;
		state.HasDifficulty = false;
		state.SoundEnabled = true;

		UIGameControlsPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Game_Controls_View(presenter);

		Check(Rml(*view).Prepare(context), "the game controls view prepares against the test context");
		view->Show(true);
		context.Update();
		context.Render();
		Check(system.Problems == problems, "the game controls screen raises no RmlUi warning or error");

		presenter.Drain();
		Check(presenter.State.Speed == 4 && presenter.State.Scroll == 2 && presenter.State.Detail == 1 && service.Calls.empty(), "opening the game controls holds the starting settings and applies nothing");

		Rml::ElementDocument * document = Rml(*view).Document();
		Check(Visible_Sliders(document) == 3, "the in-game screen has three sliders");

		Rml::Element * speed = document->GetElementById("speed");
		Check(speed != nullptr && speed->GetAttribute<int>("value", -1) == 2, "the speed slider runs from slowest to fastest, so it starts at six minus the speed");

		Rml::Element * speed_name = document->GetElementById("speed-name");
		Check(speed_name != nullptr && speed_name->GetInnerRML() == "Slow", "the speed's name shows beside its slider, read from the slider's end");

		Rml::Element * detail_name = document->GetElementById("detail-name");
		Check(detail_name != nullptr && detail_name->GetInnerRML() == "Medium", "the detail level's name shows beside its slider");

		Rml::Element * sound = document->GetElementById("sound");
		Rml::Element * keyboard = document->GetElementById("keyboard");
		Rml::Element * options = document->GetElementById("ok-options");
		Check(sound != nullptr && sound->IsVisible() && keyboard != nullptr && keyboard->IsVisible(), "the in-game screen has its Sound and Keyboard buttons");
		Check(options != nullptr && options->IsVisible(true), "the in-game accept button reads Options Menu");

		if (speed != nullptr && speed_name != nullptr) {
			Rml::Dictionary parameters;
			parameters["value"] = Rml::Variant(5.0f);
			speed->DispatchEvent(Rml::EventId::Change, parameters);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.Speed == 1 && speed_name->GetInnerRML() == "Faster" && service.Calls.empty(), "dragging the speed slider changes the held speed and its name and applies nothing");
		}

		Check(document->GetElementById("cameo") == nullptr && document->GetElementById("switch-cameo") == nullptr, "the game controls screen has no cameo names switch, which the settings file alone sets");

		if (sound != nullptr) {
			Click(context, sound);
			presenter.Drain();
			Check(presenter.Result.has_value() && presenter.Next == UIGameControlsPresenterClass::NEXT_SOUND, "the Sound button accepts the screen and names the sound options next");
			Check(service.Joined() == "speed 1; scroll 2; detail 1; lines off; tooltips on; coasting off; edge off; hidden off; save", "the Sound button applies the edited settings in order and saves");
		}

		view->Release();
		context.Update();
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state = Game_Controls_Fixture();
		state.InGame = false;
		state.HasSpeed = true;
		state.HasDifficulty = true;

		UIGameControlsPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Game_Controls_View(presenter);

		Check(Rml(*view).Prepare(context), "the frontend game controls view prepares");
		view->Show(true);
		context.Update();

		Rml::ElementDocument * document = Rml(*view).Document();
		Check(Visible_Sliders(document) == 4, "the frontend screen adds the difficulty slider");

		Rml::Element * difficulty_name = document->GetElementById("difficulty-name");
		Check(difficulty_name != nullptr && difficulty_name->GetInnerRML() == "Hard", "the difficulty's name shows beside its slider");

		Rml::Element * sound = document->GetElementById("sound");
		Rml::Element * keyboard = document->GetElementById("keyboard");
		Rml::Element * main = document->GetElementById("ok-main");
		Check(sound != nullptr && !sound->IsVisible() && keyboard != nullptr && !keyboard->IsVisible(), "the frontend screen has no Sound or Keyboard button");
		Check(main != nullptr && main->IsVisible(true), "the frontend accept button reads Main Menu");

		Rml::Element * edge = document->GetElementById("edge");
		if (edge != nullptr) {
			Click(context, edge);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.EdgeScroll && edge->HasAttribute("checked"), "a click on the edge scrolling switch turns it on and shows it");
		}

		context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
		context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
		context.Update();
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && service.Calls.empty(), "Escape leaves the game controls with nothing applied");

		view->Release();
		context.Update();
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state = Game_Controls_Fixture();
		state.InGame = false;
		state.LeaveLabel = "Back";

		UIGameControlsPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Game_Controls_View(presenter);

		Check(Rml(*view).Prepare(context), "the game controls view with a leave label prepares");
		view->Show(true);
		context.Update();

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * leave = document->GetElementById("ok-leave");
		Rml::Element * main = document->GetElementById("ok-main");
		Check(leave != nullptr && leave->IsVisible(true) && leave->GetInnerRML() == "Back", "a leave label replaces the accept button's text");
		Check(main != nullptr && !main->IsVisible(true), "the usual Main Menu text is hidden while a leave label is set");

		view->Release();
		context.Update();
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state = Game_Controls_Fixture();
		state.InGame = true;
		state.HasSpeed = false;
		state.HasDifficulty = false;
		state.SoundEnabled = false;

		UIGameControlsPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Game_Controls_View(presenter);

		Check(Rml(*view).Prepare(context), "the Internet game controls view prepares");
		view->Show(true);
		context.Update();

		Rml::ElementDocument * document = Rml(*view).Document();
		Check(Visible_Sliders(document) == 2, "the Internet screen has no game speed slider");

		Rml::Element * sound = document->GetElementById("sound");
		Check(sound != nullptr && sound->IsClassSet("disabled"), "the Sound button shows disabled without an audio device");

		if (sound != nullptr) {
			Click(context, sound);
			presenter.Drain();
			Check(!presenter.Result.has_value() && service.Calls.empty(), "a disabled Sound button does nothing");
		}

		context.ProcessKeyDown(Rml::Input::KI_RETURN, 0);
		context.ProcessKeyUp(Rml::Input::KI_RETURN, 0);
		context.Update();
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && service.Joined() == "scroll 2; detail 1; lines off; tooltips on; coasting off; edge off; hidden off; save", "Enter accepts the Internet screen without a game speed or a difficulty");

		view->Release();
		context.Update();
	}
}


// The frame the last stand-in mock was drawn on.
int Test_Sidebar_Rows_Frame_Width = 0;
int Test_Sidebar_Rows_Frame_Height = 0;


// A stand-in for the build panel's mock: one shape per row, and a box for the screen.
void Register_Test_Sidebar_Rows_Mock(void)
{
	UISettingPreview rows;
	rows.Screen = [](int value, int width, int height) {
		Test_Sidebar_Rows_Frame_Width = width;
		Test_Sidebar_Rows_Frame_Height = height;
		UISettingPreviewScreen screen;
		UISettingPreviewShape box;
		box.Classes = "setting-preview-shape mock-screen";
		box.Left = "0dp";
		box.Top = "0dp";
		box.Width = "136dp";
		box.Height = "100dp";
		screen.Shapes.push_back(box);
		for (int index = 0; index < value; index++) {
			UISettingPreviewShape shape;
			shape.Classes = "setting-preview-shape mock-cell";
			shape.Left = "0dp";
			shape.Top = "0dp";
			shape.Width = "1dp";
			shape.Height = "1dp";
			screen.Shapes.push_back(shape);
		}
		return(screen);
	};
	UI_Setting_Preview_Register("sidebar-rows", rows);
}


void Test_Sidebar_Rows_Presenter(void)
{
	Register_Test_Sidebar_Rows_Mock();
	std::vector<UIChoice> const few = { { 1, "1" }, { 2, "2" }, { 4, "4" } };

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.RowCounts = few;
		state.RowCount = 2;
		UIDisplayPresenterClass presenter(service, state);
		Check(presenter.State.Preview.Shapes.size() == 5 && Test_Sidebar_Rows_Frame_Width == 1280 && Test_Sidebar_Rows_Frame_Height == 800 && presenter.State.Preview.Caption == "1280 x 800, 4 rows", "the mock starts on the chosen resolution and the saved rows");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.RowCounts = few;
		state.RowCount = 2;
		UIDisplayPresenterClass presenter(service, state);
		Drive(presenter, "select", 2);
		Check(presenter.State.RowCounts.size() == 10 && presenter.State.RowCounts[presenter.State.RowCount].Value == 4, "a larger screen offers more rows and keeps the rows picked when they still fit");
		Check(Test_Sidebar_Rows_Frame_Width == 1920 && presenter.State.Preview.Caption == "1920 x 1080, 4 rows" && presenter.PreviewChanged, "a new resolution redraws the mock on the new screen");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.RowCounts.clear();
		for (int rows = 1; rows <= 10; rows++) {
			state.RowCounts.push_back({ rows, std::to_string(rows) });
		}
		state.RowCount = 9;
		UIDisplayPresenterClass presenter(service, state);
		Drive(presenter, "select", 0);
		Check(presenter.State.RowCounts.size() == 4 && presenter.State.RowCounts[presenter.State.RowCount].Value == 4, "a smaller screen offers fewer rows and holds the rows picked at the most it allows");
		Drive(presenter, "ok");
		Check(service.Calls == std::vector<std::string>{ "stretch off", "system cursor off", "classic menus off", "modern interface off" }, "a row count the screen could not show is not saved on its own");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.RowCounts = few;
		state.RowCount = 2;
		UIDisplayPresenterClass presenter(service, state);
		Drive(presenter, "select", 2);
		Drive(presenter, "scale", 3);
		Check(presenter.State.RowCounts.size() == 5 && presenter.State.RowCounts[presenter.State.RowCount].Value == 4 && Test_Sidebar_Rows_Frame_Width == 960, "an interface scale of two halves the frame, so the rows it fits halve too");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.RowCounts = few;
		state.RowCount = 2;
		UIDisplayPresenterClass presenter(service, state);
		Drive(presenter, "sidebarrows", 0);
		Check(presenter.State.RowCount == 0 && presenter.State.Preview.Caption == "1280 x 800, 1 row" && service.Calls.empty(), "picking rows redraws the mock and applies nothing until OK");
		Drive(presenter, "ok");
		Check(service.Calls == std::vector<std::string>{ "stretch off", "system cursor off", "classic menus off", "modern interface off", "sidebar rows 1" }, "OK saves the rows the player picked");
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.RowCounts = few;
		state.RowCount = 2;
		UIDisplayPresenterClass presenter(service, state);
		Drive(presenter, "sidebarrows", 0);
		Drive(presenter, "cancel");
		Check(service.Calls.empty() && presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED, "cancelling after picking rows saves nothing");
	}

	UI_Setting_Preview_Revert();
}


// Runs one intent on a presenter, as a control on its page would.
static void Send_Intent(UIPresenterClass & presenter, char const * name, int value = 0)
{
	UIIntent intent;
	intent.Name = name;
	intent.Value = value;
	presenter.Queue(intent);
	presenter.Drain();
}


// The graphics page: the sidebar rows in use, the HDR rows enabled and a colour-blind list for the preview.
// The declared rows with every switch off and every slider at its lowest value.
static std::vector<UISettingRow> Fixture_Setting_Rows(void)
{
	return(UI_Setting_Rows(Option_Settings(), "graphics", [](Setting<OptionsClass> const & setting) { return(setting.Min); }, Option_Setting_Presets()));
}


static UISettingRow * Fixture_Row(UIDisplayState & state, char const * key)
{
	for (UISettingRow & row : state.SettingRows) {
		if (row.Key == key) {
			return(&row);
		}
	}
	return(nullptr);
}


static UIDisplayState Graphics_Fixture(void)
{
	UIDisplayState state = Display_Fixture();
	state.SettingRows = Fixture_Setting_Rows();
	state.Page = UI_TAB_GRAPHICS;
	state.ModernInterface = true;
	state.ModernInterfaceRunning = true;
	state.HDRActive = true;
	state.RowCounts = { { 1, "1" }, { 2, "2" }, { 4, "4" } };
	state.RowCount = 2;
	state.ColorBlindModes = { { 0, "Off" }, { 1, "Protanopia" }, { 2, "Deuteranopia" }, { 3, "Tritanopia" } };
	return(state);
}


void Test_Display_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the display view prepares against the test context");
		view->Show(true);
		context.Update();
		context.Render();
		Check(system.Problems == problems, "the display screen raises no RmlUi warning or error");

		Rml::ElementDocument * document = Rml(*view).Document();
		std::vector<Rml::Element *> rows = Visible_Rows(document, "modes");
		Check(rows.size() == 3, "the display screen lists one row per mode");
		Check(rows.size() == 3 && rows[1]->IsClassSet("selected") && rows[1]->GetInnerRML() == "1280 x 800", "the row of the stored mode starts selected");

		if (rows.size() == 3) {
			Click(context, rows[2]);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.Selected == 2 && rows[2]->IsClassSet("selected") && !rows[1]->IsClassSet("selected"), "a click on a row selects it");
		}

		Rml::ElementFormControlSelect * scale = rmlui_dynamic_cast<Rml::ElementFormControlSelect *>(document->GetElementById("scale"));
		std::vector<Rml::Element *> choices;
		for (int index = 0; scale != nullptr && index < scale->GetNumOptions(); index++) {
			if (!scale->GetOption(index)->HasAttribute("data-for")) {
				choices.push_back(scale->GetOption(index));
			}
		}
		Check(choices.size() == 6, "the display screen has an interface scale drop-down with six choices");
		if (choices.size() == 6) {
			Check(scale->GetSelection() == 0 && choices[0]->GetInnerRML() == "Auto" && choices[2]->GetInnerRML() == "1.5", "the scale starts on Auto");
			scale->SetSelection(3);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.Scale == 3 && service.Calls.empty(), "choosing a scale does not apply it");
		}

		Rml::Element * cursor = document->GetElementById("system-cursor");
		Check(cursor != nullptr, "the display screen has the system pointer switch");
		if (cursor != nullptr) {
			Click(context, cursor);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.SystemCursor && cursor->HasAttribute("checked") && service.Calls.empty(), "the pointer switch turns on and shows it without applying");
		}

		Rml::Element * ok = document->GetElementById("footer-ok");
		Rml::Element * cancel = document->GetElementById("footer-cancel");
		Rml::Element * reset = document->GetElementById("footer-reset");
		Check(reset != nullptr && cancel != nullptr && ok != nullptr && reset->GetAbsoluteOffset(Rml::BoxArea::Border).x < cancel->GetAbsoluteOffset(Rml::BoxArea::Border).x && cancel->GetAbsoluteOffset(Rml::BoxArea::Border).x < ok->GetAbsoluteOffset(Rml::BoxArea::Border).x, "the footer holds Reset to defaults, then Cancel, then OK");

		Rml::Element * reveal = document->GetElementById("reveal");
		if (ok != nullptr && reveal != nullptr) {
			float bottom = ok->GetAbsoluteOffset(Rml::BoxArea::Border).y + ok->GetBox().GetSize(Rml::BoxArea::Border).y;
			float frame = reveal->GetAbsoluteOffset(Rml::BoxArea::Border).y + reveal->GetBox().GetSize(Rml::BoxArea::Border).y;
			Check(bottom <= frame, "the footer stays inside the window");
		}

		if (ok != nullptr) {
			Click(context, ok);
			presenter.Drain();
			Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && service.Calls == std::vector<std::string>{ "stretch off", "system cursor on", "classic menus off", "modern interface off", "scale 20" }, "OK applies the switches and the chosen scale");
			Check(presenter.Picked.has_value() && presenter.Picked->Width == 1920 && presenter.Picked->Height == 1080, "OK hands the caller the picked mode");
		}

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "a second display view prepares");
		view->Show(true);
		context.Update();

		std::vector<Rml::Element *> rows = Visible_Rows(Rml(*view).Document(), "modes");
		if (rows.size() == 3) {
			Click(context, rows[0]);
			presenter.Drain();
		}

		context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
		context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
		context.Update();
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && service.Calls.empty() && !presenter.Picked.has_value(), "Escape leaves the display options with nothing applied");

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Graphics_Fixture();
		UIDisplayPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the display view prepares for a picked row");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::ElementFormControlSelect * rows_select = rmlui_dynamic_cast<Rml::ElementFormControlSelect *>(document->GetElementById("sidebar-rows"));
		Rml::Element * caption = document->QuerySelector(".setting-preview-caption");
		if (rows_select != nullptr) {
			rows_select->SetSelection(0);
		}
		presenter.Drain();
		view->Sync();
		context.Update();
		Check(presenter.State.RowCount == 0 && presenter.State.Preview.Caption == "1280 x 800, 1 row", "a picked row redraws the mock caption");
		Check(caption != nullptr && caption->GetInnerRML() == "1280 x 800, 1 row", "the caption in the document shows the picked row");

		int const grown = system.Problems;
		if (rows_select != nullptr) {
			rows_select->SetSelection(2);
		}
		presenter.Drain();
		view->Sync();
		context.Update();
		Check(presenter.State.RowCount == 2 && presenter.State.Preview.Shapes.size() == 5 && system.Problems == grown, "a larger row count grows the mock without an RmlUi warning");

		view->Release();
		context.Update();
	}

	{
		// Picking a graphics quality in the drop-down sets its switches, and a hand change reads as Custom.
		RecordingDisplayServiceClass service;
		UIDisplayState state = Graphics_Fixture();
		UIDisplayPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the graphics view prepares for the quality choice");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::ElementFormControlSelect * quality = rmlui_dynamic_cast<Rml::ElementFormControlSelect *>(document->GetElementById("graphics-quality"));
		auto pick = [&](int index) {
			if (quality != nullptr) {
				quality->SetSelection(index);
			}
			presenter.Drain();
			view->Sync();
			context.Update();
		};
		Check(quality != nullptr && quality->GetSelection() == 3, "the choice reads Custom when the page opens on every switch off in the modern interface");
		pick(2);
		Check(Fixture_Row(presenter.State, "GpuVoxels")->Value == 1 && Fixture_Row(presenter.State, "GpuVoxelScale")->Value == 4 && quality->GetSelection() == 2, "picking the third preset in the drop-down sets its rows and the choice keeps showing it");
		pick(0);
		Check(Fixture_Row(presenter.State, "GpuRender")->Value == 0 && !presenter.State.ModernInterface && quality->GetSelection() == 0, "picking Classic turns GPU drawing and the modern interface off");
		pick(1);
		Check(Fixture_Row(presenter.State, "GpuRender")->Value == 1 && Fixture_Row(presenter.State, "GpuVoxels")->Value == 0 && presenter.State.ModernInterface && quality->GetSelection() == 1, "picking Enhanced turns them on again with the vehicle switches off");
		Rml::Element * advanced = document->GetElementById("advanced");
		Click(context, advanced);
		presenter.Drain();
		view->Sync();
		context.Update();
		Click(context, document->GetElementById("gpu-voxels"));
		presenter.Drain();
		view->Sync();
		context.Update();
		Check(quality->GetSelection() == 3, "ticking one switch by hand makes the drop-down read Custom");

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.Selected = 2;
		state.RowCounts.clear();
		for (int rows = 1; rows <= 10; rows++) {
			state.RowCounts.push_back({ rows, std::to_string(rows) });
		}
		state.RowCount = 9;
		UIDisplayPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the display view prepares for a change of resolution");
		view->Show(true);
		view->Sync();
		context.Update();

		int const before = system.Problems;
		std::vector<Rml::Element *> modes = Visible_Rows(Rml(*view).Document(), "modes");
		if (modes.size() == 3) {
			Click(context, modes[0]);
			presenter.Drain();
			view->Sync();
			context.Update();
		}
		Check(presenter.State.RowCounts.size() == 4 && presenter.State.RowCounts[presenter.State.RowCount].Value == 4, "a smaller resolution shows the rows it fits");
		Check(system.Problems == before, "a smaller resolution redraws the mock with fewer shapes and no RmlUi warning");

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.Page = UI_TAB_GRAPHICS;
		state.InGame = true;
		UIDisplayPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the display view prepares for the sidebar rows drop-down");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * modern = document->GetElementById("modern-interface");
		Rml::Element * rows = document->GetElementById("sidebar-rows");
		Rml::Element * row = document->GetElementById("rows-row");
		Rml::Element * preview = document->GetElementById("panel-preview");
		Check(rows != nullptr && row != nullptr && preview != nullptr && rows->HasAttribute("disabled") && row->IsClassSet("disabled") && preview->IsClassSet("disabled"), "the sidebar rows drop-down and its mock are greyed while the modern interface is off");

		if (modern != nullptr) {
			Click(context, modern);
			presenter.Drain();
			view->Sync();
			context.Update();
		}
		Check(presenter.State.ModernInterface && rows != nullptr && !rows->HasAttribute("disabled") && row != nullptr && !row->IsClassSet("disabled") && preview != nullptr && !preview->IsClassSet("disabled"), "ticking the modern interface enables the drop-down and its mock live");
		Rml::Element * notice = document->GetElementById("restart-notice");
		Check(notice != nullptr && notice->IsVisible(), "a restart notice shows while the chosen interface differs from the running one");

		if (modern != nullptr) {
			Click(context, modern);
			presenter.Drain();
			view->Sync();
			context.Update();
		}
		Check(!presenter.State.ModernInterface && rows != nullptr && rows->HasAttribute("disabled") && preview != nullptr && preview->IsClassSet("disabled"), "unticking the modern interface greys them again");
		Check(notice != nullptr && !notice->IsVisible(), "the restart notice goes once the choice matches the running interface");

		presenter.State.InGame = false;
		if (modern != nullptr) {
			Click(context, modern);
			presenter.Drain();
			view->Sync();
			context.Update();
		}
		Check(presenter.State.ModernInterface && notice != nullptr && !notice->IsVisible(), "the main menu switches the interface at once, so it shows no notice");

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Graphics_Fixture();
		UIDisplayPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the graphics view prepares for the GPU drawing switches");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * gpu = document->GetElementById("gpu-render");
		Rml::Element * voxels = document->GetElementById("gpu-voxels");
		auto sync = [&](Rml::Element * element) {
			if (element != nullptr) {
				Click(context, element);
				presenter.Drain();
				view->Sync();
				context.Update();
			}
		};
		Rml::Element * advanced = document->GetElementById("advanced");
		Check(advanced != nullptr && gpu != nullptr && gpu->GetClientHeight() == 0.0f, "the graphics page opens with the Advanced rows hidden");
		Check(advanced != nullptr && advanced->GetInnerRML().find("Advanced") != Rml::String::npos && advanced->GetInnerRML().find("[+]") == Rml::String::npos
			&& !advanced->IsClassSet("open"), "the Advanced button names the fold and has its closed mark, a triangle pointing right");
		sync(advanced);
		Check(Fixture_Row(presenter.State, "Advanced")->Value == 1 && advanced != nullptr && advanced->IsClassSet("open") && gpu != nullptr && gpu->GetClientHeight() > 0.0f, "pressing Advanced shows its rows, and the button takes its open mark, a triangle pointing down");
		Check(gpu != nullptr && voxels != nullptr && !gpu->HasAttribute("disabled") && voxels->HasAttribute("disabled"), "the vehicle switches are greyed while GPU drawing is off");

		sync(voxels);
		Check(Fixture_Row(presenter.State, "GpuVoxels")->Value == 0, "a greyed vehicle switch does not turn on");

		sync(gpu);
		Check(Fixture_Row(presenter.State, "GpuRender")->Value == 1 && voxels != nullptr && !voxels->HasAttribute("disabled"), "ticking GPU drawing enables the vehicle switches live");
		Rml::Element * smooth = document->GetElementById("gpu-voxel-smooth");
		Rml::Element * scale = document->GetElementById("gpu-voxel-scale");
		Rml::ElementFormControlInput * scale_slider = rmlui_dynamic_cast<Rml::ElementFormControlInput *>(scale);
		Check(voxels != nullptr && smooth != nullptr && scale != nullptr && !voxels->HasAttribute("disabled") && !smooth->HasAttribute("disabled") && !scale->HasAttribute("disabled"), "the GPU voxel rows are built from their declarations and follow GPU drawing");
		Check(scale_slider != nullptr && Rml::FromString<float>(scale_slider->GetValue()) == 0.0f && Fixture_Row(presenter.State, "GpuVoxelScale")->ValueText == "Auto", "the voxel scale slider starts at 0, which its row shows as Auto");

		sync(voxels);
		Check(Fixture_Row(presenter.State, "GraphicsQuality")->Value == 3, "ticking the vehicle switch by hand makes the graphics quality read Custom");
		Drive(presenter, "ok");
		long const applied = std::count_if(service.Calls.begin(), service.Calls.end(), [](std::string const & call) { return(call.rfind("declared settings", 0) == 0); });
		Check(applied == 1 && std::find(service.Calls.begin(), service.Calls.end(), "declared settings 1100000000000") != service.Calls.end(), "accepting applies the declared switches together");

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.ShowFPS = true;
		state.Fullscreen = false;
		state.VSync = false;
		state.SystemCursor = false;
		UIDisplayPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the display view prepares for a reset");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::Element * reset = Rml(*view).Document()->GetElementById("footer-reset");
		if (reset != nullptr) {
			Click(context, reset);
			presenter.Drain();
		}
		Check(!presenter.State.ShowFPS && presenter.State.Fullscreen && presenter.State.VSync && presenter.State.SystemCursor && service.Calls.empty(), "Reset to defaults puts the display settings back, full screen and vertical sync on, and applies nothing");
		Check(!presenter.Result.has_value(), "Reset to defaults keeps the page open");

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Graphics_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);
		int const graphics_problems = system.Problems;

		Check(Rml(*view).Prepare(context), "the graphics view prepares against the test context");
		view->Show(true);
		view->Sync();
		context.Update();
		context.Render();
		Check(system.Problems == graphics_problems, "the graphics screen raises no RmlUi warning or error");

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * stretch = document->GetElementById("stretch");
		Check(stretch != nullptr, "the graphics screen has the movie switch");
		if (stretch != nullptr) {
			// The page holds more rows than the test window shows, so the switch is brought into view first.
			stretch->ScrollIntoView(false);
			context.Update();
			Click(context, stretch);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.StretchMovies && stretch->HasAttribute("checked") && service.Calls.empty(), "the movie switch turns on and shows it without applying");
		}

		Send_Intent(presenter, "brightness", 150);
		Check(presenter.State.Brightness == 150 && service.Calls.back() == "preview 0 100 150 100", "a brightness change shows on the whole frame before OK");
		Send_Intent(presenter, "gamma", 120);
		Check(service.Calls.back() == "preview 0 100 150 120", "a gamma change shows on the whole frame before OK");

		Send_Intent(presenter, "cancel");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && service.Calls.back() == "preview 0 100 100 100", "Cancel puts the colour back and applies nothing");
		Check(std::find(service.Calls.begin(), service.Calls.end(), std::string("brightness gamma 150 120")) == service.Calls.end(), "Cancel does not save the brightness or gamma");

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.Page = UI_TAB_ACCESSIBILITY;
		state.ColorBlindModes = { { 0, "Off" }, { 1, "Protanopia" }, { 2, "Deuteranopia" } };
		state.PlayerColorChoices = { { 0, "Default" }, { 1, "Colour-blind safe" } };
		state.ScreenShake = true;
		UIDisplayPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the accessibility view prepares against the test context");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::Element * shake = Rml(*view).Document()->GetElementById("shake");
		Check(shake != nullptr && shake->HasAttribute("checked"), "the accessibility screen has the screen shake switch, on");
		if (shake != nullptr) {
			Click(context, shake);
			presenter.Drain();
			view->Sync();
			context.Update();
		}
		Check(!presenter.State.ScreenShake && service.Calls.empty(), "the screen shake switch turns off without applying");

		Send_Intent(presenter, "colorblindmode", 2);
		Check(service.Calls.back() == "preview 2 100 100 100", "the colour-blind mode shows on the whole frame before OK");
		Send_Intent(presenter, "colorblindstrength", 50);
		Check(service.Calls.back() == "preview 2 50 100 100", "the colour-blind strength shows on the whole frame before OK");

		Send_Intent(presenter, "reset");
		Check(presenter.State.ColorBlindMode == 0 && presenter.State.ColorBlindStrength == 100 && presenter.State.ScreenShake && service.Calls.back() == "preview 0 100 100 100", "Reset to defaults puts the accessibility settings back and shows them");

		Send_Intent(presenter, "screenshake", 0);
		Send_Intent(presenter, "ok");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && std::find(service.Calls.begin(), service.Calls.end(), std::string("shake off")) != service.Calls.end(), "OK saves the screen shake switch");

		view->Release();
		context.Update();
	}

	{
		FakeClockClass clock;
		UIConfirmModePresenterClass presenter(clock);
		std::unique_ptr<UIViewClass> view = UI_Confirm_Mode_View(presenter);

		Check(Rml(*view).Prepare(context), "the confirmation view prepares against the test context");
		presenter.Refresh();
		view->Show(true);
		view->Sync();
		context.Update();
		context.Render();
		Check(system.Problems == problems, "the confirmation screen raises no RmlUi warning or error");

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * seconds = document->GetElementById("seconds");
		Check(seconds != nullptr && seconds->GetInnerRML() == "10", "the confirmation shows the ten seconds left");

		clock.Now = 7500;
		presenter.Refresh();
		view->Sync();
		context.Update();
		Check(seconds != nullptr && seconds->GetInnerRML() == "3", "the seconds shown follow the clock");

		Check(Visible_Buttons(document).size() == 2, "the confirmation has OK and Cancel");

		Rml::Element * ok = document->GetElementById("ok");
		if (ok != nullptr) {
			Click(context, ok);
			presenter.Drain();
			Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && !presenter.TimedOut, "OK keeps the mode");
		}

		view->Release();
		context.Update();
	}

	{
		FakeClockClass clock;
		UIConfirmModePresenterClass presenter(clock);
		std::unique_ptr<UIViewClass> view = UI_Confirm_Mode_View(presenter);

		Check(Rml(*view).Prepare(context), "a second confirmation view prepares");
		presenter.Refresh();
		view->Show(true);
		view->Sync();
		context.Update();

		clock.Now = 10000;
		presenter.Refresh();
		presenter.Drain();
		view->Sync();
		context.Update();

		Rml::Element * seconds = Rml(*view).Document()->GetElementById("seconds");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && presenter.TimedOut, "the confirmation cancels itself when the clock runs out");
		Check(seconds != nullptr && seconds->GetInnerRML() == "0", "the countdown ends at zero");

		view->Release();
		context.Update();
	}
}


void Test_Keyboard_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	{
		RecordingKeyboardServiceClass service;
		UIKeyboardPresenterClass presenter(service, Keyboard_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Keyboard_View(presenter);

		Check(Rml(*view).Prepare(context), "the keyboard view prepares against the test context");
		view->Show(true);
		view->Sync();
		context.Update();
		context.Render();
		Check(system.Problems == problems, "the keyboard screen raises no RmlUi warning or error");

		Rml::ElementDocument * document = Rml(*view).Document();
		std::vector<Rml::Element *> rows = Visible_Rows(document, "commands");
		Check(rows.size() == 4, "the keyboard screen lists every command under All");
		Check(document->GetElementById("categories") != nullptr && document->GetElementById("search") != nullptr && document->GetElementById("scheme") != nullptr, "the keyboard screen has its scheme, search and category controls");

		Rml::ElementFormControlSelect * scheme = rmlui_dynamic_cast<Rml::ElementFormControlSelect *>(document->GetElementById("scheme"));
		if (scheme != nullptr) {
			service.ConfirmAnswer = false;
			service.Calls.clear();
			scheme->SetSelection(1);
			context.Update();
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(service.Calls == std::vector<std::string>({"confirm"}) && presenter.State.Scheme == 0 && scheme->GetSelection() == 0,
				"a scheme pick from the drop-down asks first, and a refusal puts the drop-down back");

			service.ConfirmAnswer = true;
			service.DefaultTable = presenter.State.Bindings;
			service.Calls.clear();
			scheme->SetSelection(1);
			context.Update();
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(service.Calls == std::vector<std::string>({"confirm", "defaults 1"}) && presenter.State.Scheme == 1, "a confirmed pick loads the scheme's keys");

			// The checks below expect the Classic scheme and only their own calls.
			scheme->SetSelection(0);
			context.Update();
			presenter.Drain();
			view->Sync();
			context.Update();
			service.Calls.clear();
		}

		Rml::Element * capture = document->GetElementById("capture");
		Rml::Element * description = document->GetElementById("description");
		Check(description != nullptr, "the description is present before a slot is picked");

		if (rows.size() == 4) {
			// Each row's second child is the primary slot; the first is the command's name.
			Click(context, rows[1]->GetChild(0)->GetChild(1));
			presenter.Drain();
			view->Sync();
			context.Update();
			capture = document->GetElementById("capture");
			description = document->GetElementById("description");
			Check(presenter.State.Selected == 1 && presenter.State.SelectedSlot == 0 && description->GetInnerRML() == "Toggles repair mode", "a click on a command's primary slot selects it and shows its description");
			Check(capture != nullptr && context.GetFocusElement() == capture, "picking a slot focuses the capture element");
		}

		if (capture != nullptr) {
			capture->Focus();
			context.ProcessKeyDown(Rml::Input::KI_R, Rml::Input::KM_SHIFT);
			context.ProcessKeyUp(Rml::Input::KI_R, Rml::Input::KM_SHIFT);
			context.Update();
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.Captured == 338 && presenter.State.CapturedName == "K338" && presenter.State.Conflict.empty(), "Shift and R in the capture element capture the number 338");
			Check(capture->GetInnerRML().find("K338") != std::string::npos, "the capture element shows the captured key");

			context.ProcessKeyDown(Rml::Input::KI_X, 0);
			context.ProcessKeyUp(Rml::Input::KI_X, 0);
			context.Update();
			presenter.Drain();
			view->Sync();
			context.Update();
			Rml::Element * conflict_text = document->GetElementById("conflict-text");
			Check(presenter.State.Captured == 88 && presenter.State.ConflictCommand == 2 && conflict_text != nullptr && conflict_text->GetInnerRML().find("already used") != std::string::npos, "a key another command uses shows the conflict and names its holder");

			context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
			context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
			context.Update();
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.Captured == 0 && presenter.State.Conflict.empty() && !presenter.Result.has_value(), "Escape ends the capture and leaves the screen open");

			capture->Focus();
			context.ProcessKeyDown(Rml::Input::KI_R, Rml::Input::KM_SHIFT);
			context.ProcessKeyUp(Rml::Input::KI_R, Rml::Input::KM_SHIFT);
			context.Update();
			presenter.Drain();
			Rml::Element * assign = document->GetElementById("assign");
			if (assign != nullptr) {
				Click(context, assign);
				presenter.Drain();
				view->Sync();
				context.Update();
				Check(Key_Of_Name(presenter.State.Bindings, "ToggleRepair") == 338 && presenter.State.Captured == 0, "Assign binds the captured key to the selected slot");
				Check(Slot_Text_Of(presenter.State, 1, 0) == "K338", "the row shows the key the slot now holds");
			}

			capture->Focus();
			context.ProcessKeyDown(Rml::Input::KI_BACK, 0);
			context.ProcessKeyUp(Rml::Input::KI_BACK, 0);
			context.Update();
			presenter.Drain();
			Check(Hotkey_Find(presenter.State.Bindings, "ToggleRepair", 0) < 0, "Backspace in the capture element clears the slot");
		}

		// A side button and the wheel on the capture box capture themselves, as keys do.
		if (capture != nullptr) {
			capture->Focus();
			Rml::Vector2f const at = Center_Of(capture);
			context.ProcessMouseMove((int)at.x, (int)at.y, 0);
			context.Update();
			context.ProcessMouseButtonDown(3, 0);
			context.ProcessMouseButtonUp(3, 0);
			context.Update();
			presenter.Drain();
			Check(presenter.State.Captured == 5, "the first side button on the capture box captures it as its own key");

			context.ProcessMouseWheel(Rml::Vector2f(0.0f, -1.0f), 0);
			context.Update();
			presenter.Drain();
			Check(presenter.State.Captured == 7, "a wheel step up on the capture box captures the wheel step");
		}

		service.ConfirmAnswer = false;
		Rml::Element * reset_all = document->GetElementById("footer-reset");
		if (reset_all != nullptr) {
			Click(context, reset_all);
			presenter.Drain();
			Check(service.Calls == std::vector<std::string>{ "confirm" } && presenter.State.Bindings.size() == 3, "Reset all asks first and a refusal changes nothing");
		}

		Rml::Element * ok = document->GetElementById("footer-ok");
		if (ok != nullptr) {
			Click(context, ok);
			presenter.Drain();
			Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && !service.Calls.empty() && service.Calls.back().rfind("save 0 ", 0) == 0, "OK saves the bindings with the Classic scheme");
		}

		view->Release();
		context.Update();
	}

	{
		RecordingKeyboardServiceClass service;
		UIKeyboardPresenterClass presenter(service, Keyboard_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Keyboard_View(presenter);

		Check(Rml(*view).Prepare(context), "a second keyboard view prepares");
		view->Show(true);
		view->Sync();
		context.Update();

		Drive(presenter, "pick", 0);
		view->Sync();
		context.Update();
		Rml::Element * capture = Rml(*view).Document()->GetElementById("capture");
		if (capture != nullptr) {
			capture->Focus();
		}
		context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
		context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
		context.Update();
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && service.Calls.empty(), "Escape with no key being captured cancels the screen without saving");

		view->Release();
		context.Update();
	}

	{
		RecordingKeyboardServiceClass service;
		UIKeyboardPresenterClass presenter(service, Keyboard_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Keyboard_View(presenter);

		Check(Rml(*view).Prepare(context), "a third keyboard view prepares");
		view->Show(true);
		context.Update();
		Rml::Element * capture = Rml(*view).Document()->GetElementById("capture");
		presenter.Drain();
		view->Release();

		// The document is destroyed at the next update, after the view may be gone.
		if (capture != nullptr) {
			Rml::Dictionary key;
			key["key_identifier"] = (int)Rml::Input::KI_ESCAPE;
			capture->DispatchEvent(Rml::EventId::Keydown, key);
		}
		Check(capture != nullptr && !presenter.Has_Pending(), "a released keyboard view hears no more keys from its capture box");
		view.reset();
		context.Update();
	}
}


std::vector<Rml::Element *> Buttons_Top_Down(Rml::ElementDocument * document)
{
	std::vector<Rml::Element *> buttons = Visible_Buttons(document);
	std::sort(buttons.begin(), buttons.end(), [](Rml::Element * a, Rml::Element * b) {
		return(a->GetAbsoluteOffset(Rml::BoxArea::Border).y < b->GetAbsoluteOffset(Rml::BoxArea::Border).y);
	});
	return(buttons);
}


void Press(Rml::Context & context, Rml::Input::KeyIdentifier key, int modifiers = 0)
{
	context.ProcessKeyDown(key, modifiers);
	context.ProcessKeyUp(key, modifiers);
	context.Update();
}


UIDisplayState Paged_Display_Fixture(void)
{
	UIDisplayState state;
	state.Modes = {
		{ 640, 400, "640 x 400" }, { 800, 600, "800 x 600" }, { 1024, 768, "1024 x 768" },
		{ 1280, 800, "1280 x 800" }, { 1400, 1050, "1400 x 1050" }, { 1600, 900, "1600 x 900" },
		{ 1680, 1050, "1680 x 1050" }, { 1920, 1080, "1920 x 1080" },
	};
	state.Selected = 0;
	return(state);
}


void Test_Keyboard_Navigation(Rml::Context & context, CountingSystemInterfaceClass & system, RecordingRenderInterfaceClass & render)
{
	int problems = system.Problems;

	{
		// The Display page: the list, then the drop-downs and switches in reading order, then the footer.
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the display view prepares for the tab order");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * modes = document->GetElementById("modes");
		auto focused = [&](char const * id) {
			Rml::Element * element = document->GetElementById(id);
			Rml::Element * focus = context.GetFocusElement();
			return(focus != nullptr && (focus == element || focus->GetParentNode() == element));
		};

		Press(context, Rml::Input::KI_TAB);
		Check(context.GetFocusElement() == modes && modes->IsPseudoClassSet("focus-visible"), "the first tab stop is the list, and it shows the focus");
		Check(document->IsClassSet("keys"), "driving by keyboard marks the document");

		context.Render();
		Press(context, Rml::Input::KI_TAB);
		Check(focused("scale"), "the next tab stop is the interface scale");
		Press(context, Rml::Input::KI_TAB);
		Check(focused("windowsize"), "the window size list follows the interface scale");
		Press(context, Rml::Input::KI_TAB);
		Check(focused("fullscreen"), "the full screen switch follows the window size list");
		Press(context, Rml::Input::KI_TAB);
		Check(focused("vsync"), "the vertical sync switch follows full screen");
		Press(context, Rml::Input::KI_TAB);
		Check(focused("framelimit"), "the frame rate limit follows vertical sync");
		Press(context, Rml::Input::KI_TAB);
		Check(focused("show-fps"), "the show FPS switch follows the frame rate limit");
		Press(context, Rml::Input::KI_TAB);
		Check(focused("system-cursor"), "the pointer switch follows the show FPS switch");
		Press(context, Rml::Input::KI_TAB);
		Check(focused("cursorscale"), "the pointer size follows the pointer switch");
		Press(context, Rml::Input::KI_TAB);
		Check(focused("menutheme"), "the menu colour follows the pointer size");
		Press(context, Rml::Input::KI_TAB);
		Check(focused("footer-reset"), "the footer's first stop is Reset to defaults");
		Press(context, Rml::Input::KI_TAB);
		Check(focused("footer-cancel"), "Cancel follows Reset to defaults");
		Press(context, Rml::Input::KI_TAB);
		Check(focused("footer-ok"), "OK is the last stop");

		Press(context, Rml::Input::KI_RETURN);
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED, "Enter presses the button that holds the focus");

		view->Release();
		context.Update();
	}

	{
		// The Graphics page: GPU drawing, interface, picture, HDR, picture level and renderer, then the footer.
		RecordingDisplayServiceClass service;
		UIDisplayState state = Graphics_Fixture();
		Fixture_Row(state, "GpuRender")->Value = 1;
		Fixture_Row(state, "GpuRender")->Start = 1;
		UIDisplayPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the graphics view prepares for the tab order");
		view->Show(true);
		view->Sync();
		context.Update();

		auto focused = [&](char const * id) {
			Rml::Element * element = Rml(*view).Document()->GetElementById(id);
			Rml::Element * focus = context.GetFocusElement();
			return(focus != nullptr && (focus == element || focus->GetParentNode() == element));
		};

		// The Advanced rows are skipped while the fold is closed.
		char const * const order[] = {
			"graphics-quality", "advanced", "perf-overlay", "zoom-out-view", "airstrike-recharge-cue", "live-menu-background", "original-game-font", "glyph-fallback", "modern-interface", "sidebar-rows", "sidebar-opacity",
			"bitmap-font", "detail-level", "filter", "integer-scaling", "framerate", "stretch", "hdr", "highlights", "paper-white", "peak-brightness", "brightness", "gamma", "renderer",
			"footer-reset", "footer-cancel", "footer-ok"
		};
		bool in_order = true;
		for (char const * id : order) {
			Press(context, Rml::Input::KI_TAB);
			in_order = in_order && focused(id);
		}
		Check(in_order, "the graphics page is tabbed through in reading order with Advanced closed, ending on the footer");

		// Enter on the focused Advanced button opens it, and the tab order then reaches every row.
		Rml::Element * advanced = Rml(*view).Document()->GetElementById("advanced");
		if (advanced != nullptr) {
			advanced->Focus();
		}
		Press(context, Rml::Input::KI_RETURN);
		presenter.Drain();
		view->Sync();
		context.Update();
		Check(Fixture_Row(presenter.State, "Advanced")->Value == 1, "Enter on the Advanced button opens it");
		char const * const open_order[] = {
			"gpu-render", "gpu-voxels", "gpu-voxel-smooth", "gpu-voxel-subpixel", "gpu-voxel-scale", "steady-voxel-placement", "shadow-stacking", "effects-over-buildings",
			"perf-overlay", "zoom-out-view", "airstrike-recharge-cue", "live-menu-background", "original-game-font", "glyph-fallback", "modern-interface", "sidebar-rows", "sidebar-opacity", "bitmap-font", "detail-level", "filter"
		};
		in_order = true;
		for (char const * id : open_order) {
			Press(context, Rml::Input::KI_TAB);
			in_order = in_order && focused(id);
		}
		Check(in_order, "with Advanced open the tab order reaches every GPU row");

		view->Release();
		context.Update();
	}

	{
		// The Accessibility page: colour, then effects, then the footer.
		RecordingDisplayServiceClass service;
		UIDisplayState state = Display_Fixture();
		state.Page = UI_TAB_ACCESSIBILITY;
		state.ColorBlindModes = { { 0, "Off" }, { 1, "Protanopia" }, { 2, "Deuteranopia" } };
		state.PlayerColorChoices = { { 0, "Default" }, { 1, "Colour-blind safe" } };
		UIDisplayPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the accessibility view prepares for the tab order");
		view->Show(true);
		view->Sync();
		context.Update();

		auto focused = [&](char const * id) {
			Rml::Element * element = Rml(*view).Document()->GetElementById(id);
			Rml::Element * focus = context.GetFocusElement();
			return(focus != nullptr && (focus == element || focus->GetParentNode() == element));
		};

		char const * const order[] = {
			"colorblind", "colorblind-strength", "player-colors", "shake", "reduce-motion", "footer-reset", "footer-cancel", "footer-ok"
		};
		bool in_order = true;
		for (char const * id : order) {
			Press(context, Rml::Input::KI_TAB);
			in_order = in_order && focused(id);
		}
		Check(in_order, "the accessibility page is tabbed through in reading order, ending on the footer");

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the display view prepares for a space on a button");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::Element * ok = Rml(*view).Document()->GetElementById("footer-ok");
		if (ok != nullptr) {
			ok->Focus();
			Press(context, Rml::Input::KI_SPACE);
			presenter.Drain();
			Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED, "a space presses the focused button");
		}

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the display view prepares for a disabled button");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::Element * ok = Rml(*view).Document()->GetElementById("footer-ok");
		if (ok != nullptr) {
			ok->SetClass("disabled", true);
			context.Update();
			ok->Focus();

			Press(context, Rml::Input::KI_SPACE);
			presenter.Drain();
			Check(!presenter.Result.has_value(), "a space on a disabled button presses nothing");

			Press(context, Rml::Input::KI_RETURN);
			presenter.Drain();
			Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED, "and Enter falls back to accepting the screen");
		}

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Paged_Display_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the display view prepares for list navigation");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * modes = document->GetElementById("modes");
		modes->SetProperty("height", "60dp");
		context.Update();

		auto step = [&](Rml::Input::KeyIdentifier key) {
			Press(context, key);
			presenter.Drain();
			view->Sync();
			context.Update();
		};

		std::vector<Rml::Element *> rows = Visible_Rows(document, "modes");
		Check(rows.size() == 8, "the list holds every mode of the fixture");

		float height = rows.empty() ? 0.0f : rows[0]->GetBox().GetSize(Rml::BoxArea::Border).y;
		int page = (height > 0.0f) ? (int)(modes->GetClientHeight() / height) : 0;
		Check(page > 1 && page < 8, "the shrunk list shows a page of more than one row and fewer than all");

		modes->Focus();
		step(Rml::Input::KI_DOWN);
		Check(presenter.State.Selected == 1, "down moves to the next row");
		step(Rml::Input::KI_DOWN);
		step(Rml::Input::KI_UP);
		Check(presenter.State.Selected == 1, "up moves back");
		step(Rml::Input::KI_END);
		Check(presenter.State.Selected == 7, "End picks the last row");
		step(Rml::Input::KI_HOME);
		Check(presenter.State.Selected == 0, "Home picks the first");
		step(Rml::Input::KI_NEXT);
		Check(presenter.State.Selected == page, "Page Down moves by the rows the list shows");
		step(Rml::Input::KI_PRIOR);
		Check(presenter.State.Selected == 0, "and Page Up comes back");

		context.ProcessTextInput('8');
		presenter.Drain();
		view->Sync();
		context.Update();
		Check(presenter.State.Selected == 1, "typing a character picks the next row that starts with it");

		view->Release();
		context.Update();
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Paged_Display_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);

		Check(Rml(*view).Prepare(context), "the display view prepares for a click then a key");
		view->Show(true);
		view->Sync();
		context.Update();

		std::vector<Rml::Element *> rows = Visible_Rows(Rml(*view).Document(), "modes");
		if (rows.size() == 8) {
			Click(context, rows[3]);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(context.GetFocusElement() == rows[3], "a click leaves the focus on the row, not the list");

			Press(context, Rml::Input::KI_DOWN);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.State.Selected == 4, "and the arrow still moves the list the row belongs to");
		}

		view->Release();
		context.Update();
	}

	{
		RecordingSoundServiceClass service;
		UISoundState state;
		state.Score = 7;
		state.Enabled = true;
		state.InGame = false;

		UISoundPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Sound_View(presenter);

		Check(Rml(*view).Prepare(context), "the sound view prepares for slider keys");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::Element * score = Rml(*view).Document()->GetElementById("score");
		auto step = [&](Rml::Input::KeyIdentifier key) {
			Press(context, key);
			presenter.Drain();
			view->Sync();
			context.Update();
		};

		if (score != nullptr) {
			score->Focus();
			step(Rml::Input::KI_HOME);
			Check(presenter.State.Score == 0, "Home takes the slider to its lowest");
			step(Rml::Input::KI_DOWN);
			Check(presenter.State.Score == 1, "down raises it by one step");
			step(Rml::Input::KI_UP);
			Check(presenter.State.Score == 0, "up lowers it again");
			step(Rml::Input::KI_NEXT);
			Check(presenter.State.Score == 2, "Page Down moves it by a fifth of the range");
			step(Rml::Input::KI_END);
			Check(presenter.State.Score == 10, "End takes it to its highest");
			step(Rml::Input::KI_PRIOR);
			Check(presenter.State.Score == 8, "and Page Up brings it back down");
		}

		view->Release();
		context.Update();
	}

	{
		UISaveGameState fixture;
		fixture.Mode = UI_SAVE_GAME_SAVE;
		fixture.Title = "SAVE";
		fixture.AcceptCaption = "Save";
		fixture.Description = "Mission 3";
		UISaveGameEntry slot;
		slot.Description = "[EMPTY SLOT]";
		fixture.Entries.push_back(slot);

		UISaveGamePresenterClass presenter(fixture);
		std::unique_ptr<UIViewClass> view = UI_Save_Game_View(presenter);

		Check(Rml(*view).Prepare(context), "the save view prepares for a space in its field");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::ElementFormControlInput * field = rmlui_dynamic_cast<Rml::ElementFormControlInput *>(Rml(*view).Document()->GetElementById("description"));
		if (field != nullptr) {
			field->Focus();
			context.ProcessKeyDown(Rml::Input::KI_SPACE, 0);
			context.ProcessTextInput(' ');
			context.ProcessKeyUp(Rml::Input::KI_SPACE, 0);
			context.Update();
			presenter.Drain();
			Check(!presenter.Accepted && field->GetValue().find(' ') != std::string::npos, "a space in a text field is text, not a button press");
		}

		view->Release();
		context.Update();
	}

	{
		RecordingKeyboardServiceClass service;
		UIKeyboardPresenterClass presenter(service, Keyboard_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Keyboard_View(presenter);

		Check(Rml(*view).Prepare(context), "the keyboard view prepares for a captured space");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::Element * capture = Rml(*view).Document()->GetElementById("capture");
		if (capture != nullptr) {
			capture->Focus();
			Press(context, Rml::Input::KI_SPACE);
			presenter.Drain();
			Check(presenter.State.Captured == UI_Key_Number(Rml::Input::KI_SPACE, false, false, false), "a space in the capture element is recorded as a shortcut");
		}

		view->Release();
		context.Update();
	}

	Check(system.Problems == problems, "keyboard navigation raises no RmlUi warning or error");
}


void Test_Menu_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	UIMenuState state;
	state.Kind = UI_MENU_MULTIPLAYER_FIRESTORM;
	state.Title = "Select Multiplayer Game";
	state.Items.push_back(UIMenuItemType{"Internet", 101, false});
	state.Items.push_back(UIMenuItemType{"Network", 102, true});
	state.Items.push_back(UIMenuItemType{"Main Menu", 2, true});
	state.Stamp = { "V1.0 <test>", "Copyright line" };
	state.Top = 400;

	UIMenuPresenterClass presenter(state);
	std::unique_ptr<UIViewClass> view = UI_Menu_View(presenter);

	Check(Rml(*view).Prepare(context), "the menu view prepares against the test context");
	view->Show(true);
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the menu raises no RmlUi warning or error");

	Rml::ElementDocument * document = Rml(*view).Document();
	Check(document->IsClassSet("multiplayer") && document->IsClassSet("firestorm"), "the document wears the template it was asked for");

	Rml::Element * dialog = document->GetElementById("reveal");
	Check(dialog != nullptr && dialog->GetAbsoluteOffset(Rml::BoxArea::Border).y == 400.0f, "the menu sits at the top edge it was given");
	Check(dialog != nullptr && dialog->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(296.0f, 206.0f), "the expansion's template is its own size");

	Rml::Element * stamp = document->GetElementById("stamp");
	Check(stamp != nullptr && stamp->GetNumChildren() == 2 && stamp->GetChild(0)->GetInnerRML().find("V1.0 &lt;test&gt;") != Rml::String::npos, "the menu prints each stamp line as plain text");

	std::vector<Rml::Element *> buttons = Buttons_Top_Down(document);
	Check(buttons.size() == 3, "the menu has a button for each item it was given");

	if (buttons.size() == 3) {
		Click(context, buttons[0]);
		presenter.Drain();
		Check(!presenter.Result.has_value() && presenter.Choice == 0, "a button that takes no press answers nothing");

		Click(context, buttons[1]);
		presenter.Drain();
		Check(presenter.Result.has_value() && presenter.Choice == 102, "a button answers with what the caller gave it");
	}

	view->Release();
	context.Update();
}


/*
 * The declared pages, against a table made for the test: a switch, a slider that shows 0 as Auto and needs
 * the switch, and a row on a second page, as the path settings and the render thread are laid out.
 */
struct DeclaredOwnerType
{
	bool Parallel = false;
	int Threads = 0;
	bool Thread = false;
};


constexpr Setting<DeclaredOwnerType> Declared_Settings[] = {
	{
		.Section = "Options", .Key = "ParallelPaths",
		.Flag = &DeclaredOwnerType::Parallel, .Default = false,
		.Page = "paths", .Group = "Path finding", .Label = "Find paths in parallel", .Tip = "Uses several threads.",
	},
	{
		.Section = "Options", .Key = "PathThreads",
		.Number = &DeclaredOwnerType::Threads, .Default = 0, .Min = 0, .Max = 8,
		.Page = "paths", .Group = "Path finding", .Label = "Path threads", .Tip = "How many threads.",
		.Needs = "ParallelPaths", .ZeroText = "Auto",
	},
	{
		.Section = "Video", .Key = "RenderThread",
		.Flag = &DeclaredOwnerType::Thread, .Default = false,
		.Page = "drawing", .Group = "Rendering", .Label = "Render thread", .Tip = "Draws on a thread.",
		.NeedsRestart = true,
	},
};


constexpr SettingPage Declared_Pages[] = {
	{ .Id = "paths", .Label = "Paths" },
	{ .Id = "drawing", .Label = "Drawing" },
};


class RecordingSettingsPageServiceClass : public UISettingsPageServiceClass
{
	public:
		virtual void Set_Declared_Settings(std::vector<UISettingRow> const & rows) override
		{
			Applied++;
			UI_Setting_Rows_Apply(std::span<Setting<DeclaredOwnerType> const>(Declared_Settings), rows, Owner);
		}

		virtual bool Condition_Met(SettingCondition condition) override
		{
			(void)condition;
			return(true);
		}

		DeclaredOwnerType Owner;
		int Applied = 0;
};


UISettingsPageState Declared_Fixture(DeclaredOwnerType const & owner)
{
	UISettingsPageState state;
	for (SettingPage const & page : Declared_Pages) {
		state.Pages.push_back(UI_Declared_Page(std::span<Setting<DeclaredOwnerType> const>(Declared_Settings), page, owner));
	}
	return(state);
}


static UISettingRow const * Declared_Row(std::vector<UISettingRow> const & rows, char const * key)
{
	for (UISettingRow const & row : rows) {
		if (row.Kind != UISettingRowKind::HEADING && row.Key == key) {
			return(&row);
		}
	}
	return(nullptr);
}


/*
 * The Interface page, against a service made for the test: two elements that take the settings, one of which the
 * classic interface draws itself.
 */
namespace
{

constexpr Setting<HudElementSettings> Hud_Test_Rows[] = {
	{ .Section = "HudOne", .Key = "OffsetX", .Number = &HudElementSettings::OffsetX, .Default = 0, .Min = -4096, .Max = 4096, .Page = "interface", .Group = "Position", .Label = "Horizontal position", .Fold = "Position" },
	{ .Section = "HudOne", .Key = "OffsetY", .Number = &HudElementSettings::OffsetY, .Default = 0, .Min = -4096, .Max = 4096, .Page = "interface", .Group = "Position", .Label = "Vertical position", .Fold = "Position" },
	{ .Section = "HudOne", .Key = "Scale", .Number = &HudElementSettings::Scale, .Default = 100, .Min = 25, .Max = 400, .Page = "interface", .Group = "One", .Label = "Size", .Unit = "%" },
	{ .Section = "HudOne", .Key = "Opacity", .Number = &HudElementSettings::Opacity, .Default = 100, .Min = 0, .Max = 100, .Page = "interface", .Group = "One", .Label = "Opacity", .Unit = "%" },
	{ .Section = "HudOne", .Key = "Visible", .Flag = &HudElementSettings::Visible, .Default = true, .Page = "interface", .Group = "One", .Label = "Visible" },
};


class FakeHudSettingsServiceClass : public UIHudSettingsServiceClass
{
	public:
		FakeHudSettingsServiceClass(void)
		{
			Shown = HudElementSettings{ 0, 0, 100, 100, true };
			Kept[0] = Kept[1] = Shown;
			// The preview hook moves the first element, as the layout does.
			for (Setting<HudElementSettings> const & row : Hud_Test_Rows) {
				UISettingPreview preview;
				preview.Preview = [this, &row](int value) { Setting_Set(row, Shown, value); };
				preview.Revert = [this]() { Shown = Kept[0]; };
				UI_Setting_Preview_Register(std::string("HudOne.") + row.Key, preview);
			}
			UISettingPreview framework;
			framework.Preview = [this](int value) { FrameworkShown = (value != 0); };
			framework.Revert = [this]() { FrameworkShown = FrameworkKept; };
			UI_Setting_Preview_Register("HudFramework", framework);
			UISettingPreview size;
			size.Preview = [this](int value) { SizeShown = value; };
			size.Revert = [this]() { SizeShown = SizeKept; };
			UI_Setting_Preview_Register("HudScale", size);
		}

		virtual bool In_Game(void) override { return(Game); }
		virtual std::vector<UIHudElementType> Elements(void) override { return(std::vector<UIHudElementType>{ UIHudElementType{ 5, "one", "One" }, UIHudElementType{ 6, "two", "Two" } }); }
		virtual std::span<Setting<HudElementSettings> const> Setting_Rows(int) override { return(Hud_Test_Rows); }
		virtual HudElementSettings Saved(int id) override { return(Kept[id - 5]); }
		virtual HudElementSettings Defaults(int) override
		{
			HudElementSettings defaults{};
			Settings_Reset(std::span<Setting<HudElementSettings> const>(Hud_Test_Rows), defaults);
			return(defaults);
		}
		virtual std::string Ignored_Reason(int id, bool framework, bool) override
		{
			return(!framework ? "Turn it on." : (id == 6 ? "Drawn by the classic interface." : ""));
		}
		virtual UIHudLayoutType Layout(bool modern) override
		{
			UIHudLayoutType layout;
			layout.Width = 1000;
			layout.Height = 500;
			layout.Scale = 2.0f;
			LaidOutModern = modern;
			layout.Boxes.push_back({ 5, 100 + Shown.OffsetX, 50 + Shown.OffsetY, 40 * Shown.Scale / 100, 20 * Shown.Scale / 100, true });
			layout.Boxes.push_back({ 6, 300, 300, 40, 20, true });
			return(layout);
		}
		virtual void Apply(int id, HudElementSettings const & settings) override { Kept[id - 5] = settings; Applied++; }
		virtual void Apply_Framework(bool on) override { FrameworkKept = on; }
		virtual void Apply_Parts(bool on) override { PartsKept = on; }
		virtual void Apply_Art(bool classic) override { ArtKept = classic; }
		virtual void Apply_Size(int percent) override { SizeKept = percent; }
		virtual void Apply_Message_Size(int percent) override { MessageKept = percent; }
		virtual std::vector<UIHudPresetType> Presets(void) override
		{
			return(std::vector<UIHudPresetType>{ { "modern", "Modern compact", "", true }, { "classic", "Classic sidebar", "", false } });
		}
		virtual bool Running_Modern(void) override { return(true); }
		virtual bool Chosen_Modern(void) override { return(StyleKept); }
		virtual void Apply_Style(bool modern) override { StyleKept = modern; }

		bool Game = true;
		bool StyleKept = true;
		bool LaidOutModern = true;
		HudElementSettings Shown;
		HudElementSettings Kept[2];
		bool FrameworkShown = false;
		bool FrameworkKept = false;
		bool PartsKept = false;
		bool ArtKept = false;
		int SizeShown = 100;
		int SizeKept = 100;
		int MessageKept = 0;
		int Applied = 0;
};


UISettingRow Hud_Test_Framework_Row(void)
{
	UISettingRow row;
	row.Key = "HudFramework";
	row.Label = "Movable HUD";
	return(row);
}


UISettingRow Hud_Test_Art_Row(void)
{
	UISettingRow row;
	row.Key = "PanelArt";
	row.Label = "Classic panel art";
	row.Needs = "HudFramework";
	row.SwitchOn = 1;
	return(row);
}


UIHudStageBox const * Hud_Stage_Box(UIHudSettingsPresenterClass const & presenter, char const * id)
{
	for (UIHudStageBox const & box : presenter.State.Boxes) {
		if (box.ElementId == id) {
			return(&box);
		}
	}
	return(nullptr);
}


UISettingRow const * Hud_Row(UIHudSettingsPresenterClass const & presenter, char const * key)
{
	for (UISettingRow const & row : presenter.State.Rows) {
		if (row.Key == key) {
			return(&row);
		}
	}
	return(nullptr);
}

}


void Test_Hud_Settings_Presenter(void)
{
	Check(UI_Hud_Moved_Along_Axis(100, 40, 30, 1000, true) == 30, "a move away from every edge keeps its length");
	Check(UI_Hud_Moved_Along_Axis(100, 40, -97, 1000, true) == -100, "a box near the left edge snaps to it");
	Check(UI_Hud_Moved_Along_Axis(100, 40, -97, 1000, false) == -97, "without snapping the box stays where it was put");
	Check(UI_Hud_Moved_Along_Axis(100, 40, 380, 1000, true) == 380, "a box away from the screen edges and centre is not snapped");
	Check(UI_Hud_Moved_Along_Axis(100, 40, 5000, 1000, true) == 1000 - 16 - 100, "a box cannot be moved fully off the right edge");
	Check(UI_Hud_Moved_Along_Axis(100, 40, -5000, 1000, true) == 16 - 40 - 100, "a box cannot be moved fully off the left edge");

	std::vector<UIHudSnapLine> const neighbour = { { 146, HudEdge::START, false, "the Two's left edge" } };
	Check(UI_Hud_Move_Along_Axis(100, 40, 0, 1000, neighbour).Delta == 0 && UI_Hud_Move_Along_Axis(100, 40, 1, 1000, neighbour).Delta == 1,
		"an element 6 units from a neighbour stays put when it has not moved along that axis, and a move of 1 is not pulled onto it");
	Check(UI_Hud_Move_Along_Axis(100, 40, 3, 1000, neighbour).Delta == 6 && UI_Hud_Move_Along_Axis(100, 40, 3, 1000, neighbour).Snapped == 0,
		"within 4 units its edge meets the neighbour's");

	FakeHudSettingsServiceClass service;
	{
		UIHudSettingsPresenterClass presenter(service, Hud_Test_Framework_Row());
		Check(presenter.State.Elements.size() == 2 && presenter.State.Elements[0].ElementId == "element-one" && presenter.State.Selected == 0
			&& presenter.State.Rows.size() == 6 && presenter.State.Rows[0].Key == "Scale" && presenter.State.Rows[3].Kind == UISettingRowKind::FOLD,
			"the page lists the elements of the service and shows the first one's size, opacity and shown rows, then the position rows in a fold");
		Check(Hud_Row(presenter, "OffsetX")->Hidden && presenter.State.Presets.size() == 2 && presenter.State.Presets[0].ElementId == "preset-modern"
			&& presenter.State.Presets[0].Current && !presenter.State.Presets[1].Current && presenter.State.PresetNote == "In use: Modern compact.",
			"the position rows start folded, and the preset whose layout is on the page is marked in use");
		Check(presenter.State.Elements[0].Ignored && presenter.State.Elements[1].Reason == "Turn it on." && Hud_Row(presenter, "OffsetX")->Disabled
			&& presenter.State.Reason == "Turn it on.", "with the framework off every element is greyed with its reason, and its rows are locked");
		Check(presenter.State.Boxes.empty() && presenter.State.Preview.Shapes.empty() && presenter.State.Preview.Caption.empty(), "with the framework off no element is a box on the stage in a game");
		Drive(presenter, "offsetx", 50);
		Check(service.Shown.OffsetX == 0 && presenter.Pending_Of(0).OffsetX == 0, "a greyed row ignores a change");

		Drive(presenter, "hudframework", 1);
		Check(presenter.Framework_On() && service.FrameworkShown && !presenter.State.Elements[0].Ignored && presenter.State.Elements[1].Reason == "Drawn by the classic interface."
			&& presenter.State.Elements[1].Ignored && !Hud_Row(presenter, "OffsetX")->Disabled, "the framework switch is previewed and frees the elements the interface style allows");

		Drive(presenter, "offsetx", 50);
		Check(service.Shown.OffsetX == 50 && presenter.Pending_Of(0).OffsetX == 50 && Hud_Row(presenter, "OffsetX")->Value == 50, "a change reaches the preview and the pending values at once");
		Check(!presenter.State.Presets[0].Current && presenter.State.PresetNote == "In use: your own layout, in the modern interface style.", "a moved element leaves the presets");
		presenter.Refresh();
		UIHudStageBox const * picked = Hud_Stage_Box(presenter, "outline-hit");
		Check(picked != nullptr && picked->Left == "300.00px" && picked->Width == "80.00px" && picked->GripId == "outline-grip" && picked->Classes.find("selected") != std::string::npos
			&& Hud_Stage_Box(presenter, "box-two") != nullptr && Hud_Stage_Box(presenter, "box-two")->Classes.find("locked") != std::string::npos && presenter.State.Preview.Caption == "One",
			"in a game each element is a box on the stage, scaled to window pixels; the picked one carries the handle and the locked one says so");
		Check(presenter.State.Preview.Shapes.size() > 12, "the outline is dashes and corner brackets");

		Drive(presenter, "dragstart", 300, "100");
		Drive(presenter, "drag", 340, "100");
		Check(presenter.Pending_Of(0).OffsetX == 70 && presenter.Pending_Of(0).OffsetY == 0, "a drag moves the element by the pointer's distance in frame pixels");
		Drive(presenter, "dragend");
		Drive(presenter, "nudge", -1, "0");
		Check(presenter.Pending_Of(0).OffsetX == 69, "an arrow key moves it one unit");

		// The box is at 169,50; the other element's left edge is at 300.
		Drive(presenter, "grab", 0, "400 100");
		Drive(presenter, "drag", 400 + 2 * 128, "100");
		Check(presenter.Pending_Of(0).OffsetX == 200 && presenter.State.Snap == "Lined up with the Two's left edge.", "a drag that ends near another element's edge snaps to it and says so");
		bool guide = false;
		for (UISettingPreviewShape const & shape : presenter.State.Preview.Shapes) {
			guide = guide || shape.Classes.find("mock-guide") != std::string::npos;
		}
		Check(guide, "a snap shows a guide line while the drag goes on");
		Drive(presenter, "dragend");

		Drive(presenter, "resizestart", 0, "0");
		Drive(presenter, "drag", 80, "0");
		Drive(presenter, "dragend");
		Check(presenter.Pending_Of(0).Scale == 200 && service.Shown.Scale == 200, "dragging the corner handle by the box's width doubles its size");
		Drive(presenter, "scaleby", -5);
		Check(presenter.Pending_Of(0).Scale == 195, "the - key makes it 5 percent smaller");
		Drive(presenter, "position", 1);
		Check(!Hud_Row(presenter, "OffsetX")->Hidden, "opening the fold shows the position rows");

		Drive(presenter, "select", 1);
		Drive(presenter, "dragstart", 0, "0");
		Drive(presenter, "drag", 100, "100");
		Check(presenter.Pending_Of(1).OffsetX == 0, "an element that is greyed is not dragged");
		Drive(presenter, "select", 0);

		Drive(presenter, "resetelement");
		Check(presenter.Pending_Of(0).OffsetX == 0 && service.Shown.OffsetX == 0, "Reset element puts the element's defaults back");
		Drive(presenter, "offsety", 12);
		Drive(presenter, "resetall");
		Check(presenter.Pending_Of(0).OffsetY == 0, "Reset all puts every element's defaults back");

		Drive(presenter, "preset", 1);
		Check(!presenter.Style_Modern() && presenter.State.Presets[1].Current && presenter.State.StyleNote == "The classic sidebar takes over when you return to the main menu."
			&& presenter.State.PresetState == "Chosen" && presenter.State.PresetNote == "Chosen: Classic sidebar."
			&& presenter.Pending_Of(0).Scale == 100 && presenter.Pending_Of(0).OffsetX == 0, "a preset puts every element back and picks its interface style, which a game takes on at the menu");
		Drive(presenter, "preset", 0);
		Check(presenter.Style_Modern() && presenter.State.Presets[0].Current && presenter.State.StyleNote.empty() && presenter.State.PresetState == "In use", "the other preset turns the style back");

		Drive(presenter, "offsetx", 30);
		Drive(presenter, "cancel");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && service.Applied == 0 && service.Kept[0].OffsetX == 0 && service.Shown.OffsetX == 0,
			"Cancel reverts the previews and keeps nothing");
	}

	{
		UIHudSettingsPresenterClass presenter(service, Hud_Test_Framework_Row());
		Drive(presenter, "hudframework", 1);
		Drive(presenter, "offsetx", 30);
		Drive(presenter, "preset", 1);
		Drive(presenter, "offsetx", 30);
		Drive(presenter, "visible", 0);
		Drive(presenter, "ok");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && service.Kept[0].OffsetX == 30 && !service.Kept[0].Visible && service.FrameworkKept && service.Applied == 2,
			"OK keeps every element's settings and the framework switch");
		Check(!service.StyleKept, "OK keeps the interface style a preset picked, when no other page holds it");
		service.StyleKept = true;
	}

	{
		UIHudSettingsPresenterClass presenter(service, Hud_Test_Framework_Row(), UISettingRow(), UIHudStyleLink(), UISettingRow(), Hud_Test_Art_Row());
		Check(!presenter.Art_On() && presenter.State.Art.Disabled, "the classic panel art switch starts off and greyed while the framework is off");
		Drive(presenter, "hudframework", 1);
		Check(!presenter.State.Art.Disabled, "the framework switch frees the panel art switch");
		Drive(presenter, "panelart", 1);
		Check(presenter.Art_On(), "the panel art switch turns on");
		Drive(presenter, "ok");
		Check(service.ArtKept, "OK keeps the panel art setting");
		service.StyleKept = true;
	}

	{
		UIHudSettingsPresenterClass presenter(service, Hud_Test_Framework_Row());
		Drive(presenter, "panelart", 1);
		Check(!presenter.Art_On(), "a page without the panel art row ignores its intent");
	}

	{
		service.Game = false;
		UIHudSettingsPresenterClass presenter(service, Hud_Test_Framework_Row());
		Check(presenter.State.Preview.Caption == "1000 x 500" && presenter.State.Boxes.empty() && presenter.State.Preview.Shapes.size() > 1,
			"with the framework off the mock shows the screen and where the elements stand, with none to pick");
		Drive(presenter, "hudframework", 1);
		Check(!presenter.State.InGame && presenter.State.Preview.Caption == "One, 1000 x 500" && !presenter.State.Preview.Shapes.empty()
			&& presenter.State.Preview.Shapes[0].Classes.find("mock-screen") != std::string::npos
			&& Hud_Stage_Box(presenter, "outline-hit") != nullptr && Hud_Stage_Box(presenter, "outline-hit")->Classes.find("mock") != std::string::npos,
			"at the main menu the page shows a mock of the screen with each element as a box");
		Drive(presenter, "stage", 500, "300");
		Check(Hud_Stage_Box(presenter, "outline-hit")->Left == "65.00px", "the mock is fitted into the stage the view measured");
		Drive(presenter, "grab", 0, "0 0");
		Drive(presenter, "drag", 10, "0");
		Check(presenter.Pending_Of(0).OffsetX == 50, "a drag on the mock moves the element by the pointer's distance at the mock's scale");
		Drive(presenter, "dragend");
		bool linked = true;
		UIHudStyleLink style;
		style.Get = [&linked]() { return(linked); };
		style.Set = [&linked](bool modern) { linked = modern; };
		UIHudSettingsPresenterClass other(service, Hud_Test_Framework_Row(), UISettingRow(), style);
		Drive(other, "preset", 1);
		Check(!linked && !service.LaidOutModern, "with a style link a preset changes the linked style, and the mock shows that style");
		Drive(other, "ok");
		Check(service.StyleKept, "with a style link OK leaves the style to the page that holds it");
		Drive(presenter, "cancel");
	}

	{
		service.Game = true;
		UISettingRow size;
		size.Key = "HudScale";
		size.Label = "HUD size";
		size.Value = size.Start = size.Default = 100;
		size.Min = 50;
		size.Max = 200;
		size.Needs = "HudFramework";
		UIHudSettingsPresenterClass presenter(service, Hud_Test_Framework_Row(), UISettingRow(), UIHudStyleLink(), size);
		Drive(presenter, "hudsize", 150);
		Check(presenter.State.Size.Disabled && service.SizeShown == 100, "the HUD size is greyed while the framework is off and ignores a choice");
		Drive(presenter, "hudframework", 1);
		Drive(presenter, "hudsize", 150);
		Check(!presenter.State.Size.Disabled && presenter.State.Size.Value == 150 && service.SizeShown == 150, "a HUD size is previewed at once");
		Drive(presenter, "hudsize", 900);
		Check(presenter.State.Size.Value == 200 && service.SizeShown == 200, "a HUD size is held to the row's range");
		Drive(presenter, "cancel");
		Check(service.SizeShown == 100 && service.SizeKept == 100, "Cancel reverts the HUD size and keeps nothing");
	}

	{
		UISettingRow size;
		size.Key = "HudScale";
		size.Label = "HUD size";
		size.Value = size.Start = size.Default = 100;
		size.Min = 50;
		size.Max = 200;
		UIHudSettingsPresenterClass presenter(service, Hud_Test_Framework_Row(), UISettingRow(), UIHudStyleLink(), size);
		Drive(presenter, "hudsize", 125);
		Drive(presenter, "ok");
		Check(service.SizeKept == 125, "OK keeps the HUD size");
		service.SizeKept = 100;
		service.SizeShown = 100;
	}

	{
		UISettingRow message;
		message.Key = "MessageSize";
		message.Label = "Message size";
		message.Min = 0;
		message.Max = 200;
		UIHudSettingsPresenterClass presenter(service, Hud_Test_Framework_Row(), UISettingRow(), UIHudStyleLink(), UISettingRow(), UISettingRow(), message);
		Drive(presenter, "messagesize", 150);
		Check(!presenter.State.Message.Disabled && presenter.State.Message.Value == 150, "a message size is chosen with the framework off");
		Drive(presenter, "messagesize", 0);
		Check(presenter.State.Message.Value == 0, "Auto message size is chosen");
		Drive(presenter, "messagesize", 200);
		Drive(presenter, "ok");
		Check(service.MessageKept == 200, "OK keeps the message size");
	}

	{
		UISettingRow size;
		size.Key = "HudScale";
		size.Label = "HUD size";
		size.Value = size.Start = 150;
		size.Default = 100;
		size.Min = 50;
		size.Max = 200;
		UISettingRow message;
		message.Key = "MessageSize";
		message.Label = "Message size";
		message.Value = message.Start = 150;
		message.Min = 0;
		message.Max = 200;
		UISettingRow framework = Hud_Test_Framework_Row();
		bool modern = false;
		UIHudStyleLink const style = {[&modern]() { return(modern); }, [&modern](bool on) { modern = on; }};
		{
			framework.Value = framework.SwitchOn;
			UIHudSettingsPresenterClass presenter(service, framework, UISettingRow(), style, size, UISettingRow(), message);
			Drive(presenter, "nudge", 25, "10");
			Check(presenter.Pending_Of(0).OffsetX == 25, "a part is moved before the page is reset");
			Drive(presenter, "reset");
			Check(presenter.Pending_Of(0).OffsetX == 0 && presenter.State.Size.Value == 100 && presenter.State.Message.Value == 0 && modern && presenter.Framework_On() == (framework.Default != framework.Off),
				"Reset to defaults puts back the parts, both sizes, the interface style and the movable HUD switch");
		}
		{
			framework.Value = framework.Off;
			UIHudSettingsPresenterClass presenter(service, framework, UISettingRow(), style, size, UISettingRow(), message);
			Drive(presenter, "reset");
			Check(presenter.State.Message.Value == 0 && presenter.State.Size.Value == 150, "with the movable HUD off, Reset to defaults leaves the hidden HUD size alone");
		}
	}
}


void Test_Declared_Pages_Presenter(void)
{
	{
		std::vector<UISettingRow> const rows = UI_Setting_Rows(Option_Settings(), "performance", [](Setting<OptionsClass> const & setting) { return(setting.Default); });
		UISettingRow const * thread = Declared_Row(rows, "RenderThread");
		Check(Option_Setting_Pages().size() >= 1 && std::string(Option_Setting_Pages()[0].Id) == "performance" && std::string(Option_Setting_Pages()[0].Label) == "Performance", "the first declared page is Performance");
		Check(rows.size() == 6 && rows[0].Kind == UISettingRowKind::HEADING && rows[0].Label == "Rendering" && thread != nullptr && thread->Kind == UISettingRowKind::SWITCH
			&& thread->Label == "Render thread" && thread->Tip.ends_with(" Applies at the next start."), "the Performance page shows the render thread switch, which applies at the next start");
		UISettingRow const * fastest = Declared_Row(rows, "FastestGpu");
		Check(fastest != nullptr && fastest->Kind == UISettingRowKind::SWITCH && fastest->Value != fastest->Off && fastest->Tip.ends_with(" Applies at the next start."), "the Performance page shows the fastest graphics card switch, on by default");
		bool before = false;
		for (Setting<OptionsClass> const & setting : Option_Settings()) {
			before = before || (std::string(setting.Key) == "RenderThread" && setting.BeforeRenderer);
		}
		Check(before, "the render thread is still read before the renderer starts");
	}

	RecordingSettingsPageServiceClass service;
	{
		UISettingsPagePresenterClass presenter(service, Declared_Fixture(service.Owner));
		std::vector<UISettingRow> const & rows = presenter.State.Rows;
		Check(presenter.Rows_Of(0).size() == 3 && rows.size() == 5 && rows[0].Label == "Path finding" && Declared_Row(rows, "ParallelPaths")->Kind == UISettingRowKind::SWITCH
			&& Declared_Row(rows, "PathThreads")->Kind == UISettingRowKind::SLIDER && Declared_Row(rows, "RenderThread")->Classes.find("other-page") != std::string::npos,
			"a declared page builds its heading, switch and slider, and the rows of the other page are hidden");
		Check(Declared_Row(rows, "PathThreads")->Disabled && Declared_Row(rows, "PathThreads")->ValueText == "Auto", "the slider is greyed while the switch it needs is off, and shows 0 as Auto");

		Drive(presenter, "paththreads", 3);
		Check(Declared_Row(rows, "PathThreads")->Value == 0, "a greyed slider keeps its value");

		Drive(presenter, "parallelpaths", 1);
		Drive(presenter, "paththreads", 3);
		Check(Declared_Row(rows, "ParallelPaths")->On && !Declared_Row(rows, "PathThreads")->Disabled && Declared_Row(rows, "PathThreads")->Value == 3
			&& Declared_Row(rows, "PathThreads")->ValueText == "3", "the switch turns on and frees the slider, which then moves");
		Drive(presenter, "paththreads", 99);
		Check(Declared_Row(rows, "PathThreads")->Value == 8, "the slider is held to its range");

		presenter.Show_Page(1);
		Drive(presenter, "renderthread", 1);
		Check(Declared_Row(presenter.Rows_Of(1), "RenderThread")->On && Declared_Row(rows, "PathThreads")->Classes.find("other-page") != std::string::npos && Declared_Row(presenter.Rows_Of(0), "PathThreads")->Value == 8, "another page shows its own rows and the first keeps its pending values");

		presenter.Show_Page(0);
		Check(Declared_Row(rows, "PathThreads")->Value == 8 && Declared_Row(presenter.Rows_Of(1), "RenderThread")->On, "returning to a page shows the values pending on it");

		Drive(presenter, "reset");
		Check(!Declared_Row(rows, "ParallelPaths")->On && Declared_Row(rows, "PathThreads")->Value == 0 && Declared_Row(presenter.Rows_Of(1), "RenderThread")->On,
			"Reset to defaults puts back the defaults of the page on show only");

		Drive(presenter, "cancel");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && service.Applied == 0 && !service.Owner.Thread, "Cancel drops every change");
	}

	{
		service.Owner.Thread = true;
		UISettingsPagePresenterClass presenter(service, Declared_Fixture(service.Owner));
		Drive(presenter, "parallelpaths", 1);
		Drive(presenter, "paththreads", 4);
		Check(service.Applied == 0 && !service.Owner.Parallel, "nothing reaches the settings before OK");
		Drive(presenter, "ok");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && service.Owner.Parallel && service.Owner.Threads == 4 && service.Owner.Thread,
			"OK writes the changed page's rows to the settings");
		Check(service.Applied == 1, "OK writes the rows once");

		service.Applied = 0;
		UISettingsPagePresenterClass same(service, Declared_Fixture(service.Owner));
		Drive(same, "ok");
		Check(same.Result.has_value() && service.Applied == 0, "OK with nothing changed writes nothing");

		service.Applied = 0;
		UISettingsPagePresenterClass both(service, Declared_Fixture(service.Owner));
		Drive(both, "paththreads", 0);
		both.Show_Page(1);
		Drive(both, "renderthread", 0);
		Drive(both, "ok");
		Check(service.Applied == 1 && service.Owner.Threads == 0 && !service.Owner.Thread, "OK applies the changes of every page, the one on show and the others");
	}
}


void Test_Settings_Page_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int const problems = system.Problems;

	RecordingSettingsPageServiceClass service;
	UISettingsPagePresenterClass presenter(service, Declared_Fixture(service.Owner));
	std::unique_ptr<UIViewClass> view = UI_Settings_Page_View(presenter);
	Check(Rml(*view).Prepare(context), "the declared settings page prepares");
	view->Show(true);
	view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the declared settings page raises no RmlUi warning or error");

	Rml::ElementDocument * document = Rml(*view).Document();
	Rml::Element * parallel = document->GetElementById("parallel-paths");
	Rml::Element * threads = document->GetElementById("path-threads");
	Rml::Element * row = document->GetElementById("path-threads-row");
	Check(parallel != nullptr && document->GetElementById("switch-parallel-paths") != nullptr && threads != nullptr && row != nullptr, "the page lists its declared switch and slider from the shared row markup");
	Check(threads != nullptr && threads->HasAttribute("disabled") && row != nullptr && row->IsClassSet("disabled") && row->GetInnerRML().find("Auto") != std::string::npos,
		"the slider shows Auto and is greyed while its switch is off");

	if (parallel != nullptr) {
		Click(context, parallel);
		presenter.Drain();
		view->Sync();
		context.Update();
	}
	Check(Declared_Row(presenter.State.Rows, "ParallelPaths")->On && threads != nullptr && !threads->HasAttribute("disabled") && row != nullptr && !row->IsClassSet("disabled"), "ticking the switch frees its slider live");

	Rml::Element * description = document->GetElementById("description");
	if (row != nullptr) {
		row->DispatchEvent(Rml::EventId::Mousemove, Rml::Dictionary());
	}
	Check(description != nullptr && description->GetInnerRML().find("How many threads.") != std::string::npos, "pointing at a row shows its tip in the description panel");

	presenter.Show_Page(1);
	view->Sync();
	context.Update();
	Rml::Element * thread_row = document->GetElementById("switch-render-thread");
	Rml::Element * parallel_row = document->GetElementById("switch-parallel-paths");
	Check(thread_row != nullptr && !thread_row->IsClassSet("other-page") && thread_row->GetComputedValues().display() != Rml::Style::Display::None
		&& parallel_row != nullptr && parallel_row->IsClassSet("other-page") && parallel_row->GetComputedValues().display() == Rml::Style::Display::None,
		"the document shows the rows of the page the host moves to and hides the others");
	Check(system.Problems == problems, "moving between the declared pages raises no RmlUi warning or error");
	Check(description != nullptr && description->GetInnerRML().find("How many threads.") == std::string::npos, "the description of the page left behind is cleared");

	Rml::Element * reset = document->GetElementById("footer-reset");
	Rml::Element * ok = document->GetElementById("footer-ok");
	Check(reset != nullptr && ok != nullptr && document->GetElementById("footer-cancel") != nullptr, "the page has Reset to defaults, Back and OK");
	if (ok != nullptr) {
		Click(context, ok);
		presenter.Drain();
	}
	Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && service.Owner.Parallel, "OK on the page applies the pages' changes");

	view->Release();
	context.Update();
}

void Test_Main_Options_Screen(Rml::Context & context, CountingSystemInterfaceClass & system, RecordingRenderInterfaceClass & render)
{
	int problems = system.Problems;

	{
		UIMainOptionsState state;
		state.SoundEnabled = true;
		UIMainOptionsPresenterClass presenter(state);
		std::unique_ptr<UIViewClass> view = UI_Main_Options_View(presenter);

		Check(Rml(*view).Prepare(context), "the options menu view prepares against the test context");
		view->Show(true);
		context.Update();
		context.Render();
		Check(system.Problems == problems, "the options menu raises no RmlUi warning or error");

		std::vector<Rml::Element *> buttons = Buttons_Top_Down(Rml(*view).Document());
		Check(buttons.size() == 6, "the options menu has six buttons");
		bool ordered = buttons.size() == 6 && buttons[0]->GetId() == "settings" && buttons[1]->GetId() == "display" && buttons[2]->GetId() == "sound" && buttons[3]->GetId() == "keyboard" && buttons[4]->GetId() == "mods" && buttons[5]->GetId() == "mainmenu";
		Check(ordered, "the buttons run Game Settings, Display, Sound, Keyboard, Mods, Main Menu from the top");

		Rml::Element * dialog = Rml(*view).Document()->GetElementById("reveal");
		float center = (float)context.GetDimensions().y * 0.5f;
		Check(dialog != nullptr && dialog->GetAbsoluteOffset(Rml::BoxArea::Border).y < center && dialog->GetAbsoluteOffset(Rml::BoxArea::Border).y + dialog->GetBox().GetSize(Rml::BoxArea::Border).y > center, "without a top edge the menu sits in the middle");

		render.Scissors.clear();
		context.Render();
		bool clipped = false;
		if (dialog != nullptr) {
			Rml::Vector2f at = dialog->GetAbsoluteOffset(Rml::BoxArea::Border).Round();
			for (Rml::Rectanglei const & scissor : render.Scissors) {
				if (scissor.Left() == (int)at.x && scissor.Top() == (int)at.y && scissor.Width() == 300 && scissor.Height() == 277) {
					clipped = true;
				}
			}
		}
		Check(clipped, "the wallpaper is cut off at the menu's edges");

		context.SetDensityIndependentPixelRatio(2.0f);
		context.Update();
		bool doubled = dialog != nullptr && dialog->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(600.0f, 554.0f)
			&& buttons.size() == 6 && buttons[0]->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(380.0f, 48.0f);
		Check(doubled, "the menu and its buttons are twice the size at twice the ratio");
		context.SetDensityIndependentPixelRatio(1.0f);
		context.Update();

		if (buttons.size() == 6) {
			Click(context, buttons[1]);
			presenter.Drain();
			Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.Choice == UI_MAIN_OPTIONS_DISPLAY, "the Display button closes the menu with the display choice");
		}

		view->Release();
		context.Update();
	}

	{
		UIMainOptionsState state;
		state.SoundEnabled = false;
		state.Top = 200;
		UIMainOptionsPresenterClass presenter(state);
		std::unique_ptr<UIViewClass> view = UI_Main_Options_View(presenter);

		Check(Rml(*view).Prepare(context), "a second options menu view prepares");
		view->Show(true);
		context.Update();

		Rml::Element * dialog = Rml(*view).Document()->GetElementById("reveal");
		Check(dialog != nullptr && std::fabs(dialog->GetAbsoluteOffset(Rml::BoxArea::Border).y - 200.0f) < 1.0f, "the menu sits at the top edge the game hands it");

		Rml::Element * sound = Rml(*view).Document()->GetElementById("sound");
		Check(sound != nullptr && sound->IsClassSet("disabled"), "the Sound button shows disabled without an audio device");
		if (sound != nullptr) {
			Click(context, sound);
			presenter.Drain();
			Check(!presenter.Result.has_value(), "a disabled Sound button does nothing");
		}

		context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
		context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
		context.Update();
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && presenter.Choice == UI_MAIN_OPTIONS_LEAVE, "Escape leaves the options menu");

		view->Release();
		context.Update();
	}

	{
		UIMainOptionsState state;
		state.SoundEnabled = true;
		UIMainOptionsPresenterClass presenter(state);
		Drive(presenter, "sound");
		Check(presenter.Result.has_value() && presenter.Choice == UI_MAIN_OPTIONS_SOUND, "a live Sound button picks the sound options");

		UIMainOptionsPresenterClass keyboard(state);
		Drive(keyboard, "keyboard");
		UIMainOptionsPresenterClass settings(state);
		Drive(settings, "settings");
		UIMainOptionsPresenterClass mods(state);
		Drive(mods, "mods");
		UIMainOptionsPresenterClass leave(state);
		Drive(leave, "ok");
		Check(keyboard.Choice == UI_MAIN_OPTIONS_KEYBOARD && settings.Choice == UI_MAIN_OPTIONS_SETTINGS && leave.Choice == UI_MAIN_OPTIONS_LEAVE && leave.Result.has_value() && *leave.Result == UI_RESULT_ACCEPTED, "Keyboard, Game Settings and Main Menu each answer with their choice");
		Check(mods.Result.has_value() && *mods.Result == UI_RESULT_ACCEPTED && mods.Choice == UI_MAIN_OPTIONS_MODS, "Mods answers with the mods choice");
	}

	{
		UIMainOptionsState state;
		state.SoundEnabled = true;
		for (SettingPage const & page : Option_Setting_Pages()) {
			if (!page.DebugOnly) {
				state.Pages.push_back({ UI_TAB_NONE, page.Id, page.Label });
			}
		}
		UIMainOptionsPresenterClass presenter(state);
		std::unique_ptr<UIViewClass> view = UI_Main_Options_View(presenter);

		Check(Rml(*view).Prepare(context), "an options menu with the declared pages prepares");
		view->Show(true);
		context.Update();
		Check(system.Problems == problems, "the declared pages' buttons raise no RmlUi warning or error");

		std::vector<Rml::Element *> buttons = Buttons_Top_Down(Rml(*view).Document());
		bool const listed = buttons.size() == 7 && buttons[5]->GetId() == "page-performance" && buttons[5]->GetInnerRML() == "Performance" && buttons[6]->GetId() == "mainmenu";
		Check(listed, "the options menu lists each declared page between Mods and Main Menu");

		Rml::Element * dialog = Rml(*view).Document()->GetElementById("reveal");
		bool const inside = listed && dialog != nullptr && buttons[6]->GetAbsoluteOffset(Rml::BoxArea::Border).y + buttons[6]->GetBox().GetSize(Rml::BoxArea::Border).y
			<= dialog->GetAbsoluteOffset(Rml::BoxArea::Border).y + dialog->GetBox().GetSize(Rml::BoxArea::Border).y;
		Check(inside, "the menu grows to hold the extra button");

		if (listed) {
			Click(context, buttons[5]);
			presenter.Drain();
		}
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.Choice == UI_MAIN_OPTIONS_PAGE && presenter.Page == "performance", "a declared page's button answers with its page");

		UIMainOptionsPresenterClass stray(state);
		Drive(stray, "page", 5);
		Check(!stray.Result.has_value(), "a page number the menu does not list does nothing");

		view->Release();
		context.Update();
	}
}


// A screen with tabs of its own, as the online lobby has for its conversations.
class OwnTabsPresenterClass : public UIPresenterClass
{
	public:
		virtual void Execute(UIIntent const & intent) override
		{
			if (intent.Name == "tab") {
				Picked = intent.Value;
			}
		}

		virtual void Refresh(void) override {}

		int Picked = -1;
};


/*
 * A page of the tabbed Settings applies as OK does when the player picks another tab, then
 * ends and names the tab. A screen that offers no Settings tabs gets the request itself.
 */
void Test_Settings_Tabs_Presenter(void)
{
	unsigned const all = (1u << UI_TAB_COUNT) - 1;

	{
		OwnTabsPresenterClass presenter;
		Drive(presenter, "tab", 1);
		Check(presenter.Picked == 1 && presenter.Tab_Request == UI_TAB_NONE, "a screen with tabs of its own gets their clicks");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		UIGameControlsPresenterClass presenter(service, state);
		Drive(presenter, "edge", 1);
		Drive(presenter, "tab", UI_TAB_KEYBOARD);
		Check(!presenter.Result.has_value() && presenter.Tab_Request == UI_TAB_NONE && service.Calls.empty(), "a screen that is not a Settings page ignores a tab request");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		UIGameControlsPresenterClass presenter(service, state);
		presenter.Offer_Tabs(all);
		Drive(presenter, "edge", 1);
		Drive(presenter, "tab", UI_TAB_COUNT);
		Drive(presenter, "tab", -1);
		Check(!presenter.Result.has_value() && presenter.Tab_Request == UI_TAB_NONE, "a tab that does not exist is ignored");
		Drive(presenter, "tab", UI_TAB_AUDIO);
		Check(!presenter.Result.has_value() && presenter.Tab_Request == UI_TAB_AUDIO, "another tab names itself and leaves the page open");
		Drive(presenter, "tab", UI_TAB_GAME);
		Check(!presenter.Result.has_value() && presenter.Tab_Request == UI_TAB_GAME, "the tab on show is named like any other; the host leaves it open");
		Check(service.Calls.empty(), "a tab request applies nothing; the edits wait for OK or Cancel");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state;
		UIGameControlsPresenterClass presenter(service, state);
		presenter.Offer_Tabs((1u << UI_TAB_GAME) | (1u << UI_TAB_KEYBOARD));
		Drive(presenter, "tab", UI_TAB_MODS);
		Check(!presenter.Result.has_value() && presenter.Tab_Request == UI_TAB_NONE, "a tab the bar does not offer is ignored");
	}

	{
		RecordingModsServiceClass service;
		service.Writable = false;
		UIModsPresenterClass presenter(service, Mods_Fixture());
		presenter.Offer_Tabs(all);
		Drive(presenter, "toggle", presenter.State.Rows[0].Id);
		Drive(presenter, "tab", UI_TAB_GAME);
		Check(!presenter.Result.has_value() && presenter.Tab_Request == UI_TAB_GAME, "a page that cannot save still hands its edits to the next tab");
	}

	{
		RecordingModsServiceClass service;
		UIModsPresenterClass presenter(service, Mods_Fixture());
		presenter.Offer_Tabs(all);
		Drive(presenter, "cancel");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && presenter.Tab_Request == UI_TAB_NONE, "Back leaves the Settings and asks for no tab");
	}
}


/*
 * The tab bar is built from one list: the built-in tabs in their order, then a tab for each declared page,
 * each button asking for its own tab. No menu style's frame holds buttons of its own.
 */
void Test_Settings_Tab_Buttons(void)
{
	struct { char const * Name; int Tab; } const builtin[] = {
		{ "game", UI_TAB_GAME }, { "display", UI_TAB_DISPLAY }, { "graphics", UI_TAB_GRAPHICS }, { "interface", UI_TAB_INTERFACE }, { "audio", UI_TAB_AUDIO },
		{ "keyboard", UI_TAB_KEYBOARD }, { "accessibility", UI_TAB_ACCESSIBILITY },
	};

	std::vector<UISettingsTabEntry> const bar = UI_Settings_Tab_Bar(Option_Setting_Pages(), ~0u);
	bool listed = bar.size() == std::size(builtin) + Option_Setting_Pages().size() + 1;
	for (std::size_t index = 0; listed && index < std::size(builtin); index++) {
		listed = bar[index].Name == builtin[index].Name && bar[index].Tab == builtin[index].Tab;
	}
	Check(listed, "the tab bar lists the built-in tabs first, in their order, with their own numbers");

	bool const performance = bar.size() > std::size(builtin) && bar[std::size(builtin)].Name == "performance"
		&& bar[std::size(builtin)].Label == "Performance" && bar[std::size(builtin)].Tab == UI_Settings_Declared_Tab(0);
	Check(performance, "the declared Performance page follows them as a tab of its own");
	Check(bar.back().Name == "mods" && bar.back().Tab == UI_TAB_MODS && bar[bar.size() - 2].Name == "debug" && bar[bar.size() - 3].Name == "performance", "the Mods tab comes last, after the Debug tab and the Performance tab");

	unsigned const offered = UI_Tab_Bit(UI_TAB_GAME) | UI_Tab_Bit(UI_TAB_AUDIO) | UI_Tab_Bit(UI_Settings_Declared_Tab(0));
	std::vector<UISettingsTabEntry> const some = UI_Settings_Tab_Bar(Option_Setting_Pages(), offered);
	Check(some.size() == 3 && some[0].Tab == UI_TAB_GAME && some[1].Tab == UI_TAB_AUDIO && some[2].Name == "performance", "a bar holds only the tabs offered");

	bool debug_only = false;
	for (UISettingsTabEntry const & entry : bar) {
		debug_only = debug_only || (entry.Name == "debug" && entry.DebugOnly);
		Check(entry.Name == "debug" || !entry.DebugOnly, "only the Debug tab is marked for Debug mode");
	}
	Check(debug_only, "the Debug tab is marked to show only in Debug mode");

	std::vector<std::string> debug_labels;
	for (UISettingRow const & row : UI_Setting_Rows(Option_Settings(), "debug", [](Setting<OptionsClass> const & setting) { return(setting.Default); })) {
		if (row.Kind == UISettingRowKind::SWITCH) {
			debug_labels.push_back(row.Label);
		}
	}
	for (char const * label : { "Defense range", "Combat units first", "Flat placement grid", "Support powers tab",
			"Cameo label plates", "Sort sidebar", "Original game speeds", "Battle background", "Modern sound mix", "Background playback" }) {
		Check(std::find(debug_labels.begin(), debug_labels.end(), label) != debug_labels.end(), (std::string("the Debug page holds ") + label).c_str());
	}

	std::vector<SettingPage> const many(40, SettingPage{ "page", "Page" });
	Check(UI_Settings_Tab_Bar(many, ~0u).size() == 32, "a declared page past the 32 tabs a mask holds is left out");

	std::filesystem::path const shipped(OPENTS_UI_DIR);
	for (char const * style : { "modern", "classic" }) {
		std::ifstream file(shipped / "themes" / style / "dialog.rml");
		std::string const text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		Check(text.find("class=\"tab\"") == std::string::npos, (std::string("the ") + style + " frame holds no tab buttons of its own").c_str());
	}
}

/*
 * A page joined to the Settings marks its document, opens without the slide, and moves between
 * the tabs from the keyboard: Ctrl+Tab and Ctrl+Page Up/Down, skipping tabs the bar does not offer.
 */
void Test_Settings_Tabs_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int const problems = system.Problems;

	RecordingGameControlsServiceClass service;
	int const declared = UI_Settings_Declared_Tab(0);
	unsigned const settings_tabs = UI_Tab_Bit(UI_TAB_GAME) | UI_Tab_Bit(UI_TAB_AUDIO) | UI_Tab_Bit(UI_TAB_KEYBOARD) | UI_Tab_Bit(declared);
	std::vector<UISettingsTabEntry> const bar = UI_Settings_Tab_Bar(Option_Setting_Pages(), settings_tabs);
	UIGameControlsPresenterClass presenter(service, Game_Controls_Fixture());
	presenter.Offer_Tabs(settings_tabs);
	std::unique_ptr<UIViewClass> view = UI_Game_Controls_View(presenter);
	view->Set_Tab(UI_TAB_GAME, bar);

	Check(Rml(*view).Prepare(context), "a Settings page prepares");
	view->Show(true);
	context.Update();

	Rml::ElementDocument * document = Rml(*view).Document();
	Check(document->IsClassSet("settings") && document->IsClassSet("tab-game"), "a Settings page marks its document with the page's tab");
	Check(view->Reveal_Width() == 0.0f, "a Settings page does not slide open");

	Press(context, Rml::Input::KI_TAB, Rml::Input::KM_CTRL);
	presenter.Drain();
	Check(!presenter.Result.has_value() && presenter.Tab_Request == UI_TAB_AUDIO, "Ctrl+Tab moves to the next tab the bar offers");
	view->Release();
	context.Update();

	UIGameControlsPresenterClass back(service, Game_Controls_Fixture());
	back.Offer_Tabs(settings_tabs);
	std::unique_ptr<UIViewClass> second = UI_Game_Controls_View(back);
	second->Set_Tab(UI_TAB_GAME, bar);
	Check(Rml(*second).Prepare(context), "a second Settings page prepares");
	second->Show(true);
	context.Update();

	Press(context, Rml::Input::KI_PRIOR, Rml::Input::KM_CTRL);
	back.Drain();
	Check(!back.Result.has_value() && back.Tab_Request == declared, "Ctrl+Page Up wraps round to the last tab, a declared page's");

	// The shared frame has no tab bar, so the test gives the page one; the host fills it on the next Set_Tab.
	Rml::ElementDocument * page = Rml(*second).Document();
	Rml::ElementPtr holder = page->CreateElement("div");
	holder->SetId("tabs");
	Rml::Element * tabs = page->AppendChild(std::move(holder));
	second->Set_Tab(UI_TAB_AUDIO, bar);
	context.Update();
	bool built = tabs->GetNumChildren() == 4;
	for (int index = 0; built && index < 4; index++) {
		built = tabs->GetChild(index)->GetId() == "tab-" + bar[index].Name && tabs->GetChild(index)->GetInnerRML() == bar[index].Label
			&& tabs->GetChild(index)->IsClassSet("active") == (bar[index].Tab == UI_TAB_AUDIO);
	}
	Check(built, "the tab bar has a button for each offered tab, in order, and lights the tab on show");
	Check(page->IsClassSet("tab-audio") && !page->IsClassSet("tab-game"), "a page moved to another tab carries only that tab's class");

	Rml::Element * performance = page->GetElementById("tab-performance");
	if (performance != nullptr) {
		performance->DispatchEvent(Rml::EventId::Click, Rml::Dictionary());
		back.Tab_Request = UI_TAB_NONE;
		back.Drain();
	}
	Check(performance != nullptr && back.Tab_Request == declared, "the declared page's tab button asks for its tab");

	second->Set_Tab(UI_TAB_GAME, bar);
	Check(tabs->GetNumChildren() == 4 && tabs->GetChild(0)->IsClassSet("active"), "a later tab change keeps the buttons and moves the light");
	second->Release();
	context.Update();

	UIGameControlsPresenterClass plain(service, Game_Controls_Fixture());
	std::unique_ptr<UIViewClass> loose = UI_Game_Controls_View(plain);
	Check(Rml(*loose).Prepare(context), "a screen opened on its own prepares");
	loose->Show(true);
	context.Update();
	Press(context, Rml::Input::KI_TAB, Rml::Input::KM_CTRL);
	plain.Drain();
	Check(!Rml(*loose).Document()->IsClassSet("settings") && !plain.Result.has_value(), "a screen opened on its own has no tabs and ignores Ctrl+Tab");
	loose->Release();
	context.Update();

	Check(system.Problems == problems, "the Settings pages raise no RmlUi warning or error");
}


class RecordingClassicOptionsPartsClass
{
	public:
		RecordingGameControlsServiceClass Game;
		RecordingSoundServiceClass Sound;
		RecordingDisplayServiceClass Display;
};


UIClassicOptionsPresenterClass Classic_Options_Presenter(RecordingClassicOptionsPartsClass & parts)
{
	UISoundState sound;
	sound.Score = 4;
	sound.Sound = 5;
	sound.Voice = 6;
	sound.Unit = 5;
	sound.Movie = 9;
	sound.Enabled = true;
	return(UIClassicOptionsPresenterClass(parts.Game, Game_Controls_Fixture(), parts.Sound, sound, parts.Display, Display_Fixture()));
}


void Drive(UIClassicOptionsPresenterClass & presenter, char const * name, int value = 0)
{
	UIIntent intent;
	intent.Name = name;
	intent.Value = value;
	presenter.Queue(intent);
	presenter.Drain();
}


void Test_Classic_Options_Presenter(void)
{
	{
		RecordingClassicOptionsPartsClass parts;
		UIClassicOptionsPresenterClass presenter = Classic_Options_Presenter(parts);

		Drive(presenter, "detail", 0);
		Drive(presenter, "scroll", 3);
		Drive(presenter, "tooltips", 0);
		Drive(presenter, "select", 2);
		Drive(presenter, "scale", 3);
		Check(presenter.Game.State.Detail == 0 && presenter.Game.State.Scroll == 3 && !presenter.Game.State.ToolTips, "the game controls take their intents");
		Check(presenter.Display.State.Selected == 2 && presenter.Display.State.Scale == 3, "the display presenter takes the resolution and the scale");
		Check(parts.Game.Calls.empty() && parts.Display.Calls.empty() && !presenter.Result.has_value(), "nothing is applied until OK");

		Drive(presenter, "music", 7);
		Check(parts.Sound.Joined() == "score 0.7 feedback", "a volume is heard as it moves");
		parts.Sound.Calls.clear();

		Drive(presenter, "ok");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.Next == UIClassicOptionsPresenterClass::NEXT_NONE, "OK accepts and goes nowhere else");
		Check(parts.Game.Joined().find("detail 0") != std::string::npos && parts.Game.Joined().find("tooltips off") != std::string::npos && parts.Game.Joined().find("scroll 3") != std::string::npos && parts.Game.Calls.back() == "save", "OK applies and saves the game settings");
		Check(parts.Sound.Joined() == "master 1.0; score 0.7; sound 0.5; voice 0.6; unit 0.5; movie 0.9", "OK sets the volumes without feedback");
		Check(parts.Display.Calls.back() == "scale 20" && presenter.Display.Picked.has_value() && presenter.Display.Picked->Width == 1920, "OK applies the scale and picks the mode");
	}

	{
		RecordingClassicOptionsPartsClass parts;
		UIClassicOptionsPresenterClass presenter = Classic_Options_Presenter(parts);

		Drive(presenter, "detail", 0);
		Drive(presenter, "hidden", 1);
		Drive(presenter, "stretch", 1);
		Drive(presenter, "select", 0);
		Drive(presenter, "music", 9);
		Drive(presenter, "sfx", 1);
		Drive(presenter, "unit", 2);
		Drive(presenter, "movie", 1);
		parts.Sound.Calls.clear();

		Drive(presenter, "cancel");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED, "Cancel closes the page");
		Check(parts.Game.Calls.empty() && parts.Display.Calls.empty() && !presenter.Display.Picked.has_value(), "Cancel applies no game or display setting");
		Check(parts.Sound.Joined() == "score 0.4; sound 0.5; unit 0.5; movie 0.9", "Cancel puts the moved volumes back without feedback");
	}

	{
		RecordingClassicOptionsPartsClass parts;
		UIClassicOptionsPresenterClass presenter = Classic_Options_Presenter(parts);
		Drive(presenter, "lines", 0);
		Drive(presenter, "keyboard");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.Next == UIClassicOptionsPresenterClass::NEXT_KEYBOARD, "the Keyboard button applies the page and names the keyboard screen next");
		Check(parts.Game.Joined().find("lines off") != std::string::npos, "the Keyboard button keeps what was set");
	}

	{
		RecordingClassicOptionsPartsClass parts;
		UIClassicOptionsPresenterClass presenter = Classic_Options_Presenter(parts);
		Drive(presenter, "mods");
		Check(presenter.Result.has_value() && presenter.Next == UIClassicOptionsPresenterClass::NEXT_MODS, "the Mods button names the mods screen next");
	}

	{
		RecordingClassicOptionsPartsClass parts;
		UIClassicOptionsPresenterClass presenter = Classic_Options_Presenter(parts);
		Drive(presenter, "settings");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.Next == UIClassicOptionsPresenterClass::NEXT_SETTINGS, "the More settings button applies the page and names the tabbed settings next");
	}
}


void Test_Classic_Options_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	RecordingClassicOptionsPartsClass parts;
	UIClassicOptionsPresenterClass presenter = Classic_Options_Presenter(parts);
	presenter.Labels.Display = "Display Options";
	std::unique_ptr<UIViewClass> view = UI_Classic_Options_View(presenter);

	Check(Rml(*view).Prepare(context), "the classic options view prepares against the test context");
	view->Show(true);
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the classic options page raises no RmlUi warning or error");

	Rml::ElementDocument * document = Rml(*view).Document();
	char const * const ids[] = { "detail", "difficulty", "scroll", "music", "sfx", "voice", "unit", "movie", "tooltips", "lines", "hidden", "modes", "keyboard", "mods", "ok", "cancel", "scale" };
	for (char const * id : ids) {
		Check(document != nullptr && document->GetElementById(id) != nullptr, (std::string("the classic options page has ") + id).c_str());
	}

	Check(document != nullptr && document->GetElementById("cameo") == nullptr && document->GetElementById("switch-cameo") == nullptr, "the classic options page has no cameo names switch");

	std::vector<Rml::Element *> rows = Visible_Rows(document, "modes");
	Check(rows.size() == 3 && rows[1]->IsClassSet("selected"), "the page lists the resolutions with the current one selected");

	Rml::Element * lines = document != nullptr ? document->GetElementById("lines") : nullptr;
	if (lines != nullptr) {
		Click(context, lines);
		presenter.Drain();
		Check(presenter.Game.State.ActionLines && parts.Game.Calls.empty(), "a check box changes the page's state and applies nothing");
	}

	Rml::Element * ok = document != nullptr ? document->GetElementById("footer-ok") : nullptr;
	if (ok != nullptr) {
		Click(context, ok);
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED, "the OK button accepts the page");
	}

	view->Release();
	context.Update();
	Check(system.Problems == problems, "closing the classic options page raises no RmlUi warning or error");
}


Rml::Element * Mod_Row_Part(Rml::Element * row, char const * part)
{
	Rml::ElementList found;
	if (row != nullptr) {
		row->GetElementsByClassName(found, part);
	}
	return(found.empty() ? nullptr : found[0]);
}


void Test_Movies_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	UIMoviesState state;
	state.Title = "Select Movie";
	state.PlayCaption = "Play Movie";
	state.BackCaption = "Back";
	state.Rows.push_back(UIMovieRow{"Intro Movie", "A00_F00E.BIK"});
	state.Rows.push_back(UIMovieRow{"Operation: Time Shift", "S01_F00e.BIK"});
	state.Rows.push_back(UIMovieRow{"Soviet Victory", "S08_F00e.BIK"});

	UIMoviesPresenterClass presenter(state);
	std::unique_ptr<UIViewClass> view = UI_Movies_View(presenter);

	Check(Rml(*view).Prepare(context), "the movies view prepares against the test context");
	view->Show(true);
	view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the movies screen raises no RmlUi warning or error");

	Rml::ElementDocument * document = Rml(*view).Document();
	std::vector<Rml::Element *> rows = Visible_Rows(document, "movies");
	Check(rows.size() == 3 && rows[0]->IsClassSet("selected") && rows[0]->GetInnerRML() == "Intro Movie", "the screen lists each movie by name with the first selected");

	if (rows.size() == 3) {
		Click(context, rows[1]);
		presenter.Drain();
		Check(!presenter.Result.has_value() && presenter.State.Selected == 1, "clicking a row selects it without playing it");

		Rml::Element * play = document->GetElementById("play");
		Click(context, play);
		presenter.Drain();
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.State.Selected == 1, "Play accepts the screen with the row that was picked");
	}

	UIMoviesPresenterClass entered(state);
	Drive(entered, "ok");
	Check(entered.Result.has_value() && *entered.Result == UI_RESULT_ACCEPTED, "Enter plays the picked movie");

	UIMoviesPresenterClass back(state);
	Drive(back, "cancel");
	Check(back.Result.has_value() && *back.Result == UI_RESULT_CANCELLED, "Back leaves the list without a movie");

	UIMoviesPresenterClass empty(UIMoviesState{});
	Drive(empty, "play");
	Check(!empty.Result.has_value(), "an empty list cannot be played");

	view->Release();
	context.Update();
}


void Test_Mods_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	{
		RecordingModsServiceClass service;
		UIModsPresenterClass presenter(service, Mods_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Mods_View(presenter);

		Check(Rml(*view).Prepare(context), "the mods view prepares against the test context");
		view->Show(true);
		view->Sync();
		context.Update();
		context.Render();
		Check(system.Problems == problems, "the mods screen raises no RmlUi warning or error");

		Rml::ElementDocument * document = Rml(*view).Document();
		std::vector<Rml::Element *> rows = Visible_Rows(document, "mods");
		Check(rows.size() == 5, "the mods screen lists one row per mod");
		if (rows.size() == 5) {
			Rml::Element * name = Mod_Row_Part(rows[0], "name");
			Rml::Element * place = Mod_Row_Part(rows[0], "place");
			Rml::Element * note = Mod_Row_Part(rows[2], "note");
			Check(rows[0]->GetId() == "mod-HighTech" && rows[0]->IsClassSet("selected"), "a row carries its mod's id and the first starts selected");
			Check(name != nullptr && name->GetInnerRML() == "High Tech" && place != nullptr && place->GetInnerRML() == "1", "a row shows its mod's name and place");
			Check(note != nullptr && note->GetInnerRML() == "Command line", "and what holds it on");

			Rml::Element * list = document->GetElementById("mods");
			float right = (list != nullptr) ? list->GetAbsoluteOffset(Rml::BoxArea::Border).x + list->GetBox().GetSize(Rml::BoxArea::Border).x : 0.0f;
			Check(note != nullptr && note->GetAbsoluteOffset(Rml::BoxArea::Border).x + note->GetBox().GetSize(Rml::BoxArea::Border).x <= right, "the note fits inside the list");
		}

		Rml::Element * tech = document->GetElementById("mod-HighTech-on");
		Rml::Element * maps = document->GetElementById("mod-MapPack-on");
		Rml::Element * extra = document->GetElementById("mod-Extra-on");
		Check(tech != nullptr && tech->HasAttribute("checked") && !tech->HasAttribute("disabled"), "a listed mod's box is ticked and live");
		Check(maps != nullptr && maps->HasAttribute("checked") && maps->HasAttribute("disabled"), "a command line mod's box is ticked and disabled");
		Check(extra != nullptr && !extra->HasAttribute("checked"), "a mod that is off has an empty box");

		Rml::Element * description = document->GetElementById("description");
		Rml::Element * folder = document->GetElementById("folder");
		Rml::Element * status = document->GetElementById("status");
		Check(description != nullptr && description->GetInnerRML() == "Adds a laser tank." && folder != nullptr && folder->GetInnerRML() == "D:\\Game\\Mods\\HighTech\\", "the selected mod's description and folder show");
		Check(status != nullptr && status->GetInnerRML() == ModsHint, "the status line says how the order and a restart work");

		if (extra != nullptr) {
			Click(context, extra);
			presenter.Drain();
			view->Sync();
			context.Update();
			rows = Visible_Rows(document, "mods");
			Check(presenter.Choice.List() == "HighTech,Gone,Extra" && presenter.State.Selected == 4, "a click on a box turns the mod on and selects it");
			Check(rows.size() == 5 && rows[2]->GetId() == "mod-Extra" && rows[2]->IsClassSet("selected") && !rows[0]->IsClassSet("selected"), "the row moves to the end of the list and shows selected");
			Rml::Element * ticked = document->GetElementById("mod-Extra-on");
			Check(ticked != nullptr && ticked->HasAttribute("checked") && service.Saved.empty(), "its box shows ticked with nothing saved");
		}

		Rml::Element * toggle = document->GetElementById("toggle");
		Rml::Element * up = document->GetElementById("up");
		Rml::Element * down = document->GetElementById("down");
		Check(toggle != nullptr && toggle->GetInnerRML() == "Turn Off" && !toggle->IsClassSet("disabled"), "the switch button offers to turn the selected mod off");
		Check(up != nullptr && !up->IsClassSet("disabled") && down != nullptr && down->IsClassSet("disabled"), "the last listed mod can move up only");

		if (up != nullptr) {
			Click(context, up);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(presenter.Choice.List() == "HighTech,Extra,Gone", "Move Up moves it");
		}

		rows = Visible_Rows(document, "mods");
		if (rows.size() == 5) {
			Click(context, rows[3]);
			presenter.Drain();
			view->Sync();
			context.Update();
			Check(rows[3]->GetId() == "mod-MapPack" && presenter.State.Selected == 3 && toggle != nullptr && toggle->IsClassSet("disabled") && up->IsClassSet("disabled"), "a click on a command line mod's row selects it with its buttons disabled");
			Check(status != nullptr && status->GetInnerRML().find("command line") != std::string::npos, "and the status line says why");
		}

		Rml::Element * ok = document->GetElementById("ok");
		Rml::Element * cancel = document->GetElementById("cancel");
		Rml::Element * reveal = document->GetElementById("reveal");
		bool level = toggle != nullptr && ok != nullptr && cancel != nullptr && down != nullptr
			&& toggle->GetAbsoluteOffset(Rml::BoxArea::Border).y == cancel->GetAbsoluteOffset(Rml::BoxArea::Border).y
			&& down->GetAbsoluteOffset(Rml::BoxArea::Border).x < ok->GetAbsoluteOffset(Rml::BoxArea::Border).x
			&& ok->GetAbsoluteOffset(Rml::BoxArea::Border).x < cancel->GetAbsoluteOffset(Rml::BoxArea::Border).x;
		Check(level, "the buttons stand in one row with OK and Cancel on the right");

		if (cancel != nullptr && reveal != nullptr) {
			float bottom = cancel->GetAbsoluteOffset(Rml::BoxArea::Border).y + cancel->GetBox().GetSize(Rml::BoxArea::Border).y;
			float frame = reveal->GetAbsoluteOffset(Rml::BoxArea::Border).y + reveal->GetBox().GetSize(Rml::BoxArea::Border).y;
			float edge = reveal->GetAbsoluteOffset(Rml::BoxArea::Border).x + reveal->GetBox().GetSize(Rml::BoxArea::Border).x;
			Check(bottom <= frame - 19.0f, "the buttons keep the dialog's bottom margin");
			Check(cancel->GetAbsoluteOffset(Rml::BoxArea::Border).x + cancel->GetBox().GetSize(Rml::BoxArea::Border).x <= edge - 33.0f, "and Cancel its right margin");
		}

		context.SetDensityIndependentPixelRatio(2.0f);
		context.Update();
		Check(reveal != nullptr && reveal->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(1320.0f, 924.0f), "the dialog is twice the size at twice the ratio");
		context.SetDensityIndependentPixelRatio(1.0f);
		context.Update();

		if (ok != nullptr) {
			Click(context, ok);
			presenter.Drain();
			Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.Saved && service.Saved == std::vector<std::string>{ "HighTech,Extra,Gone" }, "OK saves the list");
		}

		view->Release();
		context.Update();
	}

	{
		RecordingModsServiceClass service;
		UIModsPresenterClass presenter(service, Mods_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Mods_View(presenter);

		Check(Rml(*view).Prepare(context), "a second mods view prepares");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::Element * tech = Rml(*view).Document()->GetElementById("mod-HighTech-on");
		if (tech != nullptr) {
			Click(context, tech);
			presenter.Drain();
		}

		context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
		context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
		context.Update();
		presenter.Drain();
		Check(presenter.Choice.List() == "Gone" && presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && service.Saved.empty(), "Escape leaves the mods screen with nothing saved");

		view->Release();
		context.Update();
	}
}


void Test_Wait_Box_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	{
		UIWaitBoxPresenterClass presenter("Mission saving - Please Wait...", false);
		std::unique_ptr<UIViewClass> view = UI_Wait_Box_View(presenter);

		Check(Rml(*view).Prepare(context), "the wait box view prepares against the test context");
		view->Show(false);
		context.Update();
		context.Render();
		Check(system.Problems == problems, "the wait box raises no RmlUi warning or error");

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * text = document->GetElementById("text");
		Check(text != nullptr && text->GetInnerRML() == "Mission saving - Please Wait...", "the wait box shows its text");

		Rml::Element * hidden = document->GetElementById("bar");
		Check(hidden != nullptr && hidden->GetComputedValues().display() == Rml::Style::Display::None, "a wait box without a bar hides it");

		presenter.Text = "Loading in 3 seconds...";
		view->Sync();
		context.Update();
		Check(text != nullptr && text->GetInnerRML() == "Loading in 3 seconds...", "the wait box text follows the presenter");

		view->Release();
		context.Update();
	}

	{
		UIWaitBoxPresenterClass presenter("Working - Please Wait", true);
		presenter.Set_Fraction(0.5);
		std::unique_ptr<UIViewClass> view = UI_Wait_Box_View(presenter);

		Check(Rml(*view).Prepare(context), "a wait box with a bar prepares");
		view->Show(false);
		context.Update();

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * fill = document->GetElementById("bar");
		Check(fill != nullptr && fill->IsVisible(), "a wait box with a bar shows one");

		Rml::ElementProgress * progress = rmlui_dynamic_cast<Rml::ElementProgress *>(fill);
		Check(progress != nullptr && std::fabs(progress->GetValue() - 50.0f) < 0.01f, "the fill stands at fifty at fifty percent");

		presenter.Set_Fraction(1.5);
		view->Sync();
		context.Update();
		Check(presenter.Percent == 100 && progress != nullptr && std::fabs(progress->GetValue() - 100.0f) < 0.01f, "the fraction clamps to a full bar");

		view->Release();
		context.Update();
	}
}


class RecordingScenarioServiceClass : public UIScenarioServiceClass
{
	public:
		int Asked = 0;
		int Row = -1;

		int Generated = 0;
		int Made = -1;

		virtual void Preview(int index, UIMapPreviewImage & image) override
		{
			Asked++;
			Row = index;
			image.Width = 2;
			image.Height = 2;
			image.Pixels.assign(2 * 2 * 4, 128);
			image.Generation++;
		}

		virtual void Read(UIScenarioState &) override
		{
		}

		virtual int Random(void) override
		{
			Generated++;
			return(Made);
		}

		std::string Starred;
		virtual void Set_Favorite(std::string const & file, bool starred) override
		{
			Starred = file + (starred ? " on" : " off");
		}

		int Opened = 0;
		virtual void Open_Folder(void) override
		{
			Opened++;
		}

		// Reads one map a pass, as three players.
		virtual bool Read_Players(UIScenarioState & state) override
		{
			for (std::size_t index = 0; index < state.Entries.size(); index++) {
				if (state.Entries[index].Players == UI_SCENARIO_PLAYERS_UNREAD) {
					state.Entries[index].Players = 3;
					return(index + 1 == state.Entries.size());
				}
			}
			return(false);
		}
};


void Test_Scenario_Unread(void)
{
	RecordingScenarioServiceClass service;
	UIScenarioState state;
	for (char const * label : {"Alamo", "Dustbowl"}) {
		UIScenarioEntry entry;
		entry.Label = label;
		entry.Players = UI_SCENARIO_PLAYERS_UNREAD;
		state.Entries.push_back(entry);
	}
	UIScenarioPresenterClass presenter(service, std::move(state));
	Check(presenter.State.Rows.size() == 2 && presenter.State.Rows[1].Count == "..." && presenter.State.Counts.size() == 1,
		"the map list opens before the maps' player counts are read");
	presenter.Refresh();
	Check(presenter.State.Rows[0].Count == "...", "the list waits for the last count");
	presenter.Refresh();
	Check(presenter.State.Rows[1].Count == "3 players" && presenter.State.Counts.size() == 2, "the counts and the player filter follow once they are read");
	unsigned const generation = presenter.State.Generation;
	presenter.Refresh();
	Check(presenter.State.Generation == generation, "a list with every count read stays as it is");
}


void Test_Scenario_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	RecordingScenarioServiceClass service;
	UIScenarioState state;
	for (int index = 0; index < 4; index++) {
		UIScenarioEntry entry;
		entry.Label = "Map " + std::to_string(index + 1);
		state.Entries.push_back(entry);
	}

	UIScenarioPresenterClass presenter(service, std::move(state));
	std::unique_ptr<UIViewClass> view = UI_Scenario_View(presenter);

	Check(Rml(*view).Prepare(context), "the map view prepares against the test context");
	view->Show(false);
	view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the map dialog raises no RmlUi warning or error");

	Rml::ElementDocument * document = Rml(*view).Document();
	Rml::Element * dialog = document->GetElementById("reveal");
	Check(dialog != nullptr && dialog->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(620.0f, 412.0f), "the map dialog is the size its template comes to");

	Rml::Element * maps = document->GetElementById("maps");
	Check(maps != nullptr && maps->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(330.0f, 232.0f), "the mission list is its template's rect, frame and all");

	Check(rmlui_dynamic_cast<UIRmlSurfaceElementClass *>(document->GetElementById("preview")) != nullptr, "the map dialog holds a surface for the preview");

	Drive(presenter, "select", 2);
	Check(presenter.State.Selected == 2 && service.Asked == 1 && service.Row == 2, "moving the highlight asks the engine for that map's picture");
	Drive(presenter, "select", 2);
	Check(service.Asked == 1, "and standing still asks for nothing");
	Drive(presenter, "select", 9);
	Check(presenter.State.Selected == 2 && service.Asked == 1, "a row the list does not hold is ignored");

	service.Made = 3;
	Drive(presenter, "random");
	Check(!presenter.Result.has_value() && service.Generated == 1, "the generator button runs the generator over the dialog, which stays open");
	Check(presenter.State.Selected == 3 && service.Row == 3, "and the dialog takes the map it made, with its picture");

	Drive(presenter, "folder");
	Check(!presenter.Result.has_value() && service.Opened == 1, "Open Maps Folder asks for the folder and the dialog stays open");

	view->Release();
	context.Update();
}


void Test_Scenario_Duplicates(void)
{
	struct Map { char const * Label; char const * File; };
	static Map const maps[] = {
		{"The Alamo (2)", "XMP29U2.MAP"},
		{"Dustbowl (2)", "XDustbowl.MAP"},
		{"The Alamo (2)", "XMP29MW.MAP"},
		{"Dustbowl (2)", "xdustbowl.map"},
		{"Ice Age", "ICE.MAP"},
	};

	RecordingScenarioServiceClass service;
	UIScenarioState state;
	for (Map const & map : maps) {
		UIScenarioEntry entry;
		entry.Label = map.Label;
		entry.File = map.File;
		entry.Players = 2;
		state.Entries.push_back(entry);
	}
	state.Selected = 3;

	UIScenarioPresenterClass presenter(service, std::move(state));
	std::string text;
	for (UIScenarioRow const & row : presenter.State.Rows) {
		text += row.Label + "|";
	}
	Check(text == "Dustbowl (2)|Ice Age|The Alamo (2) (XMP29MW)|The Alamo (2) (XMP29U2)|", "a file listed twice shows once, and two files with one name show their file names");
	Check(presenter.State.Selected == 1, "a highlight on the second listing of a file moves to its first");
	Check(presenter.State.Summary == "4 maps", "the summary counts files, not listings");
}


void Test_Scenario_Favorites(void)
{
	struct Map { char const * Label; char const * File; bool Favorite; int Recent; };
	static Map const maps[] = {
		{"Alamo", "A.MAP", false, 2},
		{"Dustbowl", "D.MAP", true, 0},
		{"Ice Age", "I.MAP", true, 1},
		{"Zebra", "Z.MAP", false, 0},
	};

	RecordingScenarioServiceClass service;
	UIScenarioState state;
	state.FavoritesOn = true;
	for (Map const & map : maps) {
		UIScenarioEntry entry;
		entry.Label = map.Label;
		entry.File = map.File;
		entry.Players = 2;
		entry.Favorite = map.Favorite;
		entry.Recent = map.Recent;
		state.Entries.push_back(entry);
	}

	auto const labels = [](UIScenarioPresenterClass const & presenter) {
		std::string text;
		for (UIScenarioRow const & row : presenter.State.Rows) {
			text += row.Label + "|";
		}
		return(text);
	};

	UIScenarioPresenterClass presenter(service, std::move(state));
	Check(labels(presenter) == "Alamo|Dustbowl|Ice Age|Zebra|", "the All maps view lists every map");
	presenter.Execute(UIIntent{"view", UI_SCENARIO_VIEW_FAVORITES, ""});
	Check(labels(presenter) == "Dustbowl|Ice Age|", "the Favourites view lists the starred maps");
	presenter.Execute(UIIntent{"view", UI_SCENARIO_VIEW_RECENT, ""});
	Check(labels(presenter) == "Ice Age|Alamo|", "the Recent view lists the played maps, newest first");
	presenter.Execute(UIIntent{"view", UI_SCENARIO_VIEW_ALL, ""});
	presenter.Execute(UIIntent{"star", 3, ""});
	Check(service.Starred == "Z.MAP on" && presenter.State.Rows[3].Favorite, "a click on a star stars the map and tells the service");
	presenter.Execute(UIIntent{"view", UI_SCENARIO_VIEW_FAVORITES, ""});
	Check(labels(presenter) == "Dustbowl|Ice Age|Zebra|", "the new favourite joins the Favourites view");
	presenter.Execute(UIIntent{"star", 1, ""});
	Check(service.Starred == "D.MAP off" && labels(presenter) == "Ice Age|Zebra|", "a map whose star is taken away leaves the Favourites view");

	UIScenarioState plain;
	UIScenarioEntry entry;
	entry.Label = "Alamo";
	entry.File = "A.MAP";
	plain.Entries.push_back(entry);
	UIScenarioPresenterClass off(service, std::move(plain));
	off.Execute(UIIntent{"star", 0, ""});
	off.Execute(UIIntent{"view", UI_SCENARIO_VIEW_FAVORITES, ""});
	Check(!off.State.Entries[0].Favorite && off.State.Rows.size() == 1, "with the feature off a star and a view change do nothing");
}


void Test_Scenario_List(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	struct Map { char const * Label; char const * File; int Players; };
	static Map const maps[] = {
		{"Zebra Crossing", "XMP05.MAP", 4},
		{"Map 10", "XMP10.MAP", 2},
		{"alpha", "BETA.MAP", 8},
		{"Map 2", "XMP02.MAP", 2},
		{"Ghost Town", "UNKNOWN.MAP", 0},
		{"Dune Patrol (4)", "DUNE.MAP", 4},
	};

	RecordingScenarioServiceClass service;
	UIScenarioState state;
	for (Map const & map : maps) {
		UIScenarioEntry entry;
		entry.Label = map.Label;
		entry.File = map.File;
		entry.Players = map.Players;
		state.Entries.push_back(entry);
	}
	state.Selected = 3;

	UIScenarioPresenterClass presenter(service, std::move(state));
	auto labels = [&]() {
		std::string text;
		for (UIScenarioRow const & row : presenter.State.Rows) {
			text += row.Label + "|";
		}
		return(text);
	};

	Check(labels() == "alpha|Dune Patrol (4)|Ghost Town|Map 2|Map 10|Zebra Crossing|", "the list starts in name order, ignoring case, with numbers by value");
	Check(presenter.State.Selected == 3 && service.Asked == 0, "the map that was highlighted stays highlighted when the list opens");
	Check(presenter.State.Summary == "6 maps", "the summary counts every map when nothing is filtered");
	Check(presenter.State.Counts.size() == 4 && presenter.State.Counts[0].Value == 0 && presenter.State.Counts[1].Value == 2
		&& presenter.State.Counts[3].Value == 8, "the player count choices are Any number and each count a map has");

	Drive(presenter, "order", UI_SCENARIO_ORDER_PLAYERS);
	Check(labels() == "Map 2|Map 10|Dune Patrol (4)|Zebra Crossing|alpha|Ghost Town|", "ordered by players, maps with fewer starts come first and an unknown count last");

	Drive(presenter, "order", UI_SCENARIO_ORDER_NAME);
	Drive(presenter, "players", 4);
	Check(labels() == "Dune Patrol (4)|Zebra Crossing|", "the player count filter keeps maps with exactly that many starts");
	Check(presenter.State.Selected == 5 && service.Row == 5, "a highlighted map the filter hides gives way to the first row, with its picture");
	Check(presenter.State.Summary == "Showing 2 of 6 maps", "the summary says how many maps show");
	Drive(presenter, "players", 0);

	Drive(presenter, "search", 0, "ZEBRA");
	Check(labels() == "Zebra Crossing|", "the search ignores case");
	Drive(presenter, "search", 0, "xmp10");
	Check(labels() == "Map 10|", "the search also matches the file name");
	Drive(presenter, "search", 0, "map 2");
	Check(labels() == "Map 2|", "every word of the search must match");
	Drive(presenter, "search", 0, "nothing here");
	Check(presenter.State.Rows.empty(), "a search with no match leaves an empty list");
	Drive(presenter, "ok");
	Check(!presenter.Result.has_value(), "and OK does nothing then");
	Drive(presenter, "search", 0, "");

	Drive(presenter, "select", 0);
	Drive(presenter, "step", 1);
	Check(presenter.State.Selected == 0, "stepping down from the last row stays on it");
	Drive(presenter, "step", -2);
	Check(presenter.State.Selected == 3, "stepping up goes by rows of the list as shown");
	Drive(presenter, "step", -100);
	Check(presenter.State.Selected == 2, "a long step stops at the first row");

	Drive(presenter, "search", 0, "dune");
	Drive(presenter, "ok");
	Check(presenter.Choice == UI_SCENARIO_ACCEPT && presenter.State.Selected == 5, "OK takes the highlighted map of the filtered list");

	(void)context;
	Check(system.Problems == problems, "the map list raises no RmlUi warning or error");
}


class RecordingNetServiceClass : public UINetLobbyServiceClass
{
	public:
		UINetLobbyState Model;

		int Reads = 0;
		int Games = 0;
		int LastGame = -1;
		std::vector<std::string> Said;
		std::vector<std::string> Kicked;
		int Accepts = 0;
		int OptionCalls = 0;
		UIRoomOptions Options;

		virtual void Read(UINetLobbyState & state) override
		{
			Reads++;
			state.Kind = Model.Kind;
			state.Host = Model.Host;
			state.Answered = Model.Answered;
			state.Games = Model.Games;
			state.Players = Model.Players;
			state.Chat = Model.Chat;
			state.Sides = Model.Sides;
			state.Colors = Model.Colors;
			state.Starts = Model.Starts;
			state.Teams = Model.Teams;
			state.HasTeams = Model.HasTeams;
			state.Computers = Model.Computers;
			state.CanAddComputer = Model.CanAddComputer;
		}

		virtual void Set_Handle(char const *) override {}
		virtual void Select_Game(int index) override { Games++; LastGame = index; }
		virtual void Say(char const * text) override { Said.push_back(text); }
		virtual void Set_Side(int) override {}
		virtual void Set_Color(int, unsigned int) override {}
		virtual void Set_Options(UIRoomOptions const & options) override { OptionCalls++; Options = options; }
		virtual void Set_Computers(std::vector<RoomComputerType> const & computers) override { Model.Computers = computers; }
		virtual void Add_Computer(void) override { Model.Computers.push_back(Model.Computers.empty() ? RoomComputerType() : Model.Computers.back()); }
		virtual void Remove_Computer(int seat) override { Model.Computers.erase(Model.Computers.begin() + seat); }
		int ModePicks = 0;
		int LastMode = -1;
		int RowCalls = 0;
		std::vector<UISettingRow> LastRows;
		virtual void Set_Lobby_Mode(int index) override { ModePicks++; LastMode = index; }
		virtual void Set_Lobby_Rows(std::vector<UISettingRow> const & rows) override { RowCalls++; LastRows = rows; }
		virtual void Kick(std::vector<std::string> const & names) override { Kicked = names; }
		virtual void Accept(void) override { Accepts++; }

		int Picked = 0;
		virtual void Pick_Map(void) override { Picked++; }

		int Joins = 0;
		int Hosts = 0;
		int Starts = 0;
		bool Hostable = false;
		bool Startable = false;
		virtual void Join(void) override { Joins++; }
		virtual void Host(void) override { Hosts++; if (Hostable) { Model.Kind = UI_NET_LOBBY_HOST; } }
		virtual bool Can_Start(void) override { Starts++; return(Startable); }
};


static UINetPlayerRow Net_Player(char const * name)
{
	UINetPlayerRow row;
	row.Name = name;
	row.Color = "#ffd800";
	row.Hint = "GDI";
	return(row);
}


void Test_Game_Options_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	class RecordingGameOptionsServiceClass : public UIGameOptionsServiceClass
	{
		public:
			bool Files = true;

			virtual void Read(UIGameOptionsState & state) override { state.LoadEnabled = Files; state.DeleteEnabled = Files; }
			virtual void Save(void) override {}
			virtual void Delete(void) override { Files = false; }
			virtual bool Load(void) override { return(false); }
			virtual void Show_Players(void) override { Shown++; }
			virtual void Show_Keys(void) override { KeysShown++; }

			int Shown = 0;
			int KeysShown = 0;
	};
	RecordingGameOptionsServiceClass service;

	UIGameOptionsState state;
	state.SpeedNames = { "Slowest", "Fastest" };
	state.SpeedName = "Slowest";
	UIGameOptionsPresenterClass presenter(service, state);
	std::unique_ptr<UIViewClass> view = UI_Game_Options_View(presenter);

	Check(Rml(*view).Prepare(context), "the options menu view prepares against the test context");
	view->Show(true);
	view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the in-game options menu raises no RmlUi warning or error");

	Rml::ElementDocument * document = Rml(*view).Document();
	Rml::Element * load = (document != nullptr) ? document->GetElementById("load") : nullptr;
	Rml::Element * erase = (document != nullptr) ? document->GetElementById("delete") : nullptr;
	Check(load != nullptr && erase != nullptr && !load->IsClassSet("disabled") && !erase->IsClassSet("disabled"), "the menu opens with Load and Delete taking a press");

	Drive(presenter, "delete");
	view->Sync();
	context.Update();
	Check(!presenter.State.LoadEnabled && load != nullptr && erase != nullptr && load->IsClassSet("disabled") && erase->IsClassSet("disabled"), "a delete that leaves no saves takes the presses away on the same pass");

	view->Release();
	context.Update();

	// The menu of an internet match: a button must never reach into the next one, and no text of the second column into the first.
	class MatchServiceClass : public RecordingGameOptionsServiceClass
	{
		public:
			virtual void Read_Match(UIGameOptionsState & state) override { state.Players = { {"Host", "You", "background-color: #ff0000"}, {"Guest", "48 ms", "background-color: #0000ff"} }; }
	};
	MatchServiceClass match_service;
	UIGameOptionsState match;
	match.Solo = false;
	match.Internet = true;
	match.SpeedNames = { "Slowest", "Fastest" };
	match.ConnectionName = "Fast (auto)";
	match.AbortCaption = "Leave Match";
	match.ResumeCaption = "Resume Match";
	UIGameOptionsPresenterClass match_presenter(match_service, match);
	std::unique_ptr<UIViewClass> match_view = UI_Game_Options_View(match_presenter);
	Check(Rml(*match_view).Prepare(context), "the match menu prepares against the test context");
	match_view->Show(true);
	match_presenter.State.Speed = 1;
	match_presenter.Refresh();
	match_view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the match menu raises no RmlUi warning or error");
	Check(match_presenter.State.Players.size() == 2 && match_presenter.State.Speed == 1, "a refresh brings the players and keeps the picked game speed");

	Rml::ElementDocument * match_document = Rml(*match_view).Document();
	float bottom = 0.0f;
	bool apart = match_document != nullptr;
	for (char const * id : {"controls", "keys", "roster", "load", "save", "report", "abort", "resume"}) {
		Rml::Element * button = match_document != nullptr ? match_document->GetElementById(id) : nullptr;
		if (button != nullptr && !button->IsVisible()) {
			continue;		// The classic style has no report and no Players button.
		}
		apart = apart && button != nullptr && button->GetAbsoluteOffset(Rml::BoxArea::Border).y >= bottom;
		if (button != nullptr) {
			bottom = button->GetAbsoluteOffset(Rml::BoxArea::Border).y + button->GetBox().GetSize(Rml::BoxArea::Border).y;
		}
	}
	Check(apart, "the match menu's buttons do not overlap");

	Drive(match_presenter, "roster");
	Check(match_service.Shown == 1 && !match_presenter.Result, "Players opens its window over the menu, which stays open");
	Drive(match_presenter, "keys");
	Check(match_service.KeysShown == 1 && !match_presenter.Result, "Keys opens its window over the menu, which stays open");

	match_view->Release();
	context.Update();

	// A skirmish has no briefing, so Players takes its place and the menu keeps its height.
	UIGameOptionsState skirmish;
	skirmish.BriefingEnabled = false;
	UIGameOptionsPresenterClass skirmish_presenter(match_service, skirmish);
	std::unique_ptr<UIViewClass> skirmish_view = UI_Game_Options_View(skirmish_presenter);
	Check(Rml(*skirmish_view).Prepare(context), "the skirmish menu prepares against the test context");
	skirmish_view->Show(true);
	skirmish_view->Sync();
	context.Update();
	Rml::ElementDocument * skirmish_document = Rml(*skirmish_view).Document();
	Check(skirmish_document->GetElementById("roster")->IsVisible() && !skirmish_document->GetElementById("briefing")->IsVisible(), "a skirmish offers Players in place of the briefing");
	skirmish_view->Release();
	context.Update();
}


// Seats as the engine would read them, and the alliance presses it was asked for.
class TestPlayersServiceClass : public UIPlayersServiceClass
{
	public:
		virtual void Read(UIPlayersState & state) override { state = Match; }
		virtual void Toggle_Alliance(int house) override
		{
			Asked.push_back(house);
			for (UIPlayerSeat & seat : Match.Seats) {
				seat.Pending = seat.Pending || seat.House == house;
			}
		}

		virtual void Remove_Spectator(int id) override
		{
			Removed.push_back(id);
			std::erase_if(Match.Spectators, [id](UISpectator const & each) { return(each.ID == id); });
		}

		UIPlayersState Match;
		std::vector<int> Asked;
		std::vector<int> Removed;
};


UIPlayerSeat Test_Seat(int house, char const * name, UIPlayerRelation relation, UIPlayerState state = UIPlayerState::Playing)
{
	UIPlayerSeat seat;
	seat.House = house;
	seat.Name = name;
	seat.Color = "Sky Blue";
	seat.ChipStyle = "background-color: #14b1ff";
	seat.Country = "Great Britain";
	seat.Relation = relation;
	seat.State = state;
	return(seat);
}


void Test_Players_Rows(void)
{
	auto const row_of = [](UIPlayerRelation relation, bool can_change) {
		UIPlayerSeat seat = Test_Seat(1, "Guest", relation);
		seat.CanChange = can_change;
		return(UI_Players_Row(seat, false));
	};
	Check(row_of(UIPlayerRelation::Enemy, true).Action == "Offer" && row_of(UIPlayerRelation::Offered, true).Action == "Withdraw"
		&& row_of(UIPlayerRelation::Asking, true).Action == "Accept" && row_of(UIPlayerRelation::Ally, true).Action == "Break", "the alliance button says what a press does");
	Check(row_of(UIPlayerRelation::Enemy, false).Action.empty() && row_of(UIPlayerRelation::Ally, false).Action.empty(), "an alliance that is not ours to change has no button");
	Check(row_of(UIPlayerRelation::Offered, true).Relation == "Ally offered" && row_of(UIPlayerRelation::Asking, true).Relation == "Offers alliance", "a one-sided offer reads apart for each side");

	UIPlayerSeat last = Test_Seat(1, "Guest", UIPlayerRelation::Enemy);
	last.CanChange = true;
	last.LastEnemy = true;
	Check(UI_Players_Row(last, false).Disabled, "the last enemy cannot be offered an alliance");

	UIPlayerSeat random = Test_Seat(2, "Hard AI", UIPlayerRelation::Enemy);
	random.Country.clear();
	Check(UI_Players_Row(random, false).Country == "Unknown", "a country nobody told us reads Unknown");

	UIPlayerSeat left = Test_Seat(1, "Guest", UIPlayerRelation::Enemy, UIPlayerState::Left);
	Check(UI_Players_Row(left, false).StateTip.empty() && UI_Players_Row(left, false).Out, "a player who left is out of the match");
	left.Computer = true;
	Check(UI_Players_Row(left, false).State == "Left" && !UI_Players_Row(left, false).StateTip.empty(), "a computer that took over is told in the tip");

	UIPlayerSeat teamed = Test_Seat(1, "Guest", UIPlayerRelation::Enemy);
	teamed.Team = 2;
	Check(UI_Players_Row(teamed, true).Relation == "Team 2" && UI_Players_Row(Test_Seat(3, "Alone", UIPlayerRelation::Enemy), true).Relation == "-", "a watcher reads teams in place of relations");
}


void Test_Players_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	Test_Players_Rows();

	int const problems = system.Problems;
	TestPlayersServiceClass service;
	service.Match.Seats = { Test_Seat(0, "Host", UIPlayerRelation::Self), Test_Seat(1, "Guest", UIPlayerRelation::Enemy), Test_Seat(2, "Hard AI", UIPlayerRelation::Enemy) };
	service.Match.Seats[1].CanChange = true;
	service.Match.Alliances = true;

	UIPlayersPresenterClass presenter(service);
	std::unique_ptr<UIViewClass> view = UI_Players_View(presenter);
	Check(Rml(*view).Prepare(context), "the Players window prepares");
	view->Show(true);
	view->Placed();
	auto const step = [&]() {
		presenter.Drain();
		presenter.Refresh();
		view->Sync();
		context.Update();
	};
	step();
	context.Render();
	Rml::ElementDocument * const document = Rml(*view).Document();
	Check(system.Problems == problems, "the Players window raises no RmlUi warning or error");
	Check(Visible_Of_Class(document, "row").size() == 3 && Button_Labels(document) == "Close|Offer", "only a person has an alliance button");

	Rml::Element * const offer = document->GetElementById("alliance-1");
	Click(context, offer);
	step();
	Check(service.Asked == std::vector<int>{ 1 } && offer->IsClassSet("disabled"), "a press asks for the alliance once and locks the button");
	Click(context, offer);
	step();
	Check(service.Asked.size() == 1, "a press while the change is on its way asks for nothing more");

	service.Match.Seats[1].Relation = UIPlayerRelation::Ally;
	service.Match.Seats[1].Pending = false;
	step();
	Check(document->GetElementById("alliance-1")->GetInnerRML() == "Break", "the open window follows the match");

	Drive(presenter, "alliance", 2);
	Check(service.Asked.size() == 1, "an intent for a computer asks for nothing");

	context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
	context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
	context.Update();
	presenter.Drain();
	Check(presenter.Result.has_value(), "Escape closes the Players window");
	view->Release();
	context.Update();

	// Sixteen players stand inside the window without a scroll bar.
	service.Match.Seats.assign(16, Test_Seat(3, "Hard AI", UIPlayerRelation::Enemy));
	UIPlayersPresenterClass full(service);
	std::unique_ptr<UIViewClass> full_view = UI_Players_View(full);
	Check(Rml(*full_view).Prepare(context), "a match of sixteen prepares");
	full_view->Show(true);
	context.Update();
	Rml::Element * const table = Rml(*full_view).Document()->GetElementById("table");
	Check(table->GetScrollHeight() <= table->GetClientHeight() + 1.0f, "sixteen rows fit");
	full_view->Release();
	context.Update();

	// The host of a served match sees who watches. A name is shown as it is written, whatever markup it holds.
	service.Match.Seats.resize(2);
	service.Match.Served = true;
	UIPlayersPresenterClass host(service);
	std::unique_ptr<UIViewClass> host_view = UI_Players_View(host);
	Check(Rml(*host_view).Prepare(context), "the Players window of a served match prepares");
	host_view->Show(true);
	auto const sync = [&]() {
		host.Drain();
		host.Refresh();
		host_view->Sync();
		context.Update();
	};
	sync();
	Rml::ElementDocument * const served = Rml(*host_view).Document();
	Check(Visible_Of_Class(served, "nobody").size() == 1 && Visible_Of_Class(served, "spectator").empty(), "a served match without spectators says so");

	std::string const hostile = "<button id=\"evil\">{{rows.size}}</button>";
	service.Match.Spectators = { UISpectator{4, hostile, "192.168.0.7"}, UISpectator{9, "Guest", "192.168.0.8"} };
	sync();
	Check(Visible_Of_Class(served, "spectator").size() == 2 && Visible_Of_Class(served, "nobody").empty(), "each spectator has a row");
	Check(served->GetElementById("evil") == nullptr
		&& Visible_Of_Class(served, "spectator")[0]->GetInnerRML().find("&lt;button id=") != std::string::npos, "a name with markup stays text");
	Check(system.Problems == problems, "and raises no warning or error");

	Click(context, served->GetElementById("remove-9"));
	sync();
	Check(service.Removed.empty(), "a press right after the list changed is left out, since the rows have moved");
	std::this_thread::sleep_for(std::chrono::milliseconds(700));
	Click(context, served->GetElementById("remove-9"));
	sync();
	Check(service.Removed == std::vector<int>{ 9 } && Visible_Of_Class(served, "spectator").size() == 1 && served->GetElementById("remove-9") == nullptr,
		"a press on Remove removes that spectator");
	Drive(host, "removespectator", 9);
	Check(service.Removed.size() == 1, "an intent for somebody who left does nothing");
	host_view->Release();
	context.Update();
}


void Test_Keys_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	// Scatter gets a second key, repair moves to another one and sell loses its key.
	RecordingKeyboardServiceClass service;
	UIKeyboardState fixture = Keyboard_Fixture();
	Hotkey_Assign(fixture.Bindings, "ScatterObject", 1, 89, HOTKEY_DOUBLE, false);
	Hotkey_Assign(fixture.Bindings, "ToggleRepair", 0, 90, HOTKEY_PRESS, false);
	Hotkey_Clear(fixture.Bindings, "ToggleSell", 0);
	UIKeyboardPresenterClass keyboard(service, fixture);

	int const problems = system.Problems;
	UIKeysPresenterClass presenter(UI_Keys_Rows(keyboard.State));
	std::string listed;
	for (UIKeysRow const & row : presenter.Rows) {
		listed += (row.Heading ? "[" + row.Name + "]" : row.Name + "=" + row.Primary + "/" + row.Secondary) + "|";
	}
	Check(listed == "[Selection]|Select same type=K84/|[Commands]|Toggle repair=K90/|Scatter=K88/2x K89|", "the key overview lists the keys in force by group and leaves a command without a key out");

	std::unique_ptr<UIViewClass> view = UI_Keys_View(presenter);
	Check(Rml(*view).Prepare(context), "the key overview prepares");
	view->Show(true);
	view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the key overview raises no RmlUi warning or error");
	Check(Visible_Rows(Rml(*view).Document(), "lines").size() == presenter.Rows.size(), "the key overview shows its rows");

	context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
	context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
	context.Update();
	presenter.Drain();
	Check(presenter.Result.has_value(), "Escape closes the key overview");
	view->Release();
	context.Update();
}


void Test_Save_Game_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	UISaveGameState fixture;
	fixture.Mode = UI_SAVE_GAME_SAVE;
	fixture.Title = "SAVE";
	fixture.AcceptCaption = "Save";
	fixture.Suggested = "Mission 3";
	fixture.Description = "Mission 3";
	UISaveGameEntry slot;
	slot.Description = "[EMPTY SLOT]";
	fixture.Entries.push_back(slot);
	UISaveGameEntry file;
	file.Description = "Before the bridge";
	file.Date = "1/1/2026";
	file.Time = "10:00";
	file.Valid = true;
	fixture.Entries.push_back(file);

	auto open = [&](UISaveGamePresenterClass & presenter, std::unique_ptr<UIViewClass> & view) {
		view = UI_Save_Game_View(presenter);
		bool prepared = Rml(*view).Prepare(context);
		view->Show(true);
		view->Sync();
		context.Update();
		return(prepared);
	};

	{
		UISaveGamePresenterClass presenter(fixture);
		std::unique_ptr<UIViewClass> view;
		Check(open(presenter, view), "the save view prepares against the test context");
		context.Render();
		Check(system.Problems == problems, "the save screen raises no RmlUi warning or error");

		Drive(presenter, "select", 1);
		Check(presenter.State.Selected == 1 && presenter.State.Description == "Before the bridge", "picking a saved game hands its description to the field");
		Drive(presenter, "select", 0);
		Check(presenter.State.Description == "Mission 3", "picking the empty slot hands the suggestion back");

		Drive(presenter, "description", 0, "Before the br");
		Check(!presenter.Result.has_value() && presenter.State.Description == "Before the br", "typing changes the description and accepts nothing");
		Drive(presenter, "description", 1, "Before the bridge II");
		Check(presenter.Accepted && presenter.State.Description == "Before the bridge II", "a line break in the field accepts with what was typed");

		view->Release();
		context.Update();
	}

	{
		UISaveGamePresenterClass presenter(fixture);
		std::unique_ptr<UIViewClass> view;
		Check(open(presenter, view), "the save view prepares for the field to follow a pick");

		Rml::ElementFormControlInput * field = rmlui_dynamic_cast<Rml::ElementFormControlInput *>(Rml(*view).Document()->GetElementById("description"));
		Check(field != nullptr && context.GetFocusElement() != field, "the description does not hold the focus while the list is untouched");

		Drive(presenter, "select", 1);
		view->Sync();
		context.Update();
		view->Placed();
		context.Update();

		if (field != nullptr) {
			int start = 0;
			int end = 0;
			std::string selected;
			field->GetSelection(&start, &end, &selected);
			Check(context.GetFocusElement() == field, "picking a saved game moves the focus to the description");
			Check(selected == "Before the bridge", "with the whole description selected");

			context.ProcessTextInput('X');
			context.Update();
			Check(field->GetValue() == "X", "so that typing replaces it");
		}

		view->Release();
		context.Update();
	}

	{
		UISaveGamePresenterClass presenter(fixture);
		std::unique_ptr<UIViewClass> view;
		Check(open(presenter, view), "the save view prepares for its keys");

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * field = (document != nullptr) ? document->GetElementById("description") : nullptr;
		Check(field != nullptr, "the save screen has its description field");
		if (field != nullptr) {
			field->Focus();
			context.ProcessKeyDown(Rml::Input::KI_RETURN, 0);
			context.ProcessKeyUp(Rml::Input::KI_RETURN, 0);
			context.Update();
			presenter.Drain();
			Check(presenter.Accepted && presenter.State.Description == "Mission 3", "Enter in the field reaches the presenter as a line break and accepts");
		}

		view->Release();
		context.Update();
	}

	{
		UISaveGamePresenterClass presenter(fixture);
		std::unique_ptr<UIViewClass> view;
		Check(open(presenter, view), "the save view prepares for Escape");

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * field = (document != nullptr) ? document->GetElementById("description") : nullptr;
		if (field != nullptr) {
			field->Focus();
			context.ProcessKeyDown(Rml::Input::KI_ESCAPE, 0);
			context.ProcessKeyUp(Rml::Input::KI_ESCAPE, 0);
			context.Update();
			presenter.Drain();
			Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED, "Escape from the field cancels the screen");
		}

		view->Release();
		context.Update();
	}

	{
		UISaveGamePresenterClass presenter(fixture);
		std::unique_ptr<UIViewClass> view;
		Check(open(presenter, view), "the save view prepares for a double-click");

		std::vector<Rml::Element *> rows = Visible_Rows(Rml(*view).Document(), "files");
		Check(rows.size() == 2, "the save screen lists the empty slot and the file");
		if (rows.size() == 2) {
			rows[1]->DispatchEvent(Rml::EventId::Dblclick, Rml::Dictionary());
			presenter.Drain();
			Check(!presenter.Accepted, "a double-click in the save list saves nothing");
		}

		view->Release();
		context.Update();
	}

	{
		UISaveGameState loading = fixture;
		loading.Mode = UI_SAVE_GAME_LOAD;
		loading.Title = "LOAD";
		loading.AcceptCaption = "Load";

		UISaveGamePresenterClass presenter(loading);
		std::unique_ptr<UIViewClass> view;
		Check(open(presenter, view), "the load view prepares for a double-click");

		std::vector<Rml::Element *> rows = Visible_Rows(Rml(*view).Document(), "files");
		if (rows.size() == 2) {
			rows[1]->DispatchEvent(Rml::EventId::Dblclick, Rml::Dictionary());
			presenter.Drain();
			Check(presenter.Accepted, "a double-click in the load list loads that game");
		}

		view->Release();
		context.Update();
	}

	{
		UISaveGameState deleting = fixture;
		deleting.Mode = UI_SAVE_GAME_DELETE;
		deleting.Title = "DELETE";
		deleting.AcceptCaption = "Delete";

		UISaveGamePresenterClass presenter(deleting);
		std::unique_ptr<UIViewClass> view;
		Check(open(presenter, view), "the delete view prepares for a double-click");

		std::vector<Rml::Element *> rows = Visible_Rows(Rml(*view).Document(), "files");
		if (rows.size() == 2) {
			rows[1]->DispatchEvent(Rml::EventId::Dblclick, Rml::Dictionary());
			presenter.Drain();
			Check(!presenter.Accepted, "a double-click in the delete list deletes nothing");
		}

		view->Release();
		context.Update();
	}

}


void Test_Net_Browser_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	RecordingNetServiceClass service;
	service.Model.Kind = UI_NET_LOBBY_GAMES;
	for (int index = 0; index < 3; index++) {
		UINetOption game;
		game.Label = "Game " + std::to_string(index);
		service.Model.Games.push_back(game);
	}
	service.Model.Players.push_back(Net_Player("Someone"));

	UINetLobbyState state = service.Model;
	UINetLobbyPresenterClass presenter(service, state);
	std::unique_ptr<UIViewClass> view = UI_Net_Browser_View(presenter);

	Check(Rml(*view).Prepare(context), "the browser prepares against the test context");
	view->Show(false);
	view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the browser raises no RmlUi warning or error");

	Rml::ElementDocument * document = Rml(*view).Document();
	Rml::Element * dialog = document->GetElementById("reveal");
	Check(dialog != nullptr && dialog->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(640.0f, 391.0f), "the browser is the size its template comes to");

	Rml::Element * chat = document->GetElementById("chat");
	Check(chat != nullptr && chat->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(400.0f, 271.0f), "the message log is its template's rect, frame and all");

	Rml::Element * games = document->GetElementById("games");
	Check(games != nullptr && games->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(170.0f, 111.0f), "the game list is its template's rect");

	Rml::ElementList items;
	games->GetElementsByClassName(items, "item");
	Check(items.size() >= 3 && items[0]->IsClassSet("channel") && !items[1]->IsClassSet("channel"), "only the Lobby row reads as a channel heading, not a game");

	Rml::Element * join = document->GetElementById("join");
	Drive(presenter, "join");
	Check(service.Joins == 0 && join != nullptr && join->IsClassSet("disabled"), "Join does nothing and shows as off while only the lobby row is picked");

	Drive(presenter, "game", 2);
	Check(presenter.State.Game == 2 && service.Games == 1 && service.LastGame == 2, "moving the highlight asks the wire about that game");
	Drive(presenter, "game", 2);
	Check(service.Games == 1, "and standing still asks for nothing");
	Drive(presenter, "game", 9);
	Check(presenter.State.Game == 2 && service.Games == 1, "a row the list does not hold is ignored");

	Drive(presenter, "say", 0, "hello");
	Check(service.Said.empty(), "a line still being typed is not sent");
	Drive(presenter, "say", 1, "   ");
	Check(service.Said.empty(), "a line of blanks is not sent");
	Drive(presenter, "say", 1, "gg");
	Check(service.Said.size() == 1 && service.Said[0] == "gg", "a line of two letters is sent");
	Drive(presenter, "say", 1, "hello");
	Check(service.Said.size() == 2 && service.Said[1] == "hello", "ending a line sends it");
	Check(presenter.State.Say.empty(), "and empties the box");

	Drive(presenter, "say", 0, "typ");
	Drive(presenter, "join");
	presenter.Refresh();
	view->Sync();
	context.Update();
	Check(join != nullptr && !join->IsClassSet("disabled"), "Join shows as on once a game is picked");
	Check(service.Joins == 1 && !presenter.Result.has_value() && presenter.State.Say == "typ", "the join button asks to join and keeps the browser up with its chat line");
	Drive(presenter, "new");
	presenter.Refresh();
	Check(service.Hosts == 1 && !presenter.Result.has_value(), "a new game the name refuses keeps the browser up");
	service.Hostable = true;
	Drive(presenter, "new");
	presenter.Refresh();
	Check(presenter.Result.has_value() && presenter.Choice == UI_NET_NONE, "a new game moves the flow to the host's setup, which closes the browser without an answer of its own");

	view->Release();
	context.Update();
}


// A data-if that is false sets display to none, which Element::IsVisible does not look at.
static bool Is_Shown(Rml::Element * element)
{
	for (Rml::Element * at = element; at != nullptr; at = at->GetParentNode()) {
		if (at->GetComputedValues().display() == Rml::Style::Display::None) {
			return(false);
		}
	}
	return(element != nullptr);
}


static UINetOption Room_Choice(char const * label, int value, char const * color = "")
{
	UINetOption option;
	option.Label = label;
	option.Value = value;
	option.Color = color;
	return(option);
}


// A room of a host and a guest on a map with four starts. The lists are what the services give.
static void Fill_Net_Room(RecordingNetServiceClass & service, bool host)
{
	service.Model.Kind = host ? UI_NET_LOBBY_HOST : UI_NET_LOBBY_GUEST;
	service.Model.Host = host;
	service.Model.Players = {Net_Player("Host"), Net_Player("Guest")};
	service.Model.Players[host ? 0 : 1].Own = true;
	service.Model.Players[0].Kickable = false;
	service.Model.Players[1].Kickable = host;
	service.Model.Sides = {Room_Choice("GDI", 0), Room_Choice("Nod", 1)};
	service.Model.Colors = {Room_Choice("Gold", 0, "#ffd800"), Room_Choice("Red", 1, "#ff1818"), Room_Choice("Blue", 2, "#2040ff")};
	service.Model.Teams = UI_Room_Teams();
	service.Model.Starts = {Room_Choice("Random", -1), Room_Choice("1", 0), Room_Choice("2", 1), Room_Choice("3", 2), Room_Choice("4", 3)};
	service.Model.HasTeams = true;
	service.Model.CanAddComputer = host;
}


static void Show_Again(UIViewClass & view, Rml::Context & context)
{
	view.Sync();
	context.Update();
	view.Placed();
	context.Update();
}


void Test_Net_Setup_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	RecordingNetServiceClass service;
	Fill_Net_Room(service, true);

	UINetLobbyState state = service.Model;
	state.Bases = true;
	state.ShortGame = true;
	state.Crates = false;
	state.CreditsMax = 10000;
	state.UnitCountMax = 10;
	state.TechLevelMax = 10;
	state.Defaults = state;

	UINetLobbyPresenterClass presenter(service, state);
	std::unique_ptr<UIViewClass> view = UI_Net_Room_View(presenter);

	Check(Rml(*view).Prepare(context), "the room prepares against the test context");
	view->Show(false);
	Show_Again(*view, context);
	context.Render();
	Check(system.Problems == problems, "the room raises no RmlUi warning or error");

	Rml::ElementDocument * document = Rml(*view).Document();
	Rml::Element * dialog = document->GetElementById("reveal");
	Check(dialog != nullptr && dialog->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(780.0f, 472.0f), "the room is the size of the skirmish setup");
	Check(rmlui_dynamic_cast<UIRmlSurfaceElementClass *>(document->GetElementById("preview")) != nullptr, "the room holds a surface for the map's picture");
	Rml::Element * colour = document->GetElementById("swatch0");
	Check(colour != nullptr && colour->GetInnerRML().find("Gold") != std::string::npos, "the color button names the player's color");
	Check(Is_Shown(document->GetElementById("addcomputer")) && Is_Shown(document->GetElementById("go")) && !Is_Shown(document->GetElementById("accept")) && Is_Shown(document->GetElementById("chat")),
		"the host has the buttons of a host and the chat");

	Drive(presenter, "bases", 0);
	Check(!service.Options.Bases && !service.Options.ShortGame && service.OptionCalls == 1, "clearing bases clears the short game with it");
	Check(presenter.Room.Changes.size() == 2, "the changed options list what differs from the defaults");
	Drive(presenter, "short", 1);
	Check(service.Options.Bases && service.Options.ShortGame && presenter.Room.Changes.empty(), "asking for a short game brings bases back");
	Drive(presenter, "crates", 1);
	Drive(presenter, "optiondefaults");
	Check(!service.Options.Crates && presenter.Room.Changes.empty(), "Defaults takes a change back");

	Check(!presenter.Room.CanRemove, "Remove is off with nobody picked and no computer player");
	Drive(presenter, "remove");
	Check(service.Kicked.empty(), "and does nothing");
	Drive(presenter, "pick", 0);
	Check(!presenter.Room.CanRemove && !presenter.Room.RemoveTip.empty(), "the host cannot remove themselves, and the tip says so");
	Drive(presenter, "pick", 1);
	Check(presenter.Room.Rows[1].Selected && presenter.Room.CanRemove, "a picked player is marked and turns Remove on");
	Drive(presenter, "remove");
	Check(service.Kicked.size() == 1 && service.Kicked[0] == "Guest" && !presenter.Room.Rows[1].Selected, "Remove takes the picked player out and lets the pick go");

	// The computer players.
	Drive(presenter, "addcomputer");
	Drive(presenter, "addcomputer");
	Drive(presenter, "addcomputer");
	presenter.Refresh();
	Check(presenter.Room.Rows.size() == 5 && presenter.Room.Rows[2].Name == "Classic 1" && presenter.Room.Rows[4].Name == "Classic 3", "added computer players are numbered while they share an AI");
	Drive(presenter, "computeropen", 3);
	Show_Again(*view, context);
	Check(Is_Shown(document->GetElementById("computer-window")) && context.GetFocusElement() == document->GetElementById("computer-ai"), "the status button opens the computer window, which takes the focus");
	Rml::ElementFormControlSelect * ai = rmlui_dynamic_cast<Rml::ElementFormControlSelect *>(document->GetElementById("computer-ai"));
	Check(ai != nullptr && ai->GetNumOptions() == 3, "the window offers three AIs");
	ai->SetSelection(1);
	presenter.Drain();
	Check(service.Model.Computers[1].AI == ComputerAIType::IMPROVED && service.Model.Computers[0].AI == ComputerAIType::CLASSIC, "a pick in the window changes that computer player alone");
	Check(presenter.Room.Rows[2].Name == "Classic 1" && presenter.Room.Rows[3].Name == "Improved" && presenter.Room.Rows[4].Name == "Classic 2", "a number follows only an AI that is there more than once");
	Drive(presenter, "computerlevel", 2);
	Check(service.Model.Computers[1].Seat.Level == 2 && presenter.Room.Rows[3].Level == "Hard", "the difficulty shows in the row");
	Drive(presenter, "computercopy");
	Check(service.Model.Computers[0].AI == ComputerAIType::IMPROVED && service.Model.Computers[2].Seat.Level == 2 && presenter.Room.Rows[2].Name == "Improved 1", "Copy To All gives every computer player the same AI and difficulty");
	Show_Again(*view, context);
	Rml::ElementFormControlSelect * style = rmlui_dynamic_cast<Rml::ElementFormControlSelect *>(document->GetElementById("computer-style"));
	Check(style != nullptr && style->HasAttribute("disabled") && style->GetValue() == "-2" && presenter.Room.Rows[3].Style.empty(), "an AI without styles shows None in a disabled box");
	Drive(presenter, "computerstyle", 1);
	Check(presenter.Room.Rows[3].Style.empty(), "and takes none");
	Drive(presenter, "computerai", 2);
	Show_Again(*view, context);
	Check(!style->HasAttribute("disabled") && style->GetValue() == "-1" && presenter.Room.Rows[3].Style == "Random style", "the advanced AI starts with a random style");
	Drive(presenter, "computerstyle", 3);
	Check(service.Model.Computers[1].Style == 3 && presenter.Room.Rows[3].Style == "Raider" && presenter.Room.Rows[3].StatusTip == "Style: Raider", "a chosen style shows in the row and its tip");
	Drive(presenter, "computercopy");
	Check(service.Model.Computers[0].Style == 3 && presenter.Room.Rows[4].Style == "Raider", "Copy To All copies the style");
	Drive(presenter, "computerai", 1);
	Drive(presenter, "computercopy");
	Drive(presenter, "cancel");
	Show_Again(*view, context);
	Check(!presenter.Room.Computer.Open && !presenter.Result.has_value() && context.GetFocusElement() == document->GetElementById("kind2"), "Escape closes the window, keeps the room and returns the focus");

	Drive(presenter, "slotside", 2, "2");
	Check(service.Model.Computers[0].Seat.Country == 1 && presenter.Room.Rows[2].SideName == "Nod", "the host sets a computer player's country");
	Drive(presenter, "slotteam", 2, "2");
	Drive(presenter, "slotstart", 2, "3");
	Drive(presenter, "slotstart", 3, "3");
	Check(service.Model.Computers[0].Seat.Team == 1 && service.Model.Computers[1].Seat.Start == 2 && service.Model.Computers[0].Seat.Start == ComputerSeatType::RANDOM, "a start one computer player takes is no longer another's");
	Drive(presenter, "pickopen", 2);
	Drive(presenter, "pickpreset", 1);
	Drive(presenter, "pickok");
	Check(service.Model.Computers[0].Seat.Color == 1 && presenter.Room.Rows[2].ColorName == "Red", "the picker gives a computer player a listed color");
	Drive(presenter, "pickopen", 2);
	Drive(presenter, "pickrandom");
	Check(service.Model.Computers[0].Seat.Color == ComputerSeatType::RANDOM && presenter.Room.Rows[2].ColorName == "Random", "and Random leaves it to the game");

	// A person who joins moves the computer players' rows down one place.
	Show_Again(*view, context);
	service.Model.Players.push_back(Net_Player("Late"));
	presenter.Refresh();
	Show_Again(*view, context);
	Rml::ElementFormControl * const moved = rmlui_dynamic_cast<Rml::ElementFormControl *>(document->GetElementById("team1"));
	Rml::ElementFormControl * const next = rmlui_dynamic_cast<Rml::ElementFormControl *>(document->GetElementById("team2"));
	presenter.Drain();
	Check(moved != nullptr && moved->GetValue() == "2" && next != nullptr && next->GetValue() == "0" && service.Model.Computers[0].Seat.Team == 1 && service.Model.Computers[1].Seat.Team == -1,
		"a moved row's boxes show its own choices, and nothing changes");
	Drive(presenter, "computeropen", 3);
	service.Model.Players.pop_back();
	presenter.Refresh();
	Drive(presenter, "computerlevel", 1);
	Check(presenter.Room.Computer.Open && presenter.Room.Computer.Row == 2 && service.Model.Computers[0].Seat.Level == 1 && service.Model.Computers[1].Seat.Level == 2,
		"the computer window stays with its computer player when a person leaves");
	Drive(presenter, "cancel");
	service.Model.Players.push_back(Net_Player("Late"));
	presenter.Refresh();
	Show_Again(*view, context);
	presenter.Drain();
	Check(UI_Color_Readable("#ffe15a") == "#ffe15a" && UI_Color_Readable("") == "" && UI_Color_Readable("#000000") != "#000000",
		"a bright player color writes a name as it is, and a dark one is lightened");
	service.Model.Players.pop_back();
	presenter.Refresh();

	Drive(presenter, "pick", 2);
	Drive(presenter, "remove");
	presenter.Refresh();
	Check(service.Model.Computers.size() == 2, "Remove takes the picked computer player out");
	service.Model.Computers[0].Seat.Level = 0;
	service.Model.Computers[1].Seat.Level = 2;
	presenter.Refresh();
	Drive(presenter, "pick", 1);
	Drive(presenter, "computeropen", 2);
	Drive(presenter, "computerdone");
	Check(presenter.Room.Rows[2].Selected && !presenter.Room.Rows[1].Selected, "opening a computer player's window picks that player");
	Drive(presenter, "remove");
	presenter.Refresh();
	Check(service.Kicked.size() == 1 && service.Model.Computers.size() == 1 && service.Model.Computers[0].Seat.Level == 2, "so Remove takes that one out");
	Drive(presenter, "optionsopen");
	Show_Again(*view, context);
	Check(Is_Shown(document->GetElementById("options-window")) && context.GetFocusElement() == document->GetElementById("options-done"), "Game Options opens the window with the focus on Done");
	Drive(presenter, "ok");
	Show_Again(*view, context);
	Check(!presenter.Room.OptionsOpen && !presenter.Result.has_value() && context.GetFocusElement() == document->GetElementById("options-open"), "Enter closes it and starts no match");

	Drive(presenter, "pick", 1);
	Drive(presenter, "go");
	presenter.Refresh();
	Check(service.Starts == 1 && !presenter.Result.has_value() && presenter.Room.Rows[1].Selected, "a start the game refuses keeps the room up with its pick");
	service.Startable = true;
	Drive(presenter, "go");
	Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_ACCEPTED && presenter.Choice == UI_NET_GO, "a start the game allows closes the room with the go answer");

	{
		RecordingNetServiceClass room;
		Fill_Net_Room(room, true);
		UINetLobbyState hosting = room.Model;
		UINetLobbyPresenterClass host(room, hosting);
		Drive(host, "pickopen", 0);
		Drive(host, "cancel");
		Check(!host.State.Picker.Open && !host.Result.has_value(), "Escape closes the picker and keeps the room open");
		Drive(host, "pickopen", 0);
		Drive(host, "ok");
		Check(!host.State.Picker.Open && !host.Result.has_value(), "Enter takes the picked color in a room");

		host.State.ListedColorsOnly = true;
		host.State.Colors.resize(8);
		host.State.Color = -1;
		host.State.CustomColor = 0;
		Drive(host, "pickopen", 0);
		Drive(host, "pickfield", 96, "0");
		Drive(host, "pickok");
		Check(host.State.Picker.Open && !host.State.Picker.Notice.empty() && host.State.Color == -1 && host.State.CustomColor == 0,
			"a room of listed colors refuses a free color and keeps the player's own");
		Drive(host, "pickpreset", 0);
		Drive(host, "pickok");
		Check(!host.State.Picker.Open && host.State.Color == 0 && host.State.CustomColor == 0, "and takes a listed one");
	}

	UINetLobbyPresenterClass left(service, state);
	service.Model.Kind = UI_NET_LOBBY_GAMES;
	left.Refresh();
	Check(left.Result.has_value(), "a lobby the flow has left closes its screen");

	view->Release();
	context.Update();
}


// A guest sees the computer players and the options but changes neither.
void Test_Net_Guest_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int const problems = system.Problems;
	RecordingNetServiceClass service;
	Fill_Net_Room(service, false);
	RoomComputerType computer;
	computer.Seat.Level = 2;
	service.Model.Computers = {computer};
	UINetLobbyState state = service.Model;
	state.Defaults.Crates = false;
	UINetLobbyPresenterClass presenter(service, state);
	std::unique_ptr<UIViewClass> view = UI_Net_Room_View(presenter);
	Check(Rml(*view).Prepare(context), "the guest's room prepares against the test context");
	view->Show(false);
	Show_Again(*view, context);

	Rml::ElementDocument * document = Rml(*view).Document();
	Check(!Is_Shown(document->GetElementById("addcomputer")) && !Is_Shown(document->GetElementById("remove")) && !Is_Shown(document->GetElementById("pick")) && Is_Shown(document->GetElementById("accept")),
		"a guest has none of the host's buttons");
	Check(document->GetElementById("side0") != nullptr && document->GetElementById("side1") == nullptr && document->GetElementById("kind1") == nullptr, "only the guest's own row has boxes");
	Check(presenter.Room.Rows[2].Name == "Classic" && presenter.Room.Rows[2].Level == "Hard", "the computer player's name and difficulty show");

	Drive(presenter, "addcomputer");
	Drive(presenter, "computeropen", 2);
	Drive(presenter, "computerai", 1);
	Drive(presenter, "computercopy");
	Drive(presenter, "slotside", 2, "1");
	Drive(presenter, "map");
	Drive(presenter, "crates", 0);
	Drive(presenter, "optiondefaults");
	Check(!presenter.Room.Computer.Open && service.Model.Computers.size() == 1 && service.Model.Computers[0].AI == ComputerAIType::CLASSIC && service.Picked == 0 && service.OptionCalls == 0,
		"a guest's attempt to change the computer players, the map or the options does nothing");

	Drive(presenter, "optionsopen");
	Show_Again(*view, context);
	Rml::Element * crates = document->GetElementById("crates");
	Check(Is_Shown(document->GetElementById("options-window")) && !Is_Shown(document->GetElementById("options-defaults")) && crates != nullptr && crates->HasAttribute("disabled") && crates->HasAttribute("checked"),
		"a guest reads the options in the window, with every control off");
	Check(presenter.Room.Changes.size() == 1 && presenter.Room.Changes[0].Label == "Crates" && presenter.Room.Changes[0].Value == "On", "and the changed options tell what the host set");

	Check(system.Problems == problems, "the guest's room raises no RmlUi warning or error");
	view->Release();
	context.Update();
}


void Test_Net_Setup_Declared_Lobby(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	for (bool host : {true, false}) {
		RecordingNetServiceClass service;
		service.Model.Kind = host ? UI_NET_LOBBY_HOST : UI_NET_LOBBY_GUEST;
		service.Model.Host = host;
		service.Model.Players.push_back(Net_Player("Host"));
		UINetOption side;
		side.Label = "GDI";
		service.Model.Sides.push_back(side);
		UINetOption color;
		color.Label = "Gold";
		color.Color = "#ffd800";
		service.Model.Colors.push_back(color);

		UINetLobbyState state = service.Model;
		state.Declared = true;
		for (char const * label : {"Standard", "Unholy Alliance", "Assault"}) {
			UINetOption mode;
			mode.Label = label;
			state.Modes.push_back(mode);
		}
		state.HasModes = true;
		state.Mode = 1;
		UISettingRow check;
		check.Kind = UISettingRowKind::SWITCH;
		check.Key = "LobbyOptionchkCrates";
		check.Label = "Crates Appear";
		check.Locked = !host;
		UISettingRow choice;
		choice.Kind = UISettingRowKind::CHOICE;
		choice.Key = "LobbyOptioncmbCredits";
		choice.Label = "Credits";
		choice.Items = {"10000", "20000", "30000"};
		choice.Locked = !host;
		state.LobbyRows = {check, choice};
		UI_Setting_Rows_Refresh(state.LobbyRows, [](SettingCondition) { return(true); });

		UINetLobbyPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Net_Room_View(presenter);
		Check(Rml(*view).Prepare(context), "the declared lobby's setup prepares against the test context");
		view->Show(false);
		view->Sync();
		context.Update();
		context.Render();
		Check(system.Problems == problems, "the declared lobby's setup raises no RmlUi warning or error");

		Drive(presenter, "optionsopen");
		Show_Again(*view, context);
		Rml::ElementDocument * document = Rml(*view).Document();
		Check(Is_Shown(document->GetElementById("lobby-mode")), "the mode drop-down is on the screen");
		Check(Is_Shown(document->GetElementById("lobby-optionchk-crates")) && Is_Shown(document->GetElementById("lobby-optioncmb-credits")), "the declared options are rows of the options window");
		Check(document->GetElementById("units") == nullptr && document->GetElementById("bases") == nullptr, "and take the place of the stock ones");

		Drive(presenter, "lobbymode", 2);
		Drive(presenter, "lobbyoptioncmbcredits", 1);
		if (host) {
			Check(service.ModePicks == 1 && service.LastMode == 2 && presenter.State.Mode == 2, "the host's pick of a mode reaches the service");
			Check(service.RowCalls >= 1 && presenter.State.LobbyRows[1].Value == 1 && service.LastRows.size() == 2, "the host's change of an option reaches the service with the rows");
		} else {
			Check(service.ModePicks == 0 && presenter.State.Mode == 1, "a guest's pick of a mode is ignored");
			Check(service.RowCalls == 0 && presenter.State.LobbyRows[1].Value == 0, "a guest's change of an option is ignored");
		}

		view->Release();
		context.Update();
	}

	// Without a declared lobby the screen keeps its own sliders and switches.
	RecordingNetServiceClass plain;
	plain.Model.Kind = UI_NET_LOBBY_HOST;
	plain.Model.Host = true;
	UINetLobbyState state = plain.Model;
	UINetLobbyPresenterClass presenter(plain, state);
	std::unique_ptr<UIViewClass> view = UI_Net_Room_View(presenter);
	Check(Rml(*view).Prepare(context), "the plain setup prepares");
	view->Show(false);
	view->Sync();
	context.Update();
	Rml::ElementDocument * document = Rml(*view).Document();
	Drive(presenter, "optionsopen");
	Show_Again(*view, context);
	Check(Is_Shown(document->GetElementById("units")) && Is_Shown(document->GetElementById("bases")) && !Is_Shown(document->GetElementById("lobby-mode")),
		"without a declared lobby the room keeps its own options and has no mode drop-down");
	view->Release();
	context.Update();
}


class RecordingSkirmishServiceClass : public UISkirmishServiceClass
{
	public:
		int Picked = 0;
		bool Startable = true;
		int Asked = 0;

		bool Shrink = false;

		virtual void Pick_Map(UISkirmishState & state) override
		{
			Picked++;
			state.MapName = "Picked map";
			if (Shrink) {
				state.Starts.resize(3);
			}
		}

		virtual bool Can_Start(UISkirmishState const &) override
		{
			Asked++;
			return(Startable);
		}

		std::vector<std::string> Presets;
		std::string Loaded;
		virtual std::vector<std::string> Preset_Names(void) override { return(Presets); }
		virtual bool Save_Preset(std::string const & name, UISkirmishState const &) override
		{
			Presets.push_back(name);
			return(true);
		}
		virtual bool Load_Preset(std::string const & name, UISkirmishState & state) override
		{
			Loaded = name;
			state.Credits = 7777;
			return(true);
		}
		virtual void Delete_Preset(std::string const & name) override
		{
			Presets.erase(std::remove(Presets.begin(), Presets.end(), name), Presets.end());
		}
};


bool Row_Is_In_View(Rml::Element * list, Rml::Element * row)
{
	float client = list->GetAbsoluteOffset(Rml::BoxArea::Border).y + list->GetClientTop();
	float top = row->GetAbsoluteOffset(Rml::BoxArea::Border).y - client;
	return(top >= -1.5f && top + row->GetBox().GetSize(Rml::BoxArea::Border).y <= list->GetClientHeight() + 1.5f);
}


void Test_List_Scrolling(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	{
		RecordingSoundServiceClass service;
		UISoundState state;
		state.Enabled = true;
		state.InGame = true;
		for (int index = 0; index < 12; index++) {
			state.Tracks.push_back({ "Track " + std::to_string(index), index });
		}
		state.Selected = 10;

		UISoundPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Sound_View(presenter);

		Check(Rml(*view).Prepare(context), "the sound view prepares for a long track list");
		view->Show(true);
		view->Sync();
		context.Update();

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * tracks = document->GetElementById("tracks");
		tracks->SetProperty("height", "60dp");
		context.Update();
		view->Placed();
		context.Update();

		std::vector<Rml::Element *> rows = Visible_Of_Class(document, "track");
		Check(rows.size() == 12, "the track list holds every track");

		float down = tracks->GetScrollTop();
		Check(down > 0.0f, "opening on a late track scrolls the list down to it");
		Check(rows.size() == 12 && Row_Is_In_View(tracks, rows[10]), "and the playing track is in view");

		Drive(presenter, "select", 0);
		view->Sync();
		context.Update();
		view->Placed();
		context.Update();
		Check(tracks->GetScrollTop() < down, "picking the first track scrolls back up");
		Check(rows.size() == 12 && Row_Is_In_View(tracks, rows[0]), "and brings that track into view");

		view->Release();
		context.Update();
	}

	{
		RecordingNetServiceClass service;
		service.Model.Kind = UI_NET_LOBBY_GAMES;
		for (int index = 0; index < 40; index++) {
			service.Model.Chat.push_back({ "Line " + std::to_string(index), "#70ff00" });
		}

		UINetLobbyState state = service.Model;
		UINetLobbyPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Net_Browser_View(presenter);

		Check(Rml(*view).Prepare(context), "the browser prepares for a full message log");
		view->Show(false);
		view->Sync();
		context.Update();
		view->Placed();
		context.Update();

		Rml::Element * chat = Rml(*view).Document()->GetElementById("chat");
		float bottom = chat->GetScrollHeight() - chat->GetClientHeight();
		Check(bottom > 0.0f, "the log holds more lines than it can show");
		Check(std::fabs(chat->GetScrollTop() - bottom) < 1.0f, "the log opens on its newest line");

		presenter.State.Chat.push_back({ "One more", "#70ff00" });
		view->Sync();
		context.Update();
		view->Placed();
		context.Update();

		bottom = chat->GetScrollHeight() - chat->GetClientHeight();
		Check(std::fabs(chat->GetScrollTop() - bottom) < 1.0f, "and stays on the newest line as messages arrive");

		view->Release();
		context.Update();
	}

	Check(system.Problems == problems, "list scrolling raises no RmlUi warning or error");
}


static void Fill_Skirmish_Lists(UISkirmishState & state)
{
	UISkirmishOption random;
	random.Label = "Random";
	random.Value = -1;
	state.Sides.push_back(random);
	char const * const names[3] = {"Americans", "Russians", "Yuri"};
	for (int index = 0; index < 3; index++) {
		UISkirmishOption side;
		side.Label = names[index];
		side.Value = 10 + index;
		state.Sides.push_back(side);
	}

	for (int index = 0; index < 8; index++) {
		UISkirmishOption color;
		color.Label = "Color " + std::to_string(index);
		color.Value = index;
		color.Color = "#ff1818";
		state.Colors.push_back(color);
	}

	for (int index = 0; index <= UI_SKIRMISH_MAX_TEAMS; index++) {
		UISkirmishOption team;
		team.Label = index == 0 ? "None" : std::to_string(index);
		team.Value = index;
		state.Teams.push_back(team);
	}

	UISkirmishOption start;
	start.Label = "Random";
	state.Starts.push_back(start);
	for (int index = 1; index <= 4; index++) {
		start.Label = std::to_string(index);
		start.Value = index;
		state.Starts.push_back(start);
	}
}


static void Choose_Slot(UIPresenterClass & presenter, char const * field, int row, int index)
{
	Drive(presenter, field, row, std::to_string(index).c_str());
}


void Test_Skirmish_Presets(void)
{
	Check(UI_Skirmish_Preset_Name("  Duel [1]=x;  ") == "Duel 1x" && UI_Skirmish_Preset_Name(" [] ").empty(), "a preset name is trimmed and loses the characters an INI file cannot hold");
	Check(UI_Skirmish_Preset_Name(std::string(40, 'a')).size() == 32, "a preset name keeps at most 32 bytes");

	UISkirmishState state;
	state.Handle = "Player";
	Fill_Skirmish_Lists(state);
	state.Slots.resize(UI_SKIRMISH_MAX_SLOTS);
	state.PresetsOn = true;
	state.CreditsMin = 2500;
	state.CreditsMax = 10000;
	state.Credits = 5000;

	RecordingSkirmishServiceClass service;
	service.Presets = {"Old"};
	UISkirmishPresenterClass presenter(service, state);
	Check(presenter.State.PresetList.size() == 1 && presenter.State.PresetList[0].Label == "Old", "the lobby lists the saved presets");

	presenter.Execute(UIIntent{"presetsave", 0, ""});
	Check(presenter.State.Notice == "Type a name for the preset first." && service.Presets.size() == 1, "a save with no name is refused");
	presenter.Execute(UIIntent{"presetname", 0, "Duel"});
	presenter.Execute(UIIntent{"presetsave", 0, ""});
	Check(service.Presets.size() == 2 && presenter.State.PresetList.size() == 2 && presenter.State.PresetPick == 1, "a save adds the preset and shows it");
	presenter.Execute(UIIntent{"presetpick", 0, ""});
	presenter.Execute(UIIntent{"presetload", 0, ""});
	Check(service.Loaded == "Old" && presenter.State.Credits == 7777, "a load puts the chosen preset into the lobby");
	presenter.Execute(UIIntent{"presetdelete", 0, ""});
	Check(service.Presets.size() == 1 && service.Presets[0] == "Duel" && presenter.State.PresetList.size() == 1, "a delete removes the chosen preset");

	state.PresetsOn = false;
	UISkirmishPresenterClass off(service, state);
	off.Execute(UIIntent{"presetname", 0, "Nope"});
	off.Execute(UIIntent{"presetsave", 0, ""});
	Check(service.Presets.size() == 1, "with the feature off a save does nothing");
}


void Test_Skirmish_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	UISkirmishState state;
	state.Handle = "Player";
	Fill_Skirmish_Lists(state);
	state.Slots.resize(UI_SKIRMISH_MAX_SLOTS);
	state.Slots[0].Side = 1;
	state.Slots[1].Kind = UI_SKIRMISH_SLOT_MEDIUM;
	state.MapName = "Grand Canyon (2-4)";
	state.UnitCountMax = 10;
	state.CreditsMin = 2500;
	state.CreditsMax = 10000;
	state.CreditsStep = 250;
	state.Credits = 5000;
	state.TechLevelMax = 10;
	state.Preview.Width = 4;
	state.Preview.Height = 2;
	state.Preview.Pixels.assign(4 * 2 * 4, 200);
	state.Preview.Generation = 1;

	RecordingSkirmishServiceClass service;
	UISkirmishPresenterClass presenter(service, state);
	std::unique_ptr<UIViewClass> view = UI_Skirmish_View(presenter);

	Check(presenter.State.Rows == 4, "the map's start positions set how many rows the list shows");
	Check(presenter.State.Slots[0].Active && presenter.State.Slots[1].Active && !presenter.State.Slots[2].Active, "the person and a computer play and an open seat does not");
	Check(presenter.State.Slots[1].Color != presenter.State.Slots[0].Color, "the rows start with colors of their own");

	Check(Rml(*view).Prepare(context), "the skirmish view prepares against the test context");
	view->Show(false);
	view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the skirmish screen raises no RmlUi warning or error");

	Rml::ElementDocument * document = Rml(*view).Document();
	Rml::Element * dialog = document->GetElementById("reveal");
	Check(dialog != nullptr && dialog->GetBox().GetSize(Rml::BoxArea::Border) == Rml::Vector2f(780.0f, 472.0f), "the setup is the size its template comes to");

	Rml::ElementList everyone;
	Rml::ElementList slots;
	document->GetElementById("seats")->GetElementsByClassName(everyone, "seat");
	for (Rml::Element * row : everyone) {
		if (Is_Shown(row)) {
			slots.push_back(row);
		}
	}
	Check(slots.size() == 2, "the player list holds a row for each player and none for an open seat");
	if (slots.size() == 2) {
		auto visible = [](Rml::Element * row, char const * tag) {
			Rml::ElementList found;
			row->GetElementsByTagName(found, tag);
			int count = 0;
			for (Rml::Element * element : found) {
				count += Is_Shown(element) ? 1 : 0;
			}
			return(count);
		};
		Check(visible(slots[0], "select") == 3 && visible(slots[0], "input") == 1 && visible(slots[0], "button") == 1, "the first row holds the person's name field, three drop-downs and a color button");
		Check(visible(slots[1], "select") == 3 && visible(slots[1], "input") == 0 && visible(slots[1], "button") == 3, "a computer's row has the same boxes, its name and its status as buttons");
	}
	Check(document->GetElementById("kind1") != nullptr && document->GetElementById("side0") != nullptr && document->GetElementById("swatch1") != nullptr
		&& document->GetElementById("start0") != nullptr && document->GetElementById("team1") != nullptr, "each row's boxes carry an id of their field and row, so a script can open one");
	Check(!Is_Shown(document->GetElementById("chat")) && !Is_Shown(document->GetElementById("go")) && Is_Shown(document->GetElementById("ok")), "a skirmish has no chat, and a Start button of its own");
	Check(rmlui_dynamic_cast<UIRmlSurfaceElementClass *>(document->GetElementById("preview")) != nullptr, "the setup holds a surface for the map preview");

	// A drop-down's change reaches the presenter with its row and the chosen position.
	Rml::ElementFormControlSelect * team = rmlui_dynamic_cast<Rml::ElementFormControlSelect *>(document->GetElementById("team1"));
	Check(team != nullptr, "the drop-downs are select elements");
	if (team != nullptr) {
		team->SetSelection(3);
		presenter.Drain();
		Check(presenter.State.Slots[1].Team == 3, "choosing in a row's drop-down changes that row");
		Choose_Slot(presenter, "slotteam", 1, 0);
	}

	// The computer players come and go.
	Check(presenter.Room.Rows[1].Name == "Classic" && presenter.Room.Rows[1].Level == "Medium", "a computer player is named after its AI");
	Drive(presenter, "computeropen", 1);
	Drive(presenter, "computerlevel", 2);
	Drive(presenter, "computerai", 1);
	Drive(presenter, "computerdone");
	Drive(presenter, "addcomputer");
	Check(presenter.State.Computer_Count() == 2 && presenter.State.Slots[2].Kind == UI_SKIRMISH_SLOT_HARD && presenter.Room.Rows[2].Name == "Improved 2", "an added computer player takes the AI and difficulty of the last");
	Drive(presenter, "computeropen", 2);
	Drive(presenter, "computerai", 0);
	Drive(presenter, "computerlevel", 0);
	Check(presenter.Room.Rows[1].Name == "Improved" && presenter.Room.Rows[2].Name == "Classic", "two AIs need no numbers");
	Drive(presenter, "computercopy");
	Check(presenter.State.Slots[1].AI == 0 && presenter.State.Slots[1].Kind == UI_SKIRMISH_SLOT_EASY, "Copy To All reaches every computer player");
	Drive(presenter, "computerai", 2);
	Drive(presenter, "computerstyle", 2);
	Check(presenter.State.Slots[2].Style == 2 && presenter.State.Slots[1].Style == PLAY_STYLE_RANDOM && presenter.Room.Rows[2].Style == "Defender", "a style is set for one computer player");
	Drive(presenter, "computerai", 0);
	Check(presenter.State.Slots[2].Style == PLAY_STYLE_RANDOM && presenter.Room.Rows[2].Style.empty(), "and goes with the advanced AI");
	Drive(presenter, "cancel");
	Check(!presenter.Room.Computer.Open && !presenter.Result.has_value(), "Escape closes the window and not the lobby");
	for (int added = 0; added < UI_SKIRMISH_MAX_SLOTS; added++) {
		Drive(presenter, "addcomputer");
	}
	Check(presenter.State.Computer_Count() == UI_SKIRMISH_MAX_SLOTS - 1 && !presenter.Room.CanAdd, "computer players past the map's starts are added up to sixteen players");
	view->Sync();
	context.Update();
	Check(system.Problems == problems, "sixteen rows raise no RmlUi warning or error");
	Drive(presenter, "pick", 1);
	Drive(presenter, "computerai", 1);
	Drive(presenter, "remove");
	Check(presenter.State.Computer_Count() == UI_SKIRMISH_MAX_SLOTS - 2 && presenter.State.Rows == UI_SKIRMISH_MAX_SLOTS - 1, "Remove takes the picked one out and the seat past the starts with it");
	while (presenter.State.Computer_Count() > 1) {
		Drive(presenter, "remove");
	}
	Check(presenter.State.Rows == 4, "and the list ends at the map's starts again");
	presenter.State.Slots[1].Kind = UI_SKIRMISH_SLOT_MEDIUM;
	Drive(presenter, "pick", 0);

	// Escape and Enter act on an open picker, not on the lobby.
	Drive(presenter, "pickopen", 0);
	Drive(presenter, "cancel");
	Check(!presenter.State.Picker.Open && !presenter.Result.has_value(), "Escape closes the picker and stays in the skirmish lobby");
	Drive(presenter, "pickopen", 0);
	Drive(presenter, "ok");
	Check(!presenter.State.Picker.Open && !presenter.Result.has_value(), "Enter takes the picked color and starts no match");

	// Colors never repeat: a stock color another row holds changes places with it when the picker takes it.
	int const first = presenter.State.Slots[0].Color;
	int const second = presenter.State.Slots[1].Color;
	Drive(presenter, "pickopen", 0);
	Drive(presenter, "pickpreset", second);
	Drive(presenter, "pickok");
	Check(presenter.State.Slots[0].Color == second && presenter.State.Slots[1].Color == first, "a color another row holds changes places with it");
	Check(presenter.State.Slots[0].Swatch == "#ff1818" && presenter.State.Slots[0].ColorName == "Color " + std::to_string(second), "a row carries the swatch and the name of its color");
	view->Sync();
	context.Update();
	Rml::Element * shown = document->GetElementById("swatch1");
	Check(shown != nullptr && shown->GetInnerRML().find("Color " + std::to_string(first)) != std::string::npos, "the color button of the row that gave up a color shows its new name");

	// A setting the code changes shows on its check box at the next Sync, as the other settings do.
	{
		bool const superweapons = presenter.State.SuperWeapons;
		Drive(presenter, "superweapons", superweapons ? 0 : 1);
		Drive(presenter, "optionsopen");
		Show_Again(*view, context);
		Rml::Element * check = document->GetElementById("superweapons");
		Check(check != nullptr && check->HasAttribute("checked") == !superweapons, "the Superweapons check box shows the option");
		Check(std::any_of(presenter.Room.Changes.begin(), presenter.Room.Changes.end(), [](UIRoomChange const & change) { return(change.Label == "Superweapons"); }), "and the changed options list it");
		Drive(presenter, "superweapons", superweapons ? 1 : 0);
		Drive(presenter, "optionsdone");
		Show_Again(*view, context);
	}

	// Numbered starts are the same, and Random may repeat.
	Drive(presenter, "addcomputer");
	Choose_Slot(presenter, "slotstart", 0, 3);
	Choose_Slot(presenter, "slotstart", 1, 4);
	Choose_Slot(presenter, "slotstart", 1, 3);
	Check(presenter.State.Slots[1].Start == 3 && presenter.State.Slots[0].Start == 4, "a start another playing row holds changes places with it");
	Choose_Slot(presenter, "slotstart", 2, 0);
	Choose_Slot(presenter, "slotstart", 1, 0);
	Check(presenter.State.Slots[1].Start == 0 && presenter.State.Slots[2].Start == 0, "Random is open to every row");
	Choose_Slot(presenter, "slotstart", 1, 9);
	Check(presenter.State.Slots[1].Start == 0, "a start past the list is ignored");

	Choose_Slot(presenter, "slotside", 1, 3);
	Choose_Slot(presenter, "slotteam", 1, 2);
	Check(presenter.State.Slots[1].Side == 3 && presenter.State.Slots[1].Team == 2, "a row takes a country and a team");
	Choose_Slot(presenter, "slotteam", 1, 9);
	Check(presenter.State.Slots[1].Team == 2, "a team past the last is ignored");

	// What the settings file keeps.
	UISkirmishState reread = presenter.State;
	std::string const kept = UI_Skirmish_Slot_Text(reread, 1);
	Check(kept.rfind("3,12,", 0) == 0 && kept.size() > 5 && kept.compare(kept.size() - 9, 9, ",2,0,0,-1") == 0, "a row's text holds its kind, its country's value, its color, its start, its team, its free color, its AI and its style");
	reread.Slots[1].Custom = Player_Color_Pack(HSVClass(10, 200, 200));
	std::string const freed = UI_Skirmish_Slot_Text(reread, 1);
	reread.Slots[1] = UISkirmishSlot();
	UI_Skirmish_Slot_Parse(reread, 1, freed);
	Check(reread.Slots[1].Custom == Player_Color_Pack(HSVClass(10, 200, 200)), "a row's free color reads back as it was written");
	reread.Slots[1] = UISkirmishSlot();
	UI_Skirmish_Slot_Parse(reread, 1, kept);
	Check(UI_Skirmish_Slot_Text(reread, 1) == kept, "a row's text reads back as it was written");
	UI_Skirmish_Slot_Parse(reread, 1, "4,99,1,9,3");
	Check(reread.Slots[1].Kind == UI_SKIRMISH_SLOT_HARD && reread.Slots[1].Side == 0 && reread.Slots[1].Start == 0, "a country or start the lists no longer hold reads back as Random");
	reread.ComputerAI = 1;
	UI_Skirmish_Slot_Parse(reread, 1, "4,12,1,0,3,0");
	Check(reread.Slots[1].AI == 1, "text of before each computer player had its AI takes the one the lobby had");
	UI_Skirmish_Slot_Parse(reread, 1, "garbage");
	Check(reread.Slots[1].Kind == UI_SKIRMISH_SLOT_HARD, "text that is not a row's leaves the row alone");

	// The map's size changes the list.
	service.Shrink = true;
	Drive(presenter, "map");
	Check(!presenter.Result.has_value() && service.Picked == 1, "the map button runs the map dialog over the setup, which stays open");
	Check(presenter.State.MapName == "Picked map" && presenter.State.Rows == 2, "the setup takes the map that came back and shows the rows it holds");
	Check(presenter.State.Slots[1].Start <= 2 && !presenter.State.Slots[2].Active, "a start the new map lacks becomes Random and rows past the new count do not play");

	// A game with computer players needs one who is not an ally of everyone.
	Choose_Slot(presenter, "slotteam", 0, 1);
	Choose_Slot(presenter, "slotteam", 1, 1);
	Drive(presenter, "ok");
	Check(!presenter.Result.has_value() && !presenter.State.Notice.empty() && service.Asked == 0, "players who are all on one team do not start a game, and the notice says why");
	Choose_Slot(presenter, "slotteam", 1, 2);
	Check(presenter.State.Notice.empty(), "a change to the list takes the notice away");

	presenter.State.Bases = false;
	presenter.State.ShortGame = false;
	Drive(presenter, "short", 1);
	Check(presenter.State.ShortGame && presenter.State.Bases, "asking for a short game brings bases back");
	Drive(presenter, "bases", 0);
	Check(!presenter.State.Bases && !presenter.State.ShortGame, "taking bases away ends the short game");

	Drive(presenter, "credits", 99999);
	Check(presenter.State.Credits == 10000, "a reading past its bound is held at it");

	service.Startable = false;
	Drive(presenter, "ok");
	Check(!presenter.Result.has_value() && service.Asked == 1, "a map that cannot hold the players leaves the setup open");
	service.Startable = true;
	Drive(presenter, "ok");
	Check(presenter.Result.has_value() && presenter.Choice == UI_SKIRMISH_START, "and one that can starts the game");

	view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, "changing the player list raises no RmlUi warning or error");

	view->Release();
	context.Update();
}


// With no computer player the person plays alone: the setup starts whatever the team boxes say, and
// the service's map check still holds the setup open.
void Test_Skirmish_Solo(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	UISkirmishState state;
	state.Handle = "Player";
	Fill_Skirmish_Lists(state);
	state.Slots.resize(UI_SKIRMISH_MAX_SLOTS);
	state.Slots[1].Kind = UI_SKIRMISH_SLOT_OPEN;
	state.Slots[2].Kind = UI_SKIRMISH_SLOT_CLOSED;

	RecordingSkirmishServiceClass service;
	UISkirmishPresenterClass presenter(service, state);
	std::unique_ptr<UIViewClass> view = UI_Skirmish_View(presenter);

	Check(Rml(*view).Prepare(context), "the solo skirmish view prepares against the test context");
	view->Show(false);
	view->Sync();
	context.Update();
	context.Render();
	Check(presenter.State.Computer_Count() == 0 && presenter.State.Is_Active(0) && !presenter.State.Is_Active(1), "a setup with no computer player plays only the person");

	Choose_Slot(presenter, "slotteam", 0, 2);
	Drive(presenter, "ok");
	Check(presenter.Result.has_value() && presenter.Choice == UI_SKIRMISH_START && service.Asked == 1, "the person alone starts a game, whatever team they are on");
	Check(presenter.State.Notice.empty(), "and a game against nobody leaves no notice");

	view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the solo setup raises no RmlUi warning or error");
	view->Release();
	context.Update();

	RecordingSkirmishServiceClass refusing;
	refusing.Startable = false;
	UISkirmishPresenterClass refused(refusing, state);
	std::unique_ptr<UIViewClass> refused_view = UI_Skirmish_View(refused);
	Drive(refused, "ok");
	Check(!refused.Result.has_value() && refusing.Asked == 1, "a map too small for the person alone leaves the setup open");
	refused_view->Release();
	context.Update();
}


static void Collect_Outside(Rml::Element * element, Rml::Vector2f low, Rml::Vector2f high, std::vector<std::string> & outside)
{
	for (int index = 0; index < element->GetNumChildren(); index++) {
		Rml::Element * child = element->GetChild(index);
		if (!child->IsVisible()) {
			continue;
		}

		Rml::Vector2f offset = child->GetAbsoluteOffset(Rml::BoxArea::Border);
		Rml::Vector2f size = child->GetBox().GetSize(Rml::BoxArea::Border);
		if (size.x > 0.0f && size.y > 0.0f
			&& (offset.x < low.x - 0.5f || offset.y < low.y - 0.5f || offset.x + size.x > high.x + 0.5f || offset.y + size.y > high.y + 0.5f)) {
			outside.push_back(child->GetTagName() + "#" + child->GetId() + "." + child->GetClassNames());
		}
		Collect_Outside(child, low, high, outside);
	}
}


// Makes the current directory a folder with a menu style's own files laid over the shipped ones, and gives back the one it was.
static std::filesystem::path Enter_Style_Folder(std::string const & name, char const * style)
{
	std::filesystem::path const shipped(OPENTS_UI_DIR);
	std::filesystem::path const folder = TestScratch::Folder(name);
	for (std::filesystem::path const & from : {shipped, shipped / "themes" / style}) {
		for (std::filesystem::directory_entry const & entry : std::filesystem::directory_iterator(from)) {
			if (entry.is_regular_file()) {
				std::filesystem::copy_file(entry.path(), folder / entry.path().filename(), std::filesystem::copy_options::overwrite_existing);
			}
		}
	}

	std::filesystem::path const before = std::filesystem::current_path();
	std::filesystem::current_path(folder);
	Rml::Factory::ClearStyleSheetCache();
	Rml::Factory::ClearTemplateCache();
	return(before);
}


// Lays the setup out the way a menu style does: the style's own files laid over the shipped ones, in
// a context the size the style is designed for, with every seat a map could hold in use.
static void Check_Skirmish_Layout(Rml::Context & context, CountingSystemInterfaceClass & system, char const * style, int width, int height, Rml::Vector2f panel)
{
	std::filesystem::path const before = Enter_Style_Folder(std::string("skirmish-") + style, style);
	context.SetDimensions(Rml::Vector2i(width, height));

	std::string const name = std::string("the ") + style + " menu style";
	int problems = system.Problems;

	UISkirmishState state;
	state.Handle = "Player";
	Fill_Skirmish_Lists(state);
	for (int index = 5; index <= 8; index++) {
		UISkirmishOption start;
		start.Label = std::to_string(index);
		start.Value = index;
		state.Starts.push_back(start);
	}
	state.Slots.resize(UI_SKIRMISH_MAX_SLOTS);
	for (int row = 1; row < DEFAULT_START_WAYPOINTS; row++) {
		state.Slots[row].Kind = UI_SKIRMISH_SLOT_HARD;
		state.Slots[row].Side = 1;
	}
	state.MapName = "Grand Canyon (2-8)";
	state.CreditsMin = 2500;
	state.CreditsMax = 10000;
	state.CreditsStep = 250;
	state.Credits = 5000;
	state.TechLevelMax = 10;
	state.Notice = "Put a player on a different team to start.";

	RecordingSkirmishServiceClass service;
	UISkirmishPresenterClass presenter(service, state);
	std::unique_ptr<UIViewClass> view = UI_Skirmish_View(presenter);

	Check(Rml(*view).Prepare(context), (name + " prepares the setup").c_str());
	view->Show(false);
	view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, (name + " draws the setup without an RmlUi warning or error").c_str());

	Rml::ElementDocument * document = Rml(*view).Document();
	Rml::Element * reveal = document->GetElementById("reveal");
	Check(reveal != nullptr && reveal->GetBox().GetSize(Rml::BoxArea::Border) == panel, (name + " sizes the setup's panel").c_str());
	if (reveal != nullptr) {
		Rml::Vector2f const low = reveal->GetAbsoluteOffset(Rml::BoxArea::Border);
		Rml::Vector2f const high = low + reveal->GetBox().GetSize(Rml::BoxArea::Border);
		Check(low.x >= 0.0f && low.y >= 0.0f && high.x <= (float)width && high.y <= (float)height, (name + " fits the panel in the screen").c_str());

		std::vector<std::string> outside;
		Collect_Outside(Rml(*view).Document()->GetElementById("content"), low, high, outside);
		for (std::string const & lost : outside) {
			std::printf("  outside the panel: %s\n", lost.c_str());
		}
		Check(outside.empty(), (name + " keeps everything in the setup inside its panel with eight rows").c_str());
	}

	Rml::ElementList everyone;
	document->GetElementById("seats")->GetElementsByClassName(everyone, "seat");
	float bottom = -1.0f;
	int shown = 0;
	bool stacked = true;
	for (Rml::Element * row : everyone) {
		if (!Is_Shown(row)) {
			continue;
		}

		shown++;
		float top = row->GetAbsoluteOffset(Rml::BoxArea::Border).y;
		stacked = stacked && top >= bottom - 0.5f;
		bottom = top + row->GetBox().GetSize(Rml::BoxArea::Border).y;
	}
	Check(stacked && shown == DEFAULT_START_WAYPOINTS, (name + " stacks the eight rows without overlap").c_str());

	for (char const * window : {"optionsopen", "computeropen"}) {
		Drive(presenter, window, 1);
		Show_Again(*view, context);
		Rml::Element * const box = document->GetElementById(std::string(window) == "optionsopen" ? "options-window" : "computer-window");
		Rml::Vector2f const low = reveal->GetAbsoluteOffset(Rml::BoxArea::Border);
		std::vector<std::string> outside;
		Collect_Outside(box->GetParentNode(), low, low + reveal->GetBox().GetSize(Rml::BoxArea::Border), outside);
		for (std::string const & lost : outside) {
			std::printf("  outside the panel: %s\n", lost.c_str());
		}
		Check(Is_Shown(box) && outside.empty(), (name + " keeps the open window inside the panel").c_str());
		Drive(presenter, "cancel");
	}
	Check(system.Problems == problems, (name + " opens the windows without an RmlUi warning or error").c_str());

	view->Release();
	context.Update();

	std::filesystem::path const folder = std::filesystem::current_path();
	std::filesystem::current_path(before);
	std::filesystem::remove_all(folder);
	Rml::Factory::ClearStyleSheetCache();
	Rml::Factory::ClearTemplateCache();
	context.SetDimensions(Rml::Vector2i(1280, 800));
}


void Test_Mission_Score_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	std::filesystem::path const before = Enter_Style_Folder("missionscore-modern", "modern");
	Rml::Vector2i const size = context.GetDimensions();

	UIMissionScoreState state;
	state.Title = "Mission Score";
	state.Mission = "Time Lapse";
	state.Rank = "Your rank is: 1st Lieutenant";
	state.Message = "Your quick thinking caught both the Soviets and Yuri off guard. The Soviet invasion of San Francisco has been thwarted, and Yuri's plans have been thrown into disarray. Well done, Commander.";
	state.EnemiesLabel = "Enemies Destroyed";
	state.EnemiesValue = "1234";
	state.ParLabel = "Par Time";
	state.ParValue = "00:20:00";
	state.YourLabel = "Your Time";
	state.YourValue = "12:34:56";
	state.Difficulty = "Hard";
	state.Medal = 4;
	state.ContinueCaption = "Continue";
	state.ContinueTip = "Continue to the next scenario.";

	FakeClockClass clock;
	int pictures = 0;
	auto const picture = [&pictures](UIMapPreviewImage & image) {
		pictures++;
		image.Width = 424;
		image.Height = 220;
		image.Pixels.assign(424 * 220 * 4, 128);
		return(true);
	};

	auto const choice_of = [&](char const * intent) {
		UIMissionScorePresenterClass presenter(state, clock, picture);
		Drive(presenter, intent);
		return(presenter.Result.has_value() ? (int)presenter.Choice : -1);
	};
	Check(choice_of("continue") == (int)UIMissionScoreChoice::Continue && choice_of("ok") == (int)UIMissionScoreChoice::Continue, "the mission score goes on with its button and with Enter");
	Check(choice_of("replay") == (int)UIMissionScoreChoice::Replay && choice_of("mainmenu") == (int)UIMissionScoreChoice::MainMenu, "the mission score offers the mission again and the main menu");
	Check(choice_of("cancel") == -1, "Escape does not leave the mission score");

	pictures = 0;
	clock.Now = 0;
	UIMissionScorePresenterClass animated(state, clock, picture);
	Check(pictures == 1, "the emblem shows its first frame at once");
	clock.Now = 99;
	animated.Refresh();
	Check(pictures == 1, "the emblem holds a frame for a tenth of a second");
	clock.Now = 100;
	animated.Refresh();
	animated.Refresh();
	Check(pictures == 2, "the emblem then steps by one frame");

	UIMissionScorePresenterClass still(state, clock, [](UIMapPreviewImage &) { return(false); });
	Check(still.Emblem.Generation == 0, "a side with no emblem shows none");

	int const problems = system.Problems;
	UIMissionScorePresenterClass presenter(state, clock, picture);
	std::unique_ptr<UIViewClass> view = UI_Mission_Score_View(presenter);
	Check(Rml(*view).Prepare(context), "the mission score prepares against the test context");
	view->Show(true);
	view->Sync();
	context.Update();
	context.Render();
	Check(system.Problems == problems, "the mission score raises no RmlUi warning or error");

	Rml::ElementDocument * document = Rml(*view).Document();
	Check(document->QuerySelector("#star.gold") != nullptr, "the mission score shows the star of the difficulty");
	auto const edge = [document](char const * id) {
		Rml::Element * const element = document->GetElementById(id);
		return(element == nullptr ? Rml::Vector2f(100000.0f, 100000.0f) : element->GetAbsoluteOffset(Rml::BoxArea::Border) + element->GetBox().GetSize(Rml::BoxArea::Border));
	};
	Rml::Vector2f const window = edge("reveal");
	bool inside = true;
	for (char const * const id : {"side-emblem", "words", "your", "replay", "continue"}) {
		inside = inside && edge(id).x < window.x - 8.0f && edge(id).y < window.y - 8.0f;
	}
	Check(inside && window.y - edge("continue").y < 40.0f, "the mission score fits its window, with the buttons at its foot");
	Rml::Element * const emblem = document->GetElementById("side-emblem");
	Check(emblem != nullptr && emblem->GetClientWidth() == 424.0f && emblem->GetClientHeight() == 220.0f, "the emblem keeps the shape of its frames");
	Rml::Element * const words = document->GetElementById("words");
	Check(words != nullptr && words->GetScrollHeight() <= words->GetClientHeight() + 1.0f, "a long commendation fits beside the emblem");
	view->Release();
	context.Update();

	context.SetDimensions(size);
	std::filesystem::path const folder = std::filesystem::current_path();
	std::filesystem::current_path(before);
	std::filesystem::remove_all(folder);
	Rml::Factory::ClearStyleSheetCache();
	Rml::Factory::ClearTemplateCache();
}


void Test_Briefing_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	std::filesystem::path const before = Enter_Style_Folder("briefing-modern", "modern");
	int const problems = system.Problems;

	std::string story = "First line of the story.\n\n";
	for (int word = 0; word < 400; word++) {
		story += "reinforcements ";
	}
	std::string unbroken;
	for (int letter = 0; letter < 200; letter++) {
		unbroken += "\xE4\xBD\xA0";
	}

	auto const state_of = [](std::string const & text, bool video) {
		UIBriefingState state;
		state.Mission = "Time Lapse";
		state.Rows = UI_Briefing_Rows(text);
		state.CloseCaption = "Back";
		state.Video = video;
		return(state);
	};
	auto const bottom = [](Rml::Element * element) {
		return(element->GetAbsoluteOffset(Rml::BoxArea::Border).y + element->GetBox().GetSize(Rml::BoxArea::Border).y);
	};

	float short_height = 0.0f;
	{
		UIBriefingPresenterClass presenter(state_of("Short.\n\nObjective 1: Win.", false));
		std::unique_ptr<UIViewClass> view = UI_Briefing_View(presenter);
		Check(Rml(*view).Prepare(context), "the briefing prepares against the test context");
		view->Show(true);
		context.Update();
		view->Placed();
		Rml::ElementDocument * document = Rml(*view).Document();
		short_height = document->GetElementById("reveal")->GetClientHeight();
		Rml::ElementList marks;
		document->QuerySelectorAll(marks, ".item.objective .label");
		Check(marks.size() == 1, "an objective shows its mark");
		Check(document->GetElementById("video") == nullptr || !document->GetElementById("video")->IsVisible(), "a mission without a movie offers none");
		Press(context, Rml::Input::KI_RETURN);
		presenter.Drain();
		Check(presenter.Result.has_value() && !presenter.ChoseVideo, "Enter closes the briefing");
		view->Release();
		context.Update();
	}

	{
		UIBriefingPresenterClass presenter(state_of(story + "\n" + unbroken + "\nObjective 1: " + unbroken, true));
		std::unique_ptr<UIViewClass> view = UI_Briefing_View(presenter);
		Rml(*view).Prepare(context);
		view->Show(true);
		context.Update();
		view->Placed();
		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * const window = document->GetElementById("reveal");
		Rml::Element * const text = document->GetElementById("briefing");
		float const height = (float)context.GetDimensions().y;
		float const top = window->GetAbsoluteOffset(Rml::BoxArea::Border).y;
		Check(window->GetClientHeight() > short_height && top >= 0.0f && bottom(window) <= height && std::fabs(top - (height - bottom(window))) <= 2.0f,
			"the window grows with its text, stays on the screen and stands in its middle");
		Check(bottom(document->GetElementById("resume")) < bottom(window), "the buttons stand inside the window under a long text");
		Check(text->GetScrollHeight() > text->GetClientHeight() && text->GetScrollWidth() <= text->GetClientWidth() + 1.0f,
			"a long text scrolls down and never sideways, also without spaces");

		Press(context, Rml::Input::KI_DOWN);
		float const line = text->GetScrollTop();
		Press(context, Rml::Input::KI_NEXT);
		float const page = text->GetScrollTop();
		Press(context, Rml::Input::KI_END);
		float const end = text->GetScrollTop();
		Press(context, Rml::Input::KI_HOME);
		Check(line > 0.0f && line < 80.0f && page > line + 80.0f && end > page && text->GetScrollTop() == 0.0f, "the arrow, page, End and Home keys scroll the text");

		Rml::Vector2f const middle = text->GetAbsoluteOffset(Rml::BoxArea::Border) + text->GetBox().GetSize(Rml::BoxArea::Border) * 0.5f;
		context.ProcessMouseMove((int)middle.x, (int)middle.y, 0);
		context.ProcessMouseWheel(Rml::Vector2f(0.0f, 1.0f), 0);
		for (int pass = 0; pass < 20; pass++) {
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
			context.Update();
		}
		Check(text->GetScrollTop() > 0.0f, "the mouse wheel scrolls the text");

		Click(context, document->GetElementById("video"));
		presenter.Drain();
		Check(presenter.Result.has_value() && presenter.ChoseVideo, "the video button asks for the briefing movie");
		view->Release();
		context.Update();
	}

	UIBriefingPresenterClass escaped(state_of("Short.", false));
	Drive(escaped, "video");
	Check(!escaped.Result.has_value(), "a movie the mission lacks is not asked for");
	Drive(escaped, "cancel");
	Check(escaped.Result.has_value() && !escaped.ChoseVideo, "Escape closes the briefing");
	Check(system.Problems == problems, "the briefing raises no RmlUi warning or error");

	std::filesystem::path const folder = std::filesystem::current_path();
	std::filesystem::current_path(before);
	std::filesystem::remove_all(folder);
	Rml::Factory::ClearStyleSheetCache();
	Rml::Factory::ClearTemplateCache();
}


void Test_Score_Screen(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	std::filesystem::path const before = Enter_Style_Folder("score-modern", "modern");
	Rml::Vector2i const size = context.GetDimensions();

	for (int count : {1, 2, 8, 9, 14, 16, 20}) {
		std::string const name = "the result of " + std::to_string(count) + " players";
		int const problems = system.Problems;

		UIScoreState state;
		state.Result = "Victory";
		state.Title = "Multiplayer Score";
		state.Map = "A map with a name long enough to reach the game's number and the time of the match";
		state.Game = "Game: 12";
		state.Time = "01:23:45";
		state.PlayerHeading = "Player";
		state.KillsHeading = "Kills";
		state.LossesHeading = "Losses";
		state.BuiltHeading = "Built";
		state.ScoreHeading = "Score";
		state.ContinueCaption = "Continue";
		for (int index = 0; index < count; index++) {
			UIScorePlayer player;
			player.Rank = std::to_string(index + 1);
			player.Name = "A player with a long name";
			player.Country = "Great Britain";
			player.Outcome = index == 0 ? "Winner" : "Defeated";
			player.ChipStyle = "background-color: #ff0000";
			player.Winner = index == 0;
			player.Local = index == 0;
			player.Kills = 1000;
			player.Losses = 500;
			player.Built = 100;
			player.Score = 40000 / (index + 1);
			state.Players.push_back(player);
		}

		FakeClockClass clock;
		int reports = 0;
		for (char const * const key : {"ok", "cancel"}) {
			UIScorePresenterClass keyed(state, clock, []() {});
			Drive(keyed, key);
			Check(keyed.Result.has_value() && *keyed.Result == UI_RESULT_ACCEPTED, (name + " goes on at Enter and at Escape").c_str());
		}
		UIScorePresenterClass presenter(state, clock, [&reports]() { reports++; });
		std::unique_ptr<UIViewClass> view = UI_Score_View(presenter);
		Check(Rml(*view).Prepare(context), (name + " prepares against the test context").c_str());
		view->Show(true);
		presenter.Refresh();
		Check(presenter.State.Players[0].KillsShown == 0 && !presenter.Counted(), (name + " starts from zero").c_str());
		clock.Now = 600;
		presenter.Refresh();
		Check(presenter.State.Players[0].KillsShown == 500 && !presenter.Counted(), (name + " is half counted at half the time").c_str());
		clock.Now = 5000;
		presenter.Refresh();
		Check(presenter.State.Players[0].KillsShown == 1000 && presenter.State.Players[0].ScoreShown == 40000 && presenter.Counted(), (name + " ends on the final figures").c_str());
		view->Sync();
		context.Update();
		context.Render();
		Check(system.Problems == problems, (name + " raises no RmlUi warning or error").c_str());

		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * content = document->GetElementById("content");
		Rml::Element * actions = document->GetElementById("actions");
		Rml::Element * reveal = document->GetElementById("reveal");
		bool inside = content != nullptr && actions != nullptr && reveal != nullptr;
		if (inside) {
			float const bottom = actions->GetAbsoluteOffset(Rml::BoxArea::Border).y + actions->GetBox().GetSize(Rml::BoxArea::Border).y;
			float const floor = reveal->GetAbsoluteOffset(Rml::BoxArea::Border).y + reveal->GetBox().GetSize(Rml::BoxArea::Border).y;
			inside = bottom <= floor - 8.0f && floor - bottom < 32.0f;
		}
		Check(inside, (name + " fit the panel, with the buttons at its foot").c_str());

		Rml::Element * heading = document->QuerySelector("#heads .col-score");
		Rml::Element * figure = document->QuerySelector(".row .col-score .number");
		bool aligned = heading != nullptr && figure != nullptr;
		if (aligned) {
			float const heading_right = heading->GetAbsoluteOffset(Rml::BoxArea::Border).x + heading->GetBox().GetSize(Rml::BoxArea::Border).x;
			float const figure_right = figure->GetAbsoluteOffset(Rml::BoxArea::Border).x + figure->GetBox().GetSize(Rml::BoxArea::Border).x;
			aligned = std::abs(heading_right - figure_right) < 3.0f;
		}
		Check(aligned, (name + " keep the Score heading over its column").c_str());

		Drive(presenter, "report");
		Check(reports == 1 && !presenter.Result.has_value(), "reporting a problem leaves the result on the screen");
		Drive(presenter, "continue");
		Check(presenter.Result == UI_RESULT_ACCEPTED, "Continue leaves the result");
		view->Release();
		context.Update();
	}

	context.SetDimensions(size);
	std::filesystem::path const folder = std::filesystem::current_path();
	std::filesystem::current_path(before);
	std::filesystem::remove_all(folder);
	Rml::Factory::ClearStyleSheetCache();
	Rml::Factory::ClearTemplateCache();
}


void Test_Skirmish_Layouts(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	Check_Skirmish_Layout(context, system, "classic", 800, 600, Rml::Vector2f(780.0f, 472.0f));
	Check_Skirmish_Layout(context, system, "modern", 1280, 720, Rml::Vector2f(1200.0f, 672.0f));
}


static std::vector<std::uint8_t> Build_Strike(unsigned int charset, unsigned int first, int height = 4, int ascent = 3)
{
	int const widths[2] = {3, 9};
	std::size_t const name = 130;
	std::size_t const picture = 134;
	std::size_t const second = picture + (std::size_t)((widths[0] + 7) / 8) * height;
	std::size_t const end = second + (std::size_t)((widths[1] + 7) / 8) * height;

	std::vector<std::uint8_t> fnt(end, 0);
	auto word = [&fnt](std::size_t at, unsigned int value) {
		fnt[at] = (std::uint8_t)(value & 0xFF);
		fnt[at + 1] = (std::uint8_t)(value >> 8);
	};

	word(0x00, 0x200);
	word(0x44, 8);
	word(0x4A, (unsigned int)ascent);
	fnt[0x55] = (std::uint8_t)charset;
	word(0x58, (unsigned int)height);
	fnt[0x5F] = (std::uint8_t)first;
	fnt[0x60] = (std::uint8_t)(first + 1);
	word(0x69, (unsigned int)name);
	word(0x6B, 0);

	word(0x76, (unsigned int)widths[0]);
	word(0x78, (unsigned int)picture);
	word(0x7A, (unsigned int)widths[1]);
	word(0x7C, (unsigned int)second);
	word(0x7E, 0);
	word(0x80, (unsigned int)end);

	fnt[name] = 'T';
	fnt[name + 1] = 0;
	fnt[picture] = 0xA0;
	fnt[second + (std::size_t)height] = 0x80;
	return(fnt);
}


static std::vector<std::uint8_t> Build_Font_Image(std::vector<std::vector<std::uint8_t>> const & fnts)
{
	std::vector<std::size_t> starts;
	std::size_t at = 0x100;
	for (std::vector<std::uint8_t> const & fnt : fnts) {
		starts.push_back(at);
		at += ((fnt.size() + 15) / 16) * 16;
	}

	std::vector<std::uint8_t> image(at, 0);
	auto word = [&image](std::size_t place, unsigned int value) {
		image[place] = (std::uint8_t)(value & 0xFF);
		image[place + 1] = (std::uint8_t)(value >> 8);
	};

	image[0] = 'M';
	image[1] = 'Z';
	word(0x3C, 0x40);
	image[0x40] = 'N';
	image[0x41] = 'E';
	word(0x40 + 0x24, 0x40);

	word(0x80, 4);
	word(0x82, 0x8008);
	word(0x84, (unsigned int)fnts.size());

	std::size_t entry = 0x8A;
	for (std::size_t index = 0; index < fnts.size(); index++) {
		std::size_t padded = ((fnts[index].size() + 15) / 16) * 16;
		word(entry, (unsigned int)(starts[index] >> 4));
		word(entry + 2, (unsigned int)(padded >> 4));
		std::memcpy(image.data() + starts[index], fnts[index].data(), fnts[index].size());
		entry += 12;
	}
	word(entry, 0);
	return(image);
}


static std::vector<std::uint8_t> Build_Font_Image(std::vector<std::uint8_t> const & fnt)
{
	return(Build_Font_Image(std::vector<std::vector<std::uint8_t>>{fnt}));
}


static bool Read_Strike(std::vector<std::uint8_t> const & fnt, UIRasterStrike & strike)
{
	return(UI_Read_Raster_Strike(std::span<std::uint8_t const>(fnt.data(), fnt.size()), strike));
}


/// The color button and the free color picker: the names the button shows, which presets another
/// row takes, where the marker sits, and how the arrow keys move through the presets.
void Test_Colour_Picker(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	int problems = system.Problems;

	Check(UI_Color_Name("Gold", 0) == "Gold", "a stock color is named by its label");
	Check(UI_Color_Name("", Player_Color_From_RGB(RGBClass(0x00, 0x72, 0xB2))) == "Safe blue", "a free color that is exactly a preset takes the preset's name");
	Check(UI_Color_Name("", Player_Color_Pack(HSVClass(0, 255, 255))) == "Custom (near Red)", "any other free color is named for the nearest preset");
	Check(UI_Color_Button_Name("", Player_Color_Pack(HSVClass(0, 255, 255))) == "Custom" && UI_Color_Button_Name("", Player_Color_From_RGB(RGBClass(0x00, 0x72, 0xB2))) == "Safe blue", "the color button says Custom for such a color, and keeps a preset's name");

	RGBClass const safe_blue = Player_Color_Preview(Player_Color_From_RGB(RGBClass(0x00, 0x72, 0xB2)));
	UIColorPickRival blue_rival;
	blue_rival.Custom = true;
	blue_rival.Color = safe_blue;
	UIColorPickRival stock_rival;
	stock_rival.Color = UI_Stock_Color_RGB(0);
	UIColorPickRival gold_rival;
	gold_rival.Custom = true;
	gold_rival.Color = UI_Stock_Color_RGB(0);

	auto caption = [](UIColorPickState const & picker, char const * label) {
		for (UIColorPresetOption const & option : picker.Presets) {
			if (option.Label == label) {
				return(option.Caption);
			}
		}
		return(std::string());
	};
	auto taken = [&caption](UIColorPickState const & picker, char const * label) {
		return(caption(picker, label) != label);
	};

	UIColorPickState picker;
	UI_Color_Pick_Open(picker, 0, 0, 1, std::vector<UIColorPickRival>{blue_rival, stock_rival});
	Check(taken(picker, "Safe blue") && !taken(picker, "Safe orange"), "a preset that clashes with another row's free color is taken");
	Check(caption(picker, "Safe blue").ends_with("(in\xC2\xA0use)") && caption(picker, "Gold").ends_with("(in\xC2\xA0use)"), "the free and the stock color another row has are marked in use");
	int close = 0;
	for (UIColorPresetOption const & option : picker.Presets) {
		close += option.Caption.ends_with("(too\xC2\xA0" "close)") ? 1 : 0;
	}
	Check(close > 0, "a free preset like another row's color is marked too close");

	UI_Color_Pick_Open(picker, 0, 0, 1, std::vector<UIColorPickRival>{gold_rival});
	Check(taken(picker, "Gold") && !taken(picker, "Safe blue"), "a free color of another row takes the stock preset it matches, and the list is marked again on each open");

	// The brightness slider reports its own value when the picker opens; that must not turn a stock color custom.
	UIColorPickState stock_picker;
	UI_Color_Pick_Open(stock_picker, 0, 0, 0, std::vector<UIColorPickRival>());
	UI_Color_Pick_Value(stock_picker, stock_picker.Value);
	Check(stock_picker.Custom == 0, "a brightness report equal to the picker's own leaves a stock color stock");

	UISkirmishState state;
	state.Handle = "Player";
	Fill_Skirmish_Lists(state);
	state.Slots.resize(UI_SKIRMISH_MAX_SLOTS);
	state.Slots[0].Custom = Player_Color_From_RGB(RGBClass(0x00, 0x72, 0xB2));
	state.Slots[1].Kind = UI_SKIRMISH_SLOT_MEDIUM;
	state.Preview.Width = 4;
	state.Preview.Height = 2;
	state.Preview.Pixels.assign(4 * 2 * 4, 200);
	state.Preview.Generation = 1;

	RecordingSkirmishServiceClass service;
	UISkirmishPresenterClass presenter(service, state);
	std::unique_ptr<UIViewClass> view = UI_Skirmish_View(presenter);

	Check(Rml(*view).Prepare(context), "the colour test's skirmish view prepares");
	view->Show(false);
	view->Sync();
	context.Update();
	context.Render();

	Rml::ElementDocument * document = Rml(*view).Document();
	Rml::Element * first_button = document->GetElementById("swatch0");
	Check(first_button != nullptr && first_button->GetInnerRML().find("Safe blue") != std::string::npos, "a free color's button shows the name of its preset");
	Check(document->GetElementById("swatch1") != nullptr && !document->GetElementById("swatch1")->HasAttribute("disabled"), "a computer player's color button is on");

	Drive(presenter, "pickopen", 1);
	view->Sync();
	context.Update();
	context.Render();

	Rml::Element * marker = document->GetElementById("field-marker");
	std::string const placed = marker != nullptr ? marker->GetAttribute<Rml::String>("style", "") : std::string();
	Check(placed.find("left: ") != std::string::npos && placed.find("top: ") != std::string::npos, "the picker's marker is placed by its style");

	int expected = 0;
	for (UIColorPresetOption const & option : presenter.State.Picker.Presets) {
		expected += option.Taken ? 1 : 0;
	}
	Rml::ElementList marked;
	document->GetElementsByClassName(marked, "taken");
	Check(expected > 0 && (int)marked.size() == expected, "the picker marks each preset another row's color takes, and each one says in use");

	Drive(presenter, "pickfield", 96, "0");
	Drive(presenter, "pickok");
	view->Sync();
	context.Update();
	context.Render();
	Check(!presenter.State.Picker.Open && presenter.State.Slots[1].Custom != 0, "a color picked on the wheel is kept as a free color");
	Rml::Element * wheel_button = document->GetElementById("swatch1");
	Check(wheel_button != nullptr && wheel_button->GetInnerRML().find(">Custom<") != std::string::npos && wheel_button->GetInnerRML().find("Red") == std::string::npos, "the color button of a wheel color says Custom, not the stock color it sat on");
	Check(presenter.State.Slots[1].ColorTip.rfind("Custom (near ", 0) == 0 && wheel_button->GetAttribute<Rml::String>("tip", "") == presenter.State.Slots[1].ColorTip, "its hover tip names the nearest preset");
	Check(marker != nullptr && marker->GetAttribute<Rml::String>("style", "") != placed, "the marker moves when the wheel color changes");

	Drive(presenter, "pickopen", 1);
	view->Sync();
	context.Update();
	context.Render();
	Rml::Element * presets = document->GetElementById("presets");
	int captioned = 0;
	for (int child = 0; presets != nullptr && child < presets->GetNumChildren(); child++) {
		std::string const text = presets->GetChild(child)->GetInnerRML();
		captioned += text.find("(in\xC2\xA0use)") != std::string::npos || text.find("(too\xC2\xA0" "close)") != std::string::npos ? 1 : 0;
	}
	int taken_now = 0;
	for (UIColorPresetOption const & option : presenter.State.Picker.Presets) {
		taken_now += option.Taken ? 1 : 0;
	}
	Check(captioned == taken_now, "each taken preset's caption says in use or too close, and no other does");
	Check(presets != nullptr && presets->IsClassSet("grid") && presets->GetNumChildren() > 2, "the presets form a grid of buttons");
	if (presets != nullptr && presets->GetNumChildren() > 2) {
		Rml::Element * origin = presets->GetChild(1);
		origin->Focus();
		Press(context, Rml::Input::KI_RIGHT);
		Check(context.GetFocusElement() == presets->GetChild(2), "the right arrow key moves the focus to the next preset");
		Press(context, Rml::Input::KI_LEFT);
		Check(context.GetFocusElement() == presets->GetChild(1), "the left arrow key moves the focus back");
		Press(context, Rml::Input::KI_DOWN);
		Rml::Element * below = context.GetFocusElement();
		Check(below != nullptr && below != presets->GetChild(1) && below->GetAbsoluteOffset(Rml::BoxArea::Border).y > presets->GetChild(1)->GetAbsoluteOffset(Rml::BoxArea::Border).y, "the down arrow key moves the focus to a preset in the row below");
	}

	Drive(presenter, "pickcancel");
	view->Sync();
	context.Update();
	view->Release();
	context.Update();

	Check(system.Problems == problems, "the colour picker raises no RmlUi warning or error");
}


void Test_Raster_Font(void)
{
	char32_t const CYRILLIC_A = 0x0410;
	char32_t const CYRILLIC_BE = 0x0411;
	char32_t const EURO = 0x20AC;

	std::vector<std::uint8_t> fnt = Build_Strike(0, 'A');

	UIRasterStrike strike;
	Check(Read_Strike(fnt, strike), "a strike reads");
	Check(strike.Points == 8 && strike.Height == 4 && strike.Ascent == 3, "a strike carries its size and its baseline");
	Check(strike.Face == "T", "a strike names its face");
	Check(strike.Advance(U'A') == 3 && strike.Advance(U'B') == 9, "a character's advance is its own width");
	Check(strike.Advance(U'C') == 0 && strike.Find(U'C') == nullptr, "a character the strike does not carry has no width");
	Check(strike.Find(U'A') != nullptr && strike.Find(U'A')->Coverage.size() == 12
		&& strike.Find(U'A')->Coverage[0] == 255 && strike.Find(U'A')->Coverage[1] == 0 && strike.Find(U'A')->Coverage[2] == 255,
		"a glyph's first row comes out of the top bits of its first column");
	Check(strike.Find(U'B') != nullptr && strike.Find(U'B')->Coverage[8] == 255 && strike.Find(U'B')->Coverage[0] == 0,
		"a glyph wider than eight reads its ninth pixel from a second column");

	std::vector<std::uint8_t> clipped(fnt.begin(), fnt.begin() + 140);
	UIRasterStrike refused;
	Check(!UI_Read_Raster_Strike(std::span<std::uint8_t const>(clipped.data(), clipped.size()), refused), "a strike cut short is refused");

	Check(UI_Raster_Charset_Page(0) == 1252 && UI_Raster_Charset_Page(238) == 1250 && UI_Raster_Charset_Page(204) == 1251
		&& UI_Raster_Charset_Page(161) == 1253 && UI_Raster_Charset_Page(162) == 1254 && UI_Raster_Charset_Page(186) == 1257,
		"a charset byte names its code page");
	Check(UI_Raster_Charset_Page(177) == 1252 && UI_Raster_Charset_Page(99) == 1252,
		"a charset the engine has no table for is read as the page the dialogs were drawn in");

	UIRasterStrike cyrillic;
	Check(Read_Strike(Build_Strike(204, 0xC0), cyrillic), "a strike in another code page reads");
	Check(cyrillic.Advance(CYRILLIC_A) == 3 && cyrillic.Advance(CYRILLIC_BE) == 9, "its characters are the ones its page shows");
	Check(cyrillic.Advance((char32_t)0xC0) == 0, "the byte itself carries nothing");

	UIRasterStrike ascii;
	Check(Read_Strike(Build_Strike(204, 'A'), ascii) && ascii.Advance(U'A') == 3,
		"the low row is the same character whatever the page");

	UIRasterStrike undefined;
	Check(Read_Strike(Build_Strike(0, 0x80), undefined) && undefined.Glyphs.size() == 1 && undefined.Advance(EURO) == 3,
		"a byte its page leaves undefined is dropped and the one beside it is kept");

	UIRasterStrike control;
	Check(Read_Strike(Build_Strike(0, 0x1F), control) && control.Glyphs.size() == 1 && control.Advance(U' ') == 9,
		"a character below a space is dropped");

	for (UIRasterStrike const & sorted : {strike, cyrillic}) {
		bool ascending = true;
		for (std::size_t index = 1; index < sorted.Glyphs.size(); index++) {
			ascending = ascending && sorted.Glyphs[index - 1].Code < sorted.Glyphs[index].Code;
		}
		Check(ascending, "a strike holds its glyphs in code order, each code once");
	}

	std::vector<std::uint8_t> image = Build_Font_Image(fnt);
	std::vector<UIRasterStrike> strikes;
	Check(UI_Read_Raster_Font(std::span<std::uint8_t const>(image.data(), image.size()), strikes)
		&& strikes.size() == 1 && strikes[0].Advance(U'B') == 9, "a font image gives up the strikes it carries");

	std::vector<UIRasterStrike> twice;
	std::vector<std::uint8_t> pair = Build_Font_Image({Build_Strike(0, 'A'), Build_Strike(204, 0xC0)});
	Check(UI_Read_Raster_Font(std::span<std::uint8_t const>(pair.data(), pair.size()), twice)
		&& twice.size() == 1 && twice[0].Advance(U'A') == 3 && twice[0].Advance(CYRILLIC_A) == 0,
		"a file carrying a second strike of a height it already gave up is read once");

	image[1] = 'X';
	Check(!UI_Read_Raster_Font(std::span<std::uint8_t const>(image.data(), image.size()), strikes) && strikes.empty(),
		"bytes that are not a sixteen-bit image give up nothing");

	std::vector<UIRasterStrike> family;
	family.push_back(strike);
	Check(UI_Merge_Raster_Strikes(family, {cyrillic}) == 2 && family.size() == 1
		&& family[0].Advance(U'A') == 3 && family[0].Advance(CYRILLIC_A) == 3,
		"a merge adds the characters the other cut carries");

	std::vector<std::uint8_t> altered = Build_Strike(0, 'A');
	altered[134] = 0x40;
	UIRasterStrike other;
	Check(Read_Strike(altered, other), "a second cut of the same characters reads");

	std::vector<UIRasterStrike> mine;
	mine.push_back(strike);
	Check(UI_Merge_Raster_Strikes(mine, {other}) == 0
		&& mine[0].Find(U'A')->Coverage[0] == 255 && mine[0].Find(U'A')->Coverage[1] == 0,
		"the strike read first keeps a character both carry");

	std::vector<UIRasterStrike> reversed;
	reversed.push_back(other);
	Check(UI_Merge_Raster_Strikes(reversed, {strike}) == 0
		&& reversed[0].Find(U'A')->Coverage[0] == 0 && reversed[0].Find(U'A')->Coverage[1] == 255,
		"which cut wins follows the order they are merged in, not which ran last");

	UIRasterStrike taller;
	Check(Read_Strike(Build_Strike(204, 0xC0, 5), taller), "a strike of another height reads");
	std::vector<UIRasterStrike> unmatched;
	unmatched.push_back(strike);
	Check(UI_Merge_Raster_Strikes(unmatched, {taller}) == 0 && unmatched.size() == 1,
		"a cut whose height is not already there is left out rather than added beside it");

	UIRasterStrike raised;
	Check(Read_Strike(Build_Strike(204, 0xC0, 4, 2), raised), "a strike on another baseline reads");
	std::vector<UIRasterStrike> mismatched;
	mismatched.push_back(strike);
	Check(UI_Merge_Raster_Strikes(mismatched, {raised}) == 0 && mismatched[0].Advance(CYRILLIC_A) == 0,
		"a cut putting its baseline elsewhere at the same height is left out");

	std::vector<UIRasterCell> cells;
	int width = 0;
	int height = 0;
	Check(UI_Raster_Strike_Layout(family[0], UI_RASTER_ATLAS_LIMIT, cells, width, height)
		&& cells.size() == family[0].Glyphs.size(), "every glyph of a strike gets a cell");
	Check(width <= UI_RASTER_ATLAS_LIMIT && height <= UI_RASTER_ATLAS_LIMIT && height % family[0].Height == 0,
		"the atlas stays inside the limit and is whole rows of the strike");

	bool placed = true;
	for (std::size_t index = 0; index < cells.size(); index++) {
		placed = placed && cells[index].Code == family[0].Glyphs[index].Code
			&& cells[index].X >= 0 && cells[index].X + cells[index].Advance <= width
			&& cells[index].Y >= 0 && cells[index].Y + family[0].Height <= height;
		for (std::size_t earlier = 0; earlier < index; earlier++) {
			bool apart = cells[index].Y != cells[earlier].Y
				|| cells[index].X + cells[index].Advance <= cells[earlier].X
				|| cells[earlier].X + cells[earlier].Advance <= cells[index].X;
			placed = placed && apart;
		}
	}
	Check(placed, "the cells sit inside the atlas in the strike's order without overlapping");

	Check(!UI_Raster_Strike_Layout(family[0], 2, cells, width, height) && cells.empty(),
		"a strike that cannot be laid inside the limit is refused");

	UIRasterStrike nothing;
	Check(!UI_Raster_Strike_Layout(nothing, UI_RASTER_ATLAS_LIMIT, cells, width, height),
		"a strike carrying nothing has no atlas");
}


struct ListRowType
{
	Rml::String Text;
	bool Chosen = false;
};


// The bindings of a list's elements must not read the rows a shorter list no longer has.
void Test_Shrinking_List(Rml::Context & context, CountingSystemInterfaceClass & system)
{
	std::vector<ListRowType> rows;
	Rml::DataModelConstructor constructor = context.CreateDataModel("shrinkinglist");
	Rml::StructHandle<ListRowType> row = constructor.RegisterStruct<ListRowType>();
	row.RegisterMember("text", &ListRowType::Text);
	row.RegisterMember("chosen", &ListRowType::Chosen);
	constructor.RegisterArray<std::vector<ListRowType>>();
	constructor.Bind("rows", &rows);
	Rml::DataModelHandle model = constructor.GetModelHandle();

	// RmlUi updates views of one depth in the order of their addresses. The holes these blocks leave put the rows' views before the list's.
	std::vector<std::vector<char>> blocks;
	for (int index = 0; index < 20000; index++) {
		blocks.emplace_back(32 + index % 24 * 16);
	}

	Rml::ElementDocument * document = context.LoadDocumentFromMemory(
		"<rml><head><style>body { width: 400px; height: 300px; }</style></head><body data-model=\"shrinkinglist\">"
		"<div data-for=\"row : rows\" data-class-chosen=\"row.chosen\" data-class-first=\"it_index == 0\" data-attr-title=\"row.text\"></div></body></rml>");
	Check(document != nullptr, "a document with a list loads");
	if (document == nullptr) {
		return;
	}

	blocks.clear();
	int const problems = system.Problems;
	for (int round = 0; round < 10; round++) {
		for (int count : {60, 57, 3, 40, 1, 60, 0}) {
			rows.assign(count, ListRowType{"row", true});
			model.DirtyVariable("rows");
			context.Update();
		}
	}
	Check(system.Problems == problems, "a list that gets shorter reads no row past its end");

	document->Close();
	context.Update();
	context.RemoveDataModel("shrinkinglist");
}


void Test_Surface_Element(Rml::Context & context, RecordingRenderInterfaceClass & render, CountingSystemInterfaceClass & system)
{
	std::uint16_t const source[] = { 0x0000, 0xFFFF, 0xF800, 0x07E0, 0x001F, 0x8410 };
	std::vector<std::uint8_t> rgba;

	bool converted = UI_Hicolor_To_RGBA(std::span<std::uint16_t const>(source, 6), 2, 3, 2, rgba);
	Check(converted && rgba.size() == 2 * 3 * 4, "a 565 picture converts to four bytes a pixel");

	if (converted && rgba.size() == 24) {
		std::uint8_t const expected[24] = {
			0, 0, 0, 255,        255, 255, 255, 255,
			255, 0, 0, 255,      0, 255, 0, 255,
			0, 0, 255, 255,      131, 129, 131, 255
		};
		Check(std::memcmp(rgba.data(), expected, sizeof(expected)) == 0, "and widens each channel by repeating its top bits");
	}

	std::uint16_t const pitched[] = { 0xF800, 0x07E0, 0x0000, 0x0000, 0x001F, 0xFFFF };
	Check(UI_Hicolor_To_RGBA(std::span<std::uint16_t const>(pitched, 6), 2, 2, 4, rgba)
		&& rgba.size() == 16 && rgba[8] == 0 && rgba[10] == 255, "a pitch wider than the picture is followed");
	Check(!UI_Hicolor_To_RGBA(std::span<std::uint16_t const>(pitched, 5), 2, 2, 4, rgba) && rgba.empty(), "a picture short of its own size converts to nothing");

	int x = -1;
	int y = -1;
	int width = -1;
	int height = -1;
	Check(UI_Surface_Fit(200, 100, 100, 100, x, y, width, height) && x == 0 && y == 25 && width == 100 && height == 50, "a wide picture fits the width of its box and centers down it");
	Check(UI_Surface_Fit(100, 200, 100, 100, x, y, width, height) && x == 25 && y == 0 && width == 50 && height == 100, "a tall picture fits the height and centers across");
	Check(UI_Surface_Fit(50, 50, 100, 100, x, y, width, height) && x == 0 && y == 0 && width == 100 && height == 100, "a picture in proportion with its box fills it");
	Check(UI_Surface_Fit(3, 1, 10, 10, x, y, width, height) && x == 0 && y == 3 && width == 10 && height == 3, "a picture the box does not divide fills the side that runs out and centers on the other");
	Check(!UI_Surface_Fit(0, 10, 100, 100, x, y, width, height) && width == 0 && height == 0, "a picture of nothing is not placed");

	std::uint8_t const pair[8] = { 10, 20, 30, 255, 200, 210, 220, 255 };
	std::vector<std::uint8_t> scaled;
	Check(UI_Scale_RGBA_Nearest(std::span<std::uint8_t const>(pair, 8), 2, 1, 4, 2, scaled)
		&& scaled.size() == 32 && scaled[0] == 10 && scaled[4] == 10 && scaled[8] == 200 && scaled[12] == 200
		&& std::memcmp(scaled.data(), scaled.data() + 16, 16) == 0, "a picture stretches by repeating whole pixels");
	std::uint8_t const four[16] = { 1, 0, 0, 255, 2, 0, 0, 255, 3, 0, 0, 255, 4, 0, 0, 255 };
	Check(UI_Scale_RGBA_Nearest(std::span<std::uint8_t const>(four, 16), 4, 1, 2, 1, scaled)
		&& scaled.size() == 8 && scaled[0] == 2 && scaled[4] == 4, "and shrinks by dropping them");
	Check(!UI_Scale_RGBA_Nearest(std::span<std::uint8_t const>(pair, 8), 2, 1, 0, 1, scaled) && scaled.empty(),
		"a picture is not stretched to nothing");

	char const * markup =
		"<rml><head><style>"
		"body { width: 400px; height: 300px; }"
		"surface { display: block; width: 120px; height: 80px; }"
		"</style></head><body><surface id=\"picture\"/></body></rml>";

	int rendered = render.Rendered;
	int generated = render.Generated;
	int unsupported = render.Unsupported;
	int problems = system.Problems;

	Rml::ElementDocument * document = context.LoadDocumentFromMemory(markup);
	Check(document != nullptr, "a document holding a surface loads");
	if (document == nullptr) {
		return;
	}

	document->Show();
	context.Update();
	context.Render();
	Check(render.Rendered == rendered && render.Generated == generated, "a surface with no picture draws nothing and makes no texture");

	UIRmlSurfaceElementClass * surface = rmlui_dynamic_cast<UIRmlSurfaceElementClass *>(document->GetElementById("picture"));
	Check(surface != nullptr, "the surface tag instances the element the shell registered");

	if (surface != nullptr) {
		surface->Set_Image(4, 2, std::vector<std::uint8_t>(4 * 2 * 4, 255));
		context.Update();
		context.Render();
		Check(render.Generated > generated, "a surface handed pixels makes a texture of them");
		Check(render.Rendered > rendered, "and draws them");

		rendered = render.Rendered;
		surface->Set_Image(0, 0, std::vector<std::uint8_t>());
		context.Update();
		context.Render();
		Check(render.Rendered == rendered, "a surface whose picture is taken away draws nothing again");
	}

	Check(render.Unsupported == unsupported, "a surface stays within the implemented render methods");
	Check(system.Problems == problems, "a surface raises no RmlUi warning or error");

	document->Close();
	context.Update();
}


void Restate_Pass(UIRestatePresenterClass & presenter, UIViewClass & view, Rml::Context & context)
{
	presenter.Refresh();
	presenter.Drain();
	view.Sync();
	context.Update();
	view.Placed();
}


void Test_Restate_Screen(Rml::Context & context, CountingSystemInterfaceClass & system, RecordingRenderInterfaceClass & render)
{
	int problems = system.Problems;

	{
		RecordingRestateServiceClass service;
		FakeClockClass clock;
		UIRestatePresenterClass presenter(service, clock, Restate_Lines(16), true);
		std::unique_ptr<UIViewClass> view = UI_Restate_View(presenter);

		Check(Rml(*view).Prepare(context), "the objectives view prepares against the test context");
		view->Show(true);
		context.Update();
		view->Placed();
		Check(presenter.LaidOut && presenter.Pages.size() == 2 && presenter.Pages[0].size() == 14, "the screen lays its briefing out once the page's font is known");

		Restate_Pass(presenter, *view, context);
		Rml::ElementDocument * document = Rml(*view).Document();
		Rml::Element * page = document->GetElementById("page");
		Check(page->GetNumChildren() == 14 && page->GetChild(0)->GetComputedValues().visibility() == Rml::Style::Visibility::Hidden,
			"the page holds a line for each row, hidden until its turn");
		Check(Visible_Buttons(document).empty() && document->GetElementById("skip")->IsVisible(), "no button shows while the page fades in");

		clock.Now = 144;
		Restate_Pass(presenter, *view, context);
		Rml::Element * first = page->GetChild(0);
		Check(first->GetComputedValues().visibility() == Rml::Style::Visibility::Visible
			&& first->GetComputedValues().color() == Rml::Colourb(252, 252, 252, 255)
			&& page->GetChild(1)->GetComputedValues().visibility() == Rml::Style::Visibility::Hidden,
			"the first line comes up as a white blob");

		int unsupported = render.Unsupported;
		context.Render();
		Check(render.Unsupported == unsupported, "a line drawn as a blob stays within the implemented render methods");

		Click(context, document->GetElementById("skip"));
		Restate_Pass(presenter, *view, context);
		std::vector<Rml::Element *> buttons = Visible_Buttons(document);
		Check(presenter.More && page->GetChild(13)->GetComputedValues().color() == Rml::Colourb(32, 212, 96, 255)
			&& buttons.size() == 1 && buttons[0]->GetId() == "more", "a click settles the page in the side's ink and offers More");

		Press(context, Rml::Input::KI_SPACE);
		Restate_Pass(presenter, *view, context);
		Check(presenter.Page == 1 && presenter.Typing && page->GetNumChildren() == 2, "Space puts up the next page");

		Press(context, Rml::Input::KI_RETURN);
		Restate_Pass(presenter, *view, context);
		buttons = Visible_Buttons(document);
		Check(presenter.Done && buttons.size() == 2 && buttons[0]->GetId() == "resume" && buttons[1]->GetId() == "video",
			"Enter settles the last page, and Resume and Video come up side by side");

		Click(context, document->GetElementById("video"));
		presenter.Drain();
		Check(presenter.Result.has_value() && presenter.ChoseVideo, "Video asks for the briefing movie");

		view->Release();
		context.Update();
	}

	{
		RecordingRestateServiceClass service;
		FakeClockClass clock;
		UIRestatePresenterClass presenter(service, clock, Restate_Lines(2), false);
		std::unique_ptr<UIViewClass> view = UI_Restate_View(presenter);

		Rml(*view).Prepare(context);
		view->Show(true);
		context.Update();
		view->Placed();
		Restate_Pass(presenter, *view, context);

		Rml::ElementDocument * document = Rml(*view).Document();
		float const box = document->GetElementById("box")->GetAbsoluteOffset(Rml::BoxArea::Border).y;
		float const page = document->GetElementById("page")->GetAbsoluteOffset(Rml::BoxArea::Border).y;
		Check(page - box == 120.0f, "a one-page briefing sits in the middle of the text box");

		Press(context, Rml::Input::KI_ESCAPE);
		Restate_Pass(presenter, *view, context);
		std::vector<Rml::Element *> buttons = Visible_Buttons(document);
		Check(presenter.Done && buttons.size() == 1 && buttons[0]->GetId() == "resume", "without a movie Resume stands alone");

		Press(context, Rml::Input::KI_ESCAPE);
		presenter.Drain();
		Check(presenter.Result.has_value() && !presenter.ChoseVideo, "Escape at the end resumes the mission");

		view->Release();
		context.Update();
	}

	{
		RecordingRestateServiceClass service;
		FakeClockClass clock;
		UIRestatePresenterClass presenter(service, clock, Restate_Lines(2), false);
		std::unique_ptr<UIViewClass> view = UI_Restate_View(presenter);

		Rml(*view).Prepare(context);
		Rml::ElementDocument * document = Rml(*view).Document();
		Check(!UI_Apply_Style_Sheet(*document, "side-none.rcss"), "a side with no style sheet leaves the screen as it was");
		Check(UI_Apply_Style_Sheet(*document, "side-nod.rcss"), "a side's style sheet is added to a loaded screen");

		view->Show(true);
		context.Update();
		view->Placed();
		Restate_Pass(presenter, *view, context);
		clock.Now = 144;
		Restate_Pass(presenter, *view, context);
		clock.Now = 208;
		Restate_Pass(presenter, *view, context);

		Rml::Element * page = document->GetElementById("page");
		Check(page->GetChild(0)->GetComputedValues().color() == Rml::Colourb(252, 180, 176, 255), "Nod's pale stage comes from its style sheet");

		Drive(presenter, "next");
		Restate_Pass(presenter, *view, context);
		Check(page->GetChild(0)->GetComputedValues().color() == Rml::Colourb(252, 28, 28, 255)
			&& page->GetChild(0)->IsVisible(), "and its settled text outranks the screen's own color");

		view->Release();
		context.Update();
	}

	Check(system.Problems == problems, "the objectives screen raises no RmlUi warning or error");
}


void Test_Effects_Documents(Rml::Context & context, RecordingRenderInterfaceClass & render, CountingSystemInterfaceClass & system)
{
	char const * rotated =
		"<rml><head><style>"
		"body { width: 400px; height: 300px; }"
		"#box { display: block; width: 100px; height: 60px; background-color: #ffffff; transform: rotate(10deg); }"
		"</style></head><body><div id=\"box\"/></body></rml>";

	char const * rounded =
		"<rml><head><style>"
		"body { width: 400px; height: 300px; }"
		"#clip { display: block; width: 100px; height: 60px; overflow: hidden; border-radius: 12px; background-color: #ffffff; }"
		"#inner { display: block; width: 200px; height: 200px; background-color: #ff0000; }"
		"</style></head><body><div id=\"clip\"><div id=\"inner\"/></div></body></rml>";

	struct {
		char const * Markup;
		bool Transform;
		char const * What;
	} const cases[] = {
		{ rotated, true, "a rotated element" },
		{ rounded, false, "a rounded element that clips its content" }
	};

	for (auto const & effect : cases) {
		int rendered = render.Rendered;
		int unsupported = render.Unsupported;
		int transforms = render.Transforms;
		int masks = render.ClipMasks;
		int problems = system.Problems;

		Rml::ElementDocument * document = context.LoadDocumentFromMemory(effect.Markup);
		std::string name = effect.What;
		Check(document != nullptr, (name + " loads").c_str());
		if (document == nullptr) {
			continue;
		}

		document->Show();
		context.Update();
		context.Render();

		Check(render.Rendered > rendered, (name + " draws geometry").c_str());
		Check(effect.Transform ? render.Transforms > transforms : render.ClipMasks > masks,
			  (name + " asks the renderer for the effect it needs").c_str());
		Check(render.Unsupported == unsupported, (name + " stays within the implemented render methods").c_str());
		Check(system.Problems == problems, (name + " raises no RmlUi warning or error").c_str());

		document->Close();
		context.Update();
	}

	Check(!render.ClipMaskEnabled, "a document that clipped leaves no mask in force behind it");
}


// The width of each character of text in the shipped face, summed per character. A character the
// face lacks is drawn as the replacement glyph, so it has the replacement's width.
static bool Characters_All_Drawn(Rml::FontEngineInterface & engine, Rml::FontFaceHandle handle, char const * const * characters, int count)
{
	Rml::String language;
	Rml::TextShapingContext shaping{language};
	int replacement = engine.GetStringWidth(handle, "\xEF\xBF\xBD", shaping);

	for (int index = 0; index < count; index++) {
		int width = engine.GetStringWidth(handle, Rml::StringView(characters[index]), shaping);
		if (width <= 0 || width == replacement) {
			return(false);
		}
	}
	return(true);
}


void Test_Fallback_Fonts(void)
{
	std::filesystem::path directory(OPENTS_UI_DIR);
	std::filesystem::current_path(directory);

	RecordingRenderInterfaceClass render;
	CountingSystemInterfaceClass system;
	Rml::SetRenderInterface(&render);
	Rml::SetSystemInterface(&system);
	Check(Rml::Initialise(), "RmlUi initialises for the fallback font test");

	Check(Rml::LoadFontFace((directory / "Arimo.ttf").string(), "fullfnt", Rml::Style::FontStyle::Normal), "the shipped face answers for the family");

	static char const * const chinese[] = {"\xE4\xBD\xA0", "\xE5\xA5\xBD", "\xE4\xB8\x96", "\xE7\x95\x8C"};
	static char const * const cyrillic[] = {"\xD0\x9F", "\xD1\x80", "\xD0\xB8", "\xD0\xB2", "\xD0\xB5", "\xD1\x82"};
	static char const * const greek[] = {"\xCE\xA9", "\xCE\xB1", "\xCE\xB2"};

	Rml::FontEngineInterface * engine = Rml::GetFontEngineInterface();
	Rml::FontFaceHandle handle = engine->GetFontFaceHandle("fullfnt", Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Normal, 16);
	Check(handle != 0, "the shipped face has a handle at 16 pixels");

	bool shippedhasreplacement = engine->GetStringWidth(handle, "\xEF\xBF\xBD", Rml::TextShapingContext{Rml::String()}) > 0;
	Check(shippedhasreplacement, "the shipped face draws the replacement glyph, so a missing character can be told apart");
	Check(Characters_All_Drawn(*engine, handle, cyrillic, 6), "Cyrillic is drawn by the shipped face");
	Check(Characters_All_Drawn(*engine, handle, greek, 3), "Greek is drawn by the shipped face");

	Check(!Characters_All_Drawn(*engine, handle, chinese, 4), "Chinese is missing from the shipped face alone");

	char const * windows = std::getenv("WINDIR");
	std::vector<std::vector<unsigned char>> data;
	std::vector<UILoadedFallback> loaded = UI_Load_Fallback_Fonts([windows](char const * name) {
		std::filesystem::path path = std::filesystem::path(windows != nullptr ? windows : "") / "Fonts" / name;
		return(windows != nullptr && std::filesystem::exists(path) ? path.string() : std::string());
	}, data);

	bool haschinese = false;
	for (UILoadedFallback const & face : loaded) {
		std::printf("  fallback %s (%s)\n", face.File, face.Script);
		haschinese = haschinese || std::strcmp(face.Script, "Chinese") == 0;
	}

	if (haschinese) {
		handle = engine->GetFontFaceHandle("fullfnt", Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Normal, 16);
		Check(Characters_All_Drawn(*engine, handle, chinese, 4), "Chinese is drawn once a Chinese fallback face is loaded");
		Check(Characters_All_Drawn(*engine, handle, cyrillic, 6), "Cyrillic is still drawn after the fallback faces load");
	} else {
		std::printf("  no Chinese system font on this machine, so the fallback check was skipped\n");
	}

	Rml::Shutdown();
}



void Test_Documents(void)
{
	std::filesystem::path directory(OPENTS_UI_DIR);

	std::filesystem::current_path(directory);

	RecordingRenderInterfaceClass render;
	CountingSystemInterfaceClass system;
	Rml::SetRenderInterface(&render);
	Rml::SetSystemInterface(&system);

	Check(Rml::Initialise(), "RmlUi initialises with the recording interfaces");
	std::printf("  RmlUi %s\n", Rml::GetVersion().c_str());

	UI_Register_Surface_Element();

	std::string shipped = (directory / "Arimo.ttf").string();
	Check(Rml::LoadFontFace(shipped), "the shipped font loads");
	Check(Rml::LoadFontFace(shipped, "dlg-sans", Rml::Style::FontStyle::Normal), "and stands in for the dialogs' sans family");
	Check(Rml::LoadFontFace(shipped, "dlgsys", Rml::Style::FontStyle::Normal), "and for the bitmap family the art would supply");
	Check(Rml::LoadFontFace(shipped, "fullfnt", Rml::Style::FontStyle::Normal), "and for the family the old menu font's screens use");

	Rml::Context * context = Rml::CreateContext("test", Rml::Vector2i(1280, 800));
	Check(context != nullptr, "a context is created");

	int documents = 0;
	int templates = 0;
	for (std::filesystem::directory_entry const & entry : std::filesystem::directory_iterator(directory)) {
		std::filesystem::path path = entry.path();
		std::string extension = path.extension().string();

		if (extension == ".rml" || extension == ".rcss") {
			std::string what = path.filename().string() + " names its resources by bare file name";
			Check(References_Are_Bare(Read_Text(path)), what.c_str());
		}

		if (extension == ".rml" && Read_Text(path).find("<template name=") != std::string::npos) {
			templates++;
			continue;
		}

		if (extension != ".rml" || context == nullptr) {
			continue;
		}

		// A HUD document draws nothing until the game gives it rows.
		if (Read_Text(path).find("hud.rcss") != std::string::npos) {
			continue;
		}

		documents++;
		int rendered = render.Rendered;
		int unsupported = render.Unsupported;
		int invalid = render.Invalid;
		int problems = system.Problems;
		render.Scissors.clear();

		std::string model = Data_Model_Name(Read_Text(path));
		// The colour picker's marker is bound by the lobby and skirmish presenters; the bare model needs it too.
		static std::string marker_left = "0dp";
		static std::string marker_top = "0dp";
		static std::string hit_box = "0px";
		static std::string swatch = "transparent";
		if (!model.empty()) {
			Rml::DataModelConstructor constructor = context->CreateDataModel(model, nullptr, true);
			constructor.BindEventCallback("queue", [](Rml::DataModelHandle, Rml::Event &, Rml::VariantList const &) {});
			constructor.Bind("pickmarkerleft", &marker_left);
			constructor.Bind("pickmarkertop", &marker_top);
			// The color button of a network room.
			constructor.Bind("colorswatch", &swatch);
			// The Interface page places its outline from these.
			constructor.Bind("hitleft", &hit_box);
			constructor.Bind("hittop", &hit_box);
			constructor.Bind("hitwidth", &hit_box);
			constructor.Bind("hitheight", &hit_box);
		}

		Rml::ElementDocument * document = context->LoadDocument(path.string());
		std::string name = path.filename().string();
		Check(document != nullptr, (name + " loads").c_str());
		if (document == nullptr) {
			continue;
		}

		document->Show();
		context->Update();
		context->Render();

		Check(render.Rendered > rendered, (name + " draws geometry").c_str());
		Check(render.Unsupported == unsupported, (name + " stays within the implemented render methods").c_str());
		Check(render.Invalid == invalid, (name + " compiles whole, in-range, finite geometry").c_str());
		Check(system.Problems == problems, (name + " raises no RmlUi warning or error").c_str());

		bool clipped = true;
		for (Rml::Rectanglei const & scissor : render.Scissors) {
			if (!scissor.Valid() || scissor.Left() < 0 || scissor.Top() < 0 || scissor.Right() > 1280 || scissor.Bottom() > 800) {
				clipped = false;
			}
		}
		Check(clipped, (name + " scissors within the context").c_str());

		document->Close();
		context->Update();

		if (!model.empty()) {
			context->RemoveDataModel(model);
		}
	}

	Check(documents > 0, "the ui directory holds at least one document");
	Check(templates > 0, "and at least one template the documents are built on");

	if (context != nullptr) {
		Test_Effects_Documents(*context, render, system);
		Test_Raster_Font();
		Test_Surface_Element(*context, render, system);
		Test_Shrinking_List(*context, system);
		Test_Skirmish_Screen(*context, system);
		Test_Skirmish_Solo(*context, system);
		Test_Skirmish_Layouts(*context, system);
		Test_Colour_Picker(*context, system);
		Test_Scenario_Screen(*context, system);
		Test_Scenario_List(*context, system);
		Test_Scenario_Duplicates();
		Test_Scenario_Favorites();
		Test_Scenario_Unread();
		Test_Skirmish_Presets();
		Test_Net_Browser_Screen(*context, system);
		Test_Net_Setup_Screen(*context, system);
		Test_Net_Guest_Screen(*context, system);
		Test_Net_Setup_Declared_Lobby(*context, system);
		Test_Version_Screen(*context, system);
		Test_Credits_Screen(*context, system);
		Test_Save_Game_Screen(*context, system);
		Test_Score_Screen(*context, system);
		Test_Mission_Score_Screen(*context, system);
		Test_Briefing_Screen(*context, system);
		Test_Game_Options_Screen(*context, system);
		Test_Message_Box_Screen(*context, system);
		Test_Report_Screen(*context, system);
		Test_Players_Screen(*context, system);
		Test_Keys_Screen(*context, system);
		Test_Sound_Screen(*context, system);
		Test_Game_Controls_Screen(*context, system);
		Test_Settings_Tab_Buttons();
		Test_Settings_Tabs_Screen(*context, system);
		Test_Display_Screen(*context, system);
		Test_Classic_Options_Screen(*context, system);
		Test_Keyboard_Screen(*context, system);
		Test_Keyboard_Navigation(*context, system, render);
		Test_List_Scrolling(*context, system);
		Test_Menu_Screen(*context, system);
		Test_Main_Options_Screen(*context, system, render);
		Test_Settings_Page_Screen(*context, system);
		Test_Mods_Screen(*context, system);
		Test_Movies_Screen(*context, system);
		Test_Wait_Box_Screen(*context, system);
		Test_Restate_Screen(*context, system, render);
	}

	if (context != nullptr) {
		Rml::RemoveContext("test");
	}
	Rml::Shutdown();

	Check(render.ReleasedGeometry == render.Compiled, "every compiled geometry is released by shutdown");
	Check(render.ReleasedTextures == render.Loaded + render.Generated, "every texture is released by shutdown");
	std::printf("  %d geometries, %d generated textures, %d loaded textures\n", render.Compiled, render.Generated, render.Loaded);
}


void Test_Shell(void)
{
	ShellFixtureType fixture;
	UIShellClass & shell = fixture.Shell;
	TestHostClass & host = fixture.Host;

	Check(shell.Init(), "the shell initializes over the injected interfaces");
	Check(shell.Rml_Context() != nullptr, "the shell holds a context");
	Check(!shell.Screen_Shown() && shell.Modal() == nullptr && shell.Modal_Depth() == 0, "no screen is shown at start");

	{
		UIVersionPresenterClass presenter({ "one", "two" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);
		int passes = 0;
		bool shownInside = false;
		bool consumedWhileOpening = false;
		int presents = host.Presents;

		host.OnClear = [&](void) {
			if (host.Clears == 1) {
				consumedWhileOpening = Press(shell, WINDOW_BUTTON_LEFT, PointType{ 10, 10 });
			}
		};

		UIResult result = shell.Run_Modal(*view, [&](void) {
			passes++;
			if (passes == 1) {
				shownInside = shell.Screen_Shown() && shell.Modal() == view.get() && shell.Modal_Depth() == 1;
			}
			if (passes == 3) {
				Key_Down(shell, VK_RETURN);
			}
			return(false);
		});
		host.OnClear = nullptr;

		Check(result == UI_RESULT_ACCEPTED, "Enter accepts the modal");
		Check(passes == 3, "the runner stops on the pass that produced the result");
		Check(host.Presents - presents == 2, "the runner presents after each pass that continues");
		Check(shownInside, "the modal is the shown screen while the service runs");
		Check(consumedWhileOpening, "a press pumped while the screen opens is consumed");
		Check(host.Clears == 2, "the keyboard queue is cleared at open and at close");
		Check(host.Focuses == 1, "focus returns to the main window once");
		Check(!shell.Screen_Shown() && shell.Modal() == nullptr, "the modal stack is empty after the close");
	}

	{
		UIVersionPresenterClass presenter({ "escape" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);
		UIResult result = shell.Run_Modal(*view, [&](void) {
			Key_Down(shell, VK_ESCAPE);
			return(false);
		});
		Check(result == UI_RESULT_CANCELLED, "Escape cancels the modal");
	}

	{
		// Only a command that is held down takes a modifier on its own.
		UIKeyboardState state = Keyboard_Fixture();
		state.Commands[0].Name = "ForceFire";
		RecordingKeyboardServiceClass service;
		UIKeyboardPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Keyboard_View(presenter);
		auto send = [&](WindowEventType type, int key, int modifiers) {
			WindowEvent event;
			event.Type = type;
			event.VirtualKey = key;
			event.Modifiers = modifiers;
			event.System = true;
			return(Send(shell, event));
		};
		int passes = 0;
		bool window_key_taken = true;
		int lone_alt = 0;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			if (passes == 1) {
				Drive(presenter, "pick", 0);
				view->Sync();
			} else if (passes == 2) {
				if (Rml::Element * capture = Rml(*view).Document()->GetElementById("capture")) {
					capture->Focus();
				}
				window_key_taken = send(WINDOW_EVENT_KEY_DOWN, VK_F4, WINDOW_MOD_ALT);
				send(WINDOW_EVENT_KEY_DOWN, VK_MENU, WINDOW_MOD_ALT);
				send(WINDOW_EVENT_KEY_UP, VK_MENU, 0);
			} else if (passes == 3) {
				lone_alt = presenter.State.Captured;
				send(WINDOW_EVENT_KEY_DOWN, VK_F10, 0);
				send(WINDOW_EVENT_KEY_UP, VK_F10, 0);
			}
			return(passes > 4);
		});
		Check(lone_alt == 1024, "Alt pressed and released in the capture box is taken as the binding");
		Check(presenter.State.Captured == VK_F10, "F10 in the capture box is taken as the binding");
		Check(!window_key_taken, "Alt with F4 is left to the window");
	}

	{
		UIVersionPresenterClass presenter({ "ended" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);
		int passes = 0;
		UIResult result = shell.Run_Modal(*view, [&](void) {
			passes++;
			return(true);
		});
		Check(result == UI_RESULT_SESSION_ENDED && passes == 1, "a service reporting the game ended closes the modal at once");
		Check(!shell.Screen_Shown(), "a modal ended by the game leaves nothing shown");
	}

	{
		UIVersionPresenterClass outer({ "outer" });
		std::unique_ptr<UIViewClass> outerview = UI_Version_View(outer);
		int outerPasses = 0;
		std::optional<UIResult> inner;
		UIResult result = shell.Run_Modal(*outerview, [&](void) {
			outerPasses++;
			if (outerPasses == 1) {
				UIMessageBoxPresenterClass presenter("inner", { "OK" }, 0);
				std::unique_ptr<UIViewClass> view = UI_Message_Box_View(presenter);
				inner = shell.Run_Modal(*view, [](void) { return(true); });
				return(false);
			}
			return(true);
		});
		Check(inner.has_value() && *inner == UI_RESULT_SESSION_ENDED && result == UI_RESULT_SESSION_ENDED && outerPasses == 2, "a game ending under a nested screen closes each runner on its next pass");
		Check(!shell.Screen_Shown() && !Key_Down(shell, VK_SPACE), "and leaves nothing shown to take the score screen's key");
	}

	{
		UIVersionPresenterClass presenter({ "resize" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);
		int passes = 0;
		bool resized = false;
		bool unchangedInside = false;
		bool appliedBefore = false;

		fixture.Render->OnRender = [&](void) {
			if (!resized) {
				resized = true;
				host.Rect.Width = 640;
				host.Rect.Height = 400;
				shell.On_Video_Change();
				unchangedInside = shell.Rml_Context()->GetDimensions() == Rml::Vector2i(1280, 800);
			}
		};

		shell.Run_Modal(*view, [&](void) {
			passes++;
			if (passes == 2) {
				appliedBefore = shell.Rml_Context()->GetDimensions() == Rml::Vector2i(640, 400);
				Key_Down(shell, VK_ESCAPE);
			}
			return(false);
		});
		fixture.Render->OnRender = nullptr;

		Check(resized && unchangedInside, "a resize arriving inside a render is deferred");
		Check(appliedBefore, "the deferred resize is applied before the next tick");

		host.Rect = { 0, 0, 1280, 800, 1.0f, 1.0f };
		shell.On_Video_Change();
		Check(shell.Rml_Context()->GetDimensions() == Rml::Vector2i(1280, 800), "a resize outside a render is applied at once");
	}

	{
		shell.On_Archives_Change(-1);
		Check(shell.Side_Sheet().empty(), "no side style sheet applies before a side is mounted");

		host.SideName = "Nod";
		shell.On_Archives_Change(1);
		Check(shell.Side_Sheet() == "side-nod.rcss", "a mounted side names its style sheet after itself, in lower case");

		RecordingRestateServiceClass service;
		UIRestatePresenterClass presenter(service, shell.Clock(), "Line", false);
		std::unique_ptr<UIViewClass> view = UI_Restate_View(presenter);
		Rml::Colourb ink;
		int passes = 0;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			UIIntent intent;
			if (presenter.Typing) {
				intent.Name = "next";
				presenter.Queue(intent);
			} else if (presenter.Done) {
				Rml::Element * page = Rml(*view).Document()->GetElementById("page");
				if (page != nullptr && page->GetNumChildren() > 0) {
					ink = page->GetChild(0)->GetComputedValues().color();
				}
				intent.Name = "resume";
				presenter.Queue(intent);
			}
			return(passes > 50);
		});
		Check(ink == Rml::Colourb(252, 28, 28, 255), "a screen opened while Nod is mounted takes its colors from side-nod.rcss");

		host.SideName.clear();
		Check(shell.Side_Sheet().empty(), "a side without a name has no style sheet");
	}

	{
		UIVersionPresenterClass presenter({ "archives" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);
		int passes = 0;
		int released = 0;
		int fetched = 0;
		int lookups = 0;
		bool dropped = false;
		bool refetched = false;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			if (passes == 1) {
				released = fixture.Render->ReleasedTextures;
				fetched = fixture.Render->Loaded + fixture.Render->Generated;
				lookups = UITestSheetLookups;
				shell.On_Archives_Change(0);
				dropped = fixture.Render->ReleasedTextures > released;
			}
			if (passes == 2) {
				refetched = fixture.Render->Loaded + fixture.Render->Generated > fetched;
				Key_Down(shell, VK_ESCAPE);
			}
			return(false);
		});

		Check(dropped, "an archive change lets the art already loaded go");
		Check(refetched, "a document fetches its art again over the archives now mounted");
		Check(UITestSheetLookups > lookups, "the dialog font sheets are looked for again");

		int const problems = fixture.System->Problems;
		UIVersionPresenterClass after({ "reread" });
		std::unique_ptr<UIViewClass> afterview = UI_Version_View(after);
		bool built = false;

		shell.Run_Modal(*afterview, [&](void) {
			Rml::ElementDocument * document = Rml(*afterview).Document();
			built = document != nullptr && document->GetElementById("chrome") != nullptr;
			Key_Down(shell, VK_ESCAPE);
			return(false);
		});

		Check(built && fixture.System->Problems == problems, "a screen opened after the change still builds from its template");
	}

	{
		UIVersionPresenterClass presenter({ "remount" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);
		int passes = 0;
		int released = 0;
		bool asked = false;
		bool heldInside = false;
		bool appliedBefore = false;

		fixture.Render->OnRender = [&](void) {
			if (!asked) {
				asked = true;
				released = fixture.Render->ReleasedTextures;
				shell.On_Archives_Change(0);
				heldInside = fixture.Render->ReleasedTextures == released;
			}
		};

		shell.Run_Modal(*view, [&](void) {
			passes++;
			if (passes == 2) {
				appliedBefore = fixture.Render->ReleasedTextures > released;
				Key_Down(shell, VK_ESCAPE);
			}
			return(false);
		});
		fixture.Render->OnRender = nullptr;

		Check(asked && heldInside, "an archive change arriving inside a render is deferred");
		Check(appliedBefore, "the deferred archive change is applied before the next tick");
	}

	{
		UIVersionPresenterClass presenter({ "held" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);
		int passes = 0;
		bool suppressed = false;
		bool swallowed = false;
		bool quiet = false;

		host.Down[VK_LBUTTON] = true;
		host.Down['A'] = true;
		UIResult result = shell.Run_Modal(*view, [&](void) {
			passes++;
			if (passes == 1) {
				suppressed = shell.Input_State().Mouse_Owner(0) == UI_INPUT_SUPPRESSED && shell.Input_State().Key_Owner('A') == UI_INPUT_SUPPRESSED;
				swallowed = Release(shell, WINDOW_BUTTON_LEFT, PointType{ 10, 10 }) && Key_Up(shell, 'A');
				host.Down[VK_LBUTTON] = false;
				host.Down['A'] = false;
				quiet = !presenter.Has_Pending() && shell.Input_State().Mouse_Owner(0) == UI_INPUT_NONE && shell.Input_State().Key_Owner('A') == UI_INPUT_NONE;
			}
			if (passes == 2) {
				Key_Down(shell, VK_RETURN);
			}
			return(false);
		});
		Check(suppressed, "input held as a screen opens is suppressed");
		Check(swallowed, "the releases of suppressed input are swallowed");
		Check(quiet && result == UI_RESULT_ACCEPTED, "suppressed releases queue nothing and a fresh press still accepts");
	}

	{
		UIVersionPresenterClass presenter({ "capture" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);
		int passes = 0;
		bool owned = false;
		bool cancelled = false;
		bool swallowed = false;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			if (passes == 1) {
				Press(shell, WINDOW_BUTTON_LEFT, PointType{ 10, 10 });
				Key_Down(shell, 'A');
				owned = shell.Input_State().Mouse_Owner(0) == UI_INPUT_RML && shell.Input_State().Key_Owner('A') == UI_INPUT_RML && host.Captured;
				host.Captured = false;
				Capture_Lost(shell);
				cancelled = shell.Input_State().Mouse_Owner(0) == UI_INPUT_SUPPRESSED && shell.Input_State().Key_Owner('A') == UI_INPUT_RML && !host.Captured && shell.Modal() == view.get();
				swallowed = Release(shell, WINDOW_BUTTON_LEFT, PointType{ 10, 10 }) && !presenter.Has_Pending();
				Key_Up(shell, 'A');
			}
			if (passes == 2) {
				Key_Down(shell, VK_ESCAPE);
			}
			return(false);
		});
		Check(owned, "a modal owns the presses it is given and takes the capture");
		Check(cancelled, "losing the capture cancels the modal's held buttons and nothing else");
		Check(swallowed, "the release of a cancelled press is swallowed");
	}

	{
		RecordingSoundServiceClass service;
		UISoundState state;
		state.Score = 5;
		state.Sound = 5;
		state.Voice = 5;
		state.Enabled = true;
		UISoundPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Sound_View(presenter);
		int passes = 0;
		bool owned = false;
		bool dropped = false;
		bool still = false;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			Rml::Element * score = Rml(*view).Document()->GetElementById("score");
			Rml::Element * bar = nullptr;
			Rml::Element * track = nullptr;
			if (passes == 2 && score != nullptr && Slider_Parts(score, bar, track)) {
				PointType const start = Element_Point(host, bar);
				Move(shell, start);
				host.Down[VK_LBUTTON] = true;
				Press(shell, WINDOW_BUTTON_LEFT, start);
				owned = shell.Input_State().Mouse_Owner(0) == UI_INPUT_RML && host.Captured;

				host.Down[VK_LBUTTON] = false;
				Focus(shell, false);
				dropped = shell.Input_State().Mouse_Owner(0) == UI_INPUT_SUPPRESSED && !host.Captured;
				Focus(shell, true);
				Move(shell, Past_Track_End(host, bar, track));
			}
			if (passes == 3 && score != nullptr) {
				still = presenter.State.Score == 5 && score->GetAttribute<int>("value", -1) == 5 && !presenter.Has_Pending();
				Key_Down(shell, VK_ESCAPE);
			}
			return(false);
		});
		Key_Up(shell, VK_ESCAPE);
		shell.Tick();

		Check(owned, "a press on a slider's bar is the document's and takes the capture");
		Check(dropped, "losing the application cancels the held button and gives the capture back");
		Check(still, "a pointer that comes back without the button moves the slider nowhere");
	}

	{
		UIVersionPresenterClass outer({ "outer" });
		UIMessageBoxPresenterClass inner("Nested", { "OK", "Cancel" }, 0);
		std::unique_ptr<UIViewClass> outerview = UI_Version_View(outer);
		std::unique_ptr<UIViewClass> innerview = UI_Message_Box_View(inner);
		int passes = 0;
		bool nested = false;
		bool restored = false;
		bool swallowed = false;

		UIResult result = shell.Run_Modal(*outerview, [&](void) {
			passes++;
			if (passes == 1) {
				int innerpasses = 0;
				UIResult innerresult = shell.Run_Modal(*innerview, [&](void) {
					innerpasses++;
					if (innerpasses == 1) {
						nested = shell.Modal() == innerview.get() && shell.Modal_Depth() == 2;
						host.Down[VK_LBUTTON] = true;
						Press(shell, WINDOW_BUTTON_LEFT, PointType{ 10, 10 });
						Key_Down(shell, VK_ESCAPE);
					}
					return(innerpasses >= 5);
				});
				restored = innerresult == UI_RESULT_CANCELLED && shell.Modal() == outerview.get() && shell.Modal_Depth() == 1 && shell.Input_State().Mouse_Owner(0) == UI_INPUT_SUPPRESSED;
				swallowed = Release(shell, WINDOW_BUTTON_LEFT, PointType{ 10, 10 });
				host.Down[VK_LBUTTON] = false;
			}
			if (passes == 2) {
				Key_Down(shell, VK_RETURN);
			}
			return(false);
		});
		Check(nested, "a nested modal is the shown screen at depth two");
		Check(restored && result == UI_RESULT_ACCEPTED, "closing the inner modal restores the outer one, which still accepts");
		Check(swallowed, "a press held across the inner close is swallowed by the outer");
	}

	{
		UIVersionPresenterClass outer({ "serviced" });
		UIMessageBoxPresenterClass inner("Under it", { "OK" }, 0);
		std::unique_ptr<UIViewClass> outerview = UI_Version_View(outer);
		std::unique_ptr<UIViewClass> innerview = UI_Message_Box_View(inner);
		int passes = 0;
		int innerpasses = 0;
		bool outerseen = false;
		bool innerseen = false;
		bool outerback = false;

		UIServiceCallback innerservice = [&](void) {
			innerpasses++;
			if (innerpasses == 1) {
				innerseen = shell.Running_Service() == &innerservice;
				Key_Down(shell, VK_RETURN);
			}
			return(innerpasses >= 4);
		};
		UIServiceCallback outerservice = [&](void) {
			passes++;
			if (passes == 1) {
				outerseen = shell.Running_Service() == &outerservice;
				shell.Run_Modal(*innerview, innerservice);
				outerback = shell.Running_Service() == &outerservice;
			}
			if (passes == 2) {
				Key_Down(shell, VK_RETURN);
			}
			return(false);
		};

		Check(shell.Running_Service() == nullptr, "no service runs while no screen is shown");
		shell.Run_Modal(*outerview, outerservice);
		Key_Up(shell, VK_RETURN);
		shell.Tick();
		Check(outerseen && innerseen, "each running screen reports the service driving it");
		Check(outerback && shell.Running_Service() == nullptr, "closing a screen hands the service back to the one below, and the last to nobody");
	}

	{
		UIVersionPresenterClass outer({ "covered" });
		UIMessageBoxPresenterClass inner("Over it", { "OK" }, 0);
		std::unique_ptr<UIViewClass> outerview = UI_Version_View(outer);
		std::unique_ptr<UIViewClass> innerview = UI_Message_Box_View(inner);
		int passes = 0;
		bool shownbefore = false;
		bool hidden = true;
		bool shownafter = false;
		bool stillopen = false;

		shell.Run_Modal(*outerview, [&](void) {
			passes++;
			if (passes == 1) {
				shownbefore = outerview->Is_Shown();
				int innerpasses = 0;
				shell.Run_Modal(*innerview, [&](void) {
					innerpasses++;
					hidden = hidden && !outerview->Is_Shown();
					if (innerpasses == 1) {
						Key_Down(shell, VK_RETURN);
					}
					return(innerpasses >= 4);
				}, true);
				shownafter = outerview->Is_Shown();
				stillopen = !Rml(*outerview).Document()->IsClassSet("revealing") && !shell.Revealing_Shown();
			}
			if (passes == 2) {
				Key_Down(shell, VK_RETURN);
			}
			return(false);
		});
		Check(shownbefore && shownafter, "a screen is shown before and after the one it raises over itself");
		Check(hidden, "and is hidden for every pass that one runs");
		Check(stillopen, "and comes back without opening again");
	}

	{
		UIVersionPresenterClass presenter({ "messages" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);
		bool taken = false;
		bool focused = false;

		shell.Run_Modal(*view, [&](void) {
			taken = Move(shell, PointType{ 2000, 2000 })
				&& Press(shell, WINDOW_BUTTON_X1, PointType{ 10, 10 })
				&& Release(shell, WINDOW_BUTTON_X1, PointType{ 10, 10 })
				&& Wheel(shell, PointType{ 10, 10 }, 1.0f, true);
			host.Down['C'] = true;
			Focus(shell, true);
			focused = shell.Input_State().Key_Owner('C') == UI_INPUT_SUPPRESSED;
			host.Down['C'] = false;
			Key_Up(shell, 'C');
			Key_Down(shell, VK_ESCAPE);
			return(false);
		});
		Check(taken, "a modal takes moves, side buttons and the horizontal wheel");
		Check(focused, "focus returning to a shown screen quarantines what is held");

		Check(Key_Up(shell, VK_ESCAPE), "the release of the key that closed a screen is swallowed");
		shell.Tick();
		Check(!shell.Input_State().Any_Owned(), "nothing stays owned once the closing key is up and the shell has ticked");

		host.Down['C'] = true;
		Focus(shell, true);
		Check(shell.Input_State().Key_Owner('C') == UI_INPUT_NONE, "focus returning to an idle shell quarantines nothing");
		host.Down['C'] = false;
		Check(!Key_Up(shell, 'Z'), "a stray release meets an idle shell and reaches the game");
	}

	{
		class TextRecorderClass : public Rml::EventListener
		{
			public:
				std::vector<Rml::String> Texts;

				virtual void ProcessEvent(Rml::Event & event) override
				{
					Texts.push_back(event.GetParameter<Rml::String>("text", ""));
				}
		};

		TextRecorderClass recorder;
		UIVersionPresenterClass presenter({ "text" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);

		shell.Run_Modal(*view, [&](void) {
			Rml(*view).Document()->AddEventListener(Rml::EventId::Textinput, &recorder);
			Text(shell, 0xE9);
			Rml(*view).Document()->RemoveEventListener(Rml::EventId::Textinput, &recorder);
			Key_Down(shell, VK_ESCAPE);
			return(false);
		});
		Check(recorder.Texts.size() == 1 && recorder.Texts[0] == "\xC3\xA9", "a typed character reaches the document as its UTF-8 text");
	}

	{
		UIVersionPresenterClass presenter({ "text" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);
		Rml::String written;
		Rml::String repeated;
		Rml::String kept;
		bool focused = false;

		shell.Run_Modal(*view, [&](void) {
			Rml::ElementDocument * document = Rml(*view).Document();
			Rml::ElementFormControlTextArea * area = rmlui_dynamic_cast<Rml::ElementFormControlTextArea *>(document->AppendChild(document->CreateElement("textarea")));
			Rml::ElementFormControlInput * field = rmlui_dynamic_cast<Rml::ElementFormControlInput *>(document->AppendChild(document->CreateElement("input")));
			if (area != nullptr && field != nullptr) {
				area->Focus();
				Key_Down(shell, 'A');
				Text(shell, 'A');
				Key_Up(shell, 'A');
				Key_Down(shell, VK_RETURN);
				Key_Up(shell, VK_RETURN);
				Key_Down(shell, 'B');
				Text(shell, 'B');
				Key_Up(shell, 'B');
				written = area->GetValue();

				WindowEvent repeat;
				repeat.Type = WINDOW_EVENT_KEY_DOWN;
				repeat.VirtualKey = VK_RETURN;
				Key_Down(shell, VK_RETURN);
				repeat.Repeat = true;
				Send(shell, repeat);
				Key_Up(shell, VK_RETURN);
				repeated = area->GetValue();

				field->SetAttribute("type", "text");
				field->SetValue("Name");
				field->Focus();
				focused = document->GetContext()->GetFocusElement() == field;
				field->Select();
				Key_Down(shell, VK_RETURN);
				kept = field->GetValue();
				Key_Up(shell, VK_RETURN);
			}
			Key_Down(shell, VK_ESCAPE);
			return(false);
		});
		Check(written == "A\nB", "Enter in a text area types a new line");
		Check(repeated == "A\nB\n\n", "and each repeat of Enter types another");
		Check(focused && kept == "Name", "Enter in a one-line field leaves its selected text alone");
	}

	{
		UISaveGameState state;
		state.Mode = UI_SAVE_GAME_SAVE;
		state.Title = "SAVE";
		state.AcceptCaption = "Save";
		UISaveGameEntry slot;
		slot.Description = "[EMPTY SLOT]";
		state.Entries.push_back(slot);

		UISaveGamePresenterClass presenter(state);
		std::unique_ptr<UIViewClass> view = UI_Save_Game_View(presenter);
		Rml::String typed;

		shell.Run_Modal(*view, [&](void) {
			Rml::ElementDocument * document = Rml(*view).Document();
			Rml::ElementFormControlInput * field = (document != nullptr)
				? rmlui_dynamic_cast<Rml::ElementFormControlInput *>(document->GetElementById("description")) : nullptr;
			if (field != nullptr) {
				field->SetValue("");
				field->Focus();
				Text(shell, 0x041F);
				Text(shell, 0x0440);
				Text(shell, 0x0438);
				Text(shell, 0x0432);
				Text(shell, 0x0435);
				Text(shell, 0x0442);
				typed = field->GetValue();
			}
			Key_Down(shell, VK_ESCAPE);
			return(false);
		});
		Check(typed == "\xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82", "Cyrillic typed into a field reaches it as the letters themselves");
	}

	{
		char const * sample = "\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80";

		Rml::String before;
		fixture.System->GetClipboardText(before);
		fixture.System->SetClipboardText(sample);
		Rml::String after;
		fixture.System->GetClipboardText(after);
		Check(after == sample && host.Clipboard == sample, "clipboard text goes through the host and survives a round trip");
		fixture.System->SetClipboardText(before);
	}

	{
		UIVersionPresenterClass presenter({ "cursor" });
		std::unique_ptr<UIViewClass> view = UI_Version_View(presenter);
		int applied = host.Applied;
		int restored = host.Restored;
		bool opened = false;
		bool arrow = false;
		bool requested = false;
		bool shown = false;

		shell.Run_Modal(*view, [&](void) {
			opened = host.Applied > applied && host.LastCursor == UI_CURSOR_ARROW && host.Restored == restored;
			arrow = shell.Handle_Set_Cursor() && host.LastCursor == UI_CURSOR_ARROW;
			fixture.System->SetMouseCursor("text");
			requested = fixture.System->Cursor_Request() == UI_CURSOR_TEXT;
			shown = shell.Handle_Set_Cursor() && host.LastCursor == UI_CURSOR_TEXT;
			Key_Down(shell, VK_ESCAPE);
			return(false);
		});
		Check(opened, "opening a screen puts the window's arrow on the pointer before any request");
		Check(arrow, "choosing the pointer over a shown screen is the screen's even with no request");
		Check(requested, "a document's pointer request is kept");
		Check(shown, "choosing the pointer shows the requested shape while a screen is shown");
		Check(host.Restored - restored == 1 && fixture.System->Cursor_Request() == UI_CURSOR_ARROW && host.LastCursor == UI_CURSOR_ARROW, "closing a screen puts the game's pointer back once and forgets the request");
		Check(!shell.Handle_Set_Cursor(), "choosing the pointer is the game's again once nothing is shown");
	}

	{
		RecordingSoundServiceClass service;
		UISoundState state;
		state.Score = 5;
		state.Sound = 5;
		state.Voice = 5;
		state.Enabled = true;
		UISoundPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Sound_View(presenter);
		int passes = 0;
		int dragged = -1;
		bool consumed = false;
		bool held = false;
		bool kept = false;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			Rml::Element * score = Rml(*view).Document()->GetElementById("score");
			if (passes == 2 && score != nullptr) {
				service.Calls.clear();
				consumed = Drag_Slider_To_End(shell, host, score);
				dragged = score->GetAttribute<int>("value", -1);
			}
			if (passes == 3 && score != nullptr) {
				held = presenter.State.Score == dragged && score->GetAttribute<int>("value", -1) == dragged;
			}
			if (passes == 4 && score != nullptr) {
				kept = presenter.State.Score == dragged && score->GetAttribute<int>("value", -1) == dragged && service.Calls.size() == 1;
				Key_Down(shell, VK_ESCAPE);
			}
			return(false);
		});
		Key_Up(shell, VK_ESCAPE);
		shell.Tick();

		Check(consumed && dragged == UISoundPresenterClass::LEVELS, "a drag to the end of the music slider reaches the document and lands on the top level");
		Check(held, "the level a drag left is what the model holds after the pass");
		Check(kept, "the level stays put on the next pass and previews once");
	}

	{
		UIMessageBoxPresenterClass presenter("Quarantine", { "OK", "Cancel", "" }, 0);
		std::unique_ptr<UIViewClass> view = UI_Message_Box_View(presenter);
		int passes = 0;
		bool consumed = false;
		bool unpressed = false;
		bool answered = false;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			Rml::ElementList buttons;
			Rml(*view).Document()->GetElementsByTagName(buttons, "button");
			if (buttons.empty()) {
				return(true);
			}
			PointType at = Element_Point(host, buttons[0]);

			if (passes == 2) {
				host.Down[VK_LBUTTON] = true;
				Focus(shell, true);
				consumed = Press(shell, WINDOW_BUTTON_LEFT, at);
				unpressed = !buttons[0]->IsPseudoClassSet("active");
				host.Down[VK_LBUTTON] = false;
				Release(shell, WINDOW_BUTTON_LEFT, at);
			}
			if (passes == 3) {
				answered = !presenter.Result.has_value();
				Move(shell, at);
				Press(shell, WINDOW_BUTTON_LEFT, at);
				Release(shell, WINDOW_BUTTON_LEFT, at);
			}
			return(false);
		});

		Check(consumed, "a press quarantined by the window activating is kept from the game");
		Check(unpressed, "that press never reaches the document, so nothing is left pressed");
		Check(answered, "and it answers nothing");
		Check(presenter.Result.has_value() && presenter.Choice == 0, "the next click on the same button answers normally");
	}

	{
		for (int loss = 0; loss < 2; loss++) {
			UIMessageBoxPresenterClass presenter("Delete it?", { "Yes", "No", "" }, 1);
			std::unique_ptr<UIViewClass> view = UI_Message_Box_View(presenter);
			int passes = 0;
			bool held = false;
			bool quiet = false;

			shell.Run_Modal(*view, [&](void) {
				passes++;
				Rml::ElementList buttons;
				Rml(*view).Document()->GetElementsByTagName(buttons, "button");
				if (buttons.empty()) {
					return(true);
				}
				PointType at = Element_Point(host, buttons[0]);

				if (passes == 2) {
					Move(shell, at);
					host.Down[VK_LBUTTON] = true;
					Press(shell, WINDOW_BUTTON_LEFT, at);
					held = shell.Input_State().Mouse_Owner(0) == UI_INPUT_RML;

					host.Down[VK_LBUTTON] = false;
					if (loss == 0) {
						Focus(shell, false);
						Focus(shell, true);
					} else {
						Capture_Lost(shell);
					}
				}
				if (passes == 3) {
					quiet = !presenter.Result.has_value() && !presenter.Has_Pending();
					Key_Down(shell, VK_ESCAPE);
				}
				return(false);
			});

			Check(held, loss == 0 ? "a press on the question's first button is the document's" : "and again for the capture being taken back");
			Check(quiet, loss == 0 ? "losing the application over a held button answers nothing" : "and neither does the capture going");
		}
	}

	{
		UIMainOptionsState state;
		state.SoundEnabled = false;
		state.Top = 120;
		UIMainOptionsPresenterClass presenter(state);
		std::unique_ptr<UIViewClass> view = UI_Main_Options_View(presenter);
		int passes = 0;
		bool found = false;
		bool refused = false;
		bool silent = false;
		int const clicks = host.Clicks;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			Rml::ElementDocument * document = Rml(*view).Document();
			Rml::Element * sound = document->GetElementById("sound");
			Rml::Element * display = document->GetElementById("display");
			found = sound != nullptr && display != nullptr;
			if (!found) {
				return(true);
			}
			if (passes == 2) {
				Click_Through_Hook(shell, host, sound);
			}
			if (passes == 3) {
				refused = !presenter.Result.has_value();
				silent = host.Clicks == clicks;
				Click_Through_Hook(shell, host, display);
			}
			return(passes > 4);
		});

		Check(found && refused && passes == 3, "a click on the refused sound button answers nothing and leaves the menu open");
		Check(presenter.Result.has_value() && presenter.Choice == UI_MAIN_OPTIONS_DISPLAY, "a click reaches the button beneath the pointer and answers with its choice");
		Check(silent && host.Clicks == clicks + 1, "a press sounds the dialogs' click, and a disabled button sounds nothing");
	}

	{
		UIMainOptionsState state;
		state.SoundEnabled = true;
		UIMainOptionsPresenterClass presenter(state);
		std::unique_ptr<UIViewClass> view = UI_Main_Options_View(presenter);

		std::size_t const played = host.Samples.size();
		host.Animate = true;

		std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
		auto Waited = [&](void) {
			return((int)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - began).count());
		};

		int passes = 0;
		float narrowest = 1000.0f;
		float opened = -1.0f;
		float chromeleft = -1.0f;
		float chromewidth = -1.0f;
		bool anchored = true;
		bool stepped = true;
		bool clipped = true;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			Rml::Element * dialog = Rml(*view).Document()->GetElementById("reveal");
			if (dialog == nullptr) {
				return(true);
			}

			float width = dialog->GetBox().GetSize().x;
			if (passes > 1 && width < narrowest) {
				narrowest = width;
			}
			if (passes > 2 && width - opened > 24.5f) {
				stepped = false;
			}
			opened = width;

			if (passes > 2 && width < 300.0f) {
				if (fixture.Render->Unclipped > 0) {
					clipped = false;
				}
				for (Rml::Rectanglei const & scissor : fixture.Render->Scissors) {
					if (scissor.Width() > (int)width + 1) {
						clipped = false;
					}
				}
			}
			fixture.Render->Unclipped = 0;
			fixture.Render->Scissors.clear();

			Rml::Element * chrome = Rml(*view).Document()->GetElementById("chrome");
			if (chrome != nullptr && passes > 1) {
				float left = chrome->GetAbsoluteOffset(Rml::BoxArea::Border).x;
				if (chromeleft >= 0.0f && std::fabs(left - chromeleft) > 0.5f) {
					anchored = false;
				}
				chromeleft = left;
				chromewidth = chrome->GetBox().GetSize().x;
			}
			return(Waited() > 3000 || (passes > 2 && width >= 300.0f));
		});

		int waited = Waited();
		host.Animate = false;

		Check(narrowest > 0.0f && narrowest < 300.0f, "a screen is mostly hidden behind its band when it opens");
		Check(anchored, "and what is inside the band holds still while the band widens around it");
		Check(stepped, "which widens by one step a pass at most");
		Check(clipped, "and nothing draws outside the band while it opens");
		Check(chromewidth == 300.0f, "so the screen is uncovered rather than squeezed out to its full width");
		Check(opened >= 300.0f && waited >= 250 && waited < 3000, "and the band has let the whole of it out in the quarter second the schedule takes");
		Check(host.Samples.size() == played + 1 && host.Samples.back() == "EMBLEM.AUD", "opening it sounds once, as the dialog layer sounds it");
	}

	{
		for (int hide = 0; hide < 2; hide++) {
			UIVersionPresenterClass outer({ "opening" });
			UIMessageBoxPresenterClass inner("Over it", { "OK", "", "" }, 0);
			std::unique_ptr<UIViewClass> outerview = UI_Version_View(outer);
			std::unique_ptr<UIViewClass> innerview = UI_Message_Box_View(inner);
			int passes = 0;
			bool opening = false;
			bool whole = false;
			bool stayed = false;

			host.Animate = true;
			shell.Run_Modal(*outerview, [&](void) {
				passes++;
				Rml::ElementDocument * document = Rml(*outerview).Document();
				Rml::Element * dialog = document->GetElementById("reveal");
				if (dialog == nullptr) {
					return(true);
				}

				Rml::Element * chrome = document->GetElementById("chrome");
				auto uncovered = [&](void) {
					return(!document->IsClassSet("revealing") && chrome != nullptr && dialog->GetBox().GetSize().x >= chrome->GetBox().GetSize().x);
				};

				if (passes == 1) {
					opening = shell.Revealing_Shown() && !uncovered();

					int innerpasses = 0;
					shell.Run_Modal(*innerview, [&](void) {
						innerpasses++;
						if (innerpasses == 1) {
							Key_Down(shell, VK_RETURN);
						}
						return(false);
					}, hide != 0);
					whole = uncovered();
				}
				if (passes == 3) {
					stayed = uncovered();
					Key_Down(shell, VK_ESCAPE);
				}
				return(false);
			});
			host.Animate = false;

			Check(opening, hide == 0 ? "a screen still behind its band can have another raised over it" : "and can have one raised that hides it");
			Check(whole, hide == 0 ? "which puts the screen underneath out whole" : "and so does one that hid it");
			Check(stayed, hide == 0 ? "and leaves it out once the band it took is gone" : "and leaves a hidden one out when it comes back");
		}
	}

	{
		RecordingDisplayServiceClass service;
		UIDisplayPresenterClass presenter(service, Display_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Display_View(presenter);
		int passes = 0;
		bool listed = false;
		bool marked = false;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			Rml::ElementDocument * document = Rml(*view).Document();
			std::vector<Rml::Element *> rows = Visible_Rows(document, "modes");
			Rml::Element * ok = document->GetElementById("footer-ok");
			listed = rows.size() == 3 && ok != nullptr;
			if (!listed) {
				return(true);
			}
			if (passes == 2) {
				Click_Through_Hook(shell, host, rows[2]);
			}
			if (passes == 3) {
				marked = rows[2]->IsClassSet("selected") && !rows[1]->IsClassSet("selected");
				Click_Through_Hook(shell, host, ok);
			}
			return(passes > 4);
		});

		Check(listed && marked, "clicking a mode row marks that row chosen in the document");
		Check(presenter.State.Selected == 2 && presenter.Picked.has_value() && presenter.Picked->Width == 1920 && presenter.Picked->Height == 1080, "and accepting hands back the mode the row carried, not its index");
	}

	{
		RecordingGameControlsServiceClass service;
		UIGameControlsState state = Game_Controls_Fixture();
		state.InGame = true;
		state.SoundEnabled = true;
		UIGameControlsPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Game_Controls_View(presenter);
		int passes = 0;
		bool found = false;
		bool dragged = false;
		bool quiet = false;
		std::string named;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			Rml::ElementDocument * document = Rml(*view).Document();
			Rml::Element * speed = document->GetElementById("speed");
			Rml::Element * name = document->GetElementById("speed-name");
			Rml::Element * sound = document->GetElementById("sound");
			found = document->GetElementById("cameo") == nullptr && speed != nullptr && name != nullptr && sound != nullptr;
			if (!found) {
				return(true);
			}
			if (passes == 2) {
				dragged = Drag_Slider_To_End(shell, host, speed);
			}
			if (passes == 3) {
				named = name->GetInnerRML();
				quiet = service.Calls.empty();
				Click_Through_Hook(shell, host, sound);
			}
			return(passes > 4);
		});

		Check(found && dragged && presenter.State.Speed == 0 && named == "Fastest", "the speed slider runs backwards, so dragging it to the far end takes the fastest setting");
		Check(quiet, "a slider changes the screen without reaching the engine");
		Check(service.Joined() == "speed 0; scroll 2; detail 1; lines off; tooltips on; coasting off; edge off; hidden off; difficulty 2; save", "the next-screen button applies every setting in one order and saves");
		Check(presenter.Result.has_value() && presenter.Next == UIGameControlsPresenterClass::NEXT_SOUND, "and asks for the screen its button names");
	}

	{
		RecordingKeyboardServiceClass service;
		UIKeyboardPresenterClass presenter(service, Keyboard_Fixture());
		std::unique_ptr<UIViewClass> view = UI_Keyboard_View(presenter);
		int passes = 0;
		bool listed = false;
		bool focused = false;
		bool conflicted = false;
		bool modified = false;
		bool moved = false;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			Rml::ElementDocument * document = Rml(*view).Document();
			std::vector<Rml::Element *> rows = Visible_Rows(document, "commands");
			listed = rows.size() == 4 && document->GetElementById("footer-ok") != nullptr;
			if (!listed) {
				return(true);
			}

			if (passes == 2) {
				// Each row's first child is the command's name, which picks its primary slot.
				Click_Through_Hook(shell, host, rows[1]->GetChild(0)->GetChild(0));
			}
			if (passes == 3) {
				Rml::Element * capture = document->GetElementById("capture");
				focused = capture != nullptr && shell.Rml_Context()->GetFocusElement() == capture;
				Key_Down(shell, 'X');
				Key_Up(shell, 'X');
			}
			if (passes == 4) {
				Rml::Element * capture = document->GetElementById("capture");
				conflicted = presenter.State.Captured == 88 && presenter.State.ConflictCommand == 2 && capture != nullptr && capture->GetInnerRML().find("K88") != std::string::npos;

				// The host reports no keys held, so Shift can only come from the events.
				Key_Down(shell, 'R', WINDOW_MOD_SHIFT);
				Key_Up(shell, 'R', WINDOW_MOD_SHIFT);
			}
			if (passes == 5) {
				modified = presenter.State.Captured == 338 && presenter.State.Conflict.empty();
				Click_Through_Hook(shell, host, document->GetElementById("assign"));
			}
			if (passes == 6) {
				moved = Key_Of_Name(presenter.State.Bindings, "ToggleRepair") == 338 && Hotkey_Find(presenter.State.Bindings, "ToggleRepair", 0) >= 0;
				Click_Through_Hook(shell, host, document->GetElementById("footer-ok"));
			}
			return(passes > 7);
		});

		Check(listed && presenter.State.Selected == 1 && presenter.State.SelectedSlot == 0, "a click on a command's name selects its primary slot");
		Check(focused, "and moves the focus to the capture element the keys go to");
		Check(conflicted, "a key sent through the hook becomes its hotkey number and names the command holding it");
		Check(modified, "the same key with Shift is a different number that clears the conflict");
		Check(moved, "assigning it binds the key to the selected slot and drops the old one");
		Check(service.Calls == std::vector<std::string>{ "save 0 ScatterObject/0=88@0 ToggleRepair/0=338@0 ToggleSell/0=76@0 TypeSelect/0=84@0" }, "and accepting saves the bindings the edits left behind");
	}

	{
		FakeClockClass clock;
		UIConfirmModePresenterClass presenter(clock);
		std::unique_ptr<UIViewClass> view = UI_Confirm_Mode_View(presenter);
		int passes = 0;
		int counted = -1;

		shell.Run_Modal(*view, [&](void) {
			passes++;
			if (passes == 2) {
				clock.Now = UIConfirmModePresenterClass::DEFAULT_TIMEOUT - 2000;
			}
			if (passes == 3) {
				counted = presenter.Seconds;
				clock.Now = UIConfirmModePresenterClass::DEFAULT_TIMEOUT;
			}
			return(passes > 5);
		});

		Check(counted == 2, "the confirmation counts down as the runner refreshes it");
		Check(presenter.Result.has_value() && *presenter.Result == UI_RESULT_CANCELLED && presenter.TimedOut && presenter.Seconds == 0, "and silence closes it when the deadline passes, with no intent involved");
	}

	{
		UIWaitBoxPresenterClass presenter("Working", false);
		std::unique_ptr<UIViewClass> view = UI_Wait_Box_View(presenter);

		int const presentsnow = host.PresentsNow;
		Check(shell.Show_Modeless(*view), "a notice shows beside the game");
		Check(shell.Is_Modeless_Shown(*view) && view->Is_Shown(), "the shell lists the notice while it shows");
		Check(!shell.Screen_Shown(), "a notice is not a screen");

		Check(host.PresentsNow > presentsnow, "showing a notice presents at once rather than when the interval allows");

		int const hidden = host.PresentsNow;
		shell.Hide_Modeless(*view);
		Check(!shell.Is_Modeless_Shown(*view) && !view->Is_Shown(), "hiding the notice unlists it");
		Check(host.PresentsNow > hidden, "and taking it away presents at once too");
		Check(shell.Show_Modeless(*view), "the notice shows again");

		shell.Shutdown();
		Check(!shell.Is_Modeless_Shown(*view) && !view->Is_Shown(), "shutdown releases a notice still shown");
		shell.Hide_Modeless(*view);
	}

	{
		Check(shell.Init(), "the shell initializes for the tips");

		RecordingNetServiceClass service;
		service.Model.Kind = UI_NET_LOBBY_HOST;
		service.Model.Host = true;
		service.Model.Players.push_back(Net_Player("Host"));

		UINetLobbyState state = service.Model;
		UINetLobbyPresenterClass presenter(service, state);
		std::unique_ptr<UIViewClass> view = UI_Net_Room_View(presenter);
		Check(shell.Show_Modeless(*view), "the lobby shows");
		shell.Tick();

		Rml::Element * tip = Rml(*view).Document()->GetElementById("tip");
		Rml::ElementList cells;
		Rml(*view).Document()->GetElementsByClassName(cells, "name");
		Check(tip != nullptr && !cells.empty(), "the lobby carries a tip and a name cell");

		if (tip != nullptr && !cells.empty()) {
			Check(!tip->IsClassSet("up"), "no tip shows before the pointer rests anywhere");

			host.Held = true;
			host.Now = 10000;
			Move(shell, Element_Point(host, cells[0]));
			shell.Tick();
			Check(tip->GetInnerRML() == "Host", "the tip reads the whole name");
			Check(!tip->IsClassSet("up"), "the tip waits while the pointer has only just arrived");

			host.Now += 999;
			shell.Tick();
			Check(!tip->IsClassSet("up"), "the tip is still down a moment before the second is up");

			host.Now += 2;
			shell.Tick();
			Check(tip->IsClassSet("up"), "the tip shows once the pointer has rested a second");
			shell.Tick();

			cells[0]->SetAttribute("tip", Rml::String("a<b>x & \"co\""));
			shell.Tick();
			Check(tip->GetInnerRML() == "a&lt;b&gt;x &amp; &quot;co&quot;", "a tip shows the signs of markup as they are written");
			cells[0]->SetAttribute("tip", Rml::String("Host"));
			shell.Tick();

			Rml::Vector2f at = tip->GetAbsoluteOffset(Rml::BoxArea::Border);
			Rml::Vector2f size = tip->GetBox().GetSize(Rml::BoxArea::Border);
			Check(at.y > Center_Of(cells[0]).y, "the tip sits below the pointer");
			Check(at.x >= 0.0f && at.y >= 0.0f && at.x + size.x <= (float)host.Rect.Width
				&& at.y + size.y <= (float)host.Rect.Height, "the tip stays on the screen");

			host.Down[VK_LBUTTON] = true;
			Press(shell, WINDOW_BUTTON_LEFT, Element_Point(host, cells[0]));
			host.Down[VK_LBUTTON] = false;
			Release(shell, WINDOW_BUTTON_LEFT, Element_Point(host, cells[0]));
			shell.Tick();
			Check(!tip->IsClassSet("up"), "a press takes the tip down");

			host.Now += 100;
			Move(shell, PointType{ host.Rect.Width / 2, host.Rect.Height / 2 });
			Move(shell, Element_Point(host, cells[0]));
			shell.Tick();
			host.Now += 301;
			shell.Tick();
			Check(tip->IsClassSet("up"), "a tip that follows one just taken down comes sooner");

			Move(shell, PointType{ host.Rect.Width - 2, host.Rect.Height - 2 });
			shell.Tick();
			Check(!tip->IsClassSet("up"), "the tip goes once the pointer leaves the control");

			Move(shell, Element_Point(host, cells[0]));
			shell.Tick();
			host.Now += 1001;
			shell.Tick();
			Check(tip->IsClassSet("up"), "the tip comes back over the name cell");

			cells[0]->GetParentNode()->RemoveChild(cells[0]).reset();
			shell.Tick();
			Check(!tip->IsClassSet("up"), "the tip goes when its control is deleted");
			host.Held = false;
		}

		shell.Hide_Modeless(*view);
		shell.Shutdown();
	}

	Check(shell.Init(), "the shell initializes again after a shutdown");
	shell.Shutdown();

	Check(fixture.Render->ReleasedGeometry == fixture.Render->Compiled, "the shell releases every geometry it compiled");
	Check(fixture.Render->ReleasedTextures == fixture.Render->Loaded + fixture.Render->Generated, "the shell releases every texture it made");
	Check(fixture.Render->Invalid == 0, "the shell's screens compile only geometry the renderer accepts");
	Check(fixture.System->Problems == 0, "the shell's screens raise no RmlUi warning or error");
}

}


// The tabbed Settings host: pages stay loaded, one shows at a time, and a tab request moves at once.
class FakeTabPresenterClass : public UIPresenterClass
{
	public:
		virtual void Execute(UIIntent const & intent) override
		{
			Calls.push_back(intent.Name);
			if (intent.Name == "ok") {
				Result = UI_RESULT_ACCEPTED;
			} else if (intent.Name == "cancel") {
				Result = UI_RESULT_CANCELLED;
			}
		}
		virtual void Refresh(void) override {}

		std::vector<std::string> Calls;
};


class FakeTabViewClass : public UIViewClass
{
	public:
		FakeTabViewClass(UIPresenterClass & presenter, char const * name) :
			Presenter_(presenter),
			Name_(name)
		{
		}

		virtual bool Prepare(UIShellClass & shell) override
		{
			(void)shell;
			Prepared++;
			return(Loads);
		}
		virtual void Show(bool modal) override
		{
			(void)modal;
			Shown = true;
			Shows++;
		}
		virtual void Hide(void) override
		{
			Shown = false;
		}
		virtual void Release(void) override {}
		virtual void Sync(void) override {}
		virtual bool Is_Shown(void) const override { return(Shown); }
		virtual UIPresenterClass & Presenter(void) const override { return(Presenter_); }
		virtual char const * Name(void) const override { return(Name_); }
		virtual void Set_Tab(int tab, std::vector<UISettingsTabEntry> const & bar) override
		{
			LastTab = tab;
			LastBar = bar.size();
		}

		bool Shown = false;
		bool Loads = true;
		int Shows = 0;
		int Prepared = 0;
		int LastTab = -1;
		std::size_t LastBar = 0;

	private:
		UIPresenterClass & Presenter_;
		char const * Name_;
};


static void Queue_Tab(UIPresenterClass & presenter, int tab)
{
	UIIntent intent;
	intent.Name = "tab";
	intent.Value = tab;
	presenter.Queue(intent);
}


void Test_Settings_Host(void)
{
	FakeTabPresenterClass game;
	FakeTabPresenterClass display;
	FakeTabPresenterClass audio;
	FakeTabViewClass game_view(game, "game");
	FakeTabViewClass display_view(display, "display");
	FakeTabViewClass graphics_view(display, "graphics");
	FakeTabViewClass audio_view(audio, "audio");

	std::vector<UISettingsPageClass> pages;
	UISettingsPageClass page;
	page.Tab = UI_TAB_GAME;
	page.View = &game_view;
	pages.push_back(page);
	page.Tab = UI_TAB_DISPLAY;
	page.View = &display_view;
	pages.push_back(page);
	page.Tab = UI_TAB_GRAPHICS;
	page.View = &graphics_view;
	pages.push_back(page);
	page.Tab = UI_TAB_AUDIO;
	page.View = &audio_view;
	pages.push_back(page);

	// The two declared pages share one presenter and one view, as the declared pages do in the game.
	FakeTabPresenterClass declared;
	FakeTabViewClass declared_view(declared, "settingspage");
	page.Tab = (UISettingsTab)UI_Settings_Declared_Tab(0);
	page.View = &declared_view;
	pages.push_back(page);
	page.Tab = (UISettingsTab)UI_Settings_Declared_Tab(1);
	pages.push_back(page);

	std::vector<SettingPage> const declared_pages = { { "first", "First" }, { "second", "Second" } };
	unsigned const offered = UI_Tab_Bit(UI_TAB_GAME) | UI_Tab_Bit(UI_TAB_DISPLAY) | UI_Tab_Bit(UI_TAB_GRAPHICS) | UI_Tab_Bit(UI_TAB_AUDIO)
		| UI_Tab_Bit(UI_Settings_Declared_Tab(0)) | UI_Tab_Bit(UI_Settings_Declared_Tab(1));
	UISettingsHostPresenterClass host(pages, { &game, &display, &audio, &declared }, UI_Settings_Tab_Bar(declared_pages, offered), UI_TAB_GAME);
	UISettingsHostViewClass view(host);
	ShellFixtureType fixture;

	Check(view.Prepare(fixture.Shell) && game_view.Prepared == 1 && display_view.Prepared + graphics_view.Prepared + audio_view.Prepared + declared_view.Prepared == 0,
		"the settings screen opens with the document of the first page alone");
	view.Show(true);
	Check(game_view.Shown && !display_view.Shown && !audio_view.Shown && game_view.LastTab == UI_TAB_GAME, "the settings screen opens on the first tab alone");
	Check(display_view.LastTab == UI_TAB_GAME && graphics_view.LastTab == UI_TAB_GAME && audio_view.LastTab == UI_TAB_GAME, "every page's tab bar lights the tab on show");

	// Several tab requests in one update: only the last one is shown, and the page on show matches it.
	Queue_Tab(game, UI_TAB_DISPLAY);
	Queue_Tab(game, UI_TAB_AUDIO);
	Queue_Tab(game, UI_TAB_DISPLAY);
	Queue_Tab(game, UI_TAB_AUDIO);
	host.Drain();
	Check(host.Shown_Tab() == UI_TAB_AUDIO && audio_view.Shown && !game_view.Shown && !display_view.Shown && !graphics_view.Shown, "rapid tab requests show the last tab asked for, and only that page");
	Check(game.Calls.empty() && audio.Calls.empty(), "a tab change applies nothing");
	Check(audio_view.Prepared == 1 && display_view.Prepared + graphics_view.Prepared == 0, "a page's document is loaded when its page is first shown");
	Check(game_view.LastTab == UI_TAB_AUDIO && display_view.LastTab == UI_TAB_AUDIO && graphics_view.LastTab == UI_TAB_AUDIO, "a tab change lights the new tab on every page");

	// A page that shares a presenter comes back with the values it held.
	Queue_Tab(display, UI_TAB_GRAPHICS);
	host.Drain();
	Check(host.Shown_Tab() == UI_TAB_GRAPHICS && graphics_view.Shown && !audio_view.Shown && !display_view.Shown, "a request from a shared presenter shows its other tab");
	Check(view.Is_Shown() && view.Presenter().Result.has_value() == false, "the screen stays open across tab changes");

	Check(game_view.LastBar == 6, "every page's tab bar holds the six offered tabs");

	// The host moves between the two tabs one view stands for.
	Queue_Tab(display, UI_Settings_Declared_Tab(1));
	host.Drain();
	Check(host.Shown_Tab() == UI_Settings_Declared_Tab(1) && declared_view.Shown && !graphics_view.Shown && declared_view.LastTab == UI_Settings_Declared_Tab(1), "a declared page's tab shows the shared view");
	Queue_Tab(declared, UI_Settings_Declared_Tab(0));
	host.Drain();
	Check(host.Shown_Tab() == UI_Settings_Declared_Tab(0) && declared_view.Shown && declared.Calls.empty(), "moving between the declared tabs keeps the shared view shown and applies nothing");
	Check(declared_view.Prepared == 1, "a view shared by two tabs is loaded once");

	// A page that cannot be loaded leaves the page on show alone.
	graphics_view.Loads = false;
	view.Release();
	Check(view.Prepare(fixture.Shell), "a released screen can be opened again");
	Queue_Tab(declared, UI_TAB_GRAPHICS);
	host.Drain();
	Check(host.Shown_Tab() == UI_Settings_Declared_Tab(0) && declared_view.Shown && !graphics_view.Shown, "a page that does not load is not shown");

	// OK on one page applies every page; Cancel does the same for the others.
	UIIntent ok;
	ok.Name = "ok";
	audio.Queue(ok);
	host.Drain();
	Check(host.Result.has_value() && *host.Result == UI_RESULT_ACCEPTED, "OK on one page closes the screen accepted");
	Check(display.Calls == std::vector<std::string>{ "ok" } && game.Calls == std::vector<std::string>{ "ok" } && declared.Calls == std::vector<std::string>{ "ok" }, "OK applies the pages the player did not end on, once each");
	Check(audio.Calls == std::vector<std::string>{ "ok" }, "the page that ended the screen applies once");

	view.Release();
}


int main(void)
{
	Test_FreeType();
	Test_ImGui();
	Test_Coordinates();
	Test_Display_Presenter();
	Test_Sidebar_Rows_Presenter();
	Test_Game_Controls_Presenter();
	Test_Keys();
	Test_Keyboard_Presenter();
	Test_Keyboard_Shared_File();
	Test_Keyboard_Refusals();
	Test_Keyboard_Reset_Notice();
	Test_Mods_Presenter();
	Test_Mods_Packs();
	Test_Mods_Install();
	Test_Mods_Browse();
	Test_Settings_Tabs_Presenter();
	Test_Settings_Host();
	Test_Declared_Pages_Presenter();
	Test_Hud_Settings_Presenter();
	Test_Classic_Options_Presenter();
	Test_Sound_Presenter();
	Test_Map_Generator_Presenter();
	Test_Mission_Select_Presenter();
	Test_Reconnect_Presenter();
	Test_Restate_Presenter();
	Test_Briefing_Rows();
	Test_Strings();
	Test_Documents();
	Test_Fallback_Fonts();
	Test_Shell();

	std::printf("\n%s\n", Failures == 0 ? "PASSED" : "FAILED");
	return(Failures == 0 ? 0 : 1);
}
