/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "stockartfixes.h"

#include "globals.h"
#include "goptions.h"

#include <algorithm>
#include <cstring>
#include <string>


namespace
{

struct StockArtFix {
	char const * Section;
	char const * Key;
	char const * Value;
};

// Add a row for each stock art entry that is broken; say in a comment why. A mod that sets the key itself is not affected.
constexpr StockArtFix Fixes[] = {
	// The apartment blocks' shapes are a grey ramp made for the city palette, and the stock art file has Palette=city
	// commented out ("bad palette problem"). Without it they draw through the house palette as speckle.
	{ "CITY01", "Palette", "city" },
	{ "CITY02", "Palette", "city" },
	{ "CITY03", "Palette", "city" },
	{ "CITY04", "Palette", "city" },
	{ "CITY05", "Palette", "city" },
};


struct StockVoxelFix {
	char const * File;
	int Layer;
	unsigned char Size[3];
	unsigned Hash;				// Of the stock layer's size and voxels, as Voxel_Layer_Hash works it out.
	unsigned char FirstColour;	// A voxel goes when its colour index is in this range and its position is in the box.
	unsigned char LastColour;
	unsigned char BoxMin[3];
	unsigned char BoxMax[3];
};

// Add a row for each stock voxel layer that holds a mistake; say in a comment why.
constexpr StockVoxelFix VoxelFixes[] = {
	// The Lasher Tank's barrel part is a 16 by 4 by 4 bar of blue-grey voxels that lies on the hull deck beside the turret and
	// turns with it, while the long gun the tank fires from is part of the turret's own voxels. Dropping all of the bar's voxels
	// leaves the barrel part empty.
	{ "LTNKBARL.VXL", 0, { 16, 4, 4 }, 0x8420f9c8u, 92, 92, { 0, 0, 0 }, { 255, 255, 255 } },
};


unsigned Voxel_Layer_Hash(unsigned char x_size, unsigned char y_size, unsigned char z_size, std::vector<StockVoxel> const & voxels)
{
	unsigned hash = 2166136261u;
	auto add = [&hash](unsigned char byte) { hash = (hash ^ byte) * 16777619u; };
	add(x_size);
	add(y_size);
	add(z_size);
	for (StockVoxel const & voxel : voxels) {
		add(voxel.X);
		add(voxel.Y);
		add(voxel.Z);
		add(voxel.Colour);
		add(voxel.Normal);
	}
	return(hash);
}


std::string Base_Name(char const * path)
{
	char const * name = path;
	for (char const * scan = path; *scan != '\0'; scan++) {
		if (*scan == '\\' || *scan == '/') {
			name = scan + 1;
		}
	}
	return(name);
}

}


char const * Stock_Art_Fix(char const * section, char const * key)
{
	if (!Options.StockArtFixes) {
		return(NULL);
	}
	for (StockArtFix const & fix : Fixes) {
		if (stricmp(fix.Section, section) == 0 && stricmp(fix.Key, key) == 0) {
			return(fix.Value);
		}
	}
	return(NULL);
}


bool Stock_Voxel_Fix_Possible(char const * file_name)
{
	if (!Options.StockArtFixes) {
		return(false);
	}
	std::string const name = Base_Name(file_name);
	for (StockVoxelFix const & fix : VoxelFixes) {
		if (stricmp(fix.File, name.c_str()) == 0) {
			return(true);
		}
	}
	return(false);
}


bool Stock_Voxel_Fix(char const * file_name, int layer, unsigned char x_size, unsigned char y_size, unsigned char z_size, std::vector<StockVoxel> & voxels)
{
	if (!Stock_Voxel_Fix_Possible(file_name)) {
		return(false);
	}
	std::string const name = Base_Name(file_name);
	unsigned const hash = Voxel_Layer_Hash(x_size, y_size, z_size, voxels);
	for (StockVoxelFix const & fix : VoxelFixes) {
		if (stricmp(fix.File, name.c_str()) != 0 || fix.Layer != layer || fix.Hash != hash
			|| fix.Size[0] != x_size || fix.Size[1] != y_size || fix.Size[2] != z_size) {
			continue;
		}
		size_t const before = voxels.size();
		voxels.erase(std::remove_if(voxels.begin(), voxels.end(), [&fix](StockVoxel const & voxel) {
			return(voxel.Colour >= fix.FirstColour && voxel.Colour <= fix.LastColour
				&& voxel.X >= fix.BoxMin[0] && voxel.X <= fix.BoxMax[0]
				&& voxel.Y >= fix.BoxMin[1] && voxel.Y <= fix.BoxMax[1]
				&& voxel.Z >= fix.BoxMin[2] && voxel.Z <= fix.BoxMax[2]);
		}), voxels.end());
		return(voxels.size() != before);
	}
	return(false);
}


// Registers the corrections with the voxel library before the game starts.
static bool const voxel_fixes_registered = (VoxelStockFixes = { Stock_Voxel_Fix_Possible, Stock_Voxel_Fix }, true);
