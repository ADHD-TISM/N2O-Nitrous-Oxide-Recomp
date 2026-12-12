#version 450
// Sharp bilinear: each picture pixel is enlarged by the whole-number factor that fits (at least 1), sharp, and only the band
// where two pixels meet is blended. Same sums as the OpenGL shader in runtime/gfx_gl.c (sb_src); the four texels are fetched
// and blended here, so the FSR descriptor set (a nearest sampler) serves. Push constants as FSR: inSize = picture, outSize = its
// size in the window, origin = its top-left corner there; con is not used.
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(push_constant) uniform Push { vec2 inSize; vec2 outSize; vec2 origin; float con; } pc;
layout(location = 0) out vec4 fragColor;
vec3 px(ivec2 p) { return texelFetch(tex, clamp(p, ivec2(0), ivec2(pc.inSize) - 1), 0).rgb; }
void main() {
  vec2 t = (gl_FragCoord.xy - pc.origin) / pc.outSize * pc.inSize;
  vec2 sc = max(floor(pc.outSize / pc.inSize), vec2(1.0));
  vec2 r = 0.5 - 0.5 / sc;
  vec2 d = fract(t) - 0.5;
  vec2 c = floor(t) + (d - clamp(d, -r, r)) * sc;
  vec2 i = floor(c); vec2 a = c - i; ivec2 b = ivec2(i);
  fragColor = vec4(mix(mix(px(b), px(b + ivec2(1, 0)), a.x), mix(px(b + ivec2(0, 1)), px(b + ivec2(1, 1)), a.x), a.y), 1.0);
}
