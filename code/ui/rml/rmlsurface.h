/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

// windowsx.h defines macros with the names of these RmlUi Element methods.
#ifdef GetFirstChild
#undef GetFirstChild
#undef GetNextSibling
#endif

#include <RmlUi/Core/CallbackTexture.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/Geometry.h>
#include <cstdint>
#include <span>
#include <vector>


class UIRmlSurfaceElementClass : public Rml::Element
{
	public:
		RMLUI_RTTI_DeclareWithParent(UIRmlSurfaceElementClass, Rml::Element)

		explicit UIRmlSurfaceElementClass(Rml::String const & tag);
		virtual ~UIRmlSurfaceElementClass(void) override;
		void Set_Image(int width, int height, std::vector<std::uint8_t> pixels);

		// Changes rows first to end of the picture Set_Image gave, taking them from pixels, the whole picture in the same size.
		// In a stretched picture the renderer changes those rows of its texture in place, with no new texture and no new
		// geometry; otherwise, or when the size differs, this is Set_Image.
		void Update_Rows(int width, int height, std::span<std::uint8_t const> pixels, int first, int end);

		// Draws the picture at its own size stretched over the whole content box, so the renderer's sampling magnifies it,
		// instead of a copy scaled to fit the box on the processor. For a picture that changes often.
		void Set_Stretched(bool stretched);

	protected:
		virtual void OnRender(void) override;
		virtual void OnResize(void) override;

	private:
		void Generate_Geometry(void);
		bool Make_Streamed_Texture(Rml::CallbackTextureInterface const & interface);
		int Wanted_Magnification(float box_width, float box_height) const;

		int Width;
		int Height;
		int DrawnWidth;
		int DrawnHeight;
		std::uint32_t StreamId = 0;
		int Magnify = 1;	// The whole multiple of its pixels a stretched picture's texture is made at.
		std::vector<std::uint8_t> Pixels;
		bool Stretched = false;
		Rml::CallbackTexture Picture;
		Rml::Geometry Shape;
		bool Dirty;
};


void UI_Register_Surface_Element(void);
void UI_Unregister_Surface_Element(void);
