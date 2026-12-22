/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "ui/rml/rmlrender.h"

#include "bgfxbackend.h"
#include "dbgprint.h"
#include "perfstat.h"
#include "ui/rml/rmlrendermath.h"
#include "ui/rml/rmltexture.h"

#include <bgfx/bgfx.h>
#include <bgfx/embedded_shader.h>
#include "bgfxviews.hh"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fs_debugdraw_fill_texture.bin.h>
#include <imgui.h>
#include <type_traits>
#include <vector>
#include <vs_debugdraw_fill_texture.bin.h>
#include "shaders/fs_uimask.bin.h"


static const bgfx::EmbeddedShader _EmbeddedShaders[] = {
	BGFX_EMBEDDED_SHADER(vs_debugdraw_fill_texture),
	BGFX_EMBEDDED_SHADER(fs_debugdraw_fill_texture),
	BGFX_EMBEDDED_SHADER_END()
};

// The program that zeroes the emissive mask under the overlay, so an HDR highlight cannot glow through a menu.
static const bgfx::EmbeddedShader _MaskShaders[] = {
	BGFX_EMBEDDED_SHADER_D3D11(fs_uimask),
	BGFX_EMBEDDED_SHADER_END()
};

static bgfx::VertexLayout _VertexLayout;
static bgfx::VertexLayout _DevVertexLayout;

static const uint32_t UI_MAX_RESOURCE_BYTES = 64u * 1024u * 1024u;
static const uint64_t UI_MAX_GEOMETRY_BYTES = 128ull * 1024ull * 1024ull;
static const uint64_t UI_MAX_TEXTURE_BYTES = 128ull * 1024ull * 1024ull;
static const int UI_MAX_TEXTURE_DIMENSION = 4096;

static const uint32_t UI_STENCIL_WRITE = BGFX_STENCIL_TEST_ALWAYS | BGFX_STENCIL_FUNC_RMASK(0xFF)
	| BGFX_STENCIL_OP_FAIL_S_KEEP | BGFX_STENCIL_OP_FAIL_Z_KEEP | BGFX_STENCIL_OP_PASS_Z_REPLACE;
static const uint32_t UI_STENCIL_NARROW = BGFX_STENCIL_TEST_ALWAYS | BGFX_STENCIL_FUNC_RMASK(0xFF)
	| BGFX_STENCIL_OP_FAIL_S_KEEP | BGFX_STENCIL_OP_FAIL_Z_KEEP | BGFX_STENCIL_OP_PASS_Z_INCRSAT;
static const uint32_t UI_STENCIL_TEST = BGFX_STENCIL_TEST_EQUAL | BGFX_STENCIL_FUNC_RMASK(0xFF)
	| BGFX_STENCIL_OP_FAIL_S_KEEP | BGFX_STENCIL_OP_FAIL_Z_KEEP | BGFX_STENCIL_OP_PASS_Z_KEEP;


static_assert(std::is_same_v<Rml::Matrix4f, Rml::ColumnMajorMatrix4f>, "the renderer hands RmlUi's matrix to bgfx unchanged, which needs column-major storage");


static UIRenderMaskOperation Mask_Operation(Rml::ClipMaskOperation operation)
{
	switch (operation) {
		case Rml::ClipMaskOperation::SetInverse:
			return(UI_RENDER_MASK_SET_INVERSE);
		case Rml::ClipMaskOperation::Intersect:
			return(UI_RENDER_MASK_INTERSECT);
		default:
			return(UI_RENDER_MASK_SET);
	}
}


struct UIGeometry
{
	bgfx::VertexBufferHandle Vertices;
	bgfx::IndexBufferHandle Indices;
	unsigned int Bytes;
};


// RmlUi and ImGui use 0 for no texture, so a bgfx texture index is stored plus one.
static bgfx::TextureHandle Texture_Handle(Rml::TextureHandle handle)
{
	bgfx::TextureHandle texture = { (uint16_t)(handle - 1) };
	return(texture);
}


// What a picture gets that is asked for while the graphics device is gone. RmlUi never asks again for a picture that
// failed, so this counts as one until UIShellClass::Restore_Device_Resources has every picture made anew.
static Rml::TextureHandle const NO_DEVICE_TEXTURE = (Rml::TextureHandle)bgfx::kInvalidHandle + 1;


UIRmlBgfxRenderClass::UIRmlBgfxRenderClass(void) :
	IsReady(false),
	Program(bgfx::kInvalidHandle),
	MaskProgram(bgfx::kInvalidHandle),
	UiMaskReady(false),
	DevMaskReady(false),
	Sampler(bgfx::kInvalidHandle),
	WhiteTexture(bgfx::kInvalidHandle),
	ClearVertices(bgfx::kInvalidHandle),
	ClearIndices(bgfx::kInvalidHandle),
	ViewX(0),
	ViewY(0),
	ViewWidth(0),
	ViewHeight(0),
	ScissorEnabled(false),
	Scissor(Rml::Rectanglei::MakeInvalid()),
	TransformEnabled(false),
	Transform(),
	ClipMaskEnabled(false),
	StencilReference(0),
	DevShortageLogged(false)
{
}


