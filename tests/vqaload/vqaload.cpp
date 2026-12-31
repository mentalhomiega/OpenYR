/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Opens small VQA movies made here, whose chunks state more than the buffers hold, and checks that the loader refuses them
// without writing outside its memory.

#include "always.h"

#include "vqaplay.h"
#include "vqaplayp.h"

#include "audio/audiomovie.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

// The movies made here have no sound, so the player's calls to the audio engine do nothing.
long __cdecl Lock_Audio_Handler(void) { return(0); }
long __cdecl Unlock_Audio_Handler(void) { return(0); }

// In a Debug build the player notes its pauses in the debug log.
void __cdecl DebugString(char const *, ...) {}


namespace
{

int Failures = 0;

// The loader fills this many frame buffers as a movie opens.
constexpr int FRAMES = 2;

void Check(bool passed, char const * what)
{
	if (!passed) {
		Failures++;
	}
	std::printf("%s: %s\n", passed ? "ok" : "FAILED", what);
}


// Every block the player allocates has a guard on both sides of it.
constexpr std::size_t GUARD = 4096;
constexpr unsigned char GUARD_BYTE = 0xA5;
std::map<void *, std::vector<unsigned char>> Blocks;
bool GuardsWhole = true;

void Check_Guards(std::vector<unsigned char> const & block)
{
	for (std::size_t index = 0; index < GUARD; index++) {
		GuardsWhole = GuardsWhole && block[index] == GUARD_BYTE && block[block.size() - 1 - index] == GUARD_BYTE;
	}
}


intptr_t __cdecl Memory_Handler(VQAHandle *, long action, void * buffer, long nbytes)
{
	if (action == VQAMEM_ALLOC) {
		std::vector<unsigned char> block(nbytes + 2 * GUARD, GUARD_BYTE);
		void * const memory = block.data() + GUARD;
		Blocks.emplace(memory, std::move(block));
		return((intptr_t)memory);
	}
	if (action == VQAMEM_FREE) {
		auto found = Blocks.find(buffer);
		if (found != Blocks.end()) {
			Check_Guards(found->second);
			Blocks.erase(found);
		}
	}
	return(0);
}


std::vector<unsigned char> Movie;
std::size_t Position = 0;

intptr_t __cdecl Stream_Handler(VQAHandle *, long action, void * buffer, long nbytes)
{
	switch (action) {
		case VQACMD_READ:
			if (nbytes < 0 || Position + (std::size_t)nbytes > Movie.size()) {
				return(1);
			}
			std::memcpy(buffer, Movie.data() + Position, nbytes);
			Position += nbytes;
			return(0);

		case VQACMD_SEEK:
			Position = ((intptr_t)buffer == SEEK_CUR ? Position : 0) + nbytes;
			return(Position > Movie.size());

		default:
			return(0);
	}
}


unsigned long __cdecl Timer(VQAHandle *)
{
	return(0);
}


void Append(std::vector<unsigned char> & to, void const * data, std::size_t size)
{
	unsigned char const * bytes = (unsigned char const *)data;
	to.insert(to.end(), bytes, bytes + size);
}


void Append_Chunk(std::vector<unsigned char> & to, char const * id, std::vector<unsigned char> const & payload)
{
	unsigned char const size[4] = {(unsigned char)(payload.size() >> 24), (unsigned char)(payload.size() >> 16), (unsigned char)(payload.size() >> 8), (unsigned char)payload.size()};
	Append(to, id, 4);
	Append(to, size, 4);
	Append(to, payload.data(), payload.size());
	if (payload.size() & 1) {
		to.push_back(0);
	}
}


VQAHeader Plain_Header(void)
{
	VQAHeader header;
	std::memset(&header, 0, sizeof(header));
	header.Version = 2;
	header.Frames = FRAMES;
	header.ImageWidth = 32;
	header.ImageHeight = 16;
	header.BlockWidth = 4;
	header.BlockHeight = 2;
	header.FPS = 15;
	header.Groupsize = 1;
	header.CBentries = 256;
	header.ColorMode = 1;
	return(header);
}


// A movie whose every frame holds the given chunk after a codebook that fits.
void Make_Movie(VQAHeader const & header, char const * id, std::vector<unsigned char> const & payload)
{
	std::vector<unsigned char> frame;
	Append_Chunk(frame, "CBF0", std::vector<unsigned char>(256 * 8 * 2, 7));
	Append_Chunk(frame, id, payload);

	std::vector<unsigned char> body;
	Append(body, "WVQA", 4);
	std::vector<unsigned char> head;
	Append(head, &header, sizeof(header));
	Append_Chunk(body, "VQHD", head);
	Append_Chunk(body, "FINF", std::vector<unsigned char>(FRAMES * 4, 0));
	for (int index = 0; index < FRAMES; index++) {
		Append_Chunk(body, "VQFR", frame);
	}

	Movie.clear();
	Append_Chunk(Movie, "FORM", body);
	Position = 0;
	GuardsWhole = true;
}


// Opens the movie made last, closes it when it opened and returns what the open said.
long Open_Movie(void)
{
	VQAConfig config;
	VQA_DefaultConfig(&config);
	unsigned char image = 0;
	config.ImageBuf = &image;
	config.ImageWidth = -1;
	config.ImageHeight = -1;
	config.X1 = 0;
	config.Y1 = 0;
	config.StreamHandler = Stream_Handler;
	config.MemoryHandler = Memory_Handler;
	config.TimerCallback = Timer;
	config.RefreshRate = 60;
	config.AudioHandler = NULL;
	config.OptionFlags = VQAOPTF_PALOFF;
	config.FrameRate = -1;
	config.DrawRate = -1;
	config.NumFrameBufs = FRAMES;
	config.NumCBBufs = -1;

	VQAHandle * movie = NULL;
	long const result = VQA_Open("test.vqa", &config, &movie);
	if (result == VQAERR_NONE) {
		VQA_Close(movie);
	}
	for (auto const & block : Blocks) {
		Check_Guards(block.second);
	}
	Blocks.clear();
	return(result);
}

}


