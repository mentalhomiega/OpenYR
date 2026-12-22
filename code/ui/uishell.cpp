/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/uishell.h"

#include "numparse.h"
#include "strutil.h"
#include "ui/dev/uidev.h"
#include "ui/rml/rmlfont.h"
#include "ui/rml/rmlfontgame.h"
#include "ui/rml/rmlfontfallback.h"
#include "ui/rml/rmlkeys.h"
#include "ui/rml/rmlrender.h"
#include "ui/rml/rmlsystem.h"
#include "ui/rml/rmltexture.h"
#include "ui/uihost.h"
#include "ui/uireveal.h"
#include "ui/uiscript.h"
#include "ui/uitheme.h"
#include "ui/uiview.h"
#include "windowevent.hh"

// windowsx.h defines macros with the names of these RmlUi Element methods.
#undef GetFirstChild
#undef GetNextSibling

#include "ui/rml/rmlsurface.h"

#include <RmlUi/Core.h>
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdio>


namespace
{

class UIReentryGuardClass
{
	public:
		explicit UIReentryGuardClass(bool & flag) :
			Flag(flag)
		{
			Flag = true;
		}

		~UIReentryGuardClass(void)
		{
			Flag = false;
		}

		UIReentryGuardClass(UIReentryGuardClass const &) = delete;
		UIReentryGuardClass & operator=(UIReentryGuardClass const &) = delete;

	private:
		bool & Flag;
};


class UIHostClockClass : public UIClockClass
{
	public:
		explicit UIHostClockClass(UIShellHostClass & host) :
			Host(host)
		{
		}

		virtual int Milliseconds(void) override
		{
			return(Host.Milliseconds());
		}

	private:
		UIShellHostClass & Host;
};


bool Input_Event(WindowEventType type)
{
	switch (type) {
		case WINDOW_EVENT_MOUSE_MOVE:
		case WINDOW_EVENT_MOUSE_DOWN:
		case WINDOW_EVENT_MOUSE_UP:
		case WINDOW_EVENT_MOUSE_WHEEL:
		case WINDOW_EVENT_KEY_DOWN:
		case WINDOW_EVENT_KEY_UP:
		case WINDOW_EVENT_TEXT:
			return(true);

		default:
			return(false);
	}
}


int Button_Virtual_Key(unsigned button)
{
	static int const keys[UIInputStateClass::BUTTON_COUNT] = { VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2 };
	return(keys[button]);
}


int Rml_Modifiers(int modifiers)
{
	int result = 0;
	if ((modifiers & WINDOW_MOD_SHIFT) != 0) {
		result |= Rml::Input::KM_SHIFT;
	}
	if ((modifiers & WINDOW_MOD_CTRL) != 0) {
		result |= Rml::Input::KM_CTRL;
	}
	if ((modifiers & WINDOW_MOD_ALT) != 0) {
		result |= Rml::Input::KM_ALT;
	}
	if ((modifiers & WINDOW_MOD_CAPS) != 0) {
		result |= Rml::Input::KM_CAPSLOCK;
	}
	if ((modifiers & WINDOW_MOD_NUM) != 0) {
		result |= Rml::Input::KM_NUMLOCK;
	}
	return(result);
}


bool Modifier_Key(int virtualkey)
{
	switch (virtualkey) {
		case VK_SHIFT:
		case VK_CONTROL:
		case VK_MENU:
		case VK_LSHIFT:
		case VK_RSHIFT:
		case VK_LCONTROL:
		case VK_RCONTROL:
		case VK_LMENU:
		case VK_RMENU:
			return(true);

		default:
			return(false);
	}
}

}


UIShellClass::UIShellClass(UIShellHostClass & host, std::unique_ptr<UIRmlSystemClass> system, std::unique_ptr<Rml::FileInterface> file, std::unique_ptr<UIRmlRenderClass> render) :
	Host(host),
	System(std::move(system)),
	File(std::move(file)),
	Render(std::move(render)),
	Fonts(std::make_unique<UIFontEngineClass>())
{
}


UIShellClass::~UIShellClass(void)
{
}


void UIShellClass::Log(char const * format, ...)
{
	char buffer[512];
	va_list args;

	va_start(args, format);
	std::vsnprintf(buffer, sizeof(buffer), format, args);
	va_end(args);

	Host.Log(buffer);
}


bool UIShellClass::Active(void) const
{
	return(Input.Any_Owned() || !Modals.empty() || Documents_Visible(false) || UIDev_Active());
}


bool UIShellClass::Documents_Visible(bool hud) const
{
	if (Context == nullptr) {
		return(false);
	}

	for (int index = 0; index < Context->GetNumDocuments(); index++) {
		Rml::ElementDocument * document = Context->GetDocument(index);
		if (document != nullptr && document->IsVisible() && (hud || !document->IsClassSet("hud"))) {
			return(true);
		}
	}

	return(false);
}


bool UIShellClass::Text_Input_Focused(void) const
{
	Rml::Element * focus = Context->GetFocusElement();
	if (focus == nullptr) {
		return(false);
	}

	Rml::String const & tag = focus->GetTagName();
	return(tag == "input" || tag == "textarea");
}


void UIShellClass::Apply_Dimensions(void)
{
	UIFrameRect frame = Host.Frame();

	float ratio = frame.ScaleX < frame.ScaleY ? frame.ScaleX : frame.ScaleY;

	// A menu style laid out for one screen size scales with the window, so the menus look the
	// same at 1080 and 2160 lines.
	float const width = Host.Menu_Reference_Width();
	float const height = Host.Menu_Reference_Height();
	if (width > 0.0f && height > 0.0f && frame.Width > 0 && frame.Height > 0) {
		ratio = std::min((float)frame.Width / width, (float)frame.Height / height);
	}
	if (ratio <= 0.0f) {
		ratio = 1.0f;
	}

	Context->SetDimensions(Rml::Vector2i(frame.Width, frame.Height));
	Context->SetDensityIndependentPixelRatio(ratio);

	Fonts->Set_Reference_Scale(ratio);
	PixelRatio = ratio;
	Apply_Font_Policy();

	int magnification = Host.Art_Magnification();
	if (magnification != ArtMagnification) {
		ArtMagnification = magnification;
		Render->Set_Art_Magnification(magnification);
		Fonts->Set_Magnification(magnification);
		Rml::ReleaseTextures(Render.get());
	}
}


/// <summary>
/// Takes up a new menu style: the screens opened from now on are read from its files and laid
/// out at its scale. A screen already open keeps the style it was opened with.
/// </summary>
void UIShellClass::On_Menu_Style_Change(void)
{
	if (!Ready) {
		return;
	}

	Rml::Factory::ClearStyleSheetCache();
	Rml::Factory::ClearTemplateCache();
	Apply_Dimensions();
	Host.Mark_Overlay_Dirty();
}