void UIRmlBgfxRenderClass::Report(char const * message)
{
	DebugString("UI renderer: %s\n", message);
}


bool UIRmlBgfxRenderClass::Init(void)
{
	if (IsReady) {
		return(true);
	}

	_VertexLayout.begin()
		.add(bgfx::Attrib::Position, 2, bgfx::AttribType::Float)
		.add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8, true)
		.add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
		.end();

	_DevVertexLayout = Make_Ui_Vertex_Layout();

	bgfx::ProgramHandle program = Create_Embedded_Program(_EmbeddedShaders, "vs_debugdraw_fill_texture", _EmbeddedShaders, "fs_debugdraw_fill_texture");
	if (!bgfx::isValid(program)) {
		DebugString("UI: the overlay shaders are unavailable for %s\n", Backend_Renderer_Name());
		return(false);
	}

	bgfx::UniformHandle sampler = bgfx::createUniform("s_texColor", bgfx::UniformType::Sampler);

	const unsigned int white = 0xFFFFFFFF;
	bgfx::TextureHandle whitetexture = bgfx::createTexture2D(1, 1, false, 1, bgfx::TextureFormat::RGBA8, 0, bgfx::copy(&white, sizeof(white)));

	const Rml::Vertex corners[4] = {
		{ Rml::Vector2f(0.0f, 0.0f), Rml::ColourbPremultiplied(255, 255, 255, 255), Rml::Vector2f(0.0f, 0.0f) },
		{ Rml::Vector2f(1.0f, 0.0f), Rml::ColourbPremultiplied(255, 255, 255, 255), Rml::Vector2f(0.0f, 0.0f) },
		{ Rml::Vector2f(1.0f, 1.0f), Rml::ColourbPremultiplied(255, 255, 255, 255), Rml::Vector2f(0.0f, 0.0f) },
		{ Rml::Vector2f(0.0f, 1.0f), Rml::ColourbPremultiplied(255, 255, 255, 255), Rml::Vector2f(0.0f, 0.0f) }
	};
	const uint16_t cornerindices[6] = { 0, 1, 2, 0, 2, 3 };

	bgfx::VertexBufferHandle clearvertices = bgfx::createVertexBuffer(bgfx::copy(corners, sizeof(corners)), _VertexLayout);
	bgfx::IndexBufferHandle clearindices = bgfx::createIndexBuffer(bgfx::copy(cornerindices, sizeof(cornerindices)));

	if (!bgfx::isValid(program) || !bgfx::isValid(sampler) || !bgfx::isValid(whitetexture)
		|| !bgfx::isValid(clearvertices) || !bgfx::isValid(clearindices)) {
		Release_Handle(program);
		Release_Handle(sampler);
		Release_Handle(whitetexture);
		Release_Handle(clearvertices);
		Release_Handle(clearindices);
		DebugString("UI: the overlay renderer could not be created\n");
		return(false);
	}

	Program = program.idx;
	// Only Direct3D 11 has the program, and it is the only renderer with HDR output, so the others need no mask draw.
	MaskProgram = Create_Embedded_Program(_EmbeddedShaders, "vs_debugdraw_fill_texture", _MaskShaders, "fs_uimask").idx;
	Sampler = sampler.idx;
	WhiteTexture = whitetexture.idx;
	ClearVertices = clearvertices.idx;
	ClearIndices = clearindices.idx;
	Statistics = UIRenderStats();
	TextureBytes.clear();
	Clear_Error();
	IsReady = true;
	return(true);
}


void UIRmlBgfxRenderClass::Shutdown(void)
{
	if (!IsReady) {
		return;
	}

	if (Statistics.GeometryCount != 0 || Statistics.TextureCount != 0) {
		DebugString("UI renderer: %u geometries and %u textures were never released\n", Statistics.GeometryCount, Statistics.TextureCount);
	}

	bgfx::TextureHandle whitetexture = { WhiteTexture };
	bgfx::UniformHandle sampler = { Sampler };
	bgfx::ProgramHandle program = { Program };
	bgfx::ProgramHandle maskprogram = { MaskProgram };
	bgfx::VertexBufferHandle clearvertices = { ClearVertices };
	bgfx::IndexBufferHandle clearindices = { ClearIndices };

	Release_Handle(maskprogram);
	bgfx::destroy(clearindices);
	bgfx::destroy(clearvertices);
	bgfx::destroy(whitetexture);
	bgfx::destroy(sampler);
	bgfx::destroy(program);

	ClearIndices = bgfx::kInvalidHandle;
	ClearVertices = bgfx::kInvalidHandle;
	WhiteTexture = bgfx::kInvalidHandle;
	Sampler = bgfx::kInvalidHandle;
	Program = bgfx::kInvalidHandle;
	MaskProgram = bgfx::kInvalidHandle;
	UiMaskReady = false;
	DevMaskReady = false;
	Statistics = UIRenderStats();
	TextureBytes.clear();
	IsReady = false;
}


