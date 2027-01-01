/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "packcontent.h"

#include "_deploymentconfig.h"
#include "_mixfile.h"
#include "_pk.h"
#include "ccfile.h"
#include "cdfile.h"
#include "csf.h"
#include "deploymentconfig.h"
#include "dbgprint.h"
#include "init.h"
#include "mixfile.h"
#include "mods.h"
#include "strutil.h"
#include "vector.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iterator>
#include <memory>
#include <vector>


namespace {

struct MountedType
{
	MFCD * Mix;

	// Whether its members are fetched from memory, which a start with a mod asks for and one without does not.
	bool Resident;
};

// What one pack's missions, or the game itself, find. Strings holds the string table while another content's is in
// StringTable.
struct ContentType
{
	std::string Folder;
	bool Built = false;
	DeploymentConfigClass Config;
	std::vector<MountedType> Archives;
	CSFClass Strings;
};

struct KnownArchiveType
{
	// Names the file the archive was read from, and not only its name: two packs may each have an EXPANDMD05.MIX.
	std::string Identity;
	std::unique_ptr<MFCD> Mix;
};

std::vector<KnownArchiveType> Known;
std::vector<MFCD *> Mounting;

// The game's own content comes first.
std::vector<std::unique_ptr<ContentType>> Contents;
ContentType * Files = NULL;
std::string DataFolder;


// Where the file is that the name leads to now: a loose file by its path, size and date, a member by its archive and place.
std::string Identity_Of(char const * name)
{
	CDFileClass loose(name);
	if (loose.Is_Available()) {
		return(Upper(std::string(loose.File_Name()) + "|" + std::to_string(loose.Size()) + "|" + std::to_string(loose.Get_Date_Time())));
	}
	MFCD * container = NULL;
	int offset = 0;
	int size = 0;
	if (MFCD::Offset(name, NULL, &container, &offset, &size) && container != NULL) {
		return(Upper(std::string(name)) + "|" + std::to_string(reinterpret_cast<std::uintptr_t>(container)) + "|" + std::to_string(offset) + "|" + std::to_string(size));
	}
	return("missing|" + Upper(std::string(name)));
}


bool Is_Startup_Archive(MFCD const * mix)
{
	return(std::any_of(Known.begin(), Known.end(), [mix](KnownArchiveType const & known) { return(known.Mix.get() == mix); }));
}


std::vector<MountedType> Mounted_Now(void)
{
	std::vector<MountedType> archives;
	for (MFCD * mix : Mounting) {
		archives.push_back(MountedType{mix, mix->Has_Resident_Members()});
	}
	return(archives);
}


// Takes every archive out of the search and gives back the ones that are not startup archives, such as the theater's and the side's.
std::vector<MFCD *> Detach_All(void)
{
	std::vector<MFCD *> others;
	while (MFCD * const mix = MFCD::First_Attached()) {
		if (!Is_Startup_Archive(mix)) {
			others.push_back(mix);
		}
		mix->Detach();
	}
	return(others);
}


void Attach(std::vector<MountedType> const & archives)
{
	for (MountedType const & archive : archives) {
		archive.Mix->Set_Resident_Members(archive.Resident);
		if (!archive.Mix->Is_Attached()) {
			archive.Mix->Attach_Last();
		}
	}
}


// The variables that name the startup archives keep naming the game's own.
struct NamedArchivesType
{
	static inline MFCD ** const Names[] = {
		&MultiMix, &GameMix, &MoviesMix, &ConquerMix, &CacheMix, &LocalMix, &BaseGameMix, &BaseCacheMix, &BaseLocalMix, &BaseConquerMix, &GenericMix,
		&BaseGenericMix, &IsoGenericMix, &BaseIsoGenericMix, &CameoMix, &BaseCameoMix, &ModThemeMix, &ThemeMix, &BaseThemeMix, &LanguageMix,
		&BaseLanguageMix, &AudioMix, &MapsMix,
	};
	static inline DynamicVectorClass<MFCD *> * const Lists[] = {&ExpandMix, &MapsMixLocal, &MoviesMixLocal};

	std::vector<MFCD *> Singles;
	std::vector<std::vector<MFCD *>> Groups;

	NamedArchivesType(void)
	{
		for (MFCD ** name : Names) {
			Singles.push_back(*name);
		}
		for (DynamicVectorClass<MFCD *> * list : Lists) {
			Groups.emplace_back();
			for (int index = 0; index < list->Count(); index++) {
				Groups.back().push_back((*list)[index]);
			}
		}
	}