void UIShellClass::Drop_Cached_Files(void)
{
	Rml::ReleaseTextures(Render.get());

	Rml::Factory::ClearStyleSheetCache();
	Rml::Factory::ClearTemplateCache();

	DialogFontTried = false;
	Ensure_Dialog_Font();

	UIReentryGuardClass updating(InContext);
	Rml::ReleaseFontResources();
}


UIPointerPosition UIShellClass::Pointer_Position(int x, int y) const
{
	UIFrameRect frame = Host.Frame();
	return(UI_Client_To_Overlay(frame.X, frame.Y, frame.Width, frame.Height, x, y));
}


std::array<bool, UIInputStateClass::BUTTON_COUNT> UIShellClass::Physical_Buttons(void) const
{
	std::array<bool, UIInputStateClass::BUTTON_COUNT> held {};
	for (unsigned button = 0; button < held.size(); button++) {
		held[button] = Host.Key_Down(Button_Virtual_Key(button));
	}
	return(held);
}


void UIShellClass::Quarantine_Held_Input(void)
{
	Input.Reset();

	for (unsigned key = VK_XBUTTON2 + 1; key < UIInputStateClass::KEY_COUNT; key++) {
		if (!Modifier_Key((int)key) && Host.Key_Down((int)key)) {
			Input.Press_Key(key, UI_INPUT_SUPPRESSED);
		}
	}

	std::array<bool, UIInputStateClass::BUTTON_COUNT> held = Physical_Buttons();
	for (unsigned button = 0; button < held.size(); button++) {
		if (held[button]) {
			Input.Press_Mouse(button, UI_INPUT_SUPPRESSED);
		}
	}
}


void UIShellClass::Reconcile_Held_Input(void)
{
	if (!Input.Any_Suppressed()) {
		return;
	}

	std::array<bool, UIInputStateClass::KEY_COUNT> keys {};
	for (unsigned key = 1; key < keys.size(); key++) {
		keys[key] = Host.Key_Down((int)key);
	}
	Input.Reconcile_Cancelled_Keys(keys);
	Input.Reconcile_Cancelled_Mouse(Physical_Buttons());
}


void UIShellClass::Drop_Presses(void)
{
	Context->ProcessMouseLeave();
	MouseInside = false;

	for (unsigned button = 0; button < UIInputStateClass::BUTTON_COUNT; button++) {
		UIInputOwner owner = Input.Mouse_Owner(button);
		if (owner == UI_INPUT_IMGUI) {
			UIDev_Mouse_Button((int)button, false);
		} else if (owner == UI_INPUT_RML) {
			Context->ProcessMouseButtonUp((int)button, Key_Modifiers());
		}
	}

	Input.Cancel_Mouse();
	Release_UI_Capture();
}


void UIShellClass::Release_UI_Capture(void)
{
	if (TookCapture) {
		TookCapture = false;
		Host.Release_Capture();
	}
}


int UIShellClass::Key_Modifiers(void) const
{
	int modifiers = 0;

	if (Host.Key_Down(VK_SHIFT)) {
		modifiers |= Rml::Input::KM_SHIFT;
	}
	if (Host.Key_Down(VK_CONTROL)) {
		modifiers |= Rml::Input::KM_CTRL;
	}
	if (Host.Key_Down(VK_MENU)) {
		modifiers |= Rml::Input::KM_ALT;
	}
	if (Host.Key_Toggled(VK_CAPITAL)) {
		modifiers |= Rml::Input::KM_CAPSLOCK;
	}
	if (Host.Key_Toggled(VK_NUMLOCK)) {
		modifiers |= Rml::Input::KM_NUMLOCK;
	}

	return(modifiers);
}


// In a game, the HUD panels leave the pointer to the game, so it keeps the game's own cursor over them. Only a modal screen
// over the game takes the window's arrow.
bool UIShellClass::Pointer_Owned(void) const
{
	if (Modals.empty() && Host.Game_Running()) {
		return(false);
	}
	return(!Modals.empty() || Input.Has_UI_Mouse() || (MouseInside && Context->IsMouseInteracting()));
}


/// <returns>True when the interface set the cursor, and the caller should leave it
/// alone.</returns>
bool UIShellClass::Handle_Set_Cursor(void)
{
	if (!Ready || !Pointer_Owned()) {
		return(false);
	}

	UICursor request = System->Cursor_Request();
	Host.Apply_Cursor(request);
	AppliedCursor = request;
	return(true);
}


void UIShellClass::Apply_Cursor_Request(void)
{
	if (!Pointer_Owned()) {
		if (AppliedCursor.has_value()) {
			Restore_Cursor();
		}
		return;
	}

	UICursor request = System->Cursor_Request();
	if (AppliedCursor != request) {
		Host.Apply_Cursor(request);
		AppliedCursor = request;
	}
}


void UIShellClass::Restore_Cursor(void)
{
	AppliedCursor.reset();
	Host.Restore_Game_Cursor();
}


void UIShellClass::Drain_Deferred(void)
{
	DeferredWorkType work = Deferred;
	Deferred = DeferredWorkType();

#ifdef _DEBUG
	if (work.ToggleDev) {
		UIDev_Toggle(*Render);
		Host.Mark_Overlay_Dirty();
	}
#endif

	if (work.Resize) {
		Apply_Dimensions();
	}
	if (work.DropFiles) {
		Drop_Cached_Files();
	}
	if (work.DropPresses) {
		Drop_Presses();
	}
	if (work.Leave) {
		Context->ProcessMouseLeave();
		MouseInside = false;
	}
	if (work.DevFocus >= 0) {
		UIDev_Focus(work.DevFocus != 0);
	}
}


static char const * const UI_SHEET_FONT_FAMILY = "dlgsys";
static char const * const UI_SANS_FONT_FAMILY = "dlg-sans";
static char const * const UI_SANS_RASTER_FILES[] = {
	"sserife.fon",		// Western
	"sserifee.fon",		// Central European
	"sserifer.fon",		// Cyrillic
	"sserifeg.fon",		// Greek
	"sserifet.fon",		// Turkish
	"ssee1257.fon",		// Baltic
};
static char const * const UI_SANS_FONT_FILE = "micross.ttf";
static char const * const UI_PRINT_FONT_FAMILY = "fullfnt";
// The modern interface style's HUD text: the shipped face alone, loaded for every weight (it is a variable font), so that its
// bold is the shipped bold on every machine.
static char const * const UI_HUD_FONT_FAMILY = "hud-sans";
static char const * const UI_PRINT_FONT_FILE = "arial.ttf";
static char const * const UI_SHIPPED_FONT_FILE = "Arimo.ttf";

// Adds the shipped font's weights to a family one at a time: loading them all in one call fails
// with a FreeType error for every weight after one the family already holds.
static void UI_Add_Shipped_Weights(char const * family)
{
	for (int weight : {400, 500, 600, 700}) {
		Rml::LoadFontFace(UI_SHIPPED_FONT_FILE, family, Rml::Style::FontStyle::Normal, (Rml::Style::FontWeight)weight);
	}
}

static char const * const UI_REVEAL_SOUND = "EMBLEM.AUD";
static const float UI_REVEAL_VOLUME = 64.0f / 255.0f;

