/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/uimodtheme.h"

#include "dbgprint.h"
#include "deploymentconfig.h"
#include "goptions.h"
#include "globals.h"
#include "ini.h"
#include "mods.h"
#include "rawfile.h"
#include "strutil.h"
#include "ui/uitheme.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <vector>

#define STBI_NO_STDIO
#include <stb_image.h>

namespace {

// Pixels at or below this alpha are faint glow, not part of the logo.
int const LOGO_ALPHA_THRESHOLD = 48;

struct Rgb
{
	float R;
	float G;
	float B;
};

Rgb Unpack(unsigned colour)
{
	return {(float)((colour >> 16) & 0xff), (float)((colour >> 8) & 0xff), (float)(colour & 0xff)};
}

// A colour between a and b, t of the way to b.
Rgb Mix(unsigned a, unsigned b, float t)
{
	Rgb const x = Unpack(a);
	Rgb const y = Unpack(b);
	return {x.R + (y.R - x.R) * t, x.G + (y.G - x.G) * t, x.B + (y.B - x.B) * t};
}

unsigned Pack(Rgb colour)
{
	auto const channel = [](float value) { return((unsigned)std::clamp((int)(value + 0.5f), 0, 255)); };
	return(channel(colour.R) << 16 | channel(colour.G) << 8 | channel(colour.B));
}

std::string Css(unsigned colour, int alpha = 255)
{
	char text[16];
	if (alpha < 255) {
		std::snprintf(text, sizeof(text), "#%06x%02x", colour, alpha);
	} else {
		std::snprintf(text, sizeof(text), "#%06x", colour);
	}
	return(text);
}

unsigned Shifted(unsigned colour, unsigned toward, float t)
{
	return(Pack(Mix(colour, toward, t)));
}

std::optional<unsigned> Read_Colour(INIClass const & ini, char const * section, char const * key)
{
	if (!ini.Is_Present(section, key)) {
		return(std::nullopt);
	}
	std::optional<unsigned> const colour = Parse_Accent(Trimmed(ini.Get_String(section, key, ""), TRIM_SPACE_TAB));
	if (!colour.has_value()) {
		DebugString("[MenuTheme] %s must be #rrggbb or red,green,blue.\n", key);
	}
	return(colour);
}

// The name of a file of the mod's folder that a key names, or empty, with a log line when the file is missing or not a picture.
std::string Read_File(INIClass const & ini, std::string const & folder, char const * key, int * width = nullptr, int * height = nullptr)
{
	std::string const named = Trimmed(ini.Get_String("MenuTheme", key, ""), TRIM_SPACE_TAB);
	if (named.empty()) {
		return(std::string());
	}

	std::string const name(Base_Name(named));
	std::string const path = folder + name;
	std::error_code error;
	if (!std::filesystem::is_regular_file(std::filesystem::path(path), error)) {
		DebugString("[MenuTheme] %s=%s is not in the mod's folder, so the default look stays.\n", key, name.c_str());
		return(std::string());
	}

	std::string const extension = Lower(std::filesystem::path(name).extension().string());
	if (extension == ".png") {
		int picture_width = 0;
		int picture_height = 0;
		if (!UI_Mod_Theme_Picture_Size(path, picture_width, picture_height)) {
			DebugString("[MenuTheme] %s=%s is not a readable PNG, so the default look stays.\n", key, name.c_str());
			return(std::string());
		}
		if (width != nullptr) {
			*width = picture_width;
		}
		if (height != nullptr) {
			*height = picture_height;
		}
		DebugString("[MenuTheme] %s: %s, %dx%d.\n", key, name.c_str(), picture_width, picture_height);
	} else {
		DebugString("[MenuTheme] %s: %s.\n", key, name.c_str());
	}
	return(name);
}

// The colours of a CnCNet client's DTACnCNetClient.ini [General], which a mod's own keys override: UILabelColor is the
// label text, AltUIColor the text on controls, AltUIBackgroundColor the panel and DisabledButtonColor the disabled text.
void Read_Client_Colours(UIModTheme & theme, std::string const & file)
{
	RawFileClass raw(file.c_str());
	if (!raw.Is_Available()) {
		DebugString("[MenuTheme] ClientIni=%s cannot be read, so its colours are not used.\n", file.c_str());
		return;
	}

	INIClass client;
	client.Load(raw, false);
	auto const take = [&](std::optional<unsigned> & target, char const * key) {
		if (!target.has_value()) {
			target = Read_Colour(client, "General", key);
		}
	};
	take(theme.Text, "UILabelColor");
	take(theme.AltText, "AltUIColor");
	take(theme.Panel, "AltUIBackgroundColor");
	take(theme.Disabled, "DisabledButtonColor");
	if (theme.MenuMusic.empty()) {
		theme.MenuMusic = Trimmed(client.Get_String("General", "MainMenuTheme", ""), TRIM_SPACE_TAB);
	}
}

// The opaque part of a PNG: the box of the pixels whose alpha is above a faint-glow threshold. Left whole when the file cannot be decoded.
void Find_Opaque_Bounds(UIModTheme & theme, std::string const & path)
{
	theme.LogoLeft = 0;
	theme.LogoTop = 0;
	int width = 0;
	int height = 0;
	int channels = 0;
	std::ifstream file(path, std::ios::binary);
	std::vector<unsigned char> const bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
	unsigned char * pixels = bytes.empty() ? nullptr : stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels, 4);
	if (pixels == nullptr) {
		return;
	}

