$input a_position, i_data0, i_data1, i_data2, i_data3, i_data4
$output v_texcoord0, v_texcoord1, v_texcoord2, v_texcoord3

// Places one quad of the tile layer (code/gpumaplayer.cpp). a_position is a corner of the unit square, i_data0 the
// quad's corner and size in the target, i_data1 its top left corner in the image and in the map area, and i_data2 to
// i_data4 the values fs_maplayer.sc takes.

#include "bgfx_shader.sh"

void main()
{
	vec2 inside = a_position * i_data0.zw;
	gl_Position = mul(u_viewProj, vec4(i_data0.xy + inside, 0.0, 1.0));
	v_texcoord0 = i_data1 + inside.xyxy;
	v_texcoord1 = i_data2;
	v_texcoord2 = i_data3;
	v_texcoord3 = i_data4;
}