static char const * const UI_REVEAL_DONE = "UI: %s opened over %d passes in %d ms\n";


bool UIShellClass::Load_Sheet_Font(char const * family)
{
	std::string index = std::string(family) + "i.pcx";
	std::string alpha = std::string(family) + "a.pcx";

	UIImageIndexed indexsheet;
	UIImageIndexed alphasheet;
	if (!UI_Load_Indexed_Image(index.c_str(), indexsheet) || !UI_Load_Indexed_Image(alpha.c_str(), alphasheet)) {
		return(false);
	}

	return(Fonts->Load_Sheets(family, indexsheet, alphasheet));
}


void UIShellClass::Register_Fonts(void)
{
	Fonts->Set_Fallback(Rml::GetFontEngineInterface());
	Rml::SetFontEngineInterface(Fonts.get());

	bool sansloaded = false;
	std::vector<UIRasterStrike> strikes;
	for (char const * const name : UI_SANS_RASTER_FILES) {
		std::string path = Host.System_Font_Path(name);
		std::vector<std::uint8_t> bytes;
		if (path.empty() || !UI_Read_File(path.c_str(), bytes)) {
			continue;
		}

		std::vector<UIRasterStrike> cut;
		if (!UI_Read_Raster_Font(std::span<std::uint8_t const>(bytes.data(), bytes.size()), cut)) {
			continue;
		}

		if (strikes.empty()) {
			strikes = std::move(cut);
			Log("UI: %s answers for %s with %d strikes\n", name, UI_SANS_FONT_FAMILY, (int)strikes.size());
			continue;
		}

		int added = UI_Merge_Raster_Strikes(strikes, cut);
		if (added > 0) {
			Log("UI: %s adds %d characters to %s\n", name, added, UI_SANS_FONT_FAMILY);
		}
	}

	if (!strikes.empty()) {
		sansloaded = Fonts->Load_Strikes(UI_SANS_FONT_FAMILY, strikes);
	}

	std::string sans = Host.System_Font_Path(UI_SANS_FONT_FILE);
	if (!sans.empty() && UI_Read_File(sans.c_str(), SystemFontData)) {
		sansloaded = Rml::LoadFontFace(Rml::Span<const Rml::byte>(SystemFontData.data(), SystemFontData.size()), UI_SANS_FONT_FAMILY, Rml::Style::FontStyle::Normal) || sansloaded;
	}

	// Stands in for FULLFNT3.SHP, which resembles Arial.
	std::string print = Host.System_Font_Path(UI_PRINT_FONT_FILE);
	if (!print.empty() && UI_Read_File(print.c_str(), PrintFontData)
		&& Rml::LoadFontFace(Rml::Span<const Rml::byte>(PrintFontData.data(), PrintFontData.size()), UI_PRINT_FONT_FAMILY, Rml::Style::FontStyle::Normal)) {
		Log("UI: %s answers for %s\n", UI_PRINT_FONT_FILE, UI_PRINT_FONT_FAMILY);
	} else {
		Log("UI: %s is not on this machine, so %s is the shipped face\n", UI_PRINT_FONT_FILE, UI_PRINT_FONT_FAMILY);
	}

	FontLoaded = Rml::LoadFontFace(UI_SHIPPED_FONT_FILE);
	if (!FontLoaded) {
		Log("UI: %s did not load, so no document can be shown\n", UI_SHIPPED_FONT_FILE);
		return;
	}

	if (!sansloaded) {
		Log("UI: neither %s nor %s is on this machine, so %s is the shipped face\n",
			UI_SANS_RASTER_FILES[0], UI_SANS_FONT_FILE, UI_SANS_FONT_FAMILY);
	}

	UI_Add_Shipped_Weights(UI_SANS_FONT_FAMILY);

	UI_Add_Shipped_Weights(UI_PRINT_FONT_FAMILY);

	Rml::LoadFontFace(UI_SHIPPED_FONT_FILE, UI_HUD_FONT_FAMILY, Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Auto);

	UI_Add_Shipped_Weights(UI_SHEET_FONT_FAMILY);

	FallbackFontData.clear();
	for (UILoadedFallback const & face : UI_Load_Fallback_Fonts([this](char const * name) { return(Host.System_Font_Path(name)); }, FallbackFontData)) {
		Log("UI: %s answers for missing %s glyphs\n", face.File, face.Script);
	}
}


void UIShellClass::Apply_Font_Policy(void)
{
	Fonts->Set_Use_Strikes(Host.Bitmap_System_Font() && std::abs(PixelRatio - 1.0f) < 0.001f);
}


void UIShellClass::Ensure_Dialog_Font(void)
{
	if (DialogFontTried || !Ready) {
		return;
	}

	DialogFontTried = true;
	if (!Load_Sheet_Font(UI_SHEET_FONT_FAMILY)) {
		Log("UI: the %s sheets are not in the game's art, so %s stays the shipped face\n", UI_SHEET_FONT_FAMILY, UI_SHEET_FONT_FAMILY);
	}
}


bool UIShellClass::Advance_Reveal(UIViewClass & view, float full, int start, float & shown)
{
	float const ratio = Context->GetDensityIndependentPixelRatio();
	int const elapsed = Clock().Milliseconds() - start;
	shown = UI_Reveal_Width(full, ratio, elapsed, shown);

	// The side bars stay up through the reveal's final wait.
	if (shown >= full && UI_Reveal_Finished(full, ratio, elapsed)) {
		view.Reveal_Done();
		return(false);
	}

	view.Reveal_To(shown);
	return(true);
}


void UIShellClass::Advance_Shown_Reveal(UIViewClass & view)
{
	if (!Revealing) {
		return;
	}

	RevealPasses++;
	Revealing = Advance_Reveal(view, RevealWidth, RevealStart, RevealShown);
	if (!Revealing) {
		Log(UI_REVEAL_DONE, view.Name(), RevealPasses, Clock().Milliseconds() - RevealStart);
	}
}


/// <summary>
/// Advances the modal screen from the game's own message loops, where Run_Modal is not the
/// one driving it.
/// </summary>
void UIShellClass::Serve_Shown_Screen(void)
{
	if (!Ready || Modals.empty() || ModalClosing || InContext || InTick) {
		return;
	}

	Advance_Shown_Reveal(*Modals.back());

	Tick();
	Host.Mark_Overlay_Dirty();
	Host.Present_If_Dirty();
}


