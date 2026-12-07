/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Pins the Unicode font reader against fonts built in memory: the header, the character table,
// glyph lookup, and the damaged images it must refuse.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "bitfont.h"
#include "glyphfallback.h"
#include "glyphtruetype.h"

namespace {

int Failures = 0;


void Check(bool condition, char const * what)
{
	std::printf("%-76s %s\n", what, condition ? "ok" : "FAILED");

	if (!condition) {
		Failures++;
	}
}


void Put_Int(std::vector<unsigned char> & out, std::int32_t value)
{
	unsigned char bytes[4];
	std::memcpy(bytes, &value, 4);
	out.insert(out.end(), bytes, bytes + 4);
}


// A font of 'count' glyphs, 8 pixels wide and 3 rows tall, with glyph n (1-based) mapped from
// the code point in 'codes'. Each glyph's width byte is n + 2 and its rows are all n.
std::vector<unsigned char> Build(std::vector<std::uint16_t> const & codes, bool magic = true)
{
	int const stride = 1;
	int const height = 3;
	int const glyphsize = 1 + stride * height;
	int const count = (int)codes.size();

	std::vector<unsigned char> out;
	out.insert(out.end(), {'f', 'o', 'n', magic ? (unsigned char)'T' : (unsigned char)'X'});
	Put_Int(out, 8);
	Put_Int(out, stride);
	Put_Int(out, height);
	Put_Int(out, height);
	Put_Int(out, count);
	Put_Int(out, glyphsize);

	std::vector<std::uint16_t> table(0x10000, 0);
	for (int index = 0; index < count; index++) {
		table[codes[index]] = (std::uint16_t)(index + 1);
	}
	for (std::uint16_t entry : table) {
		out.push_back((unsigned char)(entry & 0xFF));
		out.push_back((unsigned char)(entry >> 8));
	}

	for (int index = 0; index < count; index++) {
		out.push_back((unsigned char)(index + 3));
		for (int row = 0; row < height; row++) {
			out.push_back((unsigned char)(index + 1));
		}
	}
	return(out);
}


// Every run of set pixels in columns first to last - 1, found one column at a time.
std::vector<std::pair<int, int>> Reference_Runs(unsigned char const * bits, int first, int last)
{
	std::vector<std::pair<int, int>> runs;
	int start = -1;
	for (int column = first; column <= last; column++) {
		bool const set = column < last && (bits[column >> 3] & (0x80 >> (column & 7))) != 0;
		if (set && start < 0) {
			start = column;
		} else if (!set && start >= 0) {
			runs.push_back({start, column});
			start = -1;
		}
	}
	return(runs);
}


// For_Each_Glyph_Run finds the same runs as a column-by-column walk, for every clip of a set of rows.
bool Glyph_Runs_Match(void)
{
	std::uint32_t seed = 12345;
	auto next = [&seed]() {seed = seed * 1103515245 + 12345; return((seed >> 16) & 0xFF);};
	for (int trial = 0; trial < 400; trial++) {
		unsigned char bits[3];
		for (unsigned char & byte : bits) {
			int const kind = next() % 4;
			byte = kind == 0 ? 0x00 : kind == 1 ? 0xFF : (unsigned char)next();
		}
		for (int first = 0; first <= 24; first++) {
			for (int last = first; last <= 24; last++) {
				std::vector<std::pair<int, int>> runs;
				For_Each_Glyph_Run(bits, first, last, [&runs](int start, int end) {runs.push_back({start, end});});
				if (runs != Reference_Runs(bits, first, last)) {
					return(false);
				}
			}
		}
	}
	return(true);
}



// A source that has glyphs for a set of characters, each 6 wide and as tall as the cell with every row 0xFC, and counts its calls.
class TableSource : public GlyphSource
{
	public:
		explicit TableSource(std::vector<char32_t> codes, int * calls) : Codes(std::move(codes)), Calls(calls) {}

		virtual bool Render(char32_t code, int height, FallbackGlyph & glyph) override
		{
			(*Calls)++;
			for (char32_t known : Codes) {
				if (known == code) {
					glyph.Stride = 1;
					glyph.Bytes.assign(1 + height, 0xFC);
					glyph.Bytes[0] = 6;
					return(true);
				}
			}
			return(false);
		}

