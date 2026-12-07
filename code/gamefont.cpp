/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "gamefont.h"

#include "_deploymentconfig.h"
#include "ccfile.h"
#include "data.h"
#include "dbgprint.h"
#include "deploymentconfig.h"
#include "globals.h"
#include "glyphtruetype.h"
#include "mixfile.h"
#include "mods.h"
#include "goptions.h"

#include "ui/rml/rmlfontfallback.h"

#include <filesystem>


namespace
{

constexpr char const * FONT_NAME = "GAME.FNT";


/// <summary>
/// Is the archive one a mod brought? A mod's archives sit in its folder, so an archive whose file
/// name is found in a mod's folder is the mod's, whichever name it has.
/// </summary>
bool Is_Mod_Archive(MixFileClass const & archive)
{
	std::string const leaf = std::filesystem::path(archive.Filename).filename().string();

	for (ModClass const & mod : Active_Mods()) {
		std::error_code error;
		if (std::filesystem::exists(mod.Folder + leaf, error)) {
			return(true);
		}
	}

	return(false);
}


std::string Archive_Name(MixFileClass const & archive)
{
	return(std::filesystem::path(archive.Filename).filename().string());
}

}


bool Original_Game_Font_Forced(void)
{
	return(DeploymentConfig.OriginalGameFont.has_value());
}


bool Original_Game_Font_In_Force(void)
{
	return(DeploymentConfig.OriginalGameFont.value_or(Options.OriginalGameFont));
}


bool Glyph_Fallback_Forced(void)
{
	return(DeploymentConfig.GlyphFallback.has_value());
}


bool Glyph_Fallback_In_Force(void)
{
	return(DeploymentConfig.GlyphFallback.value_or(Options.GlyphFallback));
}


std::shared_ptr<GlyphFallbackClass> Make_Glyph_Fallback(int height)
{
	if (!Glyph_Fallback_In_Force()) {
		return(nullptr);
	}

	// The faces the UI falls back on, so that a character shows in both with the same shape.
	std::vector<GlyphFace> faces;
	for (UIFallbackFace const & wanted : UI_Fallback_Faces()) {
		std::string const path = System_Font_File_Path(wanted.File);
		if (!path.empty()) {
			faces.push_back({path, wanted.Index});
		}
	}
	return(std::make_shared<GlyphFallbackClass>(height, std::make_unique<TrueTypeGlyphSource>(std::move(faces))));
}


bool Read_Game_Font(std::vector<unsigned char> & image, std::string & source)
{
	image.clear();

	// The archives are walked in the order the game searches them, so the first base archive with the font is the one a
	// game without the mods would read.
	if (Original_Game_Font_In_Force()) {
		for (MixFileClass * archive = MixFileClass::First_Attached(); archive != NULL; archive = archive->Next_Attached()) {
			if (!Is_Mod_Archive(*archive) && archive->Read_Member(FONT_NAME, image)) {
				source = Archive_Name(*archive);
				return(true);
			}
		}
		DebugString("The base game's archives have no %s; using the one the game finds first.\n", FONT_NAME);
	}

	CCFileClass file(FONT_NAME);
	if (!file.Is_Available()) {
		return(false);
	}

	MixFileClass * archive = NULL;
	MixFileClass::Offset(FONT_NAME, NULL, &archive);
	source = archive != NULL ? Archive_Name(*archive) : "a loose file";
	return(Read_File_Bytes(file, image));
}