bool UIShellClass::Init(void)
{
	if (Ready) {
		return(true);
	}

	if (!Render->Init()) {
		return(false);
	}

	Rml::SetSystemInterface(System.get());
	if (File != nullptr) {
		Rml::SetFileInterface(File.get());
	}
	Rml::SetRenderInterface(Render.get());

	if (!Rml::Initialise()) {
		Log("UI: RmlUi did not initialize\n");
		Render->Shutdown();
		return(false);
	}

	UIFrameRect frame = Host.Frame();
	Context = Rml::CreateContext("main", Rml::Vector2i(frame.Width, frame.Height));
	if (Context == nullptr) {
		Log("UI: the context could not be created\n");
		Rml::Shutdown();
		Render->Shutdown();
		return(false);
	}

	Apply_Dimensions();

	UI_Register_Surface_Element();
	Register_Fonts();

	Ready = true;
	Log("UI: RmlUi %s ready over a %dx%d frame at %.2f pixels per dp\n",
		Rml::GetVersion().c_str(), frame.Width, frame.Height, Context->GetDensityIndependentPixelRatio());
	return(true);
}


void UIShellClass::Shutdown(void)
{
	if (!Ready) {
		return;
	}

	Ready = false;
	Modals.clear();
	Services.clear();
	ModalClosing = false;

	if (Input.Gesture_Owner() != UI_INPUT_NONE) {
		Drop_Presses();
	}
	Input.Reset();
	if (AppliedCursor.has_value()) {
		Restore_Cursor();
	}

	for (UIViewClass * view : Modeless) {
		view->Release();
	}
	Modeless.clear();
	for (UIViewClass * view : Hud) {
		view->Release();
	}
	Hud.clear();

	UIDev_Shutdown(*Render);

	Deferred = DeferredWorkType();

	Rml::RemoveContext("main");
	Context = nullptr;

	Rml::Shutdown();
	UI_Unregister_Surface_Element();
	Render->Shutdown();
	FontLoaded = false;
}


bool UIShellClass::Screen_Shown(void) const
{
	return(!Modals.empty() || ModalClosing);
}



UIViewClass * UIShellClass::Modal(void) const
{
	return(Modals.empty() ? nullptr : Modals.back());
}


UIServiceCallback const * UIShellClass::Running_Service(void) const
{
	return(Services.empty() ? nullptr : Services.back());
}


int UIShellClass::Modal_Depth(void) const
{
	return((int)Modals.size());
}


bool UIShellClass::Is_Modeless_Shown(UIViewClass const & view) const
{
	return(std::find(Modeless.begin(), Modeless.end(), &view) != Modeless.end());
}


void UIShellClass::On_Video_Change(void)
{
	if (!Ready) {
		return;
	}

	if (InContext) {
		Deferred.Resize = true;
	} else {
		Apply_Dimensions();
	}

	Host.Mark_Overlay_Dirty();
}


void UIShellClass::Release_Device_Resources(void)
{
	if (!Ready) {
		return;
	}

	Rml::ReleaseTextures(Render.get());
	Rml::ReleaseCompiledGeometry(Render.get());
	UIDev_Release_Textures(*Render);
	Render->Shutdown();
}


void UIShellClass::Restore_Device_Resources(void)
{
	if (!Ready) {
		return;
	}

	// A document laid out while the device was gone asked for pictures that could not be made. They are asked for again.
	Rml::ReleaseTextures(Render.get());
	if (!Render->Init()) {
		Log("UI: the overlay renderer did not start again after the graphics device was restarted\n");
	}
	Host.Mark_Overlay_Dirty();
}


/// <summary>
/// Drops the pictures, style sheets, templates and dialog font read from the archives. A
/// screen already shown keeps what it was built with; the next one opened is built anew.
/// </summary>
void UIShellClass::On_Archives_Change(int side)
{
	Side = side;

	if (!Ready) {
		return;
	}

	if (InContext) {
		Deferred.DropFiles = true;
	} else {
		Drop_Cached_Files();
	}

	Host.Mark_Overlay_Dirty();
}


/// <summary>
/// The mounted side's style sheet name, empty before a side is mounted or while the menu battle runs; the file may not exist.
/// The menu battle is a scenario read as a side, which leaves that side's archives mounted, but it is no match: the menus
/// behind which it runs take no side sheet.
/// </summary>
std::string UIShellClass::Side_Sheet(void) const
{
	std::string const name = Host.Side_Name(Side);
	if (Side < 0 || name.empty() || Host.Live_Background()) {
		return(std::string());
	}

	return("side-" + Lower(name) + ".rcss");
}


/// <summary>
/// Puts a tint's class on a document, or takes it off. A tint a mod added also sets its colour variables on the document,
/// where they win over the sheets' defaults, and shows its logo, if it has one, in place of the game's.
/// </summary>
static void Apply_Tint(Rml::ElementDocument & document, UIMenuTint const & tint, bool on)
{
	if (document.IsClassSet(tint.Class) == on) {
		return;
	}

	document.SetClass(tint.Class, on);
	for (auto const & token : tint.Tokens) {
		if (on) {
			document.SetProperty(token.first, token.second);
		} else {
			document.RemoveProperty(token.first);
		}
	}

	if (!tint.Logo.empty()) {
		document.SetClass("tint-logo", on);
		Rml::Element * logo = document.GetElementById("logo");
		if (logo != nullptr) {
			if (on) {
				logo->SetProperty("decorator", "image(" + tint.Logo + " contain center)");
			} else {
				logo->RemoveProperty("decorator");
			}
		}
	}
}


/// <summary>
/// Fills the place the classic style gives missing title art, on a document that has it: with the mod theme's logo when there
/// is one, else with the mod's name. The document remembers what it shows, so a pass that changes nothing costs one comparison.
/// </summary>
static void Show_Title_Art_Stand_In(Rml::ElementDocument & document, std::string const & name, std::string const & logo)
{
	Rml::Element * place = document.GetElementById("stage-name");
	Rml::Element * art = document.GetElementById("stage-art");
	std::string const shown = logo.empty() ? name : "logo:" + logo;
	if (place == nullptr || art == nullptr || document.GetAttribute<Rml::String>("data-stagename", "") == shown) {
		return;
	}

	document.SetAttribute("data-stagename", shown);
	place->SetInnerRML(logo.empty() ? Rml::StringUtilities::EncodeRml(name) : Rml::String());
	if (logo.empty()) {
		art->RemoveProperty("decorator");
		place->RemoveProperty("display");
	} else {
		art->SetProperty("decorator", "image(" + logo + " contain center), vertical-gradient(#2e2828 #0d0a0a)");
		place->SetProperty("display", "none");
	}
}


// Loads the theme's font once, under the family name modtheme, which the theme's style sheet gives the menus.
static void Load_Mod_Theme_Font(UIModTheme const * theme)
{
	static std::string loaded;
	if (theme == nullptr || theme->Font.empty() || loaded == theme->Folder + theme->Font) {
		return;
	}
	loaded = theme->Folder + theme->Font;
	if (!Rml::LoadFontFace(theme->Folder + theme->Font, "modtheme", Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Auto, false)) {
		Rml::Log::Message(Rml::Log::LT_WARNING, "[MenuTheme] The font %s could not be loaded, so the menus keep their own.", theme->Font.c_str());
	}
}


