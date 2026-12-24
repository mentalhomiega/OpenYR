$input v_texcoord0, v_texcoord1, v_texcoord2, v_texcoord3

// Repeats one draw of the map view's background pass into the tile layer's colour and depth targets (code/gpumaplayer.cpp).
//   v_texcoord0.xy  pixel position inside the tile image, interpolated
//   v_texcoord0.zw  pixel position inside the map area, interpolated
//   v_texcoord1     x: offset of the image's first texel in s_tiles, y: the image's row length,
//                   z: first row of the tile's translator in s_lut, w: row of s_alut for its lighting level
//   v_texcoord2     x: the tile's depth, y: mode, plus a blit's flags
// Mode: 0 a tile pixel at the tile's depth plus its depth byte, 1 a tile pixel at the tile's depth, 2 the far depth
// over the whole quad, 3 a shape blit. A blit's flags are 8 times its blend (GpuLayerOp::BlendType in code/gpulayer.h),
// 64 when its colour indices are in the arena and 128 when its depth shape is. A blit reads its colour indices from
// s_layerpics or the arena, index 0 see-through, and its depth as a blit of the object pass does (fs_mapdraw.sc). The
// stores outgrow the whole numbers a float holds, so an offset comes as a row and a column:
//   v_texcoord1     x: row of the image's first index
//   v_texcoord2     x: depth of the first row, z: fraction plus 4096 times the numerator, w: column of the image's
//                   first index
//   v_texcoord3     x: denominator (0 when every row has the depth of the first), y: depth step, z, w: row and
//                   column of its depth shape (row -1 for none). With a depth shape, x is that shape's row length and
//                   every row has the depth of the first.
// s_layerskips has a value for each index of s_layerpics. The one at the first pixel of a blit's row is how far to the
// left that row reads its depth shape (GpuAtlas::Skips in code/gpuatlas.h).
// The blend keeps as much of the colour under a pixel as the alpha a blit writes, and adds its rgb.
// Mode 4 copies the picture and depths of the targets a view change replaced, s_layer and s_layerz: v_texcoord0.xy is
// the pixel in the old area, and v_texcoord1 the old targets' texel of that area's top left pixel and their size.
// A texel of s_tiles holds the colour index, the depth byte and 1 where the image has a pixel. The colour target holds
// each channel of the 565 colour in the top bits of 16, so that a halving blend loses nothing; the depth target holds
// the map's 16-bit row depth.

#include "bgfx_shader.sh"
#include "mapcommon.sh"

SAMPLER2D(s_tiles, 0);
SAMPLER2D(s_layerarena, 7);
SAMPLER2D(s_layer, 8);
SAMPLER2D(s_layerz, 9);
SAMPLER2D(s_layerpics, 10);
SAMPLER2D(s_layerskips, 11);

#define CHANNEL_UNITS ivec3(2048, 1024, 2048)

ivec3 Channels(int colour)
{
	return ivec3((colour / 2048) % 32, (colour / 32) % 64, colour % 32);
}

vec3 Stored(ivec3 channels)
{
	return vec3(channels * CHANNEL_UNITS) / 65535.0;
}

// What a blit of that blend writes: the part of the colour under the pixel that the blend keeps in alpha, and what it
// adds in rgb. Three quarters of a colour are three times its quarter rounded down, which no blend state gives, so
// that blend reads the colour from s_layer, the copy of the target, and keeps nothing.
vec4 Blended(int blend, ivec3 source, ivec2 target)
{
	if (blend == 1) {
		return vec4(0.0, 0.0, 0.0, 0.5);
	}
	if (blend == 2) {
		return vec4(Stored((source / 4) * 3), 0.25);
	}
	if (blend == 3) {
		return vec4(Stored(source / 2), 0.5);
	}
	if (blend == 4) {
		ivec3 under = ivec3(texelFetch(s_layer, target, 0).xyz * 65535.0 + vec3_splat(0.5)) / CHANNEL_UNITS;
		return vec4(Stored((under / 4) * 3 + source / 4), 0.0);
	}
	return vec4(Stored(source), 0.0);
}

void main()
{
	int flags = int(v_texcoord2.y + 0.5);
	int mode = flags % 8;
	if (mode == 2) {
		gl_FragColor = vec4_splat(0.0);
		gl_FragDepth = 1.0;
		return;
	}
	ivec2 local = ivec2(floor(v_texcoord0.xy));
	ivec2 area = ivec2(floor(v_texcoord0.zw));
	if (mode == 4) {
		ivec2 texel = (local + ivec2(v_texcoord1.xy + vec2(0.5, 0.5))) % ivec2(v_texcoord1.zw + vec2(0.5, 0.5));
		gl_FragColor = texelFetch(s_layer, texel, 0);
		gl_FragDepth = texelFetch(s_layerz, texel, 0).x;
		return;
	}
	if (mode == 3) {
		int pitch = int(v_texcoord1.y + 0.5);
		int row = int(v_texcoord1.x + 0.5) * ARENA_WIDTH + int(v_texcoord2.w + 0.5) + local.y * pitch;
		bool stored = flags % 128 < 64;
		int index = stored ? Fetch8(s_layerpics, row + local.x) : Fetch8(s_layerarena, row + local.x);
		if (index == 0) {
			discard;
		}
		int z = int(v_texcoord2.x);
		int denominator = int(v_texcoord3.x + 0.5);
		if (v_texcoord3.z >= 0.0) {
			int skip = stored ? Fetch8(s_layerskips, row) : 0;
			int at = int(v_texcoord3.z + 0.5) * ARENA_WIDTH + int(v_texcoord3.w + 0.5) + local.y * denominator + local.x - skip;
			int shape = flags < 128 ? Fetch8(s_layerpics, at) : Fetch8(s_layerarena, at);
			z -= shape > 127 ? shape - 256 : shape;
		} else if (denominator != 0) {
			int fraction = int(v_texcoord2.z + 0.5);
			z += int(v_texcoord3.y) * ((fraction % 4096 + local.y * denominator) / (fraction / 4096));
		}
		gl_FragDepth = clamp(float(z), 0.0, 65535.0) / 65535.0;
		int blend = (flags / 8) % 8;
		int colour = blend == 1 ? 0 : Translated_Colour(index, area, v_texcoord1);
		gl_FragColor = Blended(blend, Channels(colour), ivec2(gl_FragCoord.xy));
		return;
	}
	// Offsets are whole numbers, and adding 0.5 would round them from 2^23 up, where a float spaces by one.
	int offset = int(v_texcoord1.x) + local.y * int(v_texcoord1.y + 0.5) + local.x;
	vec4 texel = texelFetch(s_tiles, ivec2(offset % ARENA_WIDTH, offset / ARENA_WIDTH), 0);
	if (texel.z < 0.5) {
		discard;
	}
	int depth = int(v_texcoord2.x + 0.5);
	if (mode == 0) {
		depth = (depth + int(texel.y * 255.0 + 0.5)) % 65536;
	}
	gl_FragDepth = float(depth) / 65535.0;
	int colour = Translated_Colour(int(texel.x * 255.0 + 0.5), area, v_texcoord1);
	gl_FragColor = vec4(Stored(Channels(colour)), 1.0);
}
