/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-only
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/
// Key names and defaults from Phobos (https://github.com/Phobos-developers/Phobos), src/Phobos.INI.cpp, GPL-3.0-only.
#pragma once


/*
 * The player's settings for what the Phobos keys of a mod draw: the [Phobos] section of RA2MD.INI. A mod's folder can hold
 * a file of the same name whose [Phobos] section gives the defaults for the mod, and the player's own file wins. They only
 * change the picture of this PC, so they are neither saved with a game nor part of the sync check.
 */
struct PhobosPlayerSettings
{
	bool IsToolTipDescriptions = true;
	bool IsToolTipBlur = false;
	bool IsPlacementPreview = true;
	bool IsMessageHover = false;
	bool IsMessageInCenter = false;
	int MessageOpacity = 40;
	int MessageLabels = 6;
	int MessageRecords = 12;
	bool IsRealTimeTimers = false;
	bool IsRealTimeAdaptive = false;
	bool IsSelectBox = false;
	bool IsDigitalDisplay = false;
	bool IsSaveOnStart = false;
	bool IsPowerDelta = true;
	bool IsHarvesterCounter = true;
	bool IsWeedsCounter = true;
	bool IsLightFlashHidden = false;
	bool IsLaserTrailHidden = false;
	bool IsShakeHidden = false;
	bool IsSelectionFlash = false;
	int SuperBarSignificance = 0;
	bool IsGameTime = false;
	int GameTimeOpacity = 40;
	bool IsDesignatorRange = false;
	bool IsEnhancerRange = false;

	// Reads the defaults of the mods in use and then the player's file.
	void Load(void);

	template<class SELF, class VISITOR>
	static void Each(SELF & self, VISITOR && visit)
	{
		visit("ToolTipDescriptions", self.IsToolTipDescriptions);
		visit("ToolTipBlur", self.IsToolTipBlur);
		visit("ShowPlacementPreview", self.IsPlacementPreview);
		visit("MessageApplyHoverState", self.IsMessageHover);
		visit("MessageDisplayInCenter", self.IsMessageInCenter);
		visit("MessageDisplayInCenter.BoardOpacity", self.MessageOpacity);
		visit("MessageDisplayInCenter.LabelsCount", self.MessageLabels);
		visit("MessageDisplayInCenter.RecordsCount", self.MessageRecords);
		visit("RealTimeTimers", self.IsRealTimeTimers);
		visit("RealTimeTimers.Adaptive", self.IsRealTimeAdaptive);
		visit("EnableSelectBox", self.IsSelectBox);
		visit("DigitalDisplay.Enable", self.IsDigitalDisplay);
		visit("SaveGameOnScenarioStart", self.IsSaveOnStart);
		visit("ShowPowerDelta", self.IsPowerDelta);
		visit("ShowHarvesterCounter", self.IsHarvesterCounter);
		visit("ShowWeedsCounter", self.IsWeedsCounter);
		visit("HideLightFlashEffects", self.IsLightFlashHidden);
		visit("HideLaserTrailEffects", self.IsLaserTrailHidden);
		visit("HideShakeEffects", self.IsShakeHidden);
		visit("ShowFlashOnSelecting", self.IsSelectionFlash);
		visit("SuperWeaponSidebar.RequiredSignificance", self.SuperBarSignificance);
		visit("ShowGameTime", self.IsGameTime);
		visit("ShowGameTime.BoardOpacity", self.GameTimeOpacity);
		visit("ShowDesignatorRange", self.IsDesignatorRange);
		visit("ShowPowerPlantEnhancerRange", self.IsEnhancerRange);
	}
};


extern PhobosPlayerSettings PhobosPlayer;

// The seconds that a timer shows for a number of game frames: 15 frames to a second, or real seconds at the speed of the match
// where RealTimeTimers asks for them.
int Timer_Seconds(int frames);