/// <summary>
/// Layers a mod's menu theme over a document: its colour variables, its style sheet of art, and the mod-theme class that
/// selects that sheet. A null theme takes the layer off. The document remembers what it shows, so a pass that changes nothing
/// costs one comparison.
/// </summary>
static void Apply_Mod_Theme(Rml::ElementDocument & document, UIModTheme const * theme, int tint)
{
	std::string const key = (theme == nullptr) ? std::string() : theme->Folder + "|" + theme->Name + "|" + std::to_string(tint);
	if (document.GetAttribute<Rml::String>("data-modtheme", "") == key) {
		return;
	}

	Rml::String const previous = document.GetAttribute<Rml::String>("data-modtokens", "");
	for (std::size_t from = 0; from < previous.size();) {
		std::size_t const end = previous.find(',', from);
		document.RemoveProperty(previous.substr(from, end == std::string::npos ? std::string::npos : end - from));
		from = (end == std::string::npos) ? previous.size() : end + 1;
	}
	document.SetAttribute("data-modtokens", Rml::String());
	document.SetAttribute("data-modtheme", key);
	document.SetClass("mod-theme", theme != nullptr);
	if (document.GetAttribute<Rml::String>("data-modlogo", "") == "1" && (theme == nullptr || theme->Logo.empty())) {
		document.SetClass("tint-logo", false);
		document.SetAttribute("data-modlogo", Rml::String());
	}
	if (theme == nullptr) {
		return;
	}

	Rml::String names;
	for (auto const & token : UI_Mod_Theme_Tokens(*theme)) {
		document.SetProperty(token.first, token.second);
		names += (names.empty() ? "" : ",") + token.first;
	}
	document.SetAttribute("data-modtokens", names);

	if (!theme->Logo.empty()) {
		document.SetClass("tint-logo", true);
		document.SetAttribute("data-modlogo", "1");
	}

	if (document.GetAttribute<Rml::String>("data-modstyle", "") != theme->Folder + theme->Name) {
		std::string const css = UI_Mod_Theme_Style(*theme);
		if (!css.empty() && document.GetStyleSheetContainer() != nullptr) {
			Rml::SharedPtr<Rml::StyleSheetContainer> const sheet = Rml::Factory::InstanceStyleSheetString(css);
			if (sheet != nullptr) {
				document.SetStyleSheetContainer(document.GetStyleSheetContainer()->CombineStyleSheetContainer(*sheet));
			}
		}
		document.SetAttribute("data-modstyle", theme->Folder + theme->Name);
	}
}


/// <summary>
/// Advances the interface by one pass. A call made while the toolkit is already running is
/// ignored rather than nested, so it is safe from anywhere.
/// </summary>
void UIShellClass::Tick(void)
{
	if (!Ready || InTick || InContext) {
		return;
	}

	{
		// A style tells the menus over a game apart from the ones at the title by this class.
		// Each document carries the class of the tint in force, so only that tint's colours apply.
		bool const ingame = Host.Game_Running();
		UIMenuTintType const tint = Host.Menu_Tint();
		int const tint_count = Host.Menu_Tint_Count();
		bool const live = Host.Live_Background();
		bool const no_title_art = Host.Title_Art_Missing();
		UIModTheme const * const mod_theme = Host.Mod_Theme();
		Load_Mod_Theme_Font(mod_theme);
		for (int index = 0; index < Context->GetNumDocuments(); index++) {
			Rml::ElementDocument * document = Context->GetDocument(index);
			document->SetClass("ingame", ingame);
			document->SetClass("live", live);
			document->SetClass("no-title-art", no_title_art);
			if (no_title_art) {
				Show_Title_Art_Stand_In(*document, Host.Title_Art_Name(), Host.Title_Art_Logo());
			}
			// The tints that are off go first: they all set the same colour variables, so a tint taken off after the one put on would
			// clear the new colours.
			for (int choice = 0; choice < tint_count; choice++) {
				if (choice != tint) {
					Apply_Tint(*document, Host.Menu_Tint_Info(choice), false);
				}
			}
			if (tint >= 0 && tint < tint_count) {
				Apply_Tint(*document, Host.Menu_Tint_Info(tint), true);
			}
			Apply_Mod_Theme(*document, mod_theme, tint);
		}

		UIReentryGuardClass ticking(InTick);

		Host.Update_Hud();

		Drain_Deferred();
		Reconcile_Held_Input();

		{
			UIReentryGuardClass updating(InContext);
			numparse_detail::Nearest_Rounding_Scope const nearest;
			Context->Update();
			UIDev_Tick(*Render);
		}

		for (UIViewClass * view : Modals) {
			view->Placed();
		}
		for (UIViewClass * view : Modeless) {
			view->Placed();
		}
		for (UIViewClass * view : Hud) {
			view->Placed();
		}

		// Positions a view sets while placed are laid out before this pass is drawn.
		{
			UIReentryGuardClass updating(InContext);
			numparse_detail::Nearest_Rounding_Scope const nearest;
			Context->Update();
		}

		Apply_Cursor_Request();

		bool devactive = UIDev_Drawing();
		if (Documents_Visible(false) || devactive || DevWasActive) {
			Host.Mark_Overlay_Dirty();
		}
		DevWasActive = devactive;
	}

	// A scripted menu step acts once the pass is done and its guard is released, so a screen it
	// opens can tick, and its click arrives where a real one would, between two passes.
	UIScript_Tick(Context);
}


void UIShellClass::Render_Overlay(void)
{
	if (!Ready || InContext || Host.Movie_Playing()) {
		return;
	}

	UIFrameRect frame = Host.Frame();
	if (frame.Width <= 0 || frame.Height <= 0) {
		return;
	}

	Render->Begin_Frame(frame.X, frame.Y, frame.Width, frame.Height);

	bool documents = Documents_Visible(true);
	bool overlays = UIDev_Drawing();

	if (documents) {
		UIReentryGuardClass rendering(InContext);
		numparse_detail::Nearest_Rounding_Scope const nearest;
		Context->Render();
	}

	if (overlays) {
		Render->Begin_Dev_Frame(frame.X, frame.Y, frame.Width, frame.Height);
		UIDev_Render(*Render);
	}

	Drain_Deferred();
}


bool UIShellClass::Handle_Mouse_Move(int x, int y, int modifiers)
{
	UIPointerPosition position = Pointer_Position(x, y);

	UIDev_Mouse_Position(position.X, position.Y);
	if (UIDev_Wants_Mouse()) {
		Host.Mark_Overlay_Dirty();
		return(false);
	}

	if (Input.Has_UI_Mouse() || position.Inside) {
		Context->ProcessMouseMove(position.X, position.Y, modifiers);
		MouseInside = position.Inside;
		Host.Mark_Overlay_Dirty();
	} else if (MouseInside) {
		Context->ProcessMouseLeave();
		MouseInside = false;
		Host.Mark_Overlay_Dirty();
	}

	return(false);
}


