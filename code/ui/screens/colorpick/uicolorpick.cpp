/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/colorpick/uicolorpick.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace
{

// The longest caption that fits on one line of a swatch.
constexpr std::size_t PRESET_ONE_LINE_CHARS = 14;

/// Sets the working hue, saturation and value from a packed color.
void Load_HSV(UIColorPickState & state, unsigned int packed)
{
	HSVClass const hsv = Player_Color_Unpack(packed);
	state.Hue = hsv.Get_Hue();
	state.Saturation = hsv.Get_Saturation();
	state.Value = hsv.Get_Value();
}

// The WCAG contrast of a color against black, from 1 to 21.
double Black_Contrast(RGBClass const & rgb)
{
	auto const linear = [](int value) {
		double const channel = value / 255.0;
		return(channel <= 0.03928 ? channel / 12.92 : std::pow((channel + 0.055) / 1.055, 2.4));
	};
	double const luminance = 0.2126 * linear(rgb.Get_Red()) + 0.7152 * linear(rgb.Get_Green()) + 0.0722 * linear(rgb.Get_Blue());
	return((luminance + 0.05) / 0.05);
}

// Picks the label color with the higher WCAG contrast against a swatch: black or white.
std::string Label_Color(RGBClass const & rgb)
{
	double const with_black = Black_Contrast(rgb);
	return(with_black >= 21.0 / with_black ? "#000000" : "#ffffff");
}

// Moves the marker to the hue and saturation. The square's 1 dp border comes before the first step.
void Place_Marker(UIColorPickState & state)
{
	int const x = 1 + state.Hue * UI_COLOR_FIELD_DP / 256;
	int const y = 1 + (255 - state.Saturation) * UI_COLOR_FIELD_DP / 255;
	state.MarkerStyle = "left: " + std::to_string(x) + "dp; top: " + std::to_string(y) + "dp";
}

// A preset as the picker lists it. A stock preset takes the lobby's color of that index, whose
// name the UI file may set, and the rest are the free-color presets of the colors module.
struct ShownPreset
{
	std::string Name;
	int Stock;
	unsigned int RGB;
};

int Shown_Count(void)
{
	return(UI_Stock_Color_Count() + Player_Color_Preset_Count() - PLAYER_COLOR_SEATS);
}

ShownPreset Raw_Shown_At(int index)
{
	if (index < UI_Stock_Color_Count()) {
		std::string name = UI_Stock_Color_Name(index);
		if (name.empty() && index < PLAYER_COLOR_SEATS) {
			name = Player_Color_Preset_At(index).Name;
		}
		return(ShownPreset{name, index, 0});
	}
	PlayerColorPreset const & preset = Player_Color_Preset_At(index - UI_Stock_Color_Count() + PLAYER_COLOR_SEATS);
	return(ShownPreset{preset.Name, preset.Stock, preset.RGB});
}

// The preset at an index. A name an earlier preset already shows, such as a mod's stock color named like a free preset,
// gets a number after it, so every swatch has its own name.
ShownPreset Shown_At(int index)
{
	ShownPreset preset = Raw_Shown_At(index);
	int copies = 1;
	for (int earlier = 0; earlier < index; earlier++) {
		copies += Raw_Shown_At(earlier).Name == preset.Name ? 1 : 0;
	}
	if (copies > 1) {
		preset.Name += " " + std::to_string(copies);
	}
	return(preset);
}

// The color a preset's RGB value names, before the picker packs it.
RGBClass Preset_RGB(ShownPreset const & preset)
{
	return(RGBClass((unsigned char)((preset.RGB >> 16) & 0xFF), (unsigned char)((preset.RGB >> 8) & 0xFF), (unsigned char)(preset.RGB & 0xFF)));
}

// The color a preset gives a seat: the stock color, or the custom color it packs to, whose value may be raised.
RGBClass Preset_Applied(ShownPreset const & preset)
{
	return(preset.Stock >= 0 ? UI_Stock_Color_RGB(preset.Stock) : Player_Color_Preview(Player_Color_From_RGB(Preset_RGB(preset))));
}

// The index of the custom preset whose packed color is exactly this one, or -1.
int Exact_Preset(unsigned int custom)
{
	for (int index = 0; index < Shown_Count(); index++) {
		ShownPreset const preset = Shown_At(index);
		if (preset.Stock < 0 && Player_Color_From_RGB(Preset_RGB(preset)) == custom) {
			return(index);
		}
	}
	return(-1);
}

// Tells whether a color would clash with a rival. Two stock colors are never compared, since the lobby keeps their seats apart.
bool Clashes_With(RGBClass const & candidate, bool candidate_custom, std::vector<UIColorPickRival> const & rivals)
{
	for (UIColorPickRival const & rival : rivals) {
		if (!candidate_custom && !rival.Custom) {
			continue;
		}
		if (Player_Color_Too_Close(candidate, rival.Color)) {
			return(true);
		}
	}
	return(false);
}

// The index below count whose color looks closest to rgb to a viewer with normal color vision, the first one on a tie. color_at(index) gives the color to compare.
template <typename ColorAt>
int Nearest_Index(RGBClass const & rgb, int count, ColorAt color_at)
{
	int nearest = 0;
	double nearest_distance = 0.0;
	for (int index = 0; index < count; index++) {
		double const distance = Player_Color_Look_Distance(rgb, color_at(index));
		if (index == 0 || distance < nearest_distance) {
			nearest = index;
			nearest_distance = distance;
		}
	}
	return(nearest);
}

// The name of the stock lobby color that looks closest to a color.
std::string Nearest_Standard_Name(RGBClass const & rgb)
{
	return(Shown_At(Nearest_Index(rgb, UI_Stock_Color_Count(), UI_Stock_Color_RGB)).Name);
}

// Brings the swatch, the numbers, the nearest standard color and the remap ramp preview in line with the chosen color.
void Show_Choice(UIColorPickState & state)
{
	RGBClass const rgb = UI_Color_Pick_Color(state);
	state.Swatch = UI_Color_CSS(rgb);

	char text[96];
	std::snprintf(text, sizeof(text), "Red %d, green %d, blue %d (%c%02X%02X%02X)", rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue(),
		'#', (unsigned)rgb.Get_Red(), (unsigned)rgb.Get_Green(), (unsigned)rgb.Get_Blue());
	state.ReadRGB = text;
	std::snprintf(text, sizeof(text), "Hue %d, saturation %d%%, brightness %d%%", state.Hue * 360 / 256, state.Saturation * 100 / 255, state.Value * 100 / 255);
	state.ReadHSV = text;
	state.Nearest = std::string("Closest standard color: ") + Nearest_Standard_Name(rgb);

	HSVClass const base((unsigned char)state.Hue, (unsigned char)state.Saturation, (unsigned char)state.Value);
	state.Ramp.clear();
	for (int step = 0; step < 16; step++) {
		UIColorRampStep entry;
		entry.Color = UI_Color_CSS(RGBClass(Player_Ramp_Entry(base, step)));
		state.Ramp.push_back(entry);
	}
}

}


