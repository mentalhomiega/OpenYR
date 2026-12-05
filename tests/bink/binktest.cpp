/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks the Bink 1 decoder: the bit reader and Huffman tables, the audio transforms against their
// definitions, a small movie built here (plane fills, a sound track and the colour conversion), and,
// when OPENYR_TEST_MOVIES names a folder holding EA_WWLOGO.BIK from Yuri's Revenge, every frame and
// the sound of that movie against hashes of BINKW32.DLL's pictures and our sound. Without that folder
// the last check is skipped.

#include "bink/binkaudio.h"
#include "bink/binkbits.h"
#include "bink/binkdata.h"
#include "bink/binkfft.h"
#include "bink/binkfile.h"
#include "bink/binkrgb.h"
#include "bink/binkvideo.h"
#include "fnv.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

int Failures = 0;
int Checked = 0;


void Check(bool condition, char const * what)
{
	Checked++;
	if (!condition) {
		Failures++;
		std::printf("FAIL: %s\n", what);
	}
}


// Writes bits least significant first, as Bink reads them.
class BitWriter
{
	public:
		void Put(unsigned value, int count)
		{
			for (int i = 0; i < count; i++) {
				if (Bit == 0) {
					Bytes.push_back(0);
				}
				if ((value >> i) & 1) {
					Bytes.back() |= (std::uint8_t)(1 << Bit);
				}
				Bit = (Bit + 1) & 7;
			}
		}

		void Align_32(void)
		{
			while (Bit != 0 || (Bytes.size() & 3) != 0) {
				Put(0, 1);
			}
		}

		std::vector<std::uint8_t> Bytes;

	private:
		int Bit = 0;
};


void Put_U32(std::vector<std::uint8_t> & out, std::uint32_t value)
{
	for (int i = 0; i < 4; i++) {
		out.push_back((std::uint8_t)(value >> (8 * i)));
	}
}


void Check_Bit_Reader(void)
{
	std::uint8_t data[4 + BINK_BIT_PADDING] = {0xB5, 0x3C, 0xFF, 0x01};
	BinkBitReaderClass bits(data, 4);
	Check(bits.Bits(1) == 1, "bits: first bit is the lowest bit of the first byte");
	Check(bits.Bits(3) == 2, "bits: the next three bits");
	Check(bits.Bits(8) == 0xCB, "bits: a read across a byte boundary");
	Check(bits.Bits_Left() == 20, "bits: bits left");
	bits.Align_32();
	Check(bits.Bits_Left() == 0, "bits: aligned to 32 bits at the end");
	Check(bits.Bits(16) == 0, "bits: reads past the end give zeros");
	Check(bits.Bits_Left() == -8, "bits: the position stops 8 bits past the end");
}


void Check_Trees(void)
{
	bool all = true;
	for (int tree = 0; tree < 16; tree++) {
		BinkVlcClass vlc;
		vlc.Build(bink_tree_bits[tree], bink_tree_lens[tree], 16);
		BitWriter writer;
		for (int symbol = 0; symbol < 16; symbol++) {
			writer.Put(bink_tree_bits[tree][symbol], bink_tree_lens[tree][symbol]);
		}
		std::vector<std::uint8_t> bytes = writer.Bytes;
		std::size_t const size = bytes.size();
		bytes.resize(size + BINK_BIT_PADDING, 0);
		BinkBitReaderClass bits(bytes.data(), size);
		for (int symbol = 0; symbol < 16; symbol++) {
			all = all && vlc.Read(bits) == symbol;
		}
	}
	Check(all, "trees: every code word of the 16 Bink trees reads back as its symbol");
}