	int left = width;
	int top = height;
	int right = -1;
	int bottom = -1;
	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			if (pixels[(static_cast<std::size_t>(y) * width + x) * 4 + 3] > LOGO_ALPHA_THRESHOLD) {
				left = std::min(left, x);
				right = std::max(right, x);
				top = std::min(top, y);
				bottom = std::max(bottom, y);
			}
		}
	}
	stbi_image_free(pixels);
	if (right >= left && bottom >= top) {
		theme.LogoLeft = left;
		theme.LogoTop = top;
		theme.LogoWidth = right - left + 1;
		theme.LogoHeight = bottom - top + 1;
	}
}

void Read_Logo_Settings(UIModTheme & theme, INIClass const & ini, std::string const & folder)
{
	std::string const align = Lower(Trimmed(ini.Get_String("MenuTheme", "LogoAlign", "center"), TRIM_SPACE_TAB));
	if (align == "left" || align == "center" || align == "right") {
		theme.LogoAlign = align;
	} else {
		DebugString("[MenuTheme] LogoAlign=%s is not left, center or right, so center is used.\n", align.c_str());
	}
	std::string const offset = Trimmed(ini.Get_String("MenuTheme", "LogoOffset", "0,0"), TRIM_SPACE_TAB);
	int x = 0;
	int y = 0;
	if (std::sscanf(offset.c_str(), "%d , %d", &x, &y) == 2) {
		theme.LogoOffsetX = std::clamp(x, -400, 400);
		theme.LogoOffsetY = std::clamp(y, -400, 400);
	} else if (offset != "0,0") {
		DebugString("[MenuTheme] LogoOffset=%s is not x,y in dp, so no offset is used.\n", offset.c_str());
	}
	theme.LogoScale = std::clamp(ini.Get_Int("MenuTheme", "LogoScale", theme.LogoScale), 20, 130);
	theme.LogoGap = std::clamp(ini.Get_Int("MenuTheme", "LogoGap", theme.LogoGap), 0, 200);
	Find_Opaque_Bounds(theme, folder + theme.Logo);
	DebugString("[MenuTheme] Logo drawn from %d,%d %dx%d of the picture, %s, %d%% of the panel's width, %ddp above it, offset %d,%d dp.\n",
		theme.LogoLeft, theme.LogoTop, theme.LogoWidth, theme.LogoHeight, theme.LogoAlign.c_str(), theme.LogoScale, theme.LogoGap,
		theme.LogoOffsetX, theme.LogoOffsetY);
}

}	// namespace


bool UIModTheme::Is_Empty(void) const
{
	return(!Accent && !Text && !AltText && !Panel && !Disabled && Background.empty() && MenuArt.empty() && ButtonArt.empty()
		&& ButtonHoverArt.empty() && PanelArt.empty() && ClickSound.empty() && HoverSound.empty() && Font.empty() && Logo.empty() && MenuMusic.empty() && !Force);
}


