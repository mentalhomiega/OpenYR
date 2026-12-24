$input v_texcoord0, v_texcoord1, v_texcoord2, v_texcoord3

// Copies the tile layer's targets into one picture for the layercheck step (code/gpumaplayer.cpp): the 565 colour in
// red and green, high byte first, and the 16-bit depth in blue and alpha.
//   v_texcoord0.zw  pixel position inside the map area, interpolated
//   u_layer         xy: the targets' texel of the area's top left pixel, zw: the targets' size

#include "bgfx_shader.sh"

SAMPLER2D(s_layer, 0);
SAMPLER2D(s_layerz, 1);
uniform vec4 u_layer;

void main()
{
	ivec2 size = ivec2(u_layer.zw + vec2(0.5, 0.5));
	ivec2 texel = (ivec2(floor(v_texcoord0.zw)) + ivec2(u_layer.xy + vec2(0.5, 0.5))) % size;
	vec4 stored = texelFetch(s_layer, texel, 0);
	int colour = (int(stored.x * 65535.0 + 0.5) / 2048) * 2048 + (int(stored.y * 65535.0 + 0.5) / 1024) * 32 + int(stored.z * 65535.0 + 0.5) / 2048;
	int depth = int(texelFetch(s_layerz, texel, 0).x * 65535.0 + 0.5);
	gl_FragColor = vec4(float(colour / 256), float(colour % 256), float(depth / 256), float(depth % 256)) / 255.0;
}