bool UIShellClass::Handle_Button_Down(int button, int x, int y, int modifiers)
{
	Input.Reconcile_Cancelled_Mouse(Physical_Buttons());

	if (Input.Mouse_Owner((unsigned)button) == UI_INPUT_SUPPRESSED) {
		Host.Mark_Overlay_Dirty();
		return(true);
	}

	UIPointerPosition position = Pointer_Position(x, y);
	bool haduimouse = Input.Has_UI_Mouse();
	UIInputOwner owner = UI_INPUT_GAME;

	if (UIDev_Active()) {
		UIDev_Mouse_Position(position.X, position.Y);
		if (UIDev_Mouse_Button(button, true)) {
			owner = UI_INPUT_IMGUI;
		}
	}

	if (owner == UI_INPUT_GAME) {
		bool feed = position.Inside || Input.Gesture_Owner() != UI_INPUT_NONE;
		if (feed) {
			Context->ProcessMouseMove(position.X, position.Y, modifiers);
			MouseInside = position.Inside;
		}
		if (!Modals.empty()) {
			if (feed) {
				Context->ProcessMouseButtonDown(button, modifiers);
			}
			owner = UI_INPUT_RML;
		} else if (feed && !Context->ProcessMouseButtonDown(button, modifiers)) {
			owner = UI_INPUT_RML;
		}
	}

	UIInputOwner latched = Input.Press_Mouse((unsigned)button, owner);
	if (!haduimouse && Input.Has_UI_Mouse() && !TookCapture) {
		TookCapture = Host.Take_Capture();
	}

	Host.Mark_Overlay_Dirty();
	return(UI_Consumes_Input(latched));
}


bool UIShellClass::Handle_Button_Up(int button, int x, int y, int modifiers)
{
	UIPointerPosition position = Pointer_Position(x, y);
	UIInputOwner owner = Input.Release_Mouse((unsigned)button);

	if (owner == UI_INPUT_IMGUI) {
		UIDev_Mouse_Position(position.X, position.Y);
		UIDev_Mouse_Button(button, false);
	} else {
		if (UIDev_Active()) {
			UIDev_Mouse_Button(button, false);
		}
		if (owner == UI_INPUT_RML) {
			Context->ProcessMouseMove(position.X, position.Y, modifiers);
			Context->ProcessMouseButtonUp(button, modifiers);
			MouseInside = position.Inside;
		}
	}

	if (!Input.Has_UI_Mouse()) {
		Release_UI_Capture();
	}

	Host.Mark_Overlay_Dirty();
	return(UI_Consumes_Input(owner));
}


bool UIShellClass::Handle_Wheel(int x, int y, float delta, bool horizontal, int modifiers)
{
	UIPointerPosition position = Pointer_Position(x, y);

	if (!horizontal && UIDev_Active()) {
		UIDev_Mouse_Position(position.X, position.Y);
		if (UIDev_Mouse_Wheel(delta)) {
			Host.Mark_Overlay_Dirty();
			return(true);
		}
	}

	if (!position.Inside) {
		return(false);
	}

	Rml::Vector2f movement = horizontal ? Rml::Vector2f(delta, 0.0f) : Rml::Vector2f(0.0f, -delta);
	bool consumed = !Context->ProcessMouseWheel(movement, modifiers);
	Host.Mark_Overlay_Dirty();
	return(consumed);
}


bool UIShellClass::Handle_Key(bool down, int code, bool repeat, int modifiers)
{
	unsigned virtualkey = (unsigned)(code & 0xFF);
	Rml::Input::KeyIdentifier key = UI_Key_Identifier((int)virtualkey);

	if (!down) {
		UIInputOwner owner = Input.Release_Key(virtualkey);
		if (owner == UI_INPUT_IMGUI) {
			UIDev_Key((int)virtualkey, false);
		} else if (owner != UI_INPUT_SUPPRESSED) {
			if (UIDev_Active()) {
				UIDev_Key((int)virtualkey, false);
			}
			if (key != Rml::Input::KI_UNKNOWN) {
				Context->ProcessKeyUp(key, modifiers);
			}
		}
		Host.Mark_Overlay_Dirty();
		return(UI_Consumes_Input(owner));
	}

	if (!repeat) {
		Input.Release_Key(virtualkey);
	}

	Rml::Element * textarea = Context->GetFocusElement();
	if (textarea != nullptr && textarea->GetTagName() != "textarea") {
		textarea = nullptr;
	}

	UIInputOwner owner = Input.Key_Owner(virtualkey);
	if (owner != UI_INPUT_NONE) {
		if (owner == UI_INPUT_IMGUI) {
			UIDev_Key((int)virtualkey, true);
		} else if (owner == UI_INPUT_RML && key != Rml::Input::KI_UNKNOWN) {
			Context->ProcessKeyDown(key, modifiers);
		}
	} else {
		if (UIDev_Key((int)virtualkey, true)) {
			owner = UI_INPUT_IMGUI;
		} else if (!Modals.empty()) {
			if (key != Rml::Input::KI_UNKNOWN) {
				Context->ProcessKeyDown(key, modifiers);
			}
			owner = UI_INPUT_RML;
		} else if (key == Rml::Input::KI_UNKNOWN) {
			owner = UI_INPUT_GAME;
		} else {
			bool propagated = Context->ProcessKeyDown(key, modifiers);
			owner = (!propagated || Text_Input_Focused()) ? UI_INPUT_RML : UI_INPUT_GAME;
		}
		Input.Press_Key(virtualkey, owner);
	}

	// A text area takes its newline as typed text, and SDL types none for Enter.
	if (owner == UI_INPUT_RML && key == Rml::Input::KI_RETURN && textarea != nullptr && Context->GetFocusElement() == textarea) {
		Context->ProcessTextInput('\n');
	}

	Host.Mark_Overlay_Dirty();
	return(UI_Consumes_Input(owner));
}


bool UIShellClass::Handle_Text(char32_t code)
{
	if (code < 32 || code == 127) {
		return(false);
	}

	if (UIDev_Active()) {
		bool wanted;
		if (code > 0xFFFF) {
			char32_t offset = code - 0x10000;
			wanted = UIDev_Character((wchar_t)(0xD800 + (offset >> 10)));
			wanted = UIDev_Character((wchar_t)(0xDC00 + (offset & 0x3FF))) || wanted;
		} else {
			wanted = UIDev_Character((wchar_t)code);
		}
		if (wanted) {
			Host.Mark_Overlay_Dirty();
			return(true);
		}
	}

	bool consumed = !Context->ProcessTextInput((Rml::Character)code);
	Host.Mark_Overlay_Dirty();
	return(consumed);
}