bool UI_Mod_Theme_Picture_Size(std::string const & path, int & width, int & height)
{
	std::ifstream file(path, std::ios::binary);
	unsigned char head[24] = {};
	if (!file.read(reinterpret_cast<char *>(head), sizeof(head))) {
		return(false);
	}
	static unsigned char const SIGNATURE[8] = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
	if (!std::equal(SIGNATURE, SIGNATURE + 8, head) || head[12] != 'I' || head[13] != 'H' || head[14] != 'D' || head[15] != 'R') {
		return(false);
	}
	width = head[16] << 24 | head[17] << 16 | head[18] << 8 | head[19];
	height = head[20] << 24 | head[21] << 16 | head[22] << 8 | head[23];
	return(width > 0 && height > 0);
}


UIModTheme UI_Mod_Theme_Read(INIClass const & ini, std::string const & folder)
{
	UIModTheme theme;
	if (!ini.Is_Present("MenuTheme", "Name") && ini.Get_String("MenuTheme", "ClientIni", "").empty() && !ini.Is_Present("MenuTheme", "Accent")
		&& !ini.Is_Present("MenuTheme", "Force") && !ini.Is_Present("MenuTheme", "Background") && !ini.Is_Present("MenuTheme", "Text")
		&& !ini.Is_Present("MenuTheme", "Panel") && !ini.Is_Present("MenuTheme", "MenuArt") && !ini.Is_Present("MenuTheme", "ButtonArt")) {
		return(theme);
	}

	theme.Folder = folder;
	theme.Name = Trimmed(ini.Get_String("MenuTheme", "Name", ""), TRIM_SPACE_TAB);
	if (ini.Is_Present("MenuTheme", "Force")) {
		theme.Force = ini.Get_Bool("MenuTheme", "Force", true);
	}

	theme.Accent = Read_Colour(ini, "MenuTheme", "Accent");
	theme.Text = Read_Colour(ini, "MenuTheme", "Text");
	theme.AltText = Read_Colour(ini, "MenuTheme", "AltText");
	theme.Panel = Read_Colour(ini, "MenuTheme", "Panel");
	theme.Disabled = Read_Colour(ini, "MenuTheme", "Disabled");

	theme.MenuMusic = Trimmed(ini.Get_String("MenuTheme", "MenuMusic", ""), TRIM_SPACE_TAB);
	std::string const client = Trimmed(ini.Get_String("MenuTheme", "ClientIni", ""), TRIM_SPACE_TAB);
	if (!client.empty()) {
		Read_Client_Colours(theme, folder + client);
	}

	theme.Background = Read_File(ini, folder, "Background");
	theme.MenuArt = Read_File(ini, folder, "MenuArt");
	theme.ButtonArt = Read_File(ini, folder, "ButtonArt", &theme.ButtonWidth, &theme.ButtonHeight);
	theme.ButtonHoverArt = Read_File(ini, folder, "ButtonHoverArt");
	theme.PanelArt = Read_File(ini, folder, "PanelArt", &theme.PanelWidth, &theme.PanelHeight);
	theme.ClickSound = Read_File(ini, folder, "ClickSound");
	theme.HoverSound = Read_File(ini, folder, "HoverSound");
	theme.Font = Read_File(ini, folder, "Font");
	theme.Logo = Read_File(ini, folder, "Logo", &theme.LogoWidth, &theme.LogoHeight);
	if (!theme.Logo.empty()) {
		Read_Logo_Settings(theme, ini, folder);
	}
	if (!theme.MenuMusic.empty()) {
		DebugString("[MenuTheme] MenuMusic: %s.\n", theme.MenuMusic.c_str());
	}
	theme.ButtonSlice = std::clamp(ini.Get_Int("MenuTheme", "ButtonSlice", theme.ButtonSlice), 1, 64);
	theme.PanelSlice = std::clamp(ini.Get_Int("MenuTheme", "PanelSlice", theme.PanelSlice), 1, 64);

	if (theme.Name.empty()) {
		theme.Name = Mod_Folder_Own_Name(folder);
	}
	DebugString("[MenuTheme] %s: accent %s, text %s, alt text %s, panel %s, disabled %s.\n", theme.Name.c_str(),
		theme.Accent ? Css(*theme.Accent).c_str() : "default", theme.Text ? Css(*theme.Text).c_str() : "default",
		theme.AltText ? Css(*theme.AltText).c_str() : "default", theme.Panel ? Css(*theme.Panel).c_str() : "default",
		theme.Disabled ? Css(*theme.Disabled).c_str() : "default");
	return(theme);
}


