#version 300 es
precision mediump float;

in  vec2  fragCoord;
out vec4  fragColor;

uniform sampler2D native;

//!DESC Anime4K-v3.1-Deblur-CNN(M)-Kernel(X)
//!HOOK NATIVE
//!BIND HOOKED
//!SAVE MMKERNEL
//!COMPONENTS 2

float max3v(float a, float b, float c) {
	return max(max(a, b), c);
}
float min3v(float a, float b, float c) {
	return min(min(a, b), c);
}

vec2 minmax3(ivec2 pos, ivec2 d) {
	float a = texelFetch(native, (pos - d), 0).x;
	float b = texelFetch(native, (pos), 0).x;
	float c = texelFetch(native, (pos + d), 0).x;
	
	return vec2(min3v(a, b, c), max3v(a, b, c));
}

void main() {
  	ivec2 HOOKED_pos = ivec2(vec2(textureSize(native, 0)) * fragCoord);
    ivec2 HOOKED_pt = ivec2(1, 1);
    fragColor = vec4(minmax3(HOOKED_pos, ivec2(HOOKED_pt.x, 0)), 0, 0);
}