/// <summary>
/// Formats an RGB color the way the lobby documents read a style color.
/// </summary>
std::string UI_Color_CSS(RGBClass const & rgb)
{
	char text[16];
	std::snprintf(text, sizeof(text), "#%02x%02x%02x", (unsigned)rgb.Get_Red(), (unsigned)rgb.Get_Green(), (unsigned)rgb.Get_Blue());
	return(std::string(text));
}


/// <summary>
/// Lightens a "#rrggbb" color as far as text in it needs to be read on a dark panel, and no further. Any other text comes back as it is.
/// </summary>
std::string UI_Color_Readable(std::string const & css)
{
	unsigned int packed = 0;
	if (css.size() != 7 || std::sscanf(css.c_str(), "#%6x", &packed) != 1) {
		return(css);
	}
	int const red = packed >> 16 & 0xFF;
	int const green = packed >> 8 & 0xFF;
	int const blue = packed & 0xFF;
	constexpr double LEAST_CONTRAST = 5.5;
	for (int percent = 0; percent < 100; percent += 2) {
		auto const lighter = [percent](int value) { return(value + (255 - value) * percent / 100); };
		RGBClass const shade(lighter(red), lighter(green), lighter(blue));
		if (Black_Contrast(shade) >= LEAST_CONTRAST) {
			return(UI_Color_CSS(shade));
		}
	}
	return("#ffffff");
}


/// <summary>
/// Gives the color the picker would give the player: the custom color when one is chosen, and
/// otherwise the stock color at the seat.
/// </summary>
RGBClass UI_Color_Pick_Color(UIColorPickState const & state)
{
	return(state.Custom != 0 ? Player_Color_Preview(state.Custom) : UI_Stock_Color_RGB(state.Seat));
}


/// <summary>
/// Names a color for a lobby control. A stock color shows its label, a free color that is exactly a
/// preset shows the preset's name, and any other free color shows "Custom (near" and the nearest preset's name.
/// </summary>
/// <param name="stock_label">The label of the stock color at the seat. Used only when custom is zero.</param>
/// <param name="custom">The packed custom color, or zero for a stock color.</param>
/// <returns>The name the control shows.</returns>
std::string UI_Color_Name(std::string const & stock_label, unsigned int custom)
{
	if (!Player_Color_Is_Custom(custom)) {
		return(stock_label);
	}

	int const exact = Exact_Preset(custom);
	if (exact >= 0) {
		return(Shown_At(exact).Name);
	}

	RGBClass const chosen = Player_Color_Preview(custom);
	int const nearest = Nearest_Index(chosen, Shown_Count(), [](int index) {
		return(Preset_Applied(Shown_At(index)));
	});
	return(std::string("Custom (near ") + Shown_At(nearest).Name + ")");
}


