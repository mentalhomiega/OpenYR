/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Parts adapted from Phobos (https://github.com/Phobos-developers/Phobos), GPL-3.0-only.

#include "always.h"

#include "phobosbanner.h"

#include "_rules.h"
#include "cameopcx.h"
#include "ccfile.h"
#include "ccini.h"
#include "custompalette.h"
#include "data.h"
#include "dbgprint.h"
#include "dialog.h"
#include "draw.h"
#include "font.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "hud.h"
#include "nametable.h"
#include "playercolor.h"
#include "rules.h"
#include "savestream.h"
#include "scenario.h"
#include "scheme.h"
#include "shapeset.h"
#include "side.h"
#include "strutil.h"
#include "surface.h"

#include <map>
#include <memory>


namespace
{

PhobosBannerType const * Find_Type(std::string_view name)
{
	for (PhobosBannerType const & type : Rule->PhobosGeneral.BannerTypes) {
		if (Equals_No_Case(type.Name, name)) {
			return(&type);
		}
	}
	return(NULL);
}


/// <summary>
/// Fetches a banner's shape, which is read when it is first drawn and then kept.
/// </summary>
/// <returns>ShapeSet const *; The shape, or NULL when there is no such file.</returns>
ShapeSet const * Banner_Shape(std::string const & name)
{
	static std::map<std::string, std::unique_ptr<char[]>> _shapes;
	auto const [entry, is_new] = _shapes.try_emplace(Upper(name));
	if (is_new) {
		CCFileClass file(name.c_str());
		if (file.Is_Available()) {
			entry->second.reset((char *)Load_Alloc_Data(file));
		} else {
			DebugString("Banner: the shape %s does not exist\n", name.c_str());
		}
	}
	return((ShapeSet const *)entry->second.get());
}


/// <summary>
/// The line of a text banner: the text of its label, the variable, or both.
/// </summary>
std::string Banner_Text(PhobosBanner const & banner, PhobosBannerType const & type)
{
	std::string const label = type.Label.empty() ? std::string() : Mission_Label_Text(type.Label.c_str(), false);
	if (type.Number == PhobosBannerType::NUMBER_NONE) {
		return(label);
	}
	int value = 0;
	if (!Scen->Fetch_Variable(banner.IsGlobalVariable, banner.Variable, value)) {
		return(std::string());
	}
	std::string const number = std::to_string(value);
	switch (type.Number) {
		case PhobosBannerType::NUMBER_BEFORE: return(number + label);
		case PhobosBannerType::NUMBER_AFTER: return(label + number);
		default: return(number);
	}
}


ColorScheme * Text_Scheme(PhobosBannerType const & type)
{
	if (type.Color.has_value()) {
		return(ColorSchemes[Custom_Color_Scheme_Index(*type.Color)]);
	}
	// The player's side may name the color of the trigger texts.
	SideType const side = PlayerPtr != NULL ? PlayerPtr->Class->Side : SIDE_NONE;
	if (side != SIDE_NONE && side < Sides.Count() && !Sides[side]->MessageTextColor.empty()) {
		int const scheme = Fetch_Scheme_Index_By_Name(Sides[side]->MessageTextColor.c_str());
		if (scheme >= 0) {
			return(ColorSchemes[scheme]);
		}
	}
	return(ColorSchemes[0]);
}


/// <summary>
/// The part of the screen in which the banners are placed: the view of the map, without the build panel over it.
/// </summary>
Rect Banner_Area(void)
{
	Rect area = Tactical_View_Rect();
	if (Modern_Interface()) {
		int const right = Hud_Panel_Place().Shown.X;
		if (right > area.X) {
			area.Width = std::min(area.Width, right - area.X);
		}
	}
	return(area);
}


void Draw_Banner(Surface & surface, Rect const & area, PhobosBanner const & banner, PhobosBannerType const & type)
{
	auto const place = [&](int width, int height) {
		return(Point2D(area.X + PhobosBannerType::Start_Of(banner.X, area.Width, width, type.Across, type.IsKeptOnScreen),
			area.Y + PhobosBannerType::Start_Of(banner.Y, area.Height, height, type.Down, type.IsKeptOnScreen)));
	};

	if (Surface const * picture = type.Picture.empty() ? NULL : PCX_Cameo(type.Picture)) {
		Draw_PCX_Cameo(surface, *picture, place(picture->Get_Width(), picture->Get_Height()), surface.Get_Rect());
		return;
	}

	if (ShapeSet const * shape = type.Shape.empty() ? NULL : Banner_Shape(type.Shape)) {
		ConvertClass * drawer = Custom_Palette_Drawer(type.ShapePalette.empty() ? "PALETTE.PAL" : type.ShapePalette);
		if (drawer != NULL && shape->Get_Count() > 0) {
			Draw_Shape(surface, *drawer, shape, banner.ShapeFrame % shape->Get_Count(), place(shape->Get_Width(), shape->Get_Height()), surface.Get_Rect(), SHAPE_WIN_REL);
		}
		return;
	}

	std::string const text = Banner_Text(banner, type);
	if (text.empty()) {
		return;
	}
	int width = 0;
	int lines = 0;
	FontClass const * font = Font_From_TPF(TPF_EFNT);
	for (std::string_view const line : Split_Views(text, '\n')) {
		width = std::max(width, font->String_Pixel_Width(std::string(line).c_str()));
		lines++;
	}
	Rect const box(place(width, font->Get_Height() * lines), width, font->Get_Height() * lines);
	if (type.HasBackground) {
		surface.Fill_Rect(Intersect(box, surface.Get_Rect()), 0);
	}
	Simple_Text_Print(text.c_str(), surface, surface.Get_Rect(), box.Top_Left(), Text_Scheme(type), 0, (TextPrintType)(TPF_EFNT | TPF_FULLSHADOW), 1);
}

}


/// <summary>
/// Reads the type's own section. An absent key keeps its value.
/// </summary>
void PhobosBannerType::Read(CCINIClass const & ini)
{
	static constexpr NameEntry NUMBER_NAMES[] = {{"none", NUMBER_NONE}, {"variable", NUMBER_ALONE}, {"prefix", NUMBER_BEFORE},
		{"prefixed", NUMBER_BEFORE}, {"surfix", NUMBER_AFTER}, {"surfixed", NUMBER_AFTER}, {"suffix", NUMBER_AFTER}, {"suffixed", NUMBER_AFTER}};
	static constexpr NameEntry ANCHOR_NAMES[] = {{"left", ANCHOR_START}, {"top", ANCHOR_START}, {"center", ANCHOR_CENTER},
		{"centre", ANCHOR_CENTER}, {"right", ANCHOR_END}, {"bottom", ANCHOR_END}};

	char const * const section = Name.c_str();
	if (!ini.Is_Present(section)) {
		return;
	}
	Picture = ini.Get_String(section, "PCX", Picture.c_str());
	Shape = ini.Get_String(section, "SHP", Shape.c_str());
	ShapePalette = ini.Get_String(section, "SHP.Palette", ShapePalette.c_str());
	IsShapeRestarted = ini.Get_Bool(section, "SHP.RefreshAfterDelay", IsShapeRestarted);
	Label = ini.Get_String(section, "CSF", Label.c_str());
	if (ini.Is_Present(section, "CSF.Color")) {
		Color = Player_Color_From_RGB(ini.Get_RGBClass(section, "CSF.Color", RGBClass(255, 255, 255)));
	}
	HasBackground = ini.Get_Bool(section, "CSF.Background", HasBackground);
	Number = (NumberType)Enum_From_Name(NUMBER_NAMES, ini.Get_String(section, "CSF.VariableFormat").c_str(), Number);
	Duration = ini.Get_Int(section, "Duration", Duration);
	Delay = ini.Get_Int(section, "Delay", Delay);
	IsKeptOnScreen = ini.Get_Bool(section, "ClampToScreen", IsKeptOnScreen);
	Across = (AnchorType)Enum_From_Name(ANCHOR_NAMES, ini.Get_String(section, "Horizontal").c_str(), Across);
	Down = (AnchorType)Enum_From_Name(ANCHOR_NAMES, ini.Get_String(section, "Vertical").c_str(), Down);
}


void PhobosBannerType::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(Name);
	stream.Serialize(Picture);
	stream.Serialize(Shape);
	stream.Serialize(Label);
	stream.Serialize(ShapePalette);
	stream.Serialize(Color);
	stream.Serialize(HasBackground);
	stream.Serialize(Number);
	stream.Serialize(Duration);
	stream.Serialize(Delay);
	stream.Serialize(IsShapeRestarted);
	stream.Serialize(IsKeptOnScreen);
	stream.Serialize(Across);
	stream.Serialize(Down);
}