	private:
		std::vector<char32_t> Codes;
		int * Calls;
};


// A face's glyph drawn at a cell height: sized as the cell, the width byte first, and with ink inside it.
bool Face_Glyph_Is_Sound(char const * file, char32_t code, bool show)
{
	std::string const path = System_Font_File_Path(file);
	if (path.empty()) {
		std::printf("%-76s skipped, %s is not installed\n", "a system face draws a glyph at the cell height", file);
		return(true);
	}

	TrueTypeGlyphSource source({{path, 0}});
	FallbackGlyph glyph;
	int const height = 16;
	if (!source.Render(code, height, glyph)) {
		return(false);
	}
	int const width = glyph.Bytes[0];
	if (width < 4 || glyph.Stride != (width + 7) / 8 || glyph.Bytes.size() != 1 + (std::size_t)glyph.Stride * height) {
		return(false);
	}
	int ink = 0;
	for (int row = 0; row < height; row++) {
		for (int column = 0; column < width; column++) {
			bool const set = (glyph.Bytes[1 + row * glyph.Stride + (column >> 3)] & (0x80 >> (column & 7))) != 0;
			ink += set ? 1 : 0;
			if (show) {
				std::printf("%c", set ? '#' : '.');
			}
		}
		if (show) {
			std::printf("\n");
		}
	}
	return(ink > 10 && ink < width * height * 3 / 4);
}


void Test_Fallback(void)
{
	std::vector<unsigned char> image = Build({'A', '?'});
	std::shared_ptr<BitFontData const> font = BitFontData::Parse(image.data(), image.size());
	int calls = 0;
	GlyphFallbackClass fallback(3, std::make_unique<TableSource>(std::vector<char32_t>{0x4E2D, 0x0416, 'A'}, &calls));

	ResolvedGlyph own = Resolve_Glyph(*font, &fallback, 'A');
	Check(own.Origin == GlyphOrigin::Original && own.Bytes == font->Glyph('A') && calls == 0, "a character the font has keeps its glyph and asks nothing of the fallback");

	ResolvedGlyph han = Resolve_Glyph(*font, &fallback, 0x4E2D);
	Check(han.Origin == GlyphOrigin::Fallback && han.Bytes != nullptr && han.Bytes[0] == 6 && han.Stride == 1, "a character the font lacks is drawn from the fallback");

	Resolve_Glyph(*font, &fallback, 0x4E2D);
	ResolvedGlyph again = Resolve_Glyph(*font, &fallback, 0x4E2D);
	Check(again.Bytes == han.Bytes && calls == 1, "a fallback glyph is drawn once and keeps its address");

	ResolvedGlyph none = Resolve_Glyph(*font, &fallback, 0x0E01);
	Check(none.Origin == GlyphOrigin::Question && none.Bytes == font->Glyph('?'), "a character nothing has takes the font's question mark");

	Resolve_Glyph(*font, &fallback, 0x0E01);
	Check(calls == 2, "a character the fallback lacks is not asked for again");
	Check(fallback.Cached_Count() == 1, "only the glyphs that exist count as cached");

	ResolvedGlyph off = Resolve_Glyph(*font, nullptr, 0x4E2D);
	Check(off.Origin == GlyphOrigin::Question, "without a fallback a missing character is a question mark, as before");

	std::vector<unsigned char> bare = Build({'A'});
	std::shared_ptr<BitFontData const> noquestion = BitFontData::Parse(bare.data(), bare.size());
	Check(Resolve_Glyph(*noquestion, nullptr, 0x4E2D).Origin == GlyphOrigin::None, "a font with no question mark draws nothing for a missing character");

	Check(Face_Glyph_Is_Sound("arial.ttf", 0x0416, false), "arial.ttf draws a Cyrillic letter at the cell height");
	Check(Face_Glyph_Is_Sound("msyh.ttc", 0x4E2D, true), "msyh.ttc draws a Han character at the cell height");

	TrueTypeGlyphSource nothing({});
	FallbackGlyph glyph;
	Check(!nothing.Render(0x4E2D, 16, glyph), "a source with no faces has no glyph");
}

}


int main()
{
	Check(Glyph_Runs_Match(), "glyph runs match a pixel by pixel walk for every clip");

	std::vector<unsigned char> image = Build({'A', '?', 0x0416});
	std::shared_ptr<BitFontData const> font = BitFontData::Parse(image.data(), image.size());
	Check(font != nullptr, "a complete fonT image parses");

	if (font != nullptr) {
		Check(font->Height() == 3, "the height comes from the header");
		Check(font->Max_Width() == 8, "the maximum width comes from the header");

		unsigned char const * a = font->Glyph('A');
		Check(a != nullptr && a[0] == 3 && a[1] == 1, "the first glyph is found through the table");

		unsigned char const * zhe = font->Glyph(0x0416);
		Check(zhe != nullptr && zhe[0] == 5 && zhe[3] == 3, "a Cyrillic code point finds its glyph");

		Check(font->Glyph('B') == nullptr, "a code point the table leaves at 0 has no glyph");
		Check(font->Glyph(0x10000) == nullptr, "a code point past the table has no glyph");
	}

	std::vector<unsigned char> wrong = Build({'A'}, false);
	Check(BitFontData::Parse(wrong.data(), wrong.size()) == nullptr, "another magic is refused");

	std::vector<unsigned char> cut = Build({'A', 'B'});
	cut.resize(cut.size() - 1);
	Check(BitFontData::Parse(cut.data(), cut.size()) == nullptr, "an image missing glyph bytes is refused");

	Check(BitFontData::Parse(image.data(), 20) == nullptr, "an image shorter than its header is refused");

	// A table entry past the glyph count must not reach outside the glyph data.
	std::vector<unsigned char> overrun = Build({'A'});
	std::uint16_t const bad = 7;
	std::memcpy(&overrun[28 + 'Z' * 2], &bad, 2);
	std::shared_ptr<BitFontData const> guarded = BitFontData::Parse(overrun.data(), overrun.size());
	Check(guarded != nullptr && guarded->Glyph('Z') == nullptr, "a table entry past the last glyph reads as missing");

	Test_Fallback();

	std::printf("%s\n", Failures == 0 ? "All checks passed." : "Some checks FAILED.");
	return(Failures == 0 ? 0 : 1);
}
