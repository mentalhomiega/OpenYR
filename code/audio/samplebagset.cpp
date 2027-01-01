/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "audio/samplebagset.h"

#include "_deploymentconfig.h"
#include "_mixfile.h"
#include "_pk.h"
#include "ccfile.h"
#include "deploymentconfig.h"
#include "dbgprint.h"
#include "data.h"
#include "mixfile.h"
#include "startuptrace.h"
#include "strutil.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

SampleBagSetClass::SampleBagSetClass(void) = default;
SampleBagSetClass::~SampleBagSetClass(void) = default;


// A WAV that is not a file of its own is looked up in AUDIO.IDX and read from AUDIO.BAG,
// so a loose or archived WAV replaces the bag's sample of the same name. As in Ares,
// AUDIO01.IDX to AUDIO99.IDX are read after it, each with the bag of its own number,
// and a sample in a later index replaces one of the same name in an earlier one.
bool SampleBagSetClass::Read_From_Bag(char const * filename, std::vector<uint8_t> & bytes)
{
	std::string name(filename);
	if (!Ends_With_No_Case(name, ".WAV")) {
		return(false);
	}
	name.resize(name.size() - 4);

	Open_Bags();
	for (auto it = Bags.rbegin(); it != Bags.rend(); ++it) {
		AudioBagClass::EntryType const * entry = it->Index.Find(name.c_str());
		if (entry == nullptr || entry->Size == 0) {
			continue;
		}
		CCFileClass bag(it->BagName.c_str());
		if (!bag.Is_Available() || !bag.Open(FileClass::READ)) {
			return(false);
		}
		// A damaged index can state any size.
		if ((uint64_t)entry->Offset + entry->Size > (uint64_t)std::max(bag.Size(), 0)) {
			DebugString("Audio: %s states a sample past the end of %s\n", name.c_str(), it->BagName.c_str());
			bag.Close();
			return(false);
		}
		std::vector<uint8_t> data(entry->Size);
		bag.Seek((int)entry->Offset, SEEK_SET);
		bool const ok = bag.Read(data.data(), (int)entry->Size) == (int)entry->Size;
		bag.Close();
		if (ok) {
			bytes = AudioBagClass::Make_Wav(*entry, data.data(), data.size());
		}
		return(ok);
	}
	return(Read_From_Ra2_Bag(name, bytes));
}


// Red Alert 2's missions speak announcer lines whose samples are in its own sample archive, AUDIO.MIX, as loose WAV
// members or in its AUDIO.IDX and AUDIO.BAG. The game mounts only AUDIOMD.MIX when it has it, so that archive is
// opened here, on the first sample nothing else holds, and read by member name, since the mounted archive has members of
// the same names.
bool SampleBagSetClass::Read_From_Ra2_Bag(std::string const & name, std::vector<uint8_t> & bytes)
{
	Open_Ra2_Bag();
	if (Ra2Mix == nullptr) {
		return(false);
	}

	if (Ra2Mix->Read_Member((name + ".WAV").c_str(), bytes) && !bytes.empty()) {
		return(true);
	}
	AudioBagClass::EntryType const * entry = Ra2Index.Find(name.c_str());
	if (entry == nullptr || entry->Size == 0) {
		return(false);
	}
	std::vector<unsigned char> data;
	if (!Ra2Mix->Read_Member("AUDIO.BAG", data, (int)entry->Offset, (int)entry->Size)) {
		return(false);
	}
	bytes = AudioBagClass::Make_Wav(*entry, data.data(), data.size());
	return(true);
}


void SampleBagSetClass::Open_Bags(void)
{
	if (BagTried) {
		return;
	}
	BagTried = true;
	for (int number = 0; number <= 99; number++) {
		char stem[16];
		if (number == 0) {
			std::snprintf(stem, sizeof(stem), "AUDIO");
		} else {
			std::snprintf(stem, sizeof(stem), "AUDIO%02d", number);
		}
		CCFileClass index((std::string(stem) + ".IDX").c_str());
		if (!index.Is_Available()) {
			continue;
		}
		StartupSpanClass span("audio index %s.IDX", stem);
		BagFileType bag;
		bag.BagName = std::string(stem) + ".BAG";
		std::vector<uint8_t> data;
		if (Read_File_Bytes(index, data)) {
			bag.Index.Load_Index(data.data(), data.size());
		}
		DebugString("Audio: %s.IDX lists %d samples\n", stem, bag.Index.Count());
		if (bag.Index.Count() > 0) {
			Bags.push_back(std::move(bag));
		}
	}
}


void SampleBagSetClass::Open_Ra2_Bag(void)
{
	if (Ra2Tried) {
		return;
	}
	Ra2Tried = true;
	CCFileClass probe(DeploymentConfig.RA2AudioFile.c_str());
	if (!DeploymentConfig.RA2AudioFile.empty() && probe.Is_Available()
		&& (AudioMix == NULL || _stricmp(AudioMix->Filename, probe.File_Name()) != 0)) {
		Ra2Mix.reset(new MixFileClass(DeploymentConfig.RA2AudioFile.c_str(), &FastKey));
		std::vector<unsigned char> index;
		if (Ra2Mix->Read_Member("AUDIO.IDX", index)) {
			Ra2Index.Load_Index(index.data(), index.size());
		}
	}
}


bool SampleBagSetClass::Has(char const * filename)
{
	std::string name(filename);
	if (!Ends_With_No_Case(name, ".WAV")) {
		return(false);
	}
	name.resize(name.size() - 4);

	auto const lists = [&](AudioBagClass const & index) {
		AudioBagClass::EntryType const * const entry = index.Find(name.c_str());
		return(entry != nullptr && entry->Size != 0);
	};
	Open_Bags();
	if (std::any_of(Bags.begin(), Bags.end(), [&](BagFileType const & bag) {return(lists(bag.Index));})) {
		return(true);
	}
	Open_Ra2_Bag();
	std::vector<uint8_t> bytes;
	return(Ra2Mix != nullptr && (lists(Ra2Index) || Ra2Mix->Read_Member((name + ".WAV").c_str(), bytes)));
}