void PhobosBanner::Serialize(SaveStreamClass & stream)
{
	stream.Serialize(ID);
	stream.Serialize(Type);
	stream.Serialize(X);
	stream.Serialize(Y);
	stream.Serialize(Variable);
	stream.Serialize(IsGlobalVariable);
	stream.Serialize(Duration);
	stream.Serialize(Delay);
	stream.Serialize(ShapeFrame);
	stream.Serialize(IsShown);
}


void Read_Banner_Types(CCINIClass const & ini, std::vector<PhobosBannerType> & types)
{
	static char const * const LIST = "BannerTypes";
	for (int index = 0; index < ini.Entry_Count(LIST); index++) {
		std::string const name = ini.Get_String(LIST, ini.Get_Entry(LIST, index));
		bool const is_known = std::any_of(types.begin(), types.end(), [&name](PhobosBannerType const & type) {return(Equals_No_Case(type.Name, name));});
		if (!name.empty() && !is_known) {
			types.emplace_back().Name = name;
		}
	}
	for (PhobosBannerType & type : types) {
		type.Read(ini);
	}
}


void Show_Banner(int id, std::string_view type, int x, int y, int variable, bool is_global_variable)
{
	PhobosBannerType const * kind = Find_Type(type);
	if (kind == NULL) {
		return;
	}
	std::vector<PhobosBanner> & banners = Scen->Phobos.Banners;
	auto banner = std::find_if(banners.begin(), banners.end(), [id](PhobosBanner const & shown) {return(shown.ID == id);});
	// One that takes the place of another goes on with its counts.
	if (banner == banners.end()) {
		banner = banners.insert(banners.end(), PhobosBanner());
		banner->ID = id;
		banner->Duration = kind->Duration;
		banner->Delay = kind->Delay;
	}
	banner->Type = kind->Name;
	banner->X = x;
	banner->Y = y;
	banner->Variable = variable;
	banner->IsGlobalVariable = is_global_variable;
}


void Remove_Banner(int id)
{
	std::vector<PhobosBanner> & banners = Scen->Phobos.Banners;
	auto const banner = std::find_if(banners.begin(), banners.end(), [id](PhobosBanner const & shown) {return(shown.ID == id);});
	if (banner != banners.end()) {
		banners.erase(banner);
	}
}


void Advance_Banners(void)
{
	for (PhobosBanner & banner : Scen->Phobos.Banners) {
		if (PhobosBannerType const * type = Find_Type(banner.Type)) {
			banner.Advance(*type);
		}
	}
}


void Draw_Banners(Surface & surface)
{
	if (Scen->Phobos.Banners.empty()) {
		return;
	}
	Rect const area = Banner_Area();
	for (PhobosBanner const & banner : Scen->Phobos.Banners) {
		PhobosBannerType const * type = banner.IsShown ? Find_Type(banner.Type) : NULL;
		if (type != NULL) {
			Draw_Banner(surface, area, banner, *type);
		}
	}
}