	~NamedArchivesType(void)
	{
		for (std::size_t index = 0; index < Singles.size(); index++) {
			*Names[index] = Singles[index];
		}
		for (std::size_t index = 0; index < Groups.size(); index++) {
			Lists[index]->Clear();
			for (MFCD * mix : Groups[index]) {
				Lists[index]->Add(mix);
			}
		}
	}
};


// Mounts the archives and reads the strings as a start with the pack would.
void Build(ContentType & content)
{
	NamedArchivesType const names;
	ContentType const & own = *Contents.front();
	content.Config = own.Config;
	DeploymentConfig = own.Config;
	Apply_Mod_Files(DeploymentConfig);
	content.Config = DeploymentConfig;

	Mounting.clear();
	StringTable.Clear();
	if (Mount_Startup_Archives()) {
		content.Archives = Mounted_Now();
	} else {
		DebugString("[Mods] The archives of %s could not be mounted, so the game's own are used.\n", content.Folder.c_str());
		Detach_All();
		content.Archives = own.Archives;
		StringTable = own.Strings;
		Attach(content.Archives);
	}
	Mounting.clear();
	content.Built = true;
}


void Use_Files(ContentType & content)
{
	if (&content == Files) {
		return;
	}
	auto const start = std::chrono::steady_clock::now();

	std::swap(StringTable, Files->Strings);
	std::vector<MFCD *> const others = Detach_All();
	Use_Mission_Pack(content.Folder);
	Files = &content;
	bool const built = content.Built;
	if (built) {
		DeploymentConfig = content.Config;
		std::swap(StringTable, content.Strings);
		Attach(content.Archives);
	} else {
		Build(content);
	}
	for (MFCD * mix : others) {
		mix->Attach_Last();
	}
	if (!built) {
		DebugString("[Mods] The files of %s took %d ms.\n", content.Folder.c_str(),
			(int)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
	}
}


ContentType & Content_Of(std::string const & folder)
{
	for (std::unique_ptr<ContentType> const & content : Contents) {
		if (Equals_No_Case(content->Folder, folder)) {
			return(*content);
		}
	}
	// A folder that is no installed pack's has nothing of its own.
	if (Installed_Mission_Pack(folder) == NULL) {
		return(*Contents.front());
	}
	Contents.push_back(std::make_unique<ContentType>());
	Contents.back()->Folder = folder;
	return(*Contents.back());
}

}


MFCD * Mount_Startup_Archive(char const * name)
{
	std::string const identity = Identity_Of(name);
	auto known = std::find_if(Known.begin(), Known.end(), [&identity](KnownArchiveType const & each) { return(each.Identity == identity); });
	if (known == Known.end()) {
		Known.push_back(KnownArchiveType{identity, std::make_unique<MFCD>(name, &FastKey)});
		known = std::prev(Known.end());
		// A pack's file is copied from, not mapped, so the pack can be updated or removed after one of its missions.
		known->Mix->Set_Copied_Members(!Mission_Pack_In_Use().empty());
	} else if (!known->Mix->Is_Attached()) {
		known->Mix->Attach_Last();
	}
	MFCD * const mix = known->Mix.get();
	if (std::find(Mounting.begin(), Mounting.end(), mix) == Mounting.end()) {
		Mounting.push_back(mix);
	}
	return(mix);
}


void Pack_Content_Ready(void)
{
	Contents.push_back(std::make_unique<ContentType>());
	Files = Contents.back().get();
	Files->Config = DeploymentConfig;
	Files->Archives = Mounted_Now();
	Files->Built = true;
	Mounting.clear();
}


bool Pack_Content_Is_Ready(void)
{
	return(!Contents.empty());
}


void Pack_Files_Use(std::string const & folder)
{
	if (Pack_Content_Is_Ready()) {
		Use_Files(Content_Of(folder));
	}
}


void Pack_Content_Use(std::string const & folder)
{
	if (!Pack_Content_Is_Ready()) {
		return;
	}
	ContentType & content = Content_Of(folder);
	Use_Files(content);
	if (content.Folder == DataFolder) {
		return;
	}

	auto const start = std::chrono::steady_clock::now();
	DataFolder = content.Folder;
	Read_Game_Data_Again();
	DebugString("[Mods] The rules, art, sounds and music are now those of %s; that took %d ms.\n", DataFolder.empty() ? "the game" : DataFolder.c_str(),
		(int)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
}


std::string const & Pack_Content_In_Use(void)
{
	return(DataFolder);
}


void Pack_Content_Forget(std::string const & folder)
{
	auto const content = std::find_if(Contents.begin(), Contents.end(), [&folder](std::unique_ptr<ContentType> const & each) {
		return(!each->Folder.empty() && Equals_No_Case(each->Folder, folder));
	});
	if (content == Contents.end()) {
		return;
	}
	Pack_Content_Use(std::string());
	Contents.erase(content);
}


void Delete_Startup_Archives(void)
{
	Contents.clear();
	Files = NULL;
	for (MFCD ** name : NamedArchivesType::Names) {
		if (Is_Startup_Archive(*name)) {
			*name = NULL;
		}
	}
	// What stays in the lists is a map pack a lobby mounted, which the caller frees.
	for (DynamicVectorClass<MFCD *> * list : NamedArchivesType::Lists) {
		for (int index = list->Count() - 1; index >= 0; index--) {
			if (Is_Startup_Archive((*list)[index])) {
				list->Delete_Index(index);
			}
		}
	}
	Known.clear();
}
