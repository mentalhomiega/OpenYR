$input v_texcoord0, v_color0

// Zero emissive mask under a UI draw. The UI draws its quads with this program into the mask target, so a pixel
// that the UI covers, opaque or translucent, reads a mask of zero in the HDR composite. A pixel the UI leaves
// fully clear keeps the scene's mask. See docs/EMISSIVE_MASK.md. Edit this file and regenerate fs_uimask.bin.h as
// docs/HDR.md describes for the composite shader.

#include "bgfx_shader.sh"

SAMPLER2D(s_texColor, 0);

void main()
{
	vec4 texel = texture2D(s_texColor, v_texcoord0) * v_color0;
	if (texel.a < 0.002) {
		discard;
	}
	gl_FragColor = vec4(0.0, 0.0, 0.0, 0.0);
}
