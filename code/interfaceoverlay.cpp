/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/BuildingType/Hooks.cpp,
// src/Ext/SWType/Hooks.cpp, src/Ext/Sidebar/Hooks.cpp, src/Ext/Techno/Hooks.Misc.cpp, src/Misc/Hooks.UI.cpp and
// src/Phobos.cpp, GPL-3.0-only.

#include "always.h"

#include "interfaceoverlay.h"

#include "_convert.h"
#include "_map.h"
#include "_rect.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_uicontrol.h"
#include "building.h"
#include "builtype.h"
#include "color.hh"
#include "csf.h"
#include "custompalette.h"
#include "dbgprint.h"
#include "debug.h"
#include "dialog.h"
#include "draw.h"
#include "dsurface.h"
#include "factory.h"
#include "globals.h"
#include "gscreen.h"
#include "house.h"
#include "keptshape.h"
#include "lightcon.h"
#include "mapplate.h"
#include "phobosplayer.h"
#include "playerdisplay.h"
#include "rules.h"
#include "scenario.h"
#include "scheme.h"
#include "shapeset.h"
#include "side.h"
#include "sidebar.h"
#include "uicontrol.h"
#include "viewzoom.h"
#include "watchview.h"
#include "suprtype.h"
#include "surface.h"
#include "tactical.h"
#include "techno.h"
#include "wwfont.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <string>
#include <utility>


namespace {

int Translucency_Flags(int percent)
{
	return(percent >= 75 ? SHAPE_TRANSLUCENT75 : percent >= 50 ? SHAPE_TRANSLUCENT50 : percent >= 25 ? SHAPE_TRANSLUCENT25 : 0);
}


bool Is_Preview_On(void)
{
	return(Rule->InterfaceKeys.Visual.IsPlacementPreview && PhobosPlayer.IsPlacementPreview);
}


SideInterfaceKeys const & Player_Side_Keys(void)
{
	static SideInterfaceKeys const none;
	SideClass const * const side = PlayerPtr != NULL ? PlayerPtr->Acted_Side() : NULL;
	return(side != NULL ? side->InterfaceKeys : none);
}


// Can the player see the object where it stands? A ring around a hidden one would give it away.
bool Is_In_Plain_View(TechnoClass const & techno)
{
	Coord const at = techno.Center_Coord();
	return(!Map.Is_Shrouded(at) && !Map.Is_Fogged(at) && !techno.Is_Disguised_To_Player() && techno.Visual_Character(false) != VISUAL_HIDDEN);
}


double Range_Or_Sight(int range, TechnoTypeClass const & type)
{
	return(range >= 0 ? range : type.SightRange);
}


Coord On_Ground(Coord at)
{
	at.Z = Map.Get_Height_GL(at);
	return(at);
}

}


int Placement_Grid_Flags(void)
{
	VisualInterfaceKeys const & keys = Rule->InterfaceKeys.Visual;
	return(Translucency_Flags(Is_Preview_On() ? keys.PreviewGridTranslucency.value_or(keys.GridTranslucency) : keys.GridTranslucency));
}


void Draw_Placement_Preview(void)
{
	if (!Is_Preview_On() || Map.PendingObject == NULL || Map.PendingObject->RTTI != RTTI_BUILDINGTYPE) {
		return;
	}
	BuildingTypeClass const & type = *static_cast<BuildingTypeClass const *>(Map.PendingObject);
	BuildingInterfaceKeys const & keys = type.PlacementKeys;
	Cell const cell = Map.ZoneCell + Map.ZoneOffset;
	if (!keys.IsPreview || !Map.In_Radar(cell)) {
		return;
	}

	// The last picture of the build-up is the finished structure. Its second half holds the shadows.
	ShapeSet const * shape = Named_Shape(keys.PreviewShape);
	int frame = 0;
	if (shape == NULL) {
		shape = (ShapeSet const *)type.Get_Buildup_Data();
		if (shape != NULL) {
			frame = shape->Get_Count() / 2 - 1;
		} else {
			shape = (ShapeSet const *)type.Get_Image_Data();
		}
	}
	if (shape == NULL || shape->Get_Count() < 1) {
		return;
	}
	frame = std::clamp(keys.PreviewFrame.value_or(frame), 0, shape->Get_Count() - 1);

	auto const offset = [&keys](size_t index) {return(index < keys.PreviewOffset.size() ? keys.PreviewOffset[index] : 0);};
	Coord at = On_Ground(Coord(cell));
	at.Z += offset(2);
	Point2D pixel;
	TacticalMap->Coord_To_Pixel(at, pixel);
	pixel += Point2D(offset(0), offset(1));

	ConvertClass * drawer = NULL;
	if (keys.IsPreviewRemap) {
		drawer = ColorSchemes[House_Display_Scheme(PlayerPtr)]->Converter;
	} else {
		drawer = Custom_Palette_Drawer(keys.PreviewPalette);
		if (drawer == NULL) {
			drawer = Custom_Palette_Drawer("UNIT~~~.PAL");
		}
	}
	if (drawer == NULL) {
		return;
	}
	int const translucency = Translucency_Flags(keys.PreviewTranslucency.value_or(Rule->InterfaceKeys.Visual.PreviewTranslucency));
	Draw_Shape(*LogicalSurface, *drawer, shape, frame, pixel, TacticalRect, ShapeFlags_Type(SHAPE_WIN_REL | SHAPE_CENTER | translucency));

	static BuildingTypeClass const * logged = NULL;
	if (logged != &type) {
		logged = &type;
		DebugString("placement preview: %s frame %d of %d, translucency bits %x, grid bits %x\n", type.Name(), frame, shape->Get_Count(), translucency, Placement_Grid_Flags());
	}
}


