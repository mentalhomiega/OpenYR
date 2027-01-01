/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "side.h"

#include "builtype.h"
#include "ccini.h"
#include "computerai.h"
#include "unittype.h"
#include "crc.h"
#include "findmake.h"
#include "houstype.h"
#include "hsv.h"
#include "scheme.h"
#include "globals.h"
#include "infatype.h"
#include "rules.h"
#include "_rules.h"
#include "savestream.h"
#include "sun.h"
#include "tracker.h"


/// <summary>
/// Creates a side and adds it to the global side list.
/// This routine is used as the rules are parsed. The side is given its unique heap
/// identifier so that it can be referred to by the houses that belong to it.
/// </summary>
SideClass::SideClass(char const * ininame) :
	BASECLASS(ininame),
	Houses(),
	ListPosition(-1),
	RegularPowerPlant(NULL),
	AdvancedPowerPlant(NULL),
	PowerTurbine(NULL),
	HunterSeeker(NULL),
	AIWallTowers(),
	AIBaseDefenseCoefficient(1.0),
	AIWallDefense(0.0),
	AIWallDefenseCoefficient(0.0),
	IsAIBuildsWalls(true),
	AIBaseDefensePlaceholders(2),
	IsAIBaseDefensesWithWalls(false),
	SidebarMixFileIndex(0),
	SidebarYuriFileNames(-1),
	IsToolTipColor(false),
	ToolTipColor{0, 0, 0},
	MessageTextColor(),
	EvaTag(),
	Crew(NULL),
	Engineer(NULL),
	Technician(NULL),
	DefaultDisguise(NULL),
	SurvivorDivisor(-1),
	IsHudColor(false),
	HudColor{0, 0, 0},
	LoadingTheme(),
	SuperBarOnPCX(),
	SuperBarOffPCX(),
	SuperBarTopPCX(),
	SuperBarCenterPCX(),
	SuperBarBottomPCX(),
	MultiplayerScoreBackground(),
	MultiplayerScorePalette(),
	MultiplayerScoreBars(),
	MultiplayerScoreWinTheme(),
	MultiplayerScoreLoseTheme(),
	CampaignScoreBackground(),
	CampaignScoreAnimation(),
	CampaignScorePalette(),
	CampaignScoreTransition(),
	CampaignScoreUnderParTheme(),
	CampaignScoreOverParTheme(),
	GraphicalTextImage(),
	GraphicalTextPalette(),
	AIBaseDefenses(),
	AIBaseDefenseCounts()
{
	Create_ID();
	Sides.Add(this);

	// No rules key seeds these, so the first two positions take what Tiberian Sun hard-coded
	// for GDI and Nod.
	int position = Sides.ID(const_cast<SideClass *>(this));
	if (position == 0) {
		AIBaseDefensePlaceholders = 3;
	} else if (position == 1) {
		IsAIBaseDefensesWithWalls = true;
	}
}


/// <summary>
/// Destroys the side and removes it from the game.
/// This routine detaches anything that referred to this side before dropping it from
/// the global side list.
/// </summary>
SideClass::~SideClass(void)
{
	Detach_This_From_All(this);
	Sides.Delete(this);
}


/// <summary>
/// Fetches the place a side holds in the [Sides] list, counting from zero.
/// </summary>
/// <returns>The place, or -1 when the side is none or no list entry names it.</returns>
int SideClass::Place_In_Sides(SideType side)
{
	if (side < 0 || side >= Sides.Count()) {
		return(-1);
	}
	return(Sides[side]->ListPosition);
}


/// <summary>
/// Fetches the number that names this side's sidebar archives.
/// </summary>
int SideClass::Sidebar_Archive_Number(void) const
{
	if (SidebarMixFileIndex > 0) {
		return(SidebarMixFileIndex);
	}
	int const id = Sides.ID(const_cast<SideClass *>(this));
	return((id == SIDE_THIRD ? (int)SIDE_NOD : id) + 1);
}


