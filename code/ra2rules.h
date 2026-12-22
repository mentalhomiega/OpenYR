/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

class CCINIClass;

// Read what ui/ra2rules.ini changes for a Red Alert 2 mission: the first before the map's own rules, so the map still decides,
// and the second after them, when the map's countries exist. Both do nothing for any other mission, and for the rules of a mod
// that has its own (DeploymentConfigClass::Gives_RA2_Mission_Rules).
void Read_RA2_Mission_Rules(CCINIClass const & map);
void Limit_RA2_Player_Types(CCINIClass const & map);