void Draw_Designator_Ranges(SuperWeaponTypeClass const & type)
{
	if (!PhobosPlayer.IsDesignatorRange || !Rule->InterfaceKeys.Visual.IsDesignatorRange || !type.InterfaceKeys.IsDesignatorRange) {
		return;
	}
	if (type.Keys.Designators.Count() == 0 && type.Keys.Inhibitors.Count() == 0) {
		return;
	}
	for (int index = 0; index < Technos.Count(); index++) {
		TechnoClass const * const techno = Technos[index];
		if (techno == NULL || !techno->IsActive || techno->IsInLimbo || techno->Strength <= 0) {
			continue;
		}
		TechnoTypeClass const & kind = *techno->TClass;
		if (techno->House == PlayerPtr) {
			if (type.Keys.Designators.Is_In_List(&kind)) {
				TacticalMap->Draw_Range_Ring(On_Ground(techno->Center_Coord()), Range_Or_Sight(kind.DesignatorRange, kind), House_Display_RGB(techno->House));
			}
		} else if (!techno->House->Is_Ally(PlayerPtr) && type.Keys.Inhibitors.Is_In_List(&kind) && Is_In_Plain_View(*techno)) {
			TacticalMap->Draw_Range_Ring(On_Ground(techno->Center_Coord()), Range_Or_Sight(kind.InhibitorRange, kind), House_Display_RGB(techno->House));
		}
	}
}


void Draw_Enhancer_Ranges(BuildingTypeClass const & type)
{
	if (!PhobosPlayer.IsEnhancerRange || !Rule->InterfaceKeys.Visual.IsEnhancerRange || !PhobosBuildingKeys::EnhancersExist) {
		return;
	}
	for (int index = 0; index < Buildings.Count(); index++) {
		BuildingClass const * const building = Buildings[index];
		if (building == NULL || !building->IsActive || building->IsInLimbo || building->House != PlayerPtr || !building->Is_Powered_On()) {
			continue;
		}
		PhobosBuildingKeys const & keys = building->Class->PhobosKeys;
		int const range = (int)keys.EnhancerRange;
		if (!keys.Is_Enhancer() || range <= 0 || !keys.EnhancedPlants.Is_In_List(&type)) {
			continue;
		}
		Cell const from = Cell(building->Center_Coord()) - Map.ZoneCell;
		if (from.X * from.X + from.Y * from.Y <= range * range * 2.25) {
			TacticalMap->Draw_Range_Ring(On_Ground(building->Center_Coord()), range, House_Display_RGB(building->House));
		}
	}
}


void Draw_Game_Time(Surface & surface)
{
	if (!PhobosPlayer.IsGameTime || !Rule->InterfaceKeys.General.IsGameTime || PlayerPtr == NULL || Is_Watching_Match()) {
		return;
	}
	int const time = Scen->ElapsedTimer / TIMER_SECOND;
	char clock[32];
	if (time >= 3600) {
		std::snprintf(clock, sizeof(clock), " %d:%02d:%02d", time / 3600, time / 60 % 60, time % 60);
	} else {
		std::snprintf(clock, sizeof(clock), " %02d:%02d", time / 60, time % 60);
	}
	std::string const text = StringTable.Find_UTF8("TXT_GAMETIME", "Time:") + clock;

	TextPrintType const style = TextPrintType(TPF_EFNT | TPF_FULLSHADOW);
	int const width = Font_From_TPF(style)->String_Pixel_Width(text.c_str()) + 10;
	Rect const area = Uncovered_Map_Area();
	Rect const plate(area.X + area.Width - width, area.Y, width, 22);
	Fill_Map_Plate(surface, plate, RGBClass(0, 0, 0), PhobosPlayer.GameTimeOpacity, MapPlateType::CLOCK);
	Fancy_Text_Print(text.c_str(), surface, plate, Point2D(5, 5), Fetch_Scheme_By_Name("White"), TBLACK, style);
}