void Check_Transforms(void)
{
	constexpr double PI = 3.14159265358979323846;
	int const n = 64;
	std::vector<float> coefficients(n);
	for (int i = 0; i < n; i++) {
		coefficients[i] = (float)std::sin(i * 1.7 + 0.3) * (float)(1 + i % 5);
	}

	BinkTransformClass transform;
	Check(transform.Init(n), "transform: size 64 is accepted");
	Check(!transform.Init(48), "transform: a size that is not a power of two is refused");
	transform.Init(n);

	std::vector<float> rdft = coefficients;
	transform.Inverse_Rdft(rdft.data());
	double worst = 0;
	for (int t = 0; t < n; t++) {
		double sum = 0.5 * coefficients[0] + 0.5 * coefficients[1] * ((t & 1) ? -1 : 1);
		for (int k = 1; k < n / 2; k++) {
			double const angle = 2 * PI * k * t / n;
			sum += coefficients[2 * k] * std::cos(angle) + coefficients[2 * k + 1] * std::sin(angle);
		}
		worst = std::max(worst, std::fabs(sum - rdft[t]));
	}
	Check(worst < 1e-4, "transform: the inverse real DFT matches its definition");

	std::vector<float> dct = coefficients;
	transform.Inverse_Dct(dct.data());
	worst = 0;
	for (int t = 0; t < n; t++) {
		double sum = 0.5 * coefficients[0];
		for (int k = 1; k < n; k++) {
			sum += coefficients[k] * std::cos(PI * k * (t + 0.5) / n);
		}
		worst = std::max(worst, std::fabs(2.0 / n * sum - dct[t]));
	}
	Check(worst < 1e-5, "transform: the DCT-III matches its definition");
}


// A 'BIKk' movie of 18x10 pixels and two frames whose planes are each one fill value, with a mono
// 22050 Hz sound track whose blocks hold only the DC and highest terms.
std::vector<std::uint8_t> Build_Movie(void)
{
	std::vector<std::vector<std::uint8_t>> frames;
	// Planes in stream order: Y, then V, then U.
	std::uint8_t const fills[2][3] = {{93, 227, 102}, {16, 128, 128}};
	for (int frame = 0; frame < 2; frame++) {
		BitWriter audio;
		audio.Put(1920 * 2, 32);
		for (int block = 0; block < 2; block++) {
			// 2^18 * 2^(23-23) times the root 2 / (sqrt(1024) * 32768) is 0.5.
			audio.Put(23, 5);
			audio.Put(1u << 18, 23);
			audio.Put(0, 1);
			audio.Put(23, 5);
			audio.Put(1u << 18, 23);
			audio.Put(0, 1);
			for (int band = 0; band < 23; band++) {
				audio.Put(0, 8);
			}
			for (int i = 2; i < 1024; i += 8) {
				audio.Put(0, 1);
				audio.Put(0, 4);
			}
			audio.Align_32();
		}

		BitWriter video;
		video.Put(0, 32);
		for (int plane = 0; plane < 3; plane++) {
			video.Put(1, 1);
			video.Put(fills[frame][plane], 8);
			video.Align_32();
		}

		std::vector<std::uint8_t> packet;
		Put_U32(packet, (std::uint32_t)audio.Bytes.size());
		packet.insert(packet.end(), audio.Bytes.begin(), audio.Bytes.end());
		packet.insert(packet.end(), video.Bytes.begin(), video.Bytes.end());
		frames.push_back(packet);
	}

	std::vector<std::uint8_t> file = {'B', 'I', 'K', 'k'};
	std::size_t const header = 48 + 12 + 4 * (frames.size() + 1);
	std::size_t total = header;
	for (auto const & frame : frames) {
		total += frame.size();
	}
	Put_U32(file, (std::uint32_t)(total - 8));
	Put_U32(file, (std::uint32_t)frames.size());
	Put_U32(file, (std::uint32_t)frames[0].size());
	Put_U32(file, (std::uint32_t)frames.size());
	Put_U32(file, 18);
	Put_U32(file, 10);
	Put_U32(file, 15);
	Put_U32(file, 1);
	Put_U32(file, 0);
	Put_U32(file, 1);
	Put_U32(file, 0);           // the field only revision 'k' has
	Put_U32(file, 1920 * 2);
	file.push_back(0x22);       // 22050 Hz
	file.push_back(0x56);
	file.push_back(0x00);       // 16-bit mono, RDFT
	file.push_back(0x40);
	Put_U32(file, 0);
	std::size_t offset = header;
	for (std::size_t i = 0; i < frames.size(); i++) {
		Put_U32(file, (std::uint32_t)(offset | (i == 0 ? 1 : 0)));
		offset += frames[i].size();
	}
	Put_U32(file, (std::uint32_t)offset);
	for (auto const & frame : frames) {
		file.insert(file.end(), frame.begin(), frame.end());
	}
	return(file);
}