void UIRmlBgfxRenderClass::Set_View(unsigned short view, int x, int y, int width, int height)
{
	ViewX = x;
	ViewY = y;
	ViewWidth = width;
	ViewHeight = height;

	float projection[16];
	Backend_Build_Ortho_Projection(projection, width, height);

	Backend_Set_View_Target((unsigned short)view);
	bgfx::setViewMode(view, bgfx::ViewMode::Sequential);
	bgfx::setViewRect(view, (uint16_t)x, (uint16_t)y, (uint16_t)width, (uint16_t)height);
	bgfx::setViewTransform(view, NULL, projection);

	// The same draws go to the emissive mask target as zero, in a view of the same size, after the scene's masks.
	bool const developer = (view == VIEW_DEV);
	unsigned short const maskview = developer ? VIEW_MASK_DEV : VIEW_MASK_UI;
	bool const masked = bgfx::isValid(bgfx::ProgramHandle{ MaskProgram }) && Backend_Set_Mask_View_Target(maskview);
	if (masked) {
		bgfx::setViewMode(maskview, bgfx::ViewMode::Sequential);
		bgfx::setViewRect(maskview, (uint16_t)x, (uint16_t)y, (uint16_t)width, (uint16_t)height);
		bgfx::setViewTransform(maskview, NULL, projection);
	}
	(developer ? DevMaskReady : UiMaskReady) = masked;
}


void UIRmlBgfxRenderClass::Begin_Frame(int x, int y, int width, int height)
{
	Statistics.DrawCalls = 0;
	TransformEnabled = false;
	ClipMaskEnabled = false;
	StencilReference = 0;
	Set_View(VIEW_UI, x, y, width, height);
}


void UIRmlBgfxRenderClass::Begin_Dev_Frame(int x, int y, int width, int height)
{
	Set_View(VIEW_DEV, x, y, width, height);
}


int UIRmlBgfxRenderClass::Texture_Limit(void) const
{
	if (!IsReady) {
		return(0);
	}

	int limit = (int)bgfx::getCaps()->limits.maxTextureSize;
	return(limit < UI_MAX_TEXTURE_DIMENSION ? limit : UI_MAX_TEXTURE_DIMENSION);
}


void UIRmlBgfxRenderClass::Log_Resource_Counts(char const * when) const
{
	DebugString("UI: %s; %u geometries (%llu bytes), %u textures (%llu bytes)%s%s\n",
				when, Statistics.GeometryCount, (unsigned long long)Statistics.GeometryBytes,
				Statistics.TextureCount, (unsigned long long)Statistics.TextureBytes,
				Error()[0] != '\0' ? "; error: " : "", Error());
	Backend_Log_Resource_Counts(when);
}


bool UIRmlBgfxRenderClass::Draw_Available(void)
{
	if ((uint64_t)Statistics.DrawCalls + 2 >= bgfx::getCaps()->limits.maxDrawCalls) {
		return(Fail("the frame's draw-call limit was reached"));
	}
	return(true);
}


bool UIRmlBgfxRenderClass::Record_Texture(unsigned short index, unsigned int bytes)
{
	TextureBytes[index] = bytes;
	Statistics.TextureCount++;
	Statistics.TextureBytes += bytes;
	Perf_Count(PERF_COUNT_UI_UPLOAD_BYTES, bytes);
	Perf_Count(PERF_COUNT_UI_UPLOADS);
	return(true);
}


void UIRmlBgfxRenderClass::Forget_Texture(unsigned short index)
{
	std::unordered_map<unsigned short, unsigned int>::iterator entry = TextureBytes.find(index);
	if (entry != TextureBytes.end()) {
		Statistics.TextureCount--;
		Statistics.TextureBytes -= entry->second;
		TextureBytes.erase(entry);
	}
}


