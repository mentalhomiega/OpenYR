/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/rml/rmlsurface.h"

#include "ui/rml/rmlimage.h"
#include "ui/rml/rmlrender.h"

#include <RmlUi/Core/ComputedValues.h>
#include <RmlUi/Core/ElementInstancer.h>
#include <RmlUi/Core/Core.h>
#include <RmlUi/Core/Factory.h>
#include <RmlUi/Core/Mesh.h>
#include <RmlUi/Core/MeshUtilities.h>
#include <RmlUi/Core/RenderManager.h>
#include <memory>
#include <span>
#include <utility>


RMLUI_RTTI_Define(UIRmlSurfaceElementClass)


// The StreamId of a texture the renderer cannot update in place.
static constexpr std::uint32_t NOT_STREAMED = 0xFFFFFFFFu;


UIRmlSurfaceElementClass::UIRmlSurfaceElementClass(Rml::String const & tag) :
	Rml::Element(tag),
	Width(0),
	Height(0),
	DrawnWidth(0),
	DrawnHeight(0),
	Dirty(true)
{
}


UIRmlSurfaceElementClass::~UIRmlSurfaceElementClass(void)
{
}


void UIRmlSurfaceElementClass::Set_Image(int width, int height, std::vector<std::uint8_t> pixels)
{
	if (width <= 0 || height <= 0 || pixels.size() != (std::size_t)width * (std::size_t)height * 4) {
		Width = 0;
		Height = 0;
		Pixels.clear();
	} else {
		Width = width;
		Height = height;
		Pixels = std::move(pixels);
	}

	// Sheets key off the class, such as to hide a caption the picture covered in the original dialog.
	SetClass("filled", Width > 0);

	Picture.Release();
	DrawnWidth = 0;
	DrawnHeight = 0;
	Dirty = true;
}


void UIRmlSurfaceElementClass::Update_Rows(int width, int height, std::span<std::uint8_t const> pixels, int first, int end)
{
	std::size_t const row = (std::size_t)width * 4;
	if (!Stretched || width != Width || height != Height || pixels.size() != row * (std::size_t)height || first < 0 || end > height || first >= end) {
		Set_Image(width, height, std::vector<std::uint8_t>(pixels.begin(), pixels.end()));
		return;
	}

	std::copy(pixels.begin() + first * row, pixels.begin() + end * row, Pixels.begin() + first * row);
	if (!Picture) {
		Dirty = true;
		return;
	}

	// Until the texture is made on first use, the pixels above are all it needs.
	if (StreamId == 0) {
		return;
	}
	UIRmlRenderClass * const render = dynamic_cast<UIRmlRenderClass *>(Rml::GetRenderInterface());
	if (render == nullptr || !render->Update_Streamed_Texture(StreamId, first, end - first, width, Pixels.data() + first * row)) {
		Picture.Release();
		StreamId = 0;
		DrawnWidth = 0;
		DrawnHeight = 0;
		Dirty = true;
	}
}


void UIRmlSurfaceElementClass::Set_Stretched(bool stretched)
{
	if (Stretched != stretched) {
		Stretched = stretched;
		Picture.Release();
		Dirty = true;
	}
}


void UIRmlSurfaceElementClass::OnRender(void)
{
	if (Dirty) {
		Generate_Geometry();
	}

	if (Picture) {
		Shape.Render(GetAbsoluteOffset(Rml::BoxArea::Border), Picture);
	}
}


void UIRmlSurfaceElementClass::OnResize(void)
{
	Dirty = true;
}


