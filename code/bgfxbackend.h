/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "nativewindow.hh"
#include "rect.h"


enum BackendRenderer {
	BACKEND_RENDERER_AUTO,
	BACKEND_RENDERER_D3D11,
	BACKEND_RENDERER_D3D12,
	BACKEND_RENDERER_VULKAN,
	BACKEND_RENDERER_OPENGL,
};


enum BackendScaleMode {
	BACKEND_SCALE_NEAREST,
	BACKEND_SCALE_LINEAR,
	BACKEND_SCALE_PIXELART,
};


// Drawable sizes are physical pixel dimensions supplied by the application shell.
// With hdr set the renderer asks for an HDR10 back buffer. A renderer that cannot give one starts
// with the SDR back buffer instead, and Backend_HDR_Active reports which it has.
bool Backend_Init(NativeWindow const & window, int drawablewidth, int drawableheight, BackendRenderer renderer, bool vsync, bool hdr, bool renderthread, bool fastestgpu);
void Backend_Shutdown(void);
bool Backend_Is_Running(void);

// True from the moment the renderer reports a lost graphics device until Backend_Restart succeeds.
bool Backend_Device_Lost(void);

// Whether the renderer was started with an HDR back buffer and came back from a lost device with an SDR one, since Windows
// listed no HDR display then; and a restart for a reason of the game's own, made as after a lost device.
bool Backend_Waits_For_Hdr(void);
void Backend_Ask_For_Restart(char const * reason);
// The renderer's description of the last lost device.
char const * Backend_Lost_Reason(void);
// Releases what the renderer holds and shuts it down after a lost device. Every other holder of renderer
// resources releases them first. Backend_Is_Running is false until Backend_Restart succeeds.
void Backend_Release_Lost_Device(void);
// Starts the renderer again on the same window with the graphics API, back buffer and frame size it had,
// never another API. False while the device cannot be made; nothing is left running then.
bool Backend_Restart(void);
// For the devicelost autotest step: reports a lost device after the next frame, as a failed present would, and
// refuses the next refusals restarts.
void Backend_Simulate_Device_Loss(int refusals);

// True when the frame reaches the window as HDR10, through the composite pass.
bool Backend_HDR_Active(void);

// The paper white and the peak brightness, in nits, that HDR10 output draws with. They take effect at
// the next present.
void Backend_Set_HDR_Levels(float paperwhite, float peak);

// Sets the colour adjustment the composite pass applies to linear light: a row-major 3x3 matrix of nine
// values, then the brightness multiplier, then the gamma exponent. The identity changes nothing and
// keeps the frame on the direct path, so SDR output stays as it was.
void Backend_Set_Colour_Adjust(float const * matrix, float brightness, float gamma);

// Points a renderer view at the frame's target, which is the scene target when frames are composited
// and the window otherwise.
void Backend_Set_View_Target(unsigned short view);

// Points a renderer view at the emissive mask target, for an overlay that zeroes the mask under what it draws
// (docs/EMISSIVE_MASK.md). False means frames have no mask target, as under SDR output, and the view is left alone.
bool Backend_Set_Mask_View_Target(unsigned short view);

// The autotest probe: keeps the mask target without HDR output and shows it as the picture, so a capture reads the
// final mask, overlays included. Mode 2 also draws a mask of 255 over the whole window first, as a scene lit everywhere.
// 0 stops. The `maskprobe` step sets it.
void Backend_Set_Mask_Probe(int mode);

bool Backend_Set_Frame_Size(int width, int height);
void Backend_On_Resize(int drawablewidth, int drawableheight);
void Backend_Set_VSync(bool vsync);

// The frame's pixels of this 565 colour are see-through while a layer is drawn under the frame.
unsigned short const BACKEND_LAYER_KEY = 0xF81F;

// While a layer is drawn under the frame, the frame's pixels of these 565 colours are drawn as the tints that
// Backend_Set_Layer_Tint sets, blended over the layer.
unsigned short const BACKEND_LAYER_TINT_KEYS[5] = {0xF83F, 0xF85F, 0xF87F, 0xF89F, 0xF8BF};

// A picture drawn under the frame, showing through its BACKEND_LAYER_KEY pixels. Pixels is the
// top left pixel of the picture in 565, or NULL to draw the picture uploaded last; the part of the
// picture from Shown, in its own pixels, fills the destination, which is in window pixels.
struct BackendLayer
{
	void const * Pixels;
	int Pitch;
	int Width;
	int Height;
	int ShownX;
	int ShownY;
	int ShownWidth;
	int ShownHeight;
	int DestX;
	int DestY;
	int DestWidth;
	int DestHeight;