Rml::CompiledGeometryHandle UIRmlBgfxRenderClass::CompileGeometry(Rml::Span<const Rml::Vertex> vertices, Rml::Span<const int> indices)
{
	if (!IsReady) {
		return(0);
	}
	if (!UI_Render_Index_Range(std::span<int const>(indices.data(), indices.size()), vertices.size())) {
		Fail("a fragment's indices do not name whole triangles over its vertices");
		return(0);
	}
	for (Rml::Vertex const & vertex : vertices) {
		if (!std::isfinite(vertex.position.x) || !std::isfinite(vertex.position.y) || !std::isfinite(vertex.tex_coord.x) || !std::isfinite(vertex.tex_coord.y)) {
			Fail("a fragment holds a vertex that is not finite");
			return(0);
		}
	}

	uint32_t vertexbytes = 0;
	uint32_t indexbytes = 0;
	bool wideindices = (bgfx::getCaps()->supported & BGFX_CAPS_INDEX32) != 0;
	if (!UI_Render_Byte_Count(vertices.size(), sizeof(Rml::Vertex), vertexbytes)
		|| !UI_Render_Byte_Count(indices.size(), wideindices ? sizeof(int) : sizeof(uint16_t), indexbytes)) {
		Fail("a fragment is too large to measure");
		return(0);
	}
	if (!wideindices && vertices.size() > 65536) {
		Fail("a fragment over 65536 vertices needs 32-bit indices, which this renderer lacks");
		return(0);
	}
	if ((uint64_t)vertexbytes + indexbytes > UI_MAX_RESOURCE_BYTES) {
		Fail("a fragment is larger than the renderer accepts");
		return(0);
	}
	if (Statistics.GeometryBytes + vertexbytes + indexbytes > UI_MAX_GEOMETRY_BYTES) {
		Fail("the documents hold more geometry than the renderer accepts");
		return(0);
	}

	bgfx::VertexBufferHandle vertexbuffer = bgfx::createVertexBuffer(bgfx::copy(vertices.data(), vertexbytes), _VertexLayout);

	bgfx::IndexBufferHandle indexbuffer;
	if (wideindices) {
		indexbuffer = bgfx::createIndexBuffer(bgfx::copy(indices.data(), indexbytes), BGFX_BUFFER_INDEX32);
	} else {
		std::vector<uint16_t> narrow(indices.size());
		for (size_t index = 0; index < indices.size(); index++) {
			narrow[index] = (uint16_t)indices[index];
		}
		indexbuffer = bgfx::createIndexBuffer(bgfx::copy(narrow.data(), indexbytes));
	}

	if (!bgfx::isValid(vertexbuffer) || !bgfx::isValid(indexbuffer)) {
		Release_Handle(vertexbuffer);
		Release_Handle(indexbuffer);
		Fail("a fragment's buffers could not be created");
		return(0);
	}

	UIGeometry * geometry = new UIGeometry;
	geometry->Vertices = vertexbuffer;
	geometry->Indices = indexbuffer;
	geometry->Bytes = vertexbytes + indexbytes;
	Statistics.GeometryCount++;
	Statistics.GeometryBytes += geometry->Bytes;
	return((Rml::CompiledGeometryHandle)geometry);
}


bool UIRmlBgfxRenderClass::Submit_Geometry(Rml::CompiledGeometryHandle handle, Rml::Vector2f translation, unsigned short texture, std::uint64_t state, std::uint32_t stencil)
{
	if (!std::isfinite(translation.x) || !std::isfinite(translation.y)) {
		return(Fail("a fragment's translation is not finite"));
	}
	if (!Draw_Available()) {
		return(false);
	}
	if (ScissorEnabled && !Apply_Scissor()) {
		return(false);
	}

	UIGeometry const * geometry = (UIGeometry const *)handle;

	float model[16];
	UI_Render_Model_Matrix(TransformEnabled ? Transform : NULL, translation.x, translation.y, model);

	bgfx::TextureHandle sampled = { texture };
	bgfx::UniformHandle sampler = { Sampler };
	bgfx::ProgramHandle program = { Program };

	bgfx::setTransform(model);
	bgfx::setVertexBuffer(0, geometry->Vertices);
	bgfx::setIndexBuffer(geometry->Indices);
	bool const point = Backend_Frame_Is_Point_Sampled() && !SmoothTextures.contains(texture);
	bgfx::setTexture(0, sampler, sampled, point ? BGFX_SAMPLER_POINT : BGFX_SAMPLER_NONE);
	bgfx::setState(state);
	bgfx::setStencil(stencil);
	bgfx::submit(VIEW_UI, program);
	Statistics.DrawCalls++;

	// Every colour draw of the overlay zeroes the emissive mask under the pixels it covers, whatever opened it. The
	// clip mask draws write no colour and add nothing, and the mask target has no stencil, so a clipped fragment
	// still zeroes its pixels.
	if (UiMaskReady && (state & BGFX_STATE_WRITE_RGB) != 0 && Draw_Available()) {
		bgfx::setTransform(model);
		bgfx::setVertexBuffer(0, geometry->Vertices);
		bgfx::setIndexBuffer(geometry->Indices);
		bgfx::setTexture(0, sampler, sampled, Backend_Frame_Is_Point_Sampled() ? BGFX_SAMPLER_POINT : BGFX_SAMPLER_NONE);
		bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
		if (ScissorEnabled) {
			Apply_Scissor();
		}
		bgfx::submit(VIEW_MASK_UI, bgfx::ProgramHandle{ MaskProgram });
		Statistics.DrawCalls++;
	}
	return(true);
}


