#version 300 es
precision mediump float;

in  vec2  fragCoord;
out vec4  fragColor;

uniform sampler2D mmKernel;

//!DESC Anime4K-v3.1-Deblur-CNN(M)-Kernel(Y)
//!HOOK NATIVE
//!BIND HOOKED
//!BIND MMKERNEL
//!SAVE MMKERNEL
//!COMPONENTS 2

float max3v(float a, float b, float c) {
	return max(max(a, b), c);
}
float min3v(float a, float b, float c) {
	return min(min(a, b), c);
}

vec2 minmax3(ivec2 pos, ivec2 d) {
	float a0 = texelFetch(mmKernel, (pos - d), 0).x;
	float b0 = texelFetch(mmKernel, (pos), 0).x;
	float c0 = texelFetch(mmKernel, (pos + d), 0).x;
	
	float a1 = texelFetch(mmKernel, (pos - d), 0).y;
	float b1 = texelFetch(mmKernel, (pos), 0).y;
	float c1 = texelFetch(mmKernel, (pos + d), 0).y;
	
	return vec2(min3v(a0, b0, c0), max3v(a1, b1, c1));
}

void main() {
  	ivec2 HOOKED_pos = ivec2(vec2(textureSize(mmKernel, 0)) * fragCoord);
    ivec2 HOOKED_pt = ivec2(1, 1);
    fragColor = vec4(minmax3(HOOKED_pos, ivec2(HOOKED_pt.x, 0)), 0, 0);
}
