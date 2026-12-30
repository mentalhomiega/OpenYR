/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once


enum BgfxViewType : unsigned short
{
	// The GPU map passes run first so that the present in the same frame draws their result.
	// The tile layer's recorded draws go into its targets before the passes read them. A blit that reads the colour
	// under it starts the next of these views.
	VIEW_MAPLAYER,
	VIEW_MAPLAYER_LAST = VIEW_MAPLAYER + 31,
	// Copies the tile layer's targets into one picture for the layercheck step.
	VIEW_MAPLAYERREAD,
	VIEW_MAPSHADOW,
	VIEW_MAPDRAW,
	// Each blit of a map pass that reads the picture under it continues the drawing in the next of these views.
	VIEW_MAPWAVE,
	VIEW_MAPWAVE_LAST = VIEW_MAPWAVE + 127,
	// Builds the emissive plane of a pass that listed its plane writes.
	VIEW_MAPPLANE,
	// Builds the emissive mask of a pass with GPU voxels from the plane and the voxel parts.
	VIEW_MAPMASK,
	// Puts the map layer and the frame together at the frame's size (Submit_Joined_Frame).
	VIEW_JOIN,
	VIEW_PRESCALE,
	VIEW_PRESENT,
	VIEW_UI,
	VIEW_DEV,
	VIEW_MASK,
	// Zeroes the emissive mask under what the overlay draws, in the mask target and after the scene masks.
	VIEW_MASK_UI,
	VIEW_MASK_DEV,
	// The autotest probe: shows the finished mask target as the picture, over the overlays.
	VIEW_MASK_SHOW,
	VIEW_COMPOSITE,
	VIEW_SHOT,
	VIEW_READBACK,
	VIEW_MAPREAD,
};


// Destroys a valid handle and resets it to invalid. An invalid handle is left as it is.
// Include <bgfx/bgfx.h> and <bgfx/embedded_shader.h> before this header.
template<class Handle>
inline void Release_Handle(Handle & handle)
{
	if (bgfx::isValid(handle)) {
		bgfx::destroy(handle);
		handle = BGFX_INVALID_HANDLE;
	}
}


// Adds a texture of bytes bytes to the totals the gpumemory autotest step logs (bgfxbackend.cpp).
void Count_Texture_Made(long long bytes);


// The bytes one pixel of a texture format takes, for the formats the map passes and the presenter make.
inline int Texture_Pixel_Bytes(bgfx::TextureFormat::Enum format)
{
	switch (format) {
		case bgfx::TextureFormat::R8:
			return(1);
		case bgfx::TextureFormat::R16:
		case bgfx::TextureFormat::B5G6R5:
			return(2);
		case bgfx::TextureFormat::RG32U:
		case bgfx::TextureFormat::RGBA16:
			return(8);
		default:
			return(4);
	}
}


// bgfx::createTexture2D for a single-level texture, counted in the totals above.
inline bgfx::TextureHandle Create_Texture(int width, int height, bgfx::TextureFormat::Enum format, uint64_t flags = BGFX_TEXTURE_NONE | BGFX_SAMPLER_NONE)
{
	bgfx::TextureHandle const texture = bgfx::createTexture2D((uint16_t)width, (uint16_t)height, false, 1, format, flags);
	if (bgfx::isValid(texture)) {
		Count_Texture_Made((long long)width * height * Texture_Pixel_Bytes(format));
	}
	return(texture);
}


// An embedded-shader table entry that carries a Direct3D 11 blob only, as built by the shader compiler
// into <name>.bin.h. Other renderers get no shader.
#define BGFX_EMBEDDED_SHADER_D3D11(name) \
	{ \
		#name, \
		{ \
			{ bgfx::RendererType::Direct3D11, name##_dxbc, sizeof(name##_dxbc) }, \
			{ bgfx::RendererType::Count, NULL, 0 }, \
		} \
	}


// Builds a program from one vertex and one fragment shader of the embedded tables for the running renderer.
// Returns an invalid handle, with nothing left allocated, when either shader is missing.
inline bgfx::ProgramHandle Create_Embedded_Program(bgfx::EmbeddedShader const * vertex_table, char const * vertex_name, bgfx::EmbeddedShader const * fragment_table, char const * fragment_name)
{
	bgfx::RendererType::Enum const type = bgfx::getRendererType();
	bgfx::ShaderHandle vertexshader = bgfx::createEmbeddedShader(vertex_table, type, vertex_name);
	bgfx::ShaderHandle fragmentshader = bgfx::createEmbeddedShader(fragment_table, type, fragment_name);

	if (!bgfx::isValid(vertexshader) || !bgfx::isValid(fragmentshader)) {
		Release_Handle(vertexshader);
		Release_Handle(fragmentshader);
		bgfx::ProgramHandle invalid = BGFX_INVALID_HANDLE;
		return(invalid);
	}
	return(bgfx::createProgram(vertexshader, fragmentshader, true));
}


// The vertex layout of the overlay and ImGui draws: position, texture coordinate, packed colour.
inline bgfx::VertexLayout Make_Ui_Vertex_Layout(void)
{
	bgfx::VertexLayout layout;
	layout.begin()
		.add(bgfx::Attrib::Position, 2, bgfx::AttribType::Float)
		.add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
		.add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8, true)
		.end();
	return(layout);
}
