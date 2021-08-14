#version 300 es
precision mediump float;

in  vec2  fragCoord;
out vec4  fragColor;

uniform sampler2D native;
uniform sampler2D mmKernel;
uniform sampler2D luman0;

void main()
{
#define STRENGTH 1.0 //De-blur proportional strength, higher is sharper. However, it is better to tweak BLUR_CURVE instead to avoid ringing.
#define BLUR_CURVE 0.6 //De-blur power curve, lower is sharper. Good values are between 0.3 - 1. Values greater than 1 softens the image;
#define BLUR_THRESHOLD 0.1 //Value where curve kicks in, used to not de-blur already sharp edges. Only de-blur values that fall below this threshold.
#define NOISE_THRESHOLD 0.001 //Value where curve stops, used to not sharpen noise. Only de-blur values that fall above this threshold.

  ivec2 HOOKED_pos = ivec2(vec2(textureSize(luman0, 0)) * fragCoord);
	vec4 r = texelFetch(luman0, HOOKED_pos, 0);
	float c = (r.x + r.y + r.z + r.w) / 4.0 * STRENGTH;

	float t_range = BLUR_THRESHOLD - NOISE_THRESHOLD;

	float c_t = abs(c);
	if (c_t > NOISE_THRESHOLD) {
		c_t = (c_t - NOISE_THRESHOLD) / t_range;
		c_t = pow(c_t, BLUR_CURVE);
		c_t = c_t * t_range + NOISE_THRESHOLD;
		c_t = c_t * sign(c);
	} else {
		c_t = c;
	}

	fragColor = vec4(clamp(c_t + texelFetch(native, HOOKED_pos, 0).x,
              texelFetch(mmKernel, HOOKED_pos, 0).x, texelFetch(mmKernel, HOOKED_pos, 0).y),
              texelFetch(native, HOOKED_pos, 0).yz, 1);
}