bool SideClass::Uses_Yuri_File_Names(void) const
{
	if (SidebarYuriFileNames >= 0) {
		return(SidebarYuriFileNames != 0);
	}
	return(Sides.ID(const_cast<SideClass *>(this)) == SIDE_THIRD);
}


InfantryTypeClass const * SideClass::Crew_Type(void) const
{
	if (Crew != NULL) {
		return(Crew);
	}
	switch (ListPosition) {
		case 0:
			return(Rule->AlliedCrew);
		case 1:
			return(Rule->SovietCrew);
		case 2:
			return(Rule->ThirdCrew);
		default:
			return(Rule->Technician);
	}
}


InfantryTypeClass const * SideClass::Engineer_Type(void) const
{
	return(Engineer != NULL ? Engineer : Rule->Engineer);
}


InfantryTypeClass const * SideClass::Technician_Type(void) const
{
	return(Technician != NULL ? Technician : Rule->Technician);
}


InfantryTypeClass const * SideClass::Disguise_Type(void) const
{
	if (DefaultDisguise != NULL) {
		return(DefaultDisguise);
	}
	switch (ListPosition) {
		case 0:
			return(Rule->AlliedDisguise);
		case 1:
			return(Rule->SovietDisguise);
		default:
			// Any side past the second disguises as the third does, as gamemd's TechnoClass::Init (0x6F3F40) has it.
			return(Rule->ThirdDisguise);
	}
}


int SideClass::Survivor_Divisor(void) const
{
	if (SurvivorDivisor >= 0) {
		return(SurvivorDivisor);
	}
	switch (ListPosition) {
		case 0:
			return(Rule->AlliedSurvivorDivisor);
		case 1:
			return(Rule->SovietSurvivorDivisor);
		case 2:
			return(Rule->ThirdSurvivorDivisor);
		default:
			return(0);
	}
}


bool SideClass::Hud_Color(RGBClass & color) const
{
	if (IsHudColor) {
		color = RGBClass(HudColor[0], HudColor[1], HudColor[2]);
		return(true);
	}

	// The saturation and brightness of the frame colors the three stock sides have, with the
	// hue of the country's color scheme. A scheme close to grey gives a grey frame.
	for (int index = 0; index < Houses.Count(); index++) {
		if (Houses[index] < 0 || Houses[index] >= HouseTypes.Count()) {
			continue;
		}
		HouseTypeClass const * house = HouseTypes[Houses[index]];
		if (house != NULL && house->Scheme >= 0 && house->Scheme < ColorSchemes.Count()) {
			HSVClass const & hsv = ColorSchemes[house->Scheme]->HSV;
			int const saturation = hsv.Get_Saturation() < 48 ? hsv.Get_Saturation() / 2 : 178;
			color = HSVClass((unsigned char)hsv.Get_Hue(), (unsigned char)saturation, 199);
			return(true);
		}
	}
	return(false);
}


std::string SideClass::Eva_Voice_Name(void) const
{
	if (!EvaTag.empty()) {
		return(stricmp(EvaTag.c_str(), "none") == 0 ? std::string() : EvaTag);
	}
	int const id = Sides.ID(const_cast<SideClass *>(this));
	if (id == SIDE_NOD) {
		return("Russian");
	}
	// Every side past the second speaks in the Yuri voice (VoxClass::GetFilename, 0x753380).
	return(id >= SIDE_THIRD ? "Yuri" : "Allied");
}


/// <summary>
/// Converts a side name into a side index.
/// This routine is used when the rules are parsed and a side must be resolved from the
/// text name it was written under. The comparison ignores case.
/// </summary>
/// <returns>Returns with the identifier of the matching side, or SIDE_NONE if there is no
/// such side.</returns>
SideType SideClass::From_Name(char const * name)
{
	for (int classid = 0; classid < Sides.Count(); classid++) {
		if (stricmp(Sides[classid]->Name(), name) == 0) {
			return((SideType)classid);
		}
	}

	return(SIDE_NONE);
}


