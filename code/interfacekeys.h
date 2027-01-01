/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Adapted from Phobos (https://github.com/Phobos-developers/Phobos), src/Ext/Side, src/Ext/Rules and src/Phobos.INI.cpp, GPL-3.0-only.
#pragma once

#include "keytable.h"
#include "objectdisplay.h"
#include "point.h"
#include "rgb.h"

#include <optional>
#include <string>
#include <vector>


/*
 * The keys that Phobos adds for what the player's interface shows. They change the picture of one PC and no object of the
 * match. Every default keeps the interface as it is without the key.
 */


// [ToolTips] of uimd.ini. The labels name entries of the string table.
struct ToolTipInterfaceKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("ExtendedToolTips", self.IsExtended);
		visit("AnchoredToolTips", self.IsAnchored);
		visit("CostLabel", self.CostLabel);
		visit("PowerLabel", self.PowerLabel);
		visit("PowerBlackoutLabel", self.BlackoutLabel);
		visit("TimeLabel", self.TimeLabel);
		visit("SWShotsFormat", self.ShotsFormat);
		visit("MaxWidth", self.MaxWidth);
	}

	bool IsExtended = false;
	bool IsAnchored = false;
	std::string CostLabel;
	std::string PowerLabel;
	std::string BlackoutLabel;
	std::string TimeLabel;
	std::string ShotsFormat;
	int MaxWidth = 0;
};


// [Sidebar] of uimd.ini. The Show keys of the counters have a default that follows a setting of the player.
struct SidebarInterfaceKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("PowerDelta.Show", self.IsPowerDelta);
		visit("HarvesterCounter.Show", self.IsHarvesterCounter);
		visit("WeedsCounter.Show", self.IsWeedsCounter);
		visit("ProducingProgress.Show", self.IsProducingProgress);
		visit("CreditsIndicator.MaxStep", self.CreditsMaxStep);
		visit("CreditsIndicator.Smooth", self.IsCreditsSmooth);
	}

	std::optional<bool> IsPowerDelta;
	std::optional<bool> IsHarvesterCounter;
	bool IsWeedsCounter = false;
	bool IsProducingProgress = false;
	int CreditsMaxStep = 143;
	bool IsCreditsSmooth = true;
};


// [LoadingScreen] of uimd.ini.
struct LoadingInterfaceKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("DisableEmptySpawnPositions", self.IsEmptyStartsHidden);
	}

	bool IsEmptyStartsHidden = false;
};


// The keys of a side.
struct SideInterfaceKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("Sidebar.GDIPositions", self.IsGDIPositions);
		visit("IngameScore.WinTheme", self.WinTheme);
		visit("IngameScore.LoseTheme", self.LoseTheme);
		visit("Sidebar.HarvesterCounter.Offset", self.HarvesterOffset);
		visit("Sidebar.HarvesterCounter.HideMaxValue", self.IsHarvesterMaxHidden);
		visit("Sidebar.HarvesterCounter.OnlyMaxValue", self.IsHarvesterMaxOnly);
		visit("Sidebar.HarvesterCounter.ColorGreen", self.HarvesterGreen);
		visit("Sidebar.HarvesterCounter.ColorYellow", self.HarvesterYellow);
		visit("Sidebar.HarvesterCounter.ColorRed", self.HarvesterRed);
		visit("Sidebar.WeedsCounter.Offset", self.WeedsOffset);
		visit("Sidebar.WeedsCounter.Color", self.WeedsColor);
		visit("Sidebar.ProducingProgress.Offset", self.ProgressOffset);
		visit("Sidebar.PowerDelta.Offset", self.PowerOffset);
		visit("Sidebar.PowerDelta.ColorGreen", self.PowerGreen);
		visit("Sidebar.PowerDelta.ColorYellow", self.PowerYellow);
		visit("Sidebar.PowerDelta.ColorRed", self.PowerRed);
		visit("Sidebar.PowerDelta.ColorGrey", self.PowerGrey);
		visit("Sidebar.PowerDelta.Align", self.PowerAlign);
		visit("ToolTip.Background.Color", self.ToolTipColor);
		visit("ToolTip.Background.Opacity", self.ToolTipOpacity);
		visit("ToolTip.Background.BlurSize", self.ToolTipBlur);
	}

	std::optional<bool> IsGDIPositions;
	std::string WinTheme;
	std::string LoseTheme;
	std::optional<TPoint2D<int>> HarvesterOffset;
	bool IsHarvesterMaxHidden = false;
	bool IsHarvesterMaxOnly = false;
	std::optional<RGBClass> HarvesterGreen;
	std::optional<RGBClass> HarvesterYellow;
	std::optional<RGBClass> HarvesterRed;
	std::optional<TPoint2D<int>> WeedsOffset;
	std::optional<RGBClass> WeedsColor;
	TPoint2D<int> ProgressOffset = TPoint2D<int>(0, 0);
	std::optional<TPoint2D<int>> PowerOffset;
	std::optional<RGBClass> PowerGreen;
	std::optional<RGBClass> PowerYellow;
	std::optional<RGBClass> PowerRed;
	std::optional<RGBClass> PowerGrey;
	KeyTable::Choice<DigitalDisplayTypeClass::ALIGN_NAMES> PowerAlign;
	std::optional<RGBClass> ToolTipColor;
	std::optional<int> ToolTipOpacity;
	std::optional<double> ToolTipBlur;
};