/// <summary>
/// Shows a screen and does not return until it closes. The caller owns the view, which is
/// released on the way out whatever closed it.
/// </summary>
/// <param name="service">Run once a pass. Returning true closes the screen with
/// UI_RESULT_SESSION_ENDED, which is how the game ends a screen the player did not
/// answer.</param>
/// <returns>What closed the screen. UI_RESULT_FAILED_TO_OPEN means it never opened, and
/// the caller should carry on as though the player had chosen nothing.</returns>
UIResult UIShellClass::Run_Modal(UIViewClass & view, UIServiceCallback const & service, bool hideparent)
{
	if (!Ready) {
		Log("UI: %s cannot open; the interface system did not start\n", view.Name());
		return(UI_RESULT_FAILED_TO_OPEN);
	}
	if (!FontLoaded) {
		Log("UI: %s needs %s, which did not load\n", view.Name(), UI_SHIPPED_FONT_FILE);
		return(UI_RESULT_FAILED_TO_OPEN);
	}

	if (Revealing && !Modals.empty()) {
		Modals.back()->Reveal_Done();
		Revealing = false;
	}

	RevealShown = 0.0f;
	RevealStart = Clock().Milliseconds();
	Ensure_Dialog_Font();
	Apply_Font_Policy();

	if (!Prepare_View(view)) {
		return(UI_RESULT_FAILED_TO_OPEN);
	}

	view.Presenter().Refresh();
	view.Sync();

	if (Input.Gesture_Owner() != UI_INPUT_NONE) {
		Drop_Presses();
	}
	Quarantine_Held_Input();

	char label[160];

	UIViewClass * covered = (hideparent && !Modals.empty()) ? Modals.back() : nullptr;
	if (covered != nullptr) {
		covered->Hide();
	}

	Modals.push_back(&view);
	Services.push_back(&service);
	view.Show(true);

	Tick();
	if (Render->Error()[0] != '\0') {
		Log("UI: %s could not be shown (%s)\n", view.Name(), Render->Error());
		view.Release();
		Modals.pop_back();
		Services.pop_back();
		Uncover(covered);
		return(UI_RESULT_FAILED_TO_OPEN);
	}

	RevealWidth = Host.Animate_Screens() ? view.Reveal_Width() : 0.0f;
	RevealShown = 0.0f;
	RevealStart = Clock().Milliseconds();
	RevealPasses = 1;
	Revealing = RevealWidth > 0.0f;
	if (Revealing) {
		Advance_Shown_Reveal(view);
		Tick();
	}

	Host.Mark_Overlay_Dirty();
	std::snprintf(label, sizeof(label), "%s shown", view.Name());
	Render->Log_Resource_Counts(label);

	Host.Clear_Keyboard_Queue();
	if (Revealing) {
		Host.Play_Sample(UI_REVEAL_SOUND, UI_REVEAL_VOLUME);
	}

	UIResult result = UI_RESULT_SESSION_ENDED;

	while (true) {
		bool ended = service();
		if (!Ready) {
			break;
		}

		view.Presenter().Refresh();
		view.Presenter().Drain();
		view.Sync();

		if (ended) {
			break;
		}
		if (view.Presenter().Result.has_value()) {
			result = *view.Presenter().Result;
			break;
		}

		Advance_Shown_Reveal(view);

		Tick();
		Host.Mark_Overlay_Dirty();
		Host.Present_If_Dirty();
		if (!Revealing) {
			RevealShown = 0.0f;
		}
	}

	ModalClosing = true;
	if (Ready && Input.Gesture_Owner() != UI_INPUT_NONE) {
		Drop_Presses();
	}
	Input.Cancel_UI();
	view.Presenter().Discard();
	view.Release();

	if (Ready) {
		UIReentryGuardClass updating(InContext);
		numparse_detail::Nearest_Rounding_Scope const nearest;
		Context->Update();
	}

	if (!Modals.empty() && Modals.back() == &view) {
		Modals.pop_back();
		Services.pop_back();
	}

	Revealing = false;
	RevealShown = 0.0f;
	Uncover(covered);
	ModalClosing = false;

	if (Ready) {
		Host.Mark_Overlay_Dirty();
		std::snprintf(label, sizeof(label), "%s closed", view.Name());
		Render->Log_Resource_Counts(label);
		System->Reset_Cursor_Request();
		Apply_Cursor_Request();
		Host.Clear_Keyboard_Queue();
		Host.Focus_Main_Window();
	}

	return(result);
}


void UIShellClass::Uncover(UIViewClass * covered)
{
	if (covered == nullptr || !Ready || Modals.empty() || Modals.back() != covered) {
		return;
	}

	covered->Show(true);
}


bool UIShellClass::Prepare_View(UIViewClass & view)
{
	Render->Clear_Error();
	int errors = System->Error_Count();

	bool ready = view.Prepare(*this) && System->Error_Count() == errors && Render->Error()[0] == '\0';
	if (!ready) {
		Log("UI: %s could not be prepared (%s)\n", view.Name(),
			Render->Error()[0] != '\0' ? Render->Error() : "see the toolkit's log above");
		view.Release();
	}
	return(ready);
}


/// <summary>
/// Puts a screen up beside the game and returns at once. The caller owns the view and must
/// keep it alive until Hide_Modeless.
/// </summary>
/// <returns>False when the screen could not be opened, and nothing is shown.</returns>
bool UIShellClass::Show_Modeless(UIViewClass & view)
{
	if (!Show_Beside(view, Modeless)) {
		return(false);
	}

	Refresh();
	return(true);
}


/// <summary>
/// Prepares and shows a view beside the game and lists it, without presenting.
/// </summary>
bool UIShellClass::Show_Beside(UIViewClass & view, std::vector<UIViewClass *> & list)
{
	if (!Ready || !FontLoaded || InContext) {
		return(false);
	}

	Ensure_Dialog_Font();
	Apply_Font_Policy();

	if (!Prepare_View(view)) {
		return(false);
	}

	view.Presenter().Refresh();
	view.Sync();
	view.Show(false);
	list.push_back(&view);

	char label[160];
	std::snprintf(label, sizeof(label), "%s shown beside the game", view.Name());
	Render->Log_Resource_Counts(label);
	return(true);
}


/// <summary>
/// Puts a HUD document up over the game and returns at once. The caller owns the view and must keep it alive
/// until Hide_Hud.
/// </summary>
/// <returns>False when the document could not be opened, and nothing is shown.</returns>
bool UIShellClass::Show_Hud(UIViewClass & view)
{
	return(Show_Beside(view, Hud));
}


bool UIShellClass::Load_Game_Font(UIRasterStrike const & strike)
{
	return(Ready && Fonts->Load_Strikes(strike.Face, {strike}, true));
}


void UIShellClass::Hide_Hud(UIViewClass & view)
{
	Hud.erase(std::remove(Hud.begin(), Hud.end(), &view), Hud.end());
	view.Release();
	if (Ready) {
		Host.Mark_Overlay_Dirty();
	}
}


void UIShellClass::Hide_Modeless(UIViewClass & view)
{
	auto const unlisted = std::remove(Modeless.begin(), Modeless.end(), &view);
	bool const listed = unlisted != Modeless.end();
	Modeless.erase(unlisted, Modeless.end());
	view.Release();

	if (listed && Ready) {
		char label[160];
		std::snprintf(label, sizeof(label), "%s hidden", view.Name());
		Render->Log_Resource_Counts(label);
	}

	if (Ready && !InContext) {
		{
			UIReentryGuardClass updating(InContext);
			numparse_detail::Nearest_Rounding_Scope const nearest;
			Context->Update();
		}
		Host.Mark_Overlay_Dirty();
		Host.Present_Now();
	}
}