/// <summary>
/// Adds this side to the running game state checksum.
/// This routine is used by the multiplayer sync checking to prove that every machine
/// agrees on the side definitions it was handed.
/// </summary>
void SideClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(Houses.Count());
	crc(AIWallTowers.Count());
	crc(AIBaseDefenseCoefficient);
	crc(AIWallDefense);
	crc(AIWallDefenseCoefficient);
	crc(IsAIBuildsWalls);
	crc(AIBaseDefensePlaceholders);
	crc(IsAIBaseDefensesWithWalls);
	crc(ListPosition);
	crc(SidebarMixFileIndex);
	crc(SidebarYuriFileNames);
	crc(SurvivorDivisor);
	crc(Crew != NULL ? Crew->Name() : "");
	crc(ParaDrop.Types.Count());
	crc(Engineer != NULL ? Engineer->Name() : "");
	crc(Technician != NULL ? Technician->Name() : "");
	crc(DefaultDisguise != NULL ? DefaultDisguise->Name() : "");
}


/// <summary>
/// Reads the keys that dress this side's interface: its archives, colors, voice, pictures and themes. None of them
/// makes an object type. The local player's side is prepared with this after the object IDs have started
/// again and before the rules are read, so a type made here would draw an ID on one player's machine alone.
/// </summary>
void SideClass::Read_Presentation_INI(CCINIClass const & ini)
{
	if (!ini.Is_Present(Name())) {
		return;
	}

	KeyTable::Read(InterfaceKeys, ini, Name());

	SidebarMixFileIndex = ini.Get_Int(Name(), "Sidebar.MixFileIndex", SidebarMixFileIndex);
	if (ini.Is_Present(Name(), "Sidebar.YuriFileNames")) {
		SidebarYuriFileNames = ini.Get_Bool(Name(), "Sidebar.YuriFileNames", false) ? 1 : 0;
	}
	if (ini.Is_Present(Name(), "ToolTipColor")) {
		RGBClass const color = ini.Get_RGBClass(Name(), "ToolTipColor", RGBClass(0, 0, 0));
		IsToolTipColor = true;
		ToolTipColor[0] = color.Get_Red();
		ToolTipColor[1] = color.Get_Green();
		ToolTipColor[2] = color.Get_Blue();
	}
	char buffer[64];
	if (ini.Get_String(Name(), "MessageTextColor", "", buffer, sizeof(buffer)) > 0) {
		MessageTextColor = buffer;
	}
	if (ini.Get_String(Name(), "EVA.Tag", "", buffer, sizeof(buffer)) > 0) {
		EvaTag = buffer;
	}
	if (ini.Is_Present(Name(), "Hud.Color")) {
		RGBClass const color = ini.Get_RGBClass(Name(), "Hud.Color", RGBClass(0, 0, 0));
		IsHudColor = true;
		HudColor[0] = color.Get_Red();
		HudColor[1] = color.Get_Green();
		HudColor[2] = color.Get_Blue();
	}
	LoadingTheme = ini.Get_String(Name(), "LoadingTheme", LoadingTheme.c_str());
	BriefingTheme = ini.Get_String(Name(), "BriefingTheme", BriefingTheme.c_str());
	SuperBarOnPCX = ini.Get_String(Name(), "SuperWeaponSidebar.OnPCX", SuperBarOnPCX.c_str());
	SuperBarOffPCX = ini.Get_String(Name(), "SuperWeaponSidebar.OffPCX", SuperBarOffPCX.c_str());
	SuperBarTopPCX = ini.Get_String(Name(), "SuperWeaponSidebar.TopPCX", SuperBarTopPCX.c_str());
	SuperBarCenterPCX = ini.Get_String(Name(), "SuperWeaponSidebar.CenterPCX", SuperBarCenterPCX.c_str());
	SuperBarBottomPCX = ini.Get_String(Name(), "SuperWeaponSidebar.BottomPCX", SuperBarBottomPCX.c_str());
	MultiplayerScoreBackground = ini.Get_String(Name(), "MultiplayerScore.Background", MultiplayerScoreBackground.c_str());
	MultiplayerScorePalette = ini.Get_String(Name(), "MultiplayerScore.Palette", MultiplayerScorePalette.c_str());
	MultiplayerScoreBars = ini.Get_String(Name(), "MultiplayerScore.Bars", MultiplayerScoreBars.c_str());
	MultiplayerScoreWinTheme = ini.Get_String(Name(), "MultiplayerScore.WinTheme", MultiplayerScoreWinTheme.c_str());
	MultiplayerScoreLoseTheme = ini.Get_String(Name(), "MultiplayerScore.LoseTheme", MultiplayerScoreLoseTheme.c_str());
	CampaignScoreBackground = ini.Get_String(Name(), "CampaignScore.Background", CampaignScoreBackground.c_str());
	CampaignScoreAnimation = ini.Get_String(Name(), "CampaignScore.Animation", CampaignScoreAnimation.c_str());
	CampaignScorePalette = ini.Get_String(Name(), "CampaignScore.Palette", CampaignScorePalette.c_str());
	CampaignScoreTransition = ini.Get_String(Name(), "CampaignScore.Transition", CampaignScoreTransition.c_str());
	CampaignScoreUnderParTheme = ini.Get_String(Name(), "CampaignScore.UnderParTheme", CampaignScoreUnderParTheme.c_str());
	CampaignScoreOverParTheme = ini.Get_String(Name(), "CampaignScore.OverParTheme", CampaignScoreOverParTheme.c_str());
	GraphicalTextImage = ini.Get_String(Name(), "GraphicalText.Image", GraphicalTextImage.c_str());
	GraphicalTextPalette = ini.Get_String(Name(), "GraphicalText.Palette", GraphicalTextPalette.c_str());
}