void Check_Built_Movie(void)
{
	BinkFileClass file;
	Check(file.Open(Build_Movie()), "movie: the built movie opens");
	Check(file.Version() == 'k' && file.Width() == 18 && file.Height() == 10 && file.Frame_Count() == 2, "movie: header");
	Check(file.Rate_Numerator() == 15 && file.Rate_Denominator() == 1, "movie: frame rate");
	Check(file.Audio_Track_Count() == 1 && file.Audio_Track(0).Rate == 22050 && file.Audio_Track(0).Channels() == 1, "movie: sound track");

	BinkVideoDecoderClass video;
	video.Open(file);
	Check(video.Decode_Next_Frame() && video.Frame_Shown() == 0, "movie: frame 0 decodes");
	bool filled = true;
	for (int row = 0; row < 10; row++) {
		for (int column = 0; column < 18; column++) {
			filled = filled && video.Plane(BINK_PLANE_Y)[row * video.Stride(BINK_PLANE_Y) + column] == 93;
		}
	}
	for (int row = 0; row < 5; row++) {
		for (int column = 0; column < 9; column++) {
			filled = filled && video.Plane(BINK_PLANE_U)[row * video.Stride(BINK_PLANE_U) + column] == 102;
			filled = filled && video.Plane(BINK_PLANE_V)[row * video.Stride(BINK_PLANE_V) + column] == 227;
		}
	}
	Check(filled, "movie: frame 0 fills its planes");

	// Y 93, U 102, V 227 is (247, 19, 37) in BINKW32.DLL's 32-bit copy.
	std::uint32_t pixels[18 * 10] = {};
	Bink_Copy_Picture(video, 18, 10, pixels, 18 * 4, BINK_PIXELS_XRGB8888);
	Check(pixels[0] == 0xF71325 && pixels[18 * 10 - 1] == 0xF71325, "colour: 32-bit pixel");
	std::uint16_t pixels16[18 * 10] = {};
	Bink_Copy_Picture(video, 18, 10, pixels16, 18 * 2, BINK_PIXELS_565);
	Check(pixels16[0] == ((247 >> 3) << 11 | (19 >> 2) << 5 | (37 >> 3)), "colour: 565 pixel keeps the top bits");
	Bink_Copy_Picture(video, 18, 10, pixels16, 18 * 2, BINK_PIXELS_555);
	Check(pixels16[0] == ((247 >> 3) << 10 | (19 >> 3) << 5 | (37 >> 3)), "colour: 555 pixel keeps the top bits");

	Check(video.Decode_Next_Frame() && video.Frame_Shown() == 1, "movie: frame 1 decodes");
	Bink_Copy_Picture(video, 18, 10, pixels, 18 * 4, BINK_PIXELS_XRGB8888);
	Check(pixels[0] == 0, "colour: luma 16 with neutral chroma is black");
	Check(!video.Decode_Next_Frame(), "movie: no frame after the last");
	video.Rewind();
	Check(video.Decode_Next_Frame() && video.Frame_Shown() == 0, "movie: rewind starts at frame 0");

	// Each block is 0.5/2 + 0.5/2 (-1)^t: 16384 and 0 by turns. The overlap of equal blocks keeps them.
	BinkAudioDecoderClass audio;
	Check(audio.Open(file, 0) && audio.Rate() == 22050 && audio.Channels() == 1, "audio: track opens");
	std::vector<std::int16_t> pcm;
	Check(audio.Decode_Next_Packet(pcm) && audio.Decode_Next_Packet(pcm), "audio: both packets decode");
	Check(!audio.Decode_Next_Packet(pcm), "audio: no packet after the last frame");
	Check(pcm.size() == 4 * 960, "audio: 960 samples a block");
	bool alternating = true;
	for (std::size_t i = 0; i < pcm.size(); i++) {
		alternating = alternating && pcm[i] == ((i & 1) ? 0 : 16384);
	}
	Check(alternating, "audio: block samples and the overlap between blocks");
}