void UIRmlBgfxRenderClass::RenderGeometry(Rml::CompiledGeometryHandle handle, Rml::Vector2f translation, Rml::TextureHandle texture)
{
	if (!IsReady || handle == 0) {
		return;
	}

	unsigned short sampled = WhiteTexture;
	if (texture != 0) {
		sampled = Texture_Handle(texture).idx;
	}

	uint32_t stencil = BGFX_STENCIL_NONE;
	if (ClipMaskEnabled) {
		stencil = UI_STENCIL_TEST | BGFX_STENCIL_FUNC_REF(StencilReference);
	}

	// RmlUi's colors and textures are premultiplied by alpha.
	Submit_Geometry(handle, translation, sampled,
					BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA),
					stencil);
}


void UIRmlBgfxRenderClass::ReleaseGeometry(Rml::CompiledGeometryHandle handle)
{
	if (handle == 0) {
		return;
	}

	UIGeometry * geometry = (UIGeometry *)handle;
	bgfx::destroy(geometry->Vertices);
	bgfx::destroy(geometry->Indices);
	Statistics.GeometryCount--;
	Statistics.GeometryBytes -= geometry->Bytes;
	delete geometry;
}


Rml::TextureHandle UIRmlBgfxRenderClass::LoadTexture(Rml::Vector2i & dimensions, Rml::String const & source)
{
	std::vector<unsigned char> rgba;
	int width = 0;
	int height = 0;

	UIImageResult result = UI_Load_Image(source.c_str(), rgba, width, height, true);

	if (result == UI_IMAGE_MISSING) {
		const unsigned int clear = 0;
		rgba.assign((unsigned char const *)&clear, (unsigned char const *)&clear + sizeof(clear));
		width = 1;
		height = 1;
	} else if (result != UI_IMAGE_LOADED) {
		char message[320];
		std::snprintf(message, sizeof(message), "%s did not decode", source.c_str());
		Fail(message);
		return(0);
	}

	dimensions.x = width;
	dimensions.y = height;
	if (ArtMagnification > 1) {
		std::vector<unsigned char> magnified;
		if (!UI_Render_Magnify_RGBA(std::span<std::uint8_t const>(rgba.data(), rgba.size()), width, height, ArtMagnification, magnified)) {
			return(Fail("a picture could not be magnified"), (Rml::TextureHandle)0);
		}
		return(GenerateTexture(Rml::Span<const Rml::byte>(magnified.data(), magnified.size()), Rml::Vector2i(width * ArtMagnification, height * ArtMagnification)));
	}
	return(GenerateTexture(Rml::Span<const Rml::byte>(rgba.data(), rgba.size()), dimensions));
}


Rml::TextureHandle UIRmlBgfxRenderClass::Make_Texture(Rml::Span<const Rml::byte> source, Rml::Vector2i dimensions, bool updatable)
{
	if (!IsReady) {
		return(NO_DEVICE_TEXTURE);
	}

	int limit = Texture_Limit();
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.x > limit || dimensions.y > limit) {
		Fail("a texture is empty or larger on a side than the renderer accepts");
		return(0);
	}

	uint32_t size = 0;
	if (!UI_Render_Byte_Count((size_t)dimensions.x * (size_t)dimensions.y, 4, size) || size > UI_MAX_RESOURCE_BYTES) {
		Fail("a texture is larger than the renderer accepts");
		return(0);
	}
	if (source.size() != size) {
		Fail("a texture's pixels do not match its dimensions");
		return(0);
	}
	if (Statistics.TextureBytes + size > UI_MAX_TEXTURE_BYTES) {
		Fail("the documents hold more texture than the renderer accepts");
		return(0);
	}

	// A texture made with its pixels cannot be updated, so an updatable one is made empty and filled.
	bgfx::TextureHandle texture = bgfx::createTexture2D((uint16_t)dimensions.x, (uint16_t)dimensions.y, false, 1, bgfx::TextureFormat::RGBA8, BGFX_TEXTURE_NONE | BGFX_SAMPLER_NONE, updatable ? nullptr : bgfx::copy(source.data(), size));
	if (!bgfx::isValid(texture)) {
		Fail("a texture could not be created");
		return(0);
	}
	if (updatable) {
		bgfx::updateTexture2D(texture, 0, 0, 0, 0, (uint16_t)dimensions.x, (uint16_t)dimensions.y, bgfx::copy(source.data(), size));
	}

	Record_Texture(texture.idx, size);
	return((Rml::TextureHandle)texture.idx + 1);
}