void UIShellClass::Play_Click(void)
{
	Host.Play_Click();
}


void UIShellClass::Play_Hover(void)
{
	Host.Play_Hover();
}


UIClockClass & UIShellClass::Clock(void)
{
	static UIHostClockClass clock(Host);
	return(clock);
}


/// <summary>
/// Advances the interface and presents it at once, rather than at the next frame.
/// </summary>
void UIShellClass::Refresh(void)
{
	if (!Ready || InContext) {
		return;
	}

	Tick();
	Host.Mark_Overlay_Dirty();

	Host.Present_Now();
}


/// <returns>True when the interface took the event, and the game must not act on it.
/// A notification such as a lost capture is acted on and still answered false, because the
/// game needs it too.</returns>
bool UIShellClass::Handle_Window_Event(WindowEvent const & event)
{
	if (!Ready || InHook) {
		return(false);
	}

	bool const key = (event.Type == WINDOW_EVENT_KEY_DOWN || event.Type == WINDOW_EVENT_KEY_UP);

#ifdef _DEBUG
	if (Host.Developer_Keys_Armed() && key && !event.System && event.VirtualKey == VK_F6) {
		if (event.Type == WINDOW_EVENT_KEY_DOWN && !event.Repeat) {
			Deferred.ToggleDev = true;
		}
		return(true);
	}
#endif

	if (event.Type == WINDOW_EVENT_CAPTURE_LOST) {
		if (Input.Gesture_Owner() != UI_INPUT_NONE) {
			TookCapture = false;
			if (InContext) {
				Deferred.DropPresses = true;
			} else {
				UIReentryGuardClass hooking(InHook);
				Drop_Presses();
			}
		}
		return(false);
	}

	if (event.Type == WINDOW_EVENT_FOCUS_GAINED || event.Type == WINDOW_EVENT_FOCUS_LOST) {
		bool activated = (event.Type == WINDOW_EVENT_FOCUS_GAINED);
		if (InContext) {
			Deferred.DevFocus = activated ? 1 : 0;
		} else {
			UIDev_Focus(activated);
		}
		if (!activated) {
			if (Input.Gesture_Owner() != UI_INPUT_NONE) {
				if (InContext) {
					Deferred.DropPresses = true;
				} else {
					UIReentryGuardClass hooking(InHook);
					Drop_Presses();
				}
			}
			if (MouseInside) {
				if (InContext) {
					Deferred.Leave = true;
				} else {
					UIReentryGuardClass hooking(InHook);
					Context->ProcessMouseLeave();
					MouseInside = false;
				}
			}
			Input.Cancel_Keys();
			Release_UI_Capture();
		} else if (Active()) {
			Quarantine_Held_Input();
		}
		return(false);
	}

	// System keys, such as those pressed with Alt held, belong to the game, but a box that captures a key binding
	// takes them all except those that close and switch windows.
	Rml::Element const * const focus = (key && event.System && Active()) ? Context->GetFocusElement() : nullptr;
	bool const binding = focus != nullptr && focus->IsClassSet("hotkey") && event.VirtualKey != VK_F4 && event.VirtualKey != VK_TAB;
	if (!Input_Event(event.Type) || (key && event.System && !binding)) {
		return(false);
	}

	if (InContext) {
		return(false);
	}
	if (!Active()) {
		return(Handle_Hud_Pointer(event));
	}

	if (ModalClosing) {
		return(true);
	}

	UIReentryGuardClass hooking(InHook);
	bool consumed = Handle_Input_Event(event);

	if (!Modals.empty()) {
		consumed = true;
	}

	return(consumed);
}


/// <summary>
/// Gives the mouse to a HUD document that takes the pointer, while no screen is open. The pointer reaches the documents
/// only where one of their elements is under it, or while one has the hover or the press, so the game keeps every other
/// mouse event and the overlay is redrawn only when the hover changes.
/// </summary>
bool UIShellClass::Handle_Hud_Pointer(WindowEvent const & event)
{
	bool takes = false;
	for (UIViewClass const * view : Hud) {
		takes = takes || view->Takes_Pointer();
	}
	if (takes && event.Type == WINDOW_EVENT_MOUSE_WHEEL && !event.Horizontal) {
		return(std::any_of(Hud.begin(), Hud.end(), [&](UIViewClass * view) {return(view->Takes_Pointer() && view->Take_Wheel(event.Wheel));}));
	}
	if (takes && event.Type == WINDOW_EVENT_MOUSE_DOWN) {
		for (UIViewClass * view : Hud) {
			view->Note_Press();
		}
	}
	if (!takes || (event.Type != WINDOW_EVENT_MOUSE_MOVE && event.Type != WINDOW_EVENT_MOUSE_DOWN && event.Type != WINDOW_EVENT_MOUSE_UP)) {
		return(false);
	}

	UIPointerPosition const position = Pointer_Position(event.X, event.Y);
	bool const over = position.Inside && Context->GetElementAtPoint(Rml::Vector2f((float)position.X, (float)position.Y)) != nullptr;

	UIReentryGuardClass hooking(InHook);
	if (event.Type != WINDOW_EVENT_MOUSE_MOVE) {
		return((over || Input.Has_UI_Mouse()) && Handle_Input_Event(event));
	}
	if (over || Context->IsMouseInteracting()) {
		Rml::Element const * before = Context->GetHoverElement();
		Context->ProcessMouseMove(position.X, position.Y, Rml_Modifiers(event.Modifiers));
		MouseInside = true;
		if (Context->GetHoverElement() != before) {
			Host.Mark_Overlay_Dirty();
		}
	}
	return(false);
}


bool UIShellClass::Handle_Input_Event(WindowEvent const & event)
{
	switch (event.Type) {
		case WINDOW_EVENT_MOUSE_MOVE:
			return(Handle_Mouse_Move(event.X, event.Y, Rml_Modifiers(event.Modifiers)));

		case WINDOW_EVENT_MOUSE_DOWN:
			return(Handle_Button_Down((int)event.Button, event.X, event.Y, Rml_Modifiers(event.Modifiers)));

		case WINDOW_EVENT_MOUSE_UP:
			return(Handle_Button_Up((int)event.Button, event.X, event.Y, Rml_Modifiers(event.Modifiers)));

		case WINDOW_EVENT_MOUSE_WHEEL:
			return(Handle_Wheel(event.X, event.Y, event.Wheel, event.Horizontal, Rml_Modifiers(event.Modifiers)));

		case WINDOW_EVENT_KEY_DOWN:
		case WINDOW_EVENT_KEY_UP:
			return(Handle_Key(event.Type == WINDOW_EVENT_KEY_DOWN, event.VirtualKey, event.Repeat, Rml_Modifiers(event.Modifiers)));

		case WINDOW_EVENT_TEXT:
			return(Handle_Text(event.Text));

		default:
			return(false);
	}
}
