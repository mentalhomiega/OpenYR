$input v_texcoord0, v_texcoord1, v_texcoord2, v_texcoord3

// Builds the emissive mask of a pass with GPU voxels (code/gpumap.cpp): the CPU plane copied unchanged, then, under
// each voxel blit where the plane still holds the mark the blit left, the highlight strength of the voxel the scene
// shows there when the blit drew it, and 0 otherwise. s_voxeltop is the scene target's voxel attachment, which
// fs_voxelscene.sc writes: x the strength, y the low byte of the ordinal of the blit that drew the voxel.
//   v_texcoord0.zw  pixel position inside the map area
//   v_texcoord1     x: the low byte of a voxel blit's ordinal, y: 1 when the blit's part has highlights,
//                   z: 0 for the copy of the plane, 1 for a voxel blit, w: the scale the scene target is drawn at

#include "bgfx_shader.sh"

SAMPLER2D(s_glowmask, 0);
SAMPLER2D(s_voxeltop, 1);

// GPU_VOXEL_MASK_MARK in code/gpumapvoxel.h.
#define VOXEL_MARK 1

void main()
{
	ivec2 area = ivec2(floor(v_texcoord0.zw));
	int plane = int(texelFetch(s_glowmask, area, 0).x * 255.0 + 0.5);
	if (v_texcoord1.z < 0.5) {
		gl_FragColor = vec4_splat(float(plane) / 255.0);
		return;
	}
	if (plane != VOXEL_MARK) {
		discard;
	}
	// At a scale above 1 the mask takes the middle of the pixel's block.
	int scale = int(v_texcoord1.w + 0.5);
	vec4 top = texelFetch(s_voxeltop, area * scale + ivec2(scale / 2, scale / 2), 0);
	bool own = v_texcoord1.y > 0.5 && int(top.y * 255.0 + 0.5) == int(v_texcoord1.x + 0.5);
	gl_FragColor = vec4_splat(own ? top.x : 0.0);
}