Rml::TextureHandle UIRmlBgfxRenderClass::GenerateTexture(Rml::Span<const Rml::byte> source, Rml::Vector2i dimensions)
{
	return(Make_Texture(source, dimensions, false));
}


Rml::TextureHandle UIRmlBgfxRenderClass::Generate_Streamed_Texture(Rml::Span<const Rml::byte> source, Rml::Vector2i dimensions, std::uint32_t & id)
{
	id = 0;
	Rml::TextureHandle const handle = Make_Texture(source, dimensions, true);
	if (handle != 0 && handle != NO_DEVICE_TEXTURE) {
		id = ++LastStreamId;
		StreamedTextures[id] = {(unsigned short)(handle - 1), dimensions.x, dimensions.y};
	}
	return(handle);
}


bool UIRmlBgfxRenderClass::Pixel_Art_Filter(void) const
{
	return(Backend_Frame_Is_Pixel_Art());
}


void UIRmlBgfxRenderClass::Set_Texture_Smooth(Rml::TextureHandle texture, bool smooth)
{
	if (texture == 0 || texture == NO_DEVICE_TEXTURE) {
		return;
	}
	unsigned short const index = Texture_Handle(texture).idx;
	if (smooth) {
		SmoothTextures.insert(index);
	} else {
		SmoothTextures.erase(index);
	}
}


bool UIRmlBgfxRenderClass::Update_Streamed_Texture(std::uint32_t id, int first_row, int rows, int width, Rml::byte const * pixels)
{
	std::unordered_map<std::uint32_t, Streamed>::const_iterator entry = StreamedTextures.find(id);
	if (!IsReady || entry == StreamedTextures.end() || width != entry->second.Width || first_row < 0 || rows <= 0 || first_row + rows > entry->second.Height) {
		return(false);
	}

	uint32_t const size = (uint32_t)width * (uint32_t)rows * 4;
	bgfx::TextureHandle const texture = {entry->second.Texture};
	bgfx::updateTexture2D(texture, 0, 0, 0, (uint16_t)first_row, (uint16_t)width, (uint16_t)rows, bgfx::copy(pixels, size));
	Perf_Count(PERF_COUNT_UI_UPLOAD_BYTES, size);
	Perf_Count(PERF_COUNT_UI_UPLOADS);
	return(true);
}


void UIRmlBgfxRenderClass::ReleaseTexture(Rml::TextureHandle texture)
{
	if (texture == 0 || texture == NO_DEVICE_TEXTURE) {
		return;
	}

	bgfx::TextureHandle handle = Texture_Handle(texture);
	if (TextureBytes.find(handle.idx) == TextureBytes.end()) {
		Fail("a texture the renderer does not hold was released");
		return;
	}

	Forget_Texture(handle.idx);
	SmoothTextures.erase(handle.idx);
	std::erase_if(StreamedTextures, [&](auto const & entry) {return(entry.second.Texture == handle.idx);});
	bgfx::destroy(handle);
}


void UIRmlBgfxRenderClass::EnableScissorRegion(bool enable)
{
	ScissorEnabled = enable;
}


void UIRmlBgfxRenderClass::SetScissorRegion(Rml::Rectanglei region)
{
	Scissor = region;
}


bool UIRmlBgfxRenderClass::Apply_Scissor(void) const
{
	if (!Scissor.Valid()) {
		return(false);
	}

	UIRenderClip clip;
	if (!UI_Render_Clip_Rect((float)Scissor.Left(), (float)Scissor.Top(), (float)Scissor.Right(), (float)Scissor.Bottom(), ViewX, ViewY, ViewWidth, ViewHeight, clip)) {
		return(false);
	}

	bgfx::setScissor(clip.X, clip.Y, clip.Width, clip.Height);
	return(true);
}


void UIRmlBgfxRenderClass::SetTransform(Rml::Matrix4f const * transform)
{
	TransformEnabled = false;

	if (transform == NULL) {
		return;
	}

	float const * values = transform->data();
	for (int index = 0; index < 16; index++) {
		if (!std::isfinite(values[index])) {
			Fail("a transform is not finite");
			return;
		}
	}

	memcpy(Transform, values, sizeof(Transform));
	TransformEnabled = true;
}


void UIRmlBgfxRenderClass::EnableClipMask(bool enable)
{
	ClipMaskEnabled = enable;
}