UIModTheme const * UI_Mod_Theme(void)
{
	UIModTheme const * found = nullptr;
	for (ModClass const & mod : Active_Mods()) {
		if (!mod.MenuTheme.Is_Empty()) {
			found = &mod.MenuTheme;
		}
	}
	if (found == nullptr || Options.IsClassicMenus) {
		return(nullptr);
	}
	return(found->Force.value_or(true) ? found : nullptr);
}


std::string UI_Mod_Theme_Logo(void)
{
	UIModTheme const * found = nullptr;
	for (ModClass const & mod : Active_Mods()) {
		if (!mod.MenuTheme.Logo.empty()) {
			found = &mod.MenuTheme;
		}
	}
	return((found == nullptr || !found->Force.value_or(true)) ? std::string() : found->Logo);
}


std::vector<std::pair<std::string, std::string>> UI_Mod_Theme_Tokens(UIModTheme const & theme)
{
	std::map<std::string, std::string> values;
	std::vector<std::string> order;
	if (theme.Accent) {
		for (auto const & token : UI_Theme_Derive_Tokens(*theme.Accent)) {
			order.push_back(token.first);
			values[token.first] = token.second;
		}
	}
	auto const set = [&](char const * name, std::string const & value) {
		std::string const key = std::string("--t-") + name;
		if (values.find(key) == values.end()) {
			order.push_back(key);
		}
		values[key] = value;
	};

	if (theme.Text) {
		unsigned const text = *theme.Text;
		unsigned const base = theme.Panel.value_or(0x101010);
		set("caption", Css(text));
		set("muted", Css(Shifted(text, base, 0.30f)));
		set("stamp", Css(Shifted(text, base, 0.45f)));
	}
	if (theme.AltText) {
		unsigned const base = theme.Panel.value_or(0x101010);
		set("text", Css(*theme.AltText));
		set("tab-text", Css(Shifted(*theme.AltText, base, 0.12f)));
	}
	if (theme.Panel) {
		unsigned const panel = *theme.Panel;
		unsigned const deep = Shifted(panel, 0x000000, 0.55f);
		unsigned const ink = Shifted(panel, 0x000000, 0.65f);
		unsigned const popup = Shifted(panel, 0xffffff, 0.05f);
		set("panel", Css(panel, 0xdb));
		set("column", Css(panel, 0xe6));
		set("backdrop", Css(panel, 0xc7));
		set("popup", Css(popup));
		set("tooltip", Css(popup, 0xf2));
		set("field", Css(deep, 0xd1));
		set("field-solid", Css(deep));
		set("field-list", Css(deep, 0x99));
		set("ink", Css(ink));
		set("shade-top", Css(ink, 0x70));
		set("shade-bottom", Css(ink, 0xb0));
		set("disabled-top", Css(Shifted(panel, 0xffffff, 0.06f)));
		set("disabled-bottom", Css(panel));
		set("track", Css(Shifted(panel, 0xffffff, 0.10f)));
		set("rule", Css(Shifted(panel, 0xffffff, 0.18f)));
	}
	if (theme.Disabled) {
		unsigned const base = theme.Panel.value_or(0x101010);
		set("disabled-text", Css(*theme.Disabled));
		set("disabled-edge", Css(Shifted(*theme.Disabled, base, 0.65f)));
		set("disabled-check", Css(Shifted(*theme.Disabled, base, 0.40f)));
	}

	std::vector<std::pair<std::string, std::string>> tokens;
	for (std::string const & name : order) {
		tokens.emplace_back(name, values[name]);
	}
	return(tokens);
}