int main(void)
{
	std::size_t const pointers = (32 / 4) * (16 / 2) * 2;
	Make_Movie(Plain_Header(), "VPT0", std::vector<unsigned char>(pointers, 1));
	Check(Open_Movie() == VQAERR_NONE && GuardsWhole, "a sound movie opens");

	for (char const * id : {"VPT0", "VPTZ", "CPL0", "CPLZ", "CBF0", "CBFZ", "CBP0", "CBPZ"}) {
		Make_Movie(Plain_Header(), id, std::vector<unsigned char>(9000, 0x3C));
		long const result = Open_Movie();
		char what[96];
		std::snprintf(what, sizeof(what), "a %s chunk larger than its buffer is refused", id);
		Check(result != VQAERR_NONE, what);
		std::snprintf(what, sizeof(what), "and %s writes nothing outside the player's memory", id);
		Check(GuardsWhole, what);
	}

	VQAHeader header = Plain_Header();
	header.FPS = 0;
	Make_Movie(header, "VPT0", std::vector<unsigned char>(pointers, 1));
	Check(Open_Movie() != VQAERR_NONE, "a movie without a frame rate does not open");
	header = Plain_Header();
	header.BlockWidth = 0;
	Make_Movie(header, "VPT0", std::vector<unsigned char>(pointers, 1));
	Check(Open_Movie() != VQAERR_NONE, "a movie without a block size does not open");
	header = Plain_Header();
	header.Groupsize = 0;
	Make_Movie(header, "VPT0", std::vector<unsigned char>(pointers, 1));
	Check(Open_Movie() != VQAERR_NONE, "a movie without a codebook group does not open");

	std::printf("%d failed\n", Failures);
	return(Failures == 0 ? 0 : 1);
}