/// <summary>
/// Names a color for a lobby's color button, which holds about 96 dp of text. A free color that is
/// not a preset shows only "Custom", since "Custom (near Lime)" does not fit; UI_Color_Name gives the full name.
/// </summary>
/// <param name="stock_label">The label of the stock color at the seat. Used only when custom is zero.</param>
/// <param name="custom">The packed custom color, or zero for a stock color.</param>
/// <returns>The name the button shows.</returns>
std::string UI_Color_Button_Name(std::string const & stock_label, unsigned int custom)
{
	if (Player_Color_Is_Custom(custom) && Exact_Preset(custom) < 0) {
		return(std::string("Custom"));
	}
	return(UI_Color_Name(stock_label, custom));
}


/// <summary>
/// Fills the preset list from the presets the colors module declares.
/// </summary>
void UI_Color_Pick_Build_Presets(UIColorPickState & state)
{
	state.Presets.clear();
	for (int index = 0; index < Shown_Count(); index++) {
		ShownPreset const preset = Shown_At(index);
		RGBClass const rgb = preset.Stock >= 0 ? UI_Stock_Color_RGB(preset.Stock) : Preset_RGB(preset);

		UIColorPresetOption option;
		option.Label = preset.Name;
		option.Caption = preset.Name;
		option.Wraps = option.Caption.size() > PRESET_ONE_LINE_CHARS;
		option.Value = index;
		option.Color = UI_Color_CSS(rgb);
		option.TextColor = Label_Color(rgb);
		state.Presets.push_back(option);
	}
}


/// <summary>
/// Marks each preset another row has as in use, and each one the picker refuses for being like another row's color as too
/// close. A stock color of another row can still be picked where the lobby then swaps the two rows' colors.
/// </summary>
/// <param name="state">The picker whose presets are marked. It must hold presets.</param>
/// <param name="rivals">The colors of the other rows.</param>
void UI_Color_Pick_Mark_Taken(UIColorPickState & state, std::vector<UIColorPickRival> const & rivals)
{
	for (UIColorPresetOption & option : state.Presets) {
		ShownPreset const preset = Shown_At(option.Value);
		RGBClass const color = Preset_Applied(preset);
		bool const in_use = std::any_of(rivals.begin(), rivals.end(), [&color](UIColorPickRival const & rival) { return(rival.Color == color); });
		option.Taken = in_use || Clashes_With(color, preset.Stock < 0, rivals);
		option.Caption = option.Label;
		if (option.Taken) {
			option.Caption += in_use ? " (in\xC2\xA0use)" : " (too\xC2\xA0" "close)";
		}
		option.Wraps = option.Caption.size() > PRESET_ONE_LINE_CHARS;
	}
}


/// <summary>
/// Opens the picker on a row, starting from the color the row has now.
/// </summary>
/// <param name="state">The picker to open.</param>
/// <param name="row">The lobby row the choice is for.</param>
/// <param name="custom">The row's packed custom color, or zero for a stock color.</param>
/// <param name="seat">The row's stock color index.</param>
/// <param name="rivals">The colors of the other rows, which decide which presets are taken.</param>
void UI_Color_Pick_Open(UIColorPickState & state, int row, unsigned int custom, int seat, std::vector<UIColorPickRival> const & rivals)
{
	if (state.Presets.empty()) {
		UI_Color_Pick_Build_Presets(state);
	}
	UI_Color_Pick_Mark_Taken(state, rivals);

	state.Open = true;
	state.Row = row;
	state.Seat = std::clamp(seat, 0, UI_Stock_Color_Count() - 1);
	state.Notice.clear();
	state.Custom = Player_Color_Is_Custom(custom) ? custom : 0;
	Load_HSV(state, state.Custom != 0 ? state.Custom : Player_Color_From_RGB(UI_Stock_Color_RGB(state.Seat)));
	Place_Marker(state);
	Show_Choice(state);
	state.Generation++;
}