// The frame that each tab showed last, or -1 for none.
static std::array<int, 4> ProgressFrames = {-1, -1, -1, -1};


std::array<int, 4> const & Producing_Progress_Frames(void)
{
	return(ProgressFrames);
}


ProgressChange Draw_Producing_Progress(Surface & sidebar)
{
	if (!UIControls.SidebarKeys.IsProducingProgress || PlayerPtr == NULL || SidebarDrawer == NULL) {
		return(ProgressChange::NONE);
	}
	std::array<int, 4> const before = std::exchange(ProgressFrames, {-1, -1, -1, -1});
	bool const first = Sidebar_Is_First_Layout();
	Point2D const offset = Player_Side_Keys().ProgressOffset;
	for (int tab = 0; tab < 4; tab++) {
		ShapeSet const * const shape = Named_Shape("TAB0" + std::to_string(tab) + "PP.SHP");
		if (shape == NULL || shape->Get_Count() < 1) {
			continue;
		}
		FactoryClass * factory = NULL;
		auto const look = [&factory](RTTIType rtti, BuildCatType kind, bool naval) {
			if (factory == NULL || factory->Get_Object() == NULL) {
				factory = PlayerPtr->Fetch_Factory(rtti, kind, naval);
			}
		};
		switch (tab) {
			case 0:
				look(RTTI_BUILDING, BUILDCAT_DONTCARE, false);
				break;
			case 1:
				look(RTTI_BUILDING, BUILDCAT_COMBAT, false);
				break;
			case 2:
				look(RTTI_INFANTRY, BUILDCAT_DONTCARE, false);
				break;
			default:
				look(RTTI_UNIT, BUILDCAT_DONTCARE, false);
				look(RTTI_UNIT, BUILDCAT_DONTCARE, true);
				look(RTTI_AIRCRAFT, BUILDCAT_DONTCARE, false);
				break;
		}
		if (factory == NULL) {
			continue;
		}
		int const frame = std::clamp((int)(factory->Completion() / (double)FactoryClass::STEP_COUNT * (shape->Get_Count() - 1)), 0, shape->Get_Count() - 1);
		Point2D const at(offset.X + (first ? 26 + tab * 29 : 20 + tab * 32), SidebarRect.Y + 39 + offset.Y);
		Draw_Shape(sidebar, *SidebarDrawer, shape, frame, at, sidebar.Get_Rect(), SHAPE_WIN_REL);
		ProgressFrames[tab] = frame;
	}
	for (int tab = 0; tab < 4; tab++) {
		if (before[tab] >= 0 && ProgressFrames[tab] < 0) {
			return(ProgressChange::GONE);
		}
	}
	return(before != ProgressFrames ? ProgressChange::MOVED : ProgressChange::NONE);
}


void Object_Was_Selected(ObjectClass & object)
{
	HouseClass const * const house = object.Owner_HouseClass();
	if (Rule == NULL || house == NULL) {
		return;
	}
	if (Rule->InterfaceKeys.General.IsTabBySelecting && object.RTTI == RTTI_BUILDING && house == PlayerPtr) {
		BuildingTypeClass const & type = *static_cast<BuildingClass const &>(object).Class;
		int tab = type.PlacementKeys.Tab;
		if (tab < 0) {
			switch (type.ToBuild) {
				case RTTI_INFANTRYTYPE:
					tab = 2;
					break;
				case RTTI_UNITTYPE:
				case RTTI_AIRCRAFTTYPE:
					tab = 3;
					break;
				case RTTI_BUILDINGTYPE:
					tab = Map.ActiveTab == 0 ? 1 : 0;
					break;
				default:
					break;
			}
		}
		if (tab >= 0 && tab < 4) {
			Map.Set_Tab(tab);
		}
	}
	int const flash = Rule->InterfaceKeys.Visual.SelectionFlash;
	if (flash > 0 && PhobosPlayer.IsSelectionFlash && house->Is_Player_Control()) {
		object.Clicked_As_Target(flash);
	}
}
