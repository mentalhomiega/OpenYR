/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "glyphfallback.h"

#include "bitfont.h"


GlyphFallbackClass::GlyphFallbackClass(int height, std::unique_ptr<GlyphSource> source) :
	FontHeight(height),
	Source(std::move(source))
{
}


/// <summary>
/// Fetches the fallback glyph of a character, drawing it the first time it is asked for.
/// </summary>
/// <returns>The glyph, or NULL when the source has none for the character.</returns>
FallbackGlyph const * GlyphFallbackClass::Find(char32_t code)
{
	std::lock_guard<std::mutex> guard(Lock);

	auto const found = Cache.find(code);
	if (found != Cache.end()) {
		return(found->second.get());
	}

	std::unique_ptr<FallbackGlyph> glyph = std::make_unique<FallbackGlyph>();
	if (Source == nullptr || !Source->Render(code, FontHeight, *glyph) || glyph->Bytes.empty()) {
		glyph.reset();
	}
	return(Cache.emplace(code, std::move(glyph)).first->second.get());
}


int GlyphFallbackClass::Cached_Count(void) const
{
	std::lock_guard<std::mutex> guard(Lock);
	int count = 0;
	for (auto const & entry : Cache) {
		count += entry.second != nullptr ? 1 : 0;
	}
	return(count);
}


char const * Glyph_Origin_Name(GlyphOrigin origin)
{
	switch (origin) {
		case GlyphOrigin::Original: return("original");
		case GlyphOrigin::Fallback: return("fallback");
		case GlyphOrigin::Question: return("question");
		default: return("none");
	}
}


ResolvedGlyph Resolve_Glyph(BitFontData const & font, GlyphFallbackClass * fallback, char32_t code)
{
	ResolvedGlyph resolved;

	resolved.Bytes = font.Glyph(code);
	resolved.Stride = font.Row_Stride();
	if (resolved.Bytes != nullptr) {
		resolved.Origin = GlyphOrigin::Original;
		return(resolved);
	}

	if (fallback != nullptr) {
		FallbackGlyph const * glyph = fallback->Find(code);
		if (glyph != nullptr) {
			resolved.Bytes = glyph->Bytes.data();
			resolved.Stride = glyph->Stride;
			resolved.Origin = GlyphOrigin::Fallback;
			return(resolved);
		}
	}

	resolved.Bytes = font.Glyph('?');
	resolved.Stride = font.Row_Stride();
	resolved.Origin = resolved.Bytes != nullptr ? GlyphOrigin::Question : GlyphOrigin::None;
	return(resolved);
}
