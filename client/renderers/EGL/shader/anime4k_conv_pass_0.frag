#version 300 es
precision mediump float;

in  vec2  fragCoord;
out vec4  fragColor;

uniform sampler2D native;

void main()
{
	vec2 dp = vec2(1) / vec2(textureSize(native, 0));
  vec2 HOOKED_pos = fragCoord;
	float a = texture(native, (HOOKED_pos + vec2(-dp.x, -dp.y))).x;
	float b = texture(native, (HOOKED_pos + vec2(-dp.x, 0))).x;
	float c = texture(native, (HOOKED_pos + vec2(-dp.x, dp.y))).x;
	float d = texture(native, (HOOKED_pos + vec2(0, -dp.y))).x;
	float e = texture(native, (HOOKED_pos + vec2(0, 0))).x;
	float f = texture(native, (HOOKED_pos + vec2(0, dp.y))).x;
	float g = texture(native, (HOOKED_pos + vec2(dp.x, -dp.y))).x;
	float h = texture(native, (HOOKED_pos + vec2(dp.x, 0))).x;
	float i = texture(native, (HOOKED_pos + vec2(dp.x, dp.y))).x;

	float s = -0.09440448*a + 0.49120164*b + -0.022703001*c + -0.016553257*d + 0.6272513*e + -0.97632706*f + 0.10815585*g + -0.21898738*h + 0.09604159*i;
	float o = s+0.00028890301;
	s = 0.061990097*a + -0.87003845*b + -0.037461795*c + 0.13172528*d + 0.87585527*e + -0.13609451*f + -0.070119604*g + -0.051131595*h + 0.09209152*i;
	float p = s+-0.017290013;
	s = 0.45264956*a + -1.1240269*b + 0.07975403*c + 0.6734861*d + -0.05388544*e + 0.007570164*f + -0.06987841*g + 0.012247365*h + 0.034949988*i;
	float q = s+-0.0145500265;
	s = -0.035659406*a + 0.043313805*b + -0.056556296*c + 0.08745333*d + 0.6312519*e + -0.24501355*f + -0.13407958*g + -0.18634492*h + -0.08149098*i;
	float r = s+-0.009025143;

	fragColor = vec4(o, p, q, r);
}