/// <summary>
/// Reads this side's settings from the section carrying its own name.
/// </summary>
/// <returns>bool; Was a section for this side present?</returns>
bool SideClass::Read_INI(CCINIClass const & ini)
{
	if (!ini.Is_Present(Name())) {
		return(false);
	}

	RegularPowerPlant = TGet_Class(ini, Name(), "RegularPowerPlant", RegularPowerPlant);
	AdvancedPowerPlant = TGet_Class(ini, Name(), "AdvancedPowerPlant", AdvancedPowerPlant);
	PowerTurbine = TGet_Class(ini, Name(), "PowerTurbine", PowerTurbine);
	HunterSeeker = TGet_Class(ini, Name(), "HunterSeeker", HunterSeeker);
	AIWallTowers = TGet_TypeList<BuildingTypeClass>(ini, Name(), "AIWallTowers", AIWallTowers);
	AIBaseDefenseCoefficient = ini.Get_Float(Name(), "AIBaseDefenseCoefficient", AIBaseDefenseCoefficient);
	AIWallDefense = ini.Get_Float(Name(), "AIWallDefense", AIWallDefense);
	AIWallDefenseCoefficient = ini.Get_Float(Name(), "AIWallDefenseCoefficient", AIWallDefenseCoefficient);
	IsAIBuildsWalls = ini.Get_Bool(Name(), "AIBuildsWalls", IsAIBuildsWalls);
	AIBaseDefensePlaceholders = ini.Get_Int(Name(), "AIBaseDefensePlaceholders", AIBaseDefensePlaceholders);
	IsAIBaseDefensesWithWalls = ini.Get_Bool(Name(), "AIBaseDefensesWithWalls", IsAIBaseDefensesWithWalls);

	Read_Presentation_INI(ini);

	Crew = TGet_Class(ini, Name(), "Crew", Crew);
	ParaDrop.Take_Types(ini.Get_String(Name(), "ParaDrop.Types"));
	if (ini.Is_Present(Name(), "ParaDrop.Num")) {
		ParaDrop.Take_Num(ini.Get_IntList(Name(), "ParaDrop.Num", ParaDrop.Num));
	}
	ParaDrop.Take_Aircraft(ini.Get_String(Name(), "ParaDrop.Aircraft"));
	Engineer = TGet_Class(ini, Name(), "Engineer", Engineer);
	Technician = TGet_Class(ini, Name(), "Technician", Technician);
	DefaultDisguise = TGet_Class(ini, Name(), "DefaultDisguise", DefaultDisguise);
	SurvivorDivisor = ini.Get_Int(Name(), "SurvivorDivisor", SurvivorDivisor);
	AIBaseDefenses = TGet_TypeList<BuildingTypeClass>(ini, Name(), "AI.BaseDefenses", AIBaseDefenses);
	AIBaseDefenseCounts = ini.Get_IntList(Name(), "AI.BaseDefenseCounts", AIBaseDefenseCounts);
	return(true);
}