/// <summary>
/// Chooses the color at a point of the hue and saturation square.
/// </summary>
/// <param name="x">The column, from 0 at the left edge to UI_COLOR_FIELD_SIZE - 1.</param>
/// <param name="y">The row, from 0 at the top edge to UI_COLOR_FIELD_SIZE - 1.</param>
void UI_Color_Pick_Field(UIColorPickState & state, int x, int y)
{
	x = std::clamp(x, 0, UI_COLOR_FIELD_SIZE - 1);
	y = std::clamp(y, 0, UI_COLOR_FIELD_SIZE - 1);

	state.Hue = x * 256 / UI_COLOR_FIELD_SIZE;
	state.Saturation = 255 - (y * 255) / (UI_COLOR_FIELD_SIZE - 1);
	state.Custom = Player_Color_Pack(HSVClass((unsigned char)state.Hue, (unsigned char)state.Saturation, (unsigned char)state.Value));
	Place_Marker(state);
	Show_Choice(state);
}


/// <summary>
/// Sets the brightness of the chosen color. A value below PLAYER_COLOR_MIN_VALUE is raised to it.
/// </summary>
void UI_Color_Pick_Value(UIColorPickState & state, int value)
{
	// The brightness slider reports its own value when the picker opens. An unchanged brightness is
	// not a choice, so it leaves a stock color as it is.
	int const chosen = std::max(std::clamp(value, 0, 255), (int)PLAYER_COLOR_MIN_VALUE);
	if (chosen == state.Value) {
		return;
	}

	state.Value = chosen;
	state.Custom = Player_Color_Pack(HSVClass((unsigned char)state.Hue, (unsigned char)state.Saturation, (unsigned char)state.Value));
	Show_Choice(state);
	state.Generation++;
}


/// <summary>
/// Chooses a preset. A stock preset picks its stock color and clears any custom color.
/// </summary>
/// <param name="index">The index in the state's preset list.</param>
void UI_Color_Pick_Preset(UIColorPickState & state, int index)
{
	if (index < 0 || index >= Shown_Count()) {
		return;
	}

	ShownPreset const preset = Shown_At(index);
	if (preset.Stock >= 0) {
		state.Seat = preset.Stock;
		state.Custom = 0;
		Load_HSV(state, Player_Color_From_RGB(UI_Stock_Color_RGB(preset.Stock)));
	} else {
		state.Custom = Player_Color_From_RGB(Preset_RGB(preset));
		Load_HSV(state, state.Custom);
	}
	Place_Marker(state);
	Show_Choice(state);
	state.Generation++;
}


bool UI_Color_Pick_Intent(UIColorPickState & state, std::string const & name, int value, std::string const & text)
{
	if (name == "pickfield") {
		if (state.Open) {
			UI_Color_Pick_Field(state, value, std::atoi(text.c_str()));
		}
	} else if (name == "pickvalue") {
		if (state.Open) {
			UI_Color_Pick_Value(state, value);
		}
	} else if (name == "pickpreset") {
		if (state.Open) {
			UI_Color_Pick_Preset(state, value);
		}
	} else if (name == "pickcancel" || (name == "cancel" && state.Open)) {
		state.Open = false;
		state.Notice.clear();
	} else {
		return(false);
	}
	return(true);
}


/// <summary>
/// Tells whether the chosen color is too close to another lobby row's color.
/// Two stock colors are never compared, since the lobby keeps their seats apart; a free color is
/// compared with every other row.
/// </summary>
/// <param name="rivals">The colors of the other rows.</param>
/// <returns>bool; Is the chosen color too close to one of them?</returns>
bool UI_Color_Pick_Clashes(UIColorPickState const & state, std::vector<UIColorPickRival> const & rivals)
{
	return(Clashes_With(UI_Color_Pick_Color(state), state.Custom != 0, rivals));
}


/// <summary>
/// Paints the hue and saturation square at the picker's brightness, as RGBA pixels from the top
/// left. Hue increases to the right and saturation increases upwards.
/// </summary>
std::vector<std::uint8_t> UI_Color_Pick_Pixels(UIColorPickState const & state)
{
	std::vector<std::uint8_t> pixels(UI_COLOR_FIELD_SIZE * UI_COLOR_FIELD_SIZE * 4);
	for (int y = 0; y < UI_COLOR_FIELD_SIZE; y++) {
		int const saturation = 255 - (y * 255) / (UI_COLOR_FIELD_SIZE - 1);
		for (int x = 0; x < UI_COLOR_FIELD_SIZE; x++) {
			int const hue = x * 256 / UI_COLOR_FIELD_SIZE;
			RGBClass const rgb = HSVClass((unsigned char)hue, (unsigned char)saturation, (unsigned char)state.Value);
			std::uint8_t * pixel = &pixels[((std::size_t)y * UI_COLOR_FIELD_SIZE + x) * 4];
			pixel[0] = (std::uint8_t)rgb.Get_Red();
			pixel[1] = (std::uint8_t)rgb.Get_Green();
			pixel[2] = (std::uint8_t)rgb.Get_Blue();
			pixel[3] = 255;
		}
	}
	return(pixels);
}
