$output v_texcoord1, v_texcoord2

// Draws up to VOXEL_LAYERS layers of voxel parts into the map pass's scene target (code/gpumapvoxel.cpp), with the
// primitives of voxelwalk.sh and the uniforms of voxelshade.sh. The layers' vertices follow each other in one draw, and
// each layer has its own rows of u_vox and four rows of u_vdepth, named below as u_vdepth[0] to u_vdepth[3]. The
// layers of one draw can belong to several blits; fs_voxelscene.sc reads each layer's blit from its own rows of u_vblit.
// Each vertex gets a depth in its blit's slice (GPU_VOXEL_SLICES in code/gpuvoxel.h):
// (slice base + clamp(d, 0, 1)) / slices, with d = u_vdepth[1].x + voxel * u_vdepth[0].w + dot(cell, u_vdepth[1].yzw).
//   u_vdepth[0]  x: GPU_VOXEL_SLICES - 1 minus the slice, y: 1 / GPU_VOXEL_SLICES, z: 1 when clip depth runs from -1,
//                w: the step of d per voxel along the walk
//   u_vdepth[1]  x: d at the layer's first corner, yzw: the steps of d per voxel along the walk's three axes
//   u_vdepth[2]  x: 1 to draw the layer's voxels last first, y: the layer's voxels, z: the layer's first vertex in
//                the draw, w: in the first layer's row, the layers the draw holds
//   u_vdepth[3]  the layer's clip in target pixels, left, top, right and bottom, which fs_voxelscene.sc applies
// The samplers sit above the fragment shader's, because a stage binds to both shaders.

#include "bgfx_shader.sh"

SAMPLER2D(s_vmodel, 11);
SAMPLER2D(s_vpal, 12);
#define VOXEL_LAYERS 64
uniform vec4 u_vdepth[4 * VOXEL_LAYERS];

#include "voxelwalk.sh"

#define DEPTH(row) u_vdepth[voxLayer * 4 + (row)]

void main()
{
	vec2 at;
	vec3 cell;
	int voxel;
	int index;
	int strength;
	int id = int(gl_VertexID);
	// The layer is the last one whose first vertex is not past the vertex: six halvings find it among 64.
	int voxLayer = 0;
	int last = int(u_vdepth[2].w + 0.5) - 1;
	for (int i = 0; i < 6; i++) {
		int middle = (voxLayer + last + 1) / 2;
		if (float(id) >= u_vdepth[middle * 4 + 2].z) {
			voxLayer = middle;
		} else {
			last = middle - 1;
		}
	}
	id -= int(DEPTH(2).z + 0.5);
	if (DEPTH(2).x > 0.5) {
		// The voxels are taken last first, each with its corners in their usual order, so a line covers the same pixels.
		int perVoxel = VOX(3).y > 1.5 ? 8 : 2;
		id = (int(DEPTH(2).y + 0.5) - 1 - id / perVoxel) * perVoxel + id % perVoxel;
	}
	Voxel_Vertex(voxLayer, id, at, cell, voxel, index, strength);
	float d = DEPTH(1).x + float(voxel) * DEPTH(0).w + dot(cell, DEPTH(1).yzw);
	float depth = (DEPTH(0).x + clamp(d, 0.0, 1.0)) * DEPTH(0).y;
	// The map view's projection maps area pixels. At scale 3 the division is inexact and a corner can fall halfway
	// between two of the rasterizer's 1/256-pixel steps, so the corner is put on a step first, rounding a tie to even
	// as the rasterizer does.
	gl_Position = mul(u_viewProj, vec4(round(at * 256.0) / 256.0 / VOX(3).y, 0.0, 1.0));
	gl_Position.z = DEPTH(0).z > 0.5 ? depth * 2.0 - 1.0 : depth;
	v_texcoord1 = vec4(float(index), float(strength), float(voxLayer), 0.0);
	v_texcoord2 = DEPTH(3);
}