void UIRmlBgfxRenderClass::RenderToClipMask(Rml::ClipMaskOperation operation, Rml::CompiledGeometryHandle handle, Rml::Vector2f translation)
{
	if (!IsReady || handle == 0) {
		return;
	}

	UIRenderMaskStep step;
	if (!UI_Render_Mask_Step(Mask_Operation(operation), StencilReference, step)) {
		Fail("clip masks nest deeper than the stencil counts");
		return;
	}
	if (step.Clear && !Clear_Clip_Mask()) {
		return;
	}

	uint32_t stencil = UI_STENCIL_NARROW;
	if (!step.Increment) {
		stencil = UI_STENCIL_WRITE | BGFX_STENCIL_FUNC_REF(step.Write);
	}

	if (Submit_Geometry(handle, translation, WhiteTexture, BGFX_STATE_NONE, stencil)) {
		StencilReference = step.Reference;
	}
}


bool UIRmlBgfxRenderClass::Clear_Clip_Mask(void)
{
	if (!Draw_Available()) {
		return(false);
	}

	float model[16];
	memset(model, 0, sizeof(model));
	model[0] = (float)ViewWidth;
	model[5] = (float)ViewHeight;
	model[10] = 1.0f;
	model[15] = 1.0f;

	bgfx::VertexBufferHandle vertices = { ClearVertices };
	bgfx::IndexBufferHandle indices = { ClearIndices };
	bgfx::TextureHandle sampled = { WhiteTexture };
	bgfx::UniformHandle sampler = { Sampler };
	bgfx::ProgramHandle program = { Program };

	bgfx::setTransform(model);
	bgfx::setVertexBuffer(0, vertices);
	bgfx::setIndexBuffer(indices);
	bgfx::setTexture(0, sampler, sampled);
	bgfx::setState(BGFX_STATE_NONE);
	bgfx::setStencil(UI_STENCIL_WRITE | BGFX_STENCIL_FUNC_REF(0));
	bgfx::submit(VIEW_UI, program);
	Statistics.DrawCalls++;
	return(true);
}


