$input v_texcoord0, v_texcoord1, v_texcoord2, v_texcoord3

// Repeats one draw of the map view's background pass into the tile layer's colour and depth targets (code/gpumaplayer.cpp).
//   v_texcoord0.xy  pixel position inside the tile image, interpolated
//   v_texcoord0.zw  pixel position inside the map area, interpolated
//   v_texcoord1     x: offset of the image's first texel in s_tiles, y: the image's row length,
//                   z: first row of the tile's translator in s_lut, w: row of s_alut for its lighting level
//   v_texcoord2     x: the tile's depth, y: mode, plus 8 for a blit that halves the colour under it
// Mode: 0 a tile pixel at the tile's depth plus its depth byte, 1 a tile pixel at the tile's depth, 2 the far depth
// over the whole quad, 3 a shape blit. A shape blit reads its colour indices from s_layerpix, index 0 see-through,
// and its depth as a blit of the object pass does (fs_mapdraw.sc). Its arenas outgrow the whole numbers a float
// holds, so an offset comes as a row and a column:
//   v_texcoord1     x: row of the image's first byte in s_layerpix
//   v_texcoord2     x: depth of the first row, z: fraction plus 4096 times the numerator, w: column of the image's
//                   first byte
//   v_texcoord3     x: denominator (0 when every row has x), y: depth step, z, w: row and column of its depth shape
//                   in s_zshape (row -1 for none)
// The blend halves the colour under a pixel from the alpha a blit writes.
// Mode 4 copies the picture and depths of the targets a view change replaced, s_layer and s_layerz: v_texcoord0.xy is
// the pixel in the old area, and v_texcoord1 the old targets' texel of that area's top left pixel and their size.
// A texel of s_tiles holds the colour index, the depth byte and 1 where the image has a pixel. The colour target holds
// each channel of the 565 colour in the top bits of 16, so that a halving blend loses nothing; the depth target holds
// the map's 16-bit row depth.

#include "bgfx_shader.sh"
#include "mapcommon.sh"

SAMPLER2D(s_tiles, 0);
SAMPLER2D(s_layerpix, 7);
SAMPLER2D(s_layer, 8);
SAMPLER2D(s_layerz, 9);

vec4 Layer_Colour(int colour)
{
	return vec4(float(((colour / 2048) % 32) * 2048) / 65535.0, float(((colour / 32) % 64) * 1024) / 65535.0, float((colour % 32) * 2048) / 65535.0, 1.0);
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
		int texel = local.y * pitch + local.x;
		int index = Fetch8(s_layerpix, int(v_texcoord1.x + 0.5) * ARENA_WIDTH + int(v_texcoord2.w + 0.5) + texel);
		if (index == 0) {
			discard;
		}
		int z = int(v_texcoord2.x);
		int denominator = int(v_texcoord3.x + 0.5);
		if (denominator != 0) {
			int fraction = int(v_texcoord2.z + 0.5);
			z += int(v_texcoord3.y) * ((fraction % 4096 + local.y * denominator) / (fraction / 4096));
		}
		if (v_texcoord3.z >= 0.0) {
			int shape = Fetch8(s_zshape, int(v_texcoord3.z + 0.5) * ARENA_WIDTH + int(v_texcoord3.w + 0.5) + texel);
			z -= shape > 127 ? shape - 256 : shape;
		}
		gl_FragDepth = clamp(float(z), 0.0, 65535.0) / 65535.0;
		if (flags >= 8) {
			gl_FragColor = vec4(0.0, 0.0, 0.0, 0.5);
			return;
		}
		gl_FragColor = vec4(Layer_Colour(Translated_Colour(index, area, v_texcoord1)).xyz, 0.0);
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
	gl_FragColor = Layer_Colour(colour);
}