std::string UI_Mod_Theme_Style(UIModTheme const & theme)
{
	std::string css;
	auto const sprite = [&](char const * id, std::string const & file, int width, int height, int slice) {
		css += std::string("@spritesheet mt-") + id + " { src: " + file + "; " + id + ": 0px 0px " + std::to_string(width) + "px "
			+ std::to_string(height) + "px; " + id + "-inner: " + std::to_string(slice) + "px " + std::to_string(slice) + "px "
			+ std::to_string(std::max(1, width - 2 * slice)) + "px " + std::to_string(std::max(1, height - 2 * slice)) + "px; }\n";
	};

	if (!theme.Background.empty() || !theme.MenuArt.empty()) {
		// The classic style shows the theme's art in the title art's place, and so has no name to print there.
		std::string const art = theme.MenuArt.empty() ? std::string() : "image(" + theme.MenuArt + " contain center)";
		std::string const back = theme.Background.empty() ? std::string() : "image(" + theme.Background + " cover center)";
		css += "body.mod-theme #stage-art { decorator: " + art + (art.empty() || back.empty() ? "" : ", ") + back + "; }\n";
		css += "body.mod-theme #stage-name { display: none; }\n";
	}
	if (!theme.Background.empty()) {
		css += "body.mod-theme #screen-art { decorator: image(" + theme.Background + " cover center); }\n";
	}
	if (!theme.MenuArt.empty()) {
		// The title art sits to the right of the menu panel, over the background where there is one.
		std::string const under = theme.Background.empty() ? std::string() : ", image(" + theme.Background + " cover center)";
		css += "body.mod-theme.titlemenu #screen-art { decorator: image(" + theme.MenuArt + " contain right center)" + under + "; }\n";
	}

	if (!theme.ButtonArt.empty() && theme.ButtonWidth > 0) {
		std::string const hover = theme.ButtonHoverArt.empty() ? theme.ButtonArt : theme.ButtonHoverArt;
		sprite("mtbtn", theme.ButtonArt, theme.ButtonWidth, theme.ButtonHeight, theme.ButtonSlice);
		sprite("mtbtnh", hover, theme.ButtonWidth, theme.ButtonHeight, theme.ButtonSlice);
		char const * const idle = "body.mod-theme button, body.mod-theme.titlemenu #content > button, body.mod-theme #tabs button.tab, body.mod-theme button.primary";
		char const * const lit = "body.mod-theme button:hover, body.mod-theme button:active, body.mod-theme #tabs button.tab:hover, body.mod-theme button.primary:hover";
		css += std::string(idle) + " { decorator: ninepatch(mtbtn, mtbtn-inner); image-color: #ffffffa8; }\n";
		css += std::string(lit) + " { decorator: ninepatch(mtbtnh, mtbtnh-inner); image-color: #ffffffd0; }\n";
		css += "body.mod-theme button:disabled, body.mod-theme button.disabled { decorator: ninepatch(mtbtn, mtbtn-inner); image-color: #ffffff48; }\n";
	}
	if (!theme.PanelArt.empty() && theme.PanelWidth > 0) {
		sprite("mtpanel", theme.PanelArt, theme.PanelWidth, theme.PanelHeight, theme.PanelSlice);
		css += "body.mod-theme #wallpaper, body.mod-theme #profile, body.mod-theme #update { decorator: ninepatch(mtpanel, mtpanel-inner); image-color: #ffffff; }\n";
	}
	if (!theme.Logo.empty() && theme.LogoWidth > 0 && theme.LogoHeight > 0) {
		// The panel is 300dp wide at 7% of the window, and its height depends on its button count, so the logo is placed from the
		// panel's top: half the panel's height above the window's middle, then the gap, then the logo's own height.
		float const panel_width = 300.0f;
		float const width = panel_width * theme.LogoScale / 100.0f;
		float const height = width * theme.LogoHeight / theme.LogoWidth;
		float const left = (theme.LogoAlign == "left") ? 0.0f : (theme.LogoAlign == "right") ? panel_width - width : (panel_width - width) / 2.0f;
		auto const number = [](float value) {
			char text[32];
			std::snprintf(text, sizeof(text), "%.1f", value);
			return(std::string(text));
		};
		css += "@spritesheet mt-mtlogo { src: " + theme.Logo + "; mtlogo: " + std::to_string(theme.LogoLeft) + "px " + std::to_string(theme.LogoTop) + "px "
			+ std::to_string(theme.LogoWidth) + "px " + std::to_string(theme.LogoHeight) + "px; }\n";
		struct { char const * Selector; float Half; } const heights[] = {{"", 164.0f}, {".count-7", 188.0f}, {".count-8", 212.0f}};
		for (auto const & panel : heights) {
			css += std::string("body.mod-theme.main") + panel.Selector + " #logo { width: " + number(width) + "dp; height: " + number(height)
				+ "dp; margin: " + number(-(panel.Half + theme.LogoGap + height) + theme.LogoOffsetY) + "dp 0 0 " + number(left + theme.LogoOffsetX)
				+ "dp; decorator: image(mtlogo contain center); }\n";
		}
	}
	if (!theme.Font.empty()) {
		css += "body.mod-theme { font-family: modtheme; }\n";
	}
	return(css);
}
