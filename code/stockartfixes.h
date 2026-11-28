/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "voxlib.h"

/*
 * Corrections to stock art data, applied while a type reads its art section and never written to a file.
 * With StockArtFixes=yes (the default), a key that the stock art file gives up on is filled in from a short table
 * in stockartfixes.cpp. A key the art section sets, whether the stock file, a patch of it or a mod, always wins.
 * The same table lists corrections to stock voxel layers, applied when the voxel file loads.
 */

/// The corrected value for a key of an art section, or null when the setting is off or the table has none.
char const * Stock_Art_Fix(char const * section, char const * key);

/*
 * Removes the voxels of a stock voxel layer that the table of corrections names, and returns whether any went.
 * The correction applies only when the file name, the layer number, the layer's size and a hash of its voxels all match
 * the stock layer, so a replaced or modded voxel file is never touched. Nothing happens when StockArtFixes is off.
 * The voxels are listed column by column, with the lowest Z first in each.
 */
bool Stock_Voxel_Fix(char const * file_name, int layer, unsigned char x_size, unsigned char y_size, unsigned char z_size, std::vector<StockVoxel> & voxels);

/// Whether the table has a correction for a voxel file of that name, so a loader skips reading layers for the other files.
bool Stock_Voxel_Fix_Possible(char const * file_name);
