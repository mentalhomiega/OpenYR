/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/rml/rmlfontfallback.h"

#include <RmlUi/Core.h>
#include <fstream>
#include <iterator>


// Segoe UI comes first because it is small and covers Cyrillic, Greek and Hebrew. The CJK faces
// follow in the order a shared Han character takes its shape from: Chinese, then Japanese, then
// Korean. Kana and Hangul are found in the face that has them.
std::vector<UIFallbackFace> const & UI_Fallback_Faces(void)
{
	static std::vector<UIFallbackFace> const faces = {
		{"segoeui.ttf", 0, "Cyrillic, Greek, Hebrew, Arabic"},
		{"msyh.ttc", 0, "Chinese"},
		{"YuGothR.ttc", 0, "Japanese"},
		{"malgun.ttf", 0, "Korean"},
	};
	return(faces);
}


std::vector<UILoadedFallback> UI_Load_Fallback_Fonts(std::function<std::string(char const *)> const & find, std::vector<std::vector<unsigned char>> & data)
{
	std::vector<UILoadedFallback> loaded;

	// Each face's bytes stay in their own vector, so the address RmlUi holds survives later growth.
	data.reserve(data.size() + UI_Fallback_Faces().size());

	for (UIFallbackFace const & face : UI_Fallback_Faces()) {
		std::string path = find(face.File);
		if (path.empty()) {
			continue;
		}

		std::ifstream file(path, std::ios::binary);
		std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		if (bytes.empty()) {
			continue;
		}

		data.push_back(std::move(bytes));
		std::vector<unsigned char> const & kept = data.back();
		if (Rml::LoadFontFace(Rml::Span<const Rml::byte>(kept.data(), kept.size()), face.File, Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Auto, true, face.Index)) {
			loaded.push_back({face.File, face.Script});
		} else {
			data.pop_back();
		}
	}

	return(loaded);
}