void Check_Damaged_Files(void)
{
	BinkFileClass file;
	Check(!file.Open({}), "damage: an empty file is refused");
	std::vector<std::uint8_t> movie = Build_Movie();
	movie[3] = 'z';
	Check(!file.Open(movie), "damage: an unknown revision is refused");
	movie = Build_Movie();
	movie.resize(70);
	Check(!file.Open(movie), "damage: a file cut inside its index is refused");

	// A video packet of garbage must not read or write outside the decoder's buffers.
	movie = Build_Movie();
	for (std::size_t i = 100; i < movie.size(); i++) {
		movie[i] = (std::uint8_t)(i * 37 + 11);
	}
	if (file.Open(movie)) {
		BinkVideoDecoderClass video;
		video.Open(file);
		for (int frame = 0; frame < file.Frame_Count(); frame++) {
			video.Decode_Next_Frame();
		}
		BinkAudioDecoderClass audio;
		std::vector<std::int16_t> pcm;
		if (audio.Open(file, 0)) {
			while (audio.Decode_Next_Packet(pcm)) {
			}
		}
	}
	Check(true, "damage: garbage packets decode without a crash");
}


std::vector<std::uint8_t> Read_File(std::string const & path)
{
	std::vector<std::uint8_t> bytes;
	FILE * file = std::fopen(path.c_str(), "rb");
	if (file == nullptr) {
		return(bytes);
	}
	std::uint8_t buffer[65536];
	std::size_t got;
	while ((got = std::fread(buffer, 1, sizeof(buffer), file)) > 0) {
		bytes.insert(bytes.end(), buffer, buffer + got);
	}
	std::fclose(file);
	return(bytes);
}


// EA_WWLOGO.BIK from Yuri's Revenge (langmd.mix), as `dumpfile EA_WWLOGO.BIK` in an autotest writes it.
void Check_Game_Movie(void)
{
	char const * folder = std::getenv("OPENYR_TEST_MOVIES");
	std::vector<std::uint8_t> data;
	if (folder != nullptr) {
		data = Read_File(std::string(folder) + "/EA_WWLOGO.BIK");
	}
	if (data.empty()) {
		std::printf("skipped: set OPENYR_TEST_MOVIES to a folder holding EA_WWLOGO.BIK to check a game movie\n");
		return;
	}

	BinkFileClass file;
	Check(file.Open(std::move(data)), "game movie: opens");
	Check(file.Width() == 800 && file.Height() == 600 && file.Frame_Count() == 190, "game movie: 800x600, 190 frames");

	// The hash of all 190 frames in 565, the same for BINKW32.DLL's copies.
	BinkVideoDecoderClass video;
	video.Open(file);
	std::vector<std::uint16_t> pixels(800 * 600);
	std::uint64_t hash = FNV64_BASIS;
	int decoded = 0;
	while (video.Decode_Next_Frame()) {
		Bink_Copy_Picture(video, 800, 600, pixels.data(), 800 * 2, BINK_PIXELS_565);
		hash = Fnv64_Add_Bytes(hash, pixels.data(), pixels.size() * 2);
		decoded++;
	}
	Check(decoded == 190, "game movie: every frame decodes");
	Check(hash == 0xb4c98851101ece12ull, "game movie: the pictures match BINKW32.DLL's");

	BinkAudioDecoderClass audio;
	Check(audio.Open(file, 0) && audio.Rate() == 44100 && audio.Channels() == 2, "game movie: sound track");
	std::vector<std::int16_t> pcm;
	while (audio.Decode_Next_Packet(pcm)) {
	}
	Check(pcm.size() == 558720 * 2, "game movie: sound length");
	std::uint64_t const sound = Fnv64_Add_Bytes(FNV64_BASIS, pcm.data(), pcm.size() * 2);
	// Our sound; BINKW32.DLL's differs by one in about 1 sample of 900.
	Check(sound == 0x9bd6cc0ce5be0dc0ull, "game movie: sound hash");
}

}


int main(void)
{
	Check_Bit_Reader();
	Check_Trees();
	Check_Transforms();
	Check_Built_Movie();
	Check_Damaged_Files();
	Check_Game_Movie();

	std::printf("%d of %d checks passed\n", Checked - Failures, Checked);
	return(Failures == 0 ? 0 : 1);
}