ClassID SideClass::Class_ID(void) const
{
	return(ClassID_SideClass);
}


/// <summary>
/// Lists the members this side carries.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void SideClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);

	stream.Serialize(Houses);
	stream.Serialize(ListPosition);
	stream.Serialize(RegularPowerPlant);
	stream.Serialize(AdvancedPowerPlant);
	stream.Serialize(PowerTurbine);
	stream.Serialize(HunterSeeker);
	stream.Serialize(AIWallTowers);
	stream.Serialize(AIBaseDefenseCoefficient);
	stream.Serialize(AIWallDefense);
	stream.Serialize(AIWallDefenseCoefficient);
	stream.Serialize(IsAIBuildsWalls);
	stream.Serialize(AIBaseDefensePlaceholders);
	stream.Serialize(IsAIBaseDefensesWithWalls);
	stream.Serialize(SidebarMixFileIndex);
	stream.Serialize(SidebarYuriFileNames);
	stream.Serialize(IsToolTipColor);
	stream.Serialize(ToolTipColor);
	stream.Serialize(MessageTextColor);
	stream.Serialize(EvaTag);
	stream.Serialize(Crew);
	ParaDrop.Serialize(stream);
	stream.Serialize(Engineer);
	stream.Serialize(Technician);
	stream.Serialize(DefaultDisguise);
	stream.Serialize(SurvivorDivisor);
	stream.Serialize(IsHudColor);
	stream.Serialize(HudColor);
	stream.Serialize(LoadingTheme);
	stream.Serialize(SuperBarOnPCX);
	stream.Serialize(SuperBarOffPCX);
	stream.Serialize(SuperBarTopPCX);
	stream.Serialize(SuperBarCenterPCX);
	stream.Serialize(SuperBarBottomPCX);
	stream.Serialize(MultiplayerScoreBackground);
	stream.Serialize(MultiplayerScorePalette);
	stream.Serialize(MultiplayerScoreBars);
	stream.Serialize(MultiplayerScoreWinTheme);
	stream.Serialize(MultiplayerScoreLoseTheme);
	stream.Serialize(CampaignScoreBackground);
	stream.Serialize(CampaignScoreAnimation);
	stream.Serialize(CampaignScorePalette);
	stream.Serialize(CampaignScoreTransition);
	stream.Serialize(CampaignScoreUnderParTheme);
	stream.Serialize(CampaignScoreOverParTheme);
	stream.Serialize(GraphicalTextImage);
	stream.Serialize(GraphicalTextPalette);
	stream.Serialize(AIBaseDefenses);
	stream.Serialize(AIBaseDefenseCounts);
	if (stream.Revision() >= PHOBOS_KEYS_REVISION) {
		KeyTable::Serialize(InterfaceKeys, stream);
	}
}
