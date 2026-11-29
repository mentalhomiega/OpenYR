/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

class BuildingClass;
class HouseClass;

// Under Ares rules, a tech secret lab that a playing country (not MultiplayPassive) has just taken, been given or built draws the
// item it offers: once, or each time with SecretLab.GenerateOnCapture. Does nothing outside Ares rules or for other structures.
void Secret_Lab_Joined_Owner(BuildingClass & lab, HouseClass const & owner);

// Under Ares rules, draws the item of each tech secret lab a playing country owns at game start, in place of the stock draw.
void Pick_Ares_Secret_Lab_Items(void);