// [AudioVisual] of the rules.
struct VisualInterfaceKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("ToolTip.Background.Color", self.ToolTipColor);
		visit("ToolTip.Background.Opacity", self.ToolTipOpacity);
		visit("ToolTip.Background.BlurSize", self.ToolTipBlur);
		visit("SuperWeaponTimer.Percentage", self.IsTimerPercentage);
		visit("MissingCameo", self.MissingCameo);
		visit("SelectionFlashDuration", self.SelectionFlash);
		visit("PlacementPreview", self.IsPlacementPreview);
		visit("PlacementPreview.Translucency", self.PreviewTranslucency);
		visit("PlacementGrid.Translucency", self.GridTranslucency);
		visit("PlacementGrid.TranslucencyWithPreview", self.PreviewGridTranslucency);
		visit("ShowDesignatorRange", self.IsDesignatorRange);
		visit("ShowPowerPlantEnhancerRange", self.IsEnhancerRange);
	}

	std::optional<RGBClass> ToolTipColor;
	std::optional<int> ToolTipOpacity;
	std::optional<double> ToolTipBlur;
	bool IsTimerPercentage = false;
	std::string MissingCameo = "XXICON.SHP";
	int SelectionFlash = 0;
	bool IsPlacementPreview = false;
	int PreviewTranslucency = 75;
	int GridTranslucency = 0;
	std::optional<int> PreviewGridTranslucency;
	bool IsDesignatorRange = true;
	bool IsEnhancerRange = true;
};


// [General] of the rules.
struct GeneralInterfaceKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("AllowChatBoxInSinglePlayer", self.IsChatAlone);
		visit("SetTabBySelectingFactory", self.IsTabBySelecting);
		visit("ShowGameTime", self.IsGameTime);
		visit("ExtendedPlayerRepair", self.IsRepairToggle);
	}

	bool IsChatAlone = false;
	bool IsTabBySelecting = false;
	bool IsGameTime = true;
	bool IsRepairToggle = false;
};


// [GlobalControls] of the rules: which commands the player can use.
struct CommandInterfaceKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("CycleSelectionKeyEnabled", self.IsCycleSelection);
		visit("CycleTypeSelectionKeyEnabled", self.IsCycleType);
		visit("CycleTypeSelectionPrintSummary", self.IsCycleSummary);
		visit("DeselectObjectKeysEnabled", self.IsDeselect);
		visit("NextIdleHarvesterKeyEnabled", self.IsIdleHarvester);
		visit("QuickSaveKeyEnabled", self.IsQuickSave);
		visit("SelectCapturedKeyEnabled", self.IsSelectCaptured);
		visit("ToggleDesignatorRangeKeyEnabled", self.IsToggleDesignator);
		visit("ToggleDigitalDisplayKeyEnabled", self.IsToggleNumbers);
		visit("ToggleMessageListKeyEnabled", self.IsToggleMessages);
	}

	bool IsCycleSelection = false;
	bool IsCycleType = false;
	bool IsCycleSummary = true;
	bool IsDeselect = false;
	bool IsIdleHarvester = false;
	bool IsQuickSave = true;
	bool IsSelectCaptured = false;
	bool IsToggleDesignator = false;
	bool IsToggleNumbers = false;
	bool IsToggleMessages = false;
};


struct RulesInterfaceKeys
{
	VisualInterfaceKeys Visual;
	GeneralInterfaceKeys General;
	CommandInterfaceKeys Commands;

	void Read(CCINIClass const & ini)
	{
		KeyTable::Read(Visual, ini, "AudioVisual");
		KeyTable::Read(General, ini, "General");
		KeyTable::Read(Commands, ini, "GlobalControls");
	}

	template<class S>
	void Serialize(S & stream)
	{
		KeyTable::Serialize(Visual, stream);
		KeyTable::Serialize(General, stream);
		KeyTable::Serialize(Commands, stream);
	}
};


// The keys of a techno type.
struct TechnoInterfaceKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("UIDescription", self.Description);
		visit("Harvester.Counted", self.IsHarvesterCounted);
		visit("TypeCyclePriority", self.CyclePriority);
	}

	std::string Description;
	std::optional<bool> IsHarvesterCounted;
	int CyclePriority = 0;
};


// The keys of a structure type. A Translucency is a percentage: 0, 25, 50 or 75.
struct BuildingInterfaceKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("SetTabBySelecting", self.Tab);
		visit("PlacementPreview", self.IsPreview);
		visit("PlacementPreview.Shape", self.PreviewShape);
		visit("PlacementPreview.ShapeFrame", self.PreviewFrame);
		visit("PlacementPreview.Offset", self.PreviewOffset);
		visit("PlacementPreview.Remap", self.IsPreviewRemap);
		visit("PlacementPreview.Palette", self.PreviewPalette);
		visit("PlacementPreview.Translucency", self.PreviewTranslucency);
	}

	int Tab = -1;
	bool IsPreview = true;
	std::string PreviewShape;
	std::optional<int> PreviewFrame;
	std::vector<int> PreviewOffset = {0, -15, 1};
	bool IsPreviewRemap = true;
	std::string PreviewPalette;
	std::optional<int> PreviewTranslucency;
};


// The keys of a superweapon type.
struct SuperInterfaceKeys
{
	template<class SELF, class VISIT>
	static void Each(SELF && self, VISIT && visit)
	{
		visit("UIDescription", self.Description);
		visit("ShowTimer.Percentage", self.IsTimerPercentage);
		visit("ShowTimer.Priority", self.TimerPriority);
		visit("ShowDesignatorRange", self.IsDesignatorRange);
		visit("SuperWeaponSidebar.Significance", self.Significance);
	}

	std::string Description;
	std::optional<bool> IsTimerPercentage;
	int TimerPriority = 0;
	bool IsDesignatorRange = true;
	int Significance = 0;
};