	// The picture is the GPU map texture (gpumap.h) instead of Pixels.
	bool Gpu;

	// When valid, the frame pixels the layer covers one to one: the two are put together at the frame's size and then
	// scaled to the window as a frame without a layer is.
	Rect Joined;

	// The view is moving, so thin lines must keep their look from one present to the next (Submit_Moving_Layer).
	bool Moving;
};

// Emissive masks for the frame and the layer, one byte per pixel laid out like their pictures. A
// null pointer means the picture has no mask this present. Each Width and Height is how many bytes
// per row and how many rows can be read from its pointer; the presenter reads no further.
struct BackendEmissive
{
	unsigned char const * Frame;
	int FramePitch;
	int FrameWidth;
	int FrameHeight;
	unsigned char const * Layer;
	int LayerPitch;
	int LayerWidth;
	int LayerHeight;
	// One byte per row of the frame's mask, zero only where the whole row is zero; null when any row may hold a value.
	unsigned char const * FrameLit = NULL;
};

// Names the rows of the next present's picture that may differ from the picture of the present before it, each
// entry naming the eighths of its row that may (Tile_Row_Eighths in tilediff.h).
// Null rows, or a count other than the picture's height, means any row may differ. The rows stay noted
// until the frame textures that use them have been brought up to date.
void Backend_Note_Changed_Rows(unsigned char const * rows, int count);

bool Backend_Present(void const * pixels, int pitch, int destx, int desty, int destwidth, int destheight, BackendScaleMode mode, BackendLayer const * layer = nullptr, BackendEmissive const * emissive = nullptr);

// Moves the picture and the map layer of later presents by x and y window pixels, right and down positive.
// Zero draws them where they are. A fractional shift samples a picture without a layer linearly, so it is not pixel-exact while shifted.
void Backend_Set_Present_Shift(float x, float y);

// Shows the emissive masks in place of the pictures; the red channel carries the mask value.
void Backend_Set_Emissive_View(bool masks);
// Sets the tint for frame pixels of BACKEND_LAYER_TINT_KEYS[index]; opacity runs from 0, see-through, to 255.
void Backend_Set_Layer_Tint(int index, unsigned char red, unsigned char green, unsigned char blue, unsigned char opacity);
void Backend_End_Frame(void);

void Backend_Build_Ortho_Projection(float * result, int width, int height);

bool Backend_Frame_Is_Point_Sampled(void);

// Was the frame last presented with the pixel art scaling filter?
bool Backend_Frame_Is_Pixel_Art(void);

// Does the frame texture hold the frame's 565 pixels, for the GPU to widen? Otherwise they are widened by Rgb565_Widen.
bool Backend_Frame_Is_565(void);

char const * Backend_Renderer_Name(void);

// Logs the live texture and buffer counts from bgfx, tagged with the given label.
void Backend_Log_Resource_Counts(char const * when);

// Logs an AUTOTEST gpumemory line: the textures and render targets bgfx holds, the GPU memory the process uses, and how many
// textures and bytes the map passes and the presenter have made since the game started.
void Backend_Log_Gpu_Memory(char const * label);

// How many textures the map passes and the presenter have made since the game started.
long long Backend_Textures_Made(void);

// Saves what the window shows after the next present, as a PNG when the path ends in .png and as a TGA otherwise. Returns false when there is no renderer to ask.
bool Backend_Request_Window_Capture(char const * filepath);

// Asks for the same capture, and logs one `AUTOTEST windowdark` line with the mean and the darkest brightness of the
// pixels of area (window pixels, counted from the top left) instead of saving a file. With red, the line is an
// `AUTOTEST windowred` line with the mean of each colour and the count of pixels whose red is 192 or more and
// exceeds both green and blue by 64 or more. Returns false when there is no renderer to ask.
bool Backend_Request_Window_Measure(Rect const & area, char const * label, bool red = false);

// Whether a capture or measure that was asked for has not been written or logged yet.
bool Backend_Window_Capture_Pending(void);

// Turns on a check that the copy kept of each texture matches the picture it was sent from, counting
// checks and mismatches. Turning it on zeroes the counts.
void Backend_Verify_Uploads(bool on);
void Backend_Upload_Verify_Totals(unsigned int * checks, unsigned int * mismatches);