void UIRmlSurfaceElementClass::Generate_Geometry(void)
{
	Dirty = false;

	Rml::Mesh mesh = Shape.Release(Rml::Geometry::ReleaseMode::ClearMesh);
	Rml::RenderManager * manager = GetRenderManager();

	if (manager == nullptr || Pixels.empty()) {
		Picture.Release();
		return;
	}

	Rml::RenderBox box = GetRenderBox(Rml::BoxArea::Content);
	Rml::Vector2f offset = box.GetFillOffset();
	Rml::Vector2f size = box.GetFillSize();

	int x = 0;
	int y = 0;
	int width = 0;
	int height = 0;
	if (Stretched) {
		width = (int)size.x;
		height = (int)size.y;
	} else if (!UI_Surface_Fit(Width, Height, (int)size.x, (int)size.y, x, y, width, height)) {
		Picture.Release();
		return;
	}

	// A stretched picture's texture is at its own size, so it outlives a change of the box.
	int const textureWidth = Stretched ? Width : width;
	int const textureHeight = Stretched ? Height : height;
	if (!Picture || DrawnWidth != textureWidth || DrawnHeight != textureHeight) {
		StreamId = 0;
		if (Stretched) {
			Picture = manager->MakeCallbackTexture([this](Rml::CallbackTextureInterface const & interface) {
				return(Make_Streamed_Texture(interface));
			});
		} else {
			std::vector<std::uint8_t> drawn;
			if (!UI_Scale_RGBA_Nearest(std::span<std::uint8_t const>(Pixels.data(), Pixels.size()), Width, Height, width, height, drawn)) {
				Picture.Release();
				return;
			}
			Picture = manager->MakeCallbackTexture([drawn = std::move(drawn), dimensions = Rml::Vector2i(width, height)](Rml::CallbackTextureInterface const & interface) {
				return(interface.GenerateTexture(Rml::Span<const Rml::byte>(drawn.data(), drawn.size()), dimensions));
			});
		}
		DrawnWidth = textureWidth;
		DrawnHeight = textureHeight;
	}

	Rml::ComputedValues const & computed = GetComputedValues();
	Rml::ColourbPremultiplied color = computed.image_color().ToPremultiplied(computed.opacity());

	Rml::MeshUtilities::GenerateQuad(mesh, offset + Rml::Vector2f((float)x, (float)y),
		Rml::Vector2f((float)width, (float)height), color, Rml::Vector2f(0.0f, 0.0f), Rml::Vector2f(1.0f, 1.0f));
	Shape = manager->MakeGeometry(std::move(mesh));
}


// Makes the texture of a stretched picture from the pixels it holds now, one the renderer can change in place when it can.
bool UIRmlSurfaceElementClass::Make_Streamed_Texture(Rml::CallbackTextureInterface const & interface)
{
	Rml::Span<const Rml::byte> const source(Pixels.data(), Pixels.size());
	Rml::Vector2i const dimensions(Width, Height);
	UIRmlRenderClass * const render = dynamic_cast<UIRmlRenderClass *>(Rml::GetRenderInterface());
	if (render == nullptr) {
		StreamId = NOT_STREAMED;
		return(interface.GenerateTexture(source, dimensions));
	}

	Rml::TextureHandle const handle = render->Generate_Streamed_Texture(source, dimensions, StreamId);
	if (handle == 0) {
		return(false);
	}
	if (StreamId == 0) {
		StreamId = NOT_STREAMED;
	}
	interface.SetTextureHandle(handle, dimensions);
	return(true);
}


// Not a function-local static: the C runtime destroys one at exit, and that can come before
// Prog_End shuts the interface down while a surface is still in an open document.
static std::unique_ptr<Rml::ElementInstancerGeneric<UIRmlSurfaceElementClass>> Surface_Instancer;


void UI_Register_Surface_Element(void)
{
	if (!Surface_Instancer) {
		Surface_Instancer = std::make_unique<Rml::ElementInstancerGeneric<UIRmlSurfaceElementClass>>();
	}
	Rml::Factory::RegisterElementInstancer("surface", Surface_Instancer.get());
}


// Call only after Rml::Shutdown, when no element can still be released through the instancer.
void UI_Unregister_Surface_Element(void)
{
	Surface_Instancer.reset();
}
