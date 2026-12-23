$input v_texcoord0, v_texcoord1, v_texcoord2, v_texcoord3

// Repeats one draw of the map view's background pass into the tile layer's colour and depth targets (code/gpumaplayer.cpp).
//   v_texcoord0.xy  pixel position inside the tile image, interpolated
//   v_texcoord0.zw  pixel position inside the map area, interpolated
//   v_texcoord1     x: offset of the image's first texel in s_tiles, y: the image's row length,
//                   z: first row of the tile's translator in s_lut, w: row of s_alut for its lighting level
//   v_texcoord2     x: the tile's depth, y: mode
// Mode: 0 a tile pixel at the tile's depth plus its depth byte, 1 a tile pixel at the tile's depth, 2 the far depth
// over the whole quad.
// A texel of s_tiles holds the colour index, the depth byte and 1 where the image has a pixel. The colour target holds
// each channel of the 565 colour in the top bits of 16, so that a halving blend loses nothing; the depth target holds
// the map's 16-bit row depth.

#include "bgfx_shader.sh"
#include "mapcommon.sh"

SAMPLER2D(s_tiles, 0);

void main()
{
	int mode = int(v_texcoord2.y + 0.5);
	if (mode == 2) {
		gl_FragColor = vec4_splat(0.0);
		gl_FragDepth = 1.0;
		return;
	}
	ivec2 local = ivec2(floor(v_texcoord0.xy));
	ivec2 area = ivec2(floor(v_texcoord0.zw));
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
	gl_FragColor = vec4(float(((colour / 2048) % 32) * 2048) / 65535.0, float(((colour / 32) % 64) * 1024) / 65535.0, float((colour % 32) * 2048) / 65535.0, 1.0);
}