void UIRmlBgfxRenderClass::Update_ImGui_Texture(ImTextureData * texture)
{
	if (texture->Status == ImTextureStatus_WantCreate) {
		int limit = Texture_Limit();
		uint32_t size = 0;
		if (texture->Format != ImTextureFormat_RGBA32) {
			DebugString("UI: an overlay texture is not RGBA\n");
			return;
		}
		if (texture->Width <= 0 || texture->Height <= 0 || texture->Width > limit || texture->Height > limit) {
			DebugString("UI: a %dx%d overlay texture is empty or larger on a side than the renderer accepts\n", texture->Width, texture->Height);
			return;
		}
		if (!UI_Render_Byte_Count((size_t)texture->Width * (size_t)texture->Height, 4, size) || size > UI_MAX_RESOURCE_BYTES
			|| Statistics.TextureBytes + size > UI_MAX_TEXTURE_BYTES || (size_t)texture->GetSizeInBytes() != size) {
			DebugString("UI: a %dx%d overlay texture is larger than the renderer accepts\n", texture->Width, texture->Height);
			return;
		}

		bgfx::TextureHandle handle = bgfx::createTexture2D((uint16_t)texture->Width, (uint16_t)texture->Height, false, 1, bgfx::TextureFormat::RGBA8, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
		if (!bgfx::isValid(handle)) {
			DebugString("UI: a %dx%d overlay texture could not be created\n", texture->Width, texture->Height);
			return;
		}

		bgfx::updateTexture2D(handle, 0, 0, 0, 0, (uint16_t)texture->Width, (uint16_t)texture->Height, bgfx::copy(texture->GetPixels(), size));
		Record_Texture(handle.idx, size);
		texture->SetTexID((ImTextureID)handle.idx + 1);
		texture->SetStatus(ImTextureStatus_OK);
	} else if (texture->Status == ImTextureStatus_WantUpdates) {
		bgfx::TextureHandle handle = { (uint16_t)(texture->TexID - 1) };
		int pitch = texture->GetPitch();

		for (ImTextureRect const & rect : texture->Updates) {
			uint32_t size = (uint32_t)((rect.h - 1) * pitch + rect.w * texture->BytesPerPixel);
			bgfx::updateTexture2D(handle, 0, 0, rect.x, rect.y, rect.w, rect.h, bgfx::copy(texture->GetPixelsAt(rect.x, rect.y), size), (uint16_t)pitch);
		}

		texture->SetStatus(ImTextureStatus_OK);
	}

	if (texture->Status == ImTextureStatus_WantDestroy && texture->UnusedFrames > 0) {
		Destroy_ImGui_Texture(texture);
	}
}


void UIRmlBgfxRenderClass::Destroy_ImGui_Texture(ImTextureData * texture)
{
	if (texture->TexID != ImTextureID_Invalid) {
		bgfx::TextureHandle handle = { (uint16_t)(texture->TexID - 1) };
		Forget_Texture(handle.idx);
		bgfx::destroy(handle);
		texture->SetTexID(ImTextureID_Invalid);
	}
	texture->SetStatus(ImTextureStatus_Destroyed);
}


void UIRmlBgfxRenderClass::Destroy_ImGui_Textures(void)
{
	for (ImTextureData * texture : ImGui::GetPlatformIO().Textures) {
		Destroy_ImGui_Texture(texture);
	}
}


void UIRmlBgfxRenderClass::Render_ImGui(ImDrawData * data)
{
	if (!IsReady || data == NULL || !data->Valid || data->DisplaySize.x <= 0.0f || data->DisplaySize.y <= 0.0f) {
		return;
	}

	if (data->Textures != NULL) {
		for (ImTextureData * texture : *data->Textures) {
			if (texture->Status != ImTextureStatus_OK) {
				Update_ImGui_Texture(texture);
			}
		}
	}

	float identity[16];
	memset(identity, 0, sizeof(identity));
	identity[0] = 1.0f;
	identity[5] = 1.0f;
	identity[10] = 1.0f;
	identity[15] = 1.0f;

	bgfx::UniformHandle sampler = { Sampler };
	bgfx::ProgramHandle program = { Program };
	ImDrawCallback resetstate = ImGui::GetPlatformIO().DrawCallback_ResetRenderState;

	for (ImDrawList const * list : data->CmdLists) {
		uint32_t vertexcount = (uint32_t)list->VtxBuffer.Size;
		uint32_t indexcount = (uint32_t)list->IdxBuffer.Size;
		if (vertexcount == 0 || indexcount == 0) {
			continue;
		}

		if (bgfx::getAvailTransientVertexBuffer(vertexcount, _DevVertexLayout) < vertexcount || bgfx::getAvailTransientIndexBuffer(indexcount) < indexcount) {
			if (!DevShortageLogged) {
				DebugString("UI: an overlay draw list did not fit the transient buffers and was skipped\n");
				DevShortageLogged = true;
			}
			continue;
		}

		bgfx::TransientVertexBuffer vertices;
		bgfx::TransientIndexBuffer indices;
		bgfx::allocTransientVertexBuffer(&vertices, vertexcount, _DevVertexLayout);
		bgfx::allocTransientIndexBuffer(&indices, indexcount);
		memcpy(vertices.data, list->VtxBuffer.Data, vertexcount * sizeof(ImDrawVert));
		memcpy(indices.data, list->IdxBuffer.Data, indexcount * sizeof(ImDrawIdx));

		for (ImDrawCmd const & command : list->CmdBuffer) {
			if (command.UserCallback != NULL) {
				if (command.UserCallback != resetstate) {
					command.UserCallback(list, &command);
				}
				continue;
			}
			if (command.ElemCount == 0) {
				continue;
			}

			UIRenderClip clip;
			if (!UI_Render_Clip_Rect(command.ClipRect.x - data->DisplayPos.x, command.ClipRect.y - data->DisplayPos.y,
									 command.ClipRect.z - data->DisplayPos.x, command.ClipRect.w - data->DisplayPos.y,
									 ViewX, ViewY, ViewWidth, ViewHeight, clip)) {
				continue;
			}
			if (!Draw_Available()) {
				return;
			}

			if (command.TexRef._TexData != nullptr && command.TexRef._TexData->TexID == ImTextureID_Invalid) {
				continue;
			}

			bgfx::TextureHandle sampled = { WhiteTexture };
			ImTextureID id = command.GetTexID();
			if (id != ImTextureID_Invalid) {
				sampled.idx = (uint16_t)(id - 1);
			}

			bgfx::setScissor(clip.X, clip.Y, clip.Width, clip.Height);
			bgfx::setTransform(identity);
			bgfx::setVertexBuffer(0, &vertices, command.VtxOffset, vertexcount - command.VtxOffset);
			bgfx::setIndexBuffer(&indices, command.IdxOffset, command.ElemCount);
			bgfx::setTexture(0, sampler, sampled, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
			bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_BLEND_FUNC_SEPARATE(BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_INV_SRC_ALPHA, BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA));
			bgfx::submit(VIEW_DEV, program);
			Statistics.DrawCalls++;

			if (DevMaskReady && Draw_Available()) {
				bgfx::setScissor(clip.X, clip.Y, clip.Width, clip.Height);
				bgfx::setTransform(identity);
				bgfx::setVertexBuffer(0, &vertices, command.VtxOffset, vertexcount - command.VtxOffset);
				bgfx::setIndexBuffer(&indices, command.IdxOffset, command.ElemCount);
				bgfx::setTexture(0, sampler, sampled, BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP);
				bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
				bgfx::submit(VIEW_MASK_DEV, bgfx::ProgramHandle{ MaskProgram });
				Statistics.DrawCalls++;
			}
		}
	}
}
