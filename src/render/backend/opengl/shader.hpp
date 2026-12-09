#pragma once

#include <string_view>

namespace kawa::gl_shader {

constexpr std::string_view QUAD_2D_VERTEX = R"glsl(
#version 430 core

layout(location = 0) in vec2 a_pos;
layout(location = 1) in vec2 a_uv;
layout(location = 2) in vec4 a_color;

layout(std140, binding = 0) uniform FrameUBO {
  mat4 u_proj;
};

layout(location = 0) out vec2 v_uv;
layout(location = 1) out vec4 v_color;

void main() {
  v_uv = a_uv;
  v_color = a_color;
  gl_Position = u_proj * vec4(a_pos, 0.0, 1.0);
}
)glsl";

constexpr std::string_view QUAD_2D_FRAGMENT = R"glsl(
#version 430 core

layout(binding = 0) uniform sampler2D u_texture;

layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec4 v_color;

layout(location = 0) out vec4 frag_color;

void main() {
  frag_color = texture(u_texture, v_uv) * v_color;
}
)glsl";

constexpr std::string_view TEXT_2D_FRAGMENT = R"glsl(
#version 430 core

layout(binding = 0) uniform sampler2D u_texture;

layout(std140, binding = 1) uniform TextUBO {
  vec4 u_outline_color;
};

layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec4 v_color;

layout(location = 0) out vec4 frag_color;

void main() {
  vec2 sample_rg = texture(u_texture, v_uv).rg;
  float fill_a = sample_rg.r * v_color.a;
  float outline_a = sample_rg.g * u_outline_color.a;
  float out_a = fill_a + outline_a * (1.0 - fill_a);
  if (out_a <= 0.0) {
    discard;
  }
  vec3 rgb = (v_color.rgb * fill_a + u_outline_color.rgb * outline_a * (1.0 - fill_a)) / out_a;
  frag_color = vec4(rgb, out_a);
}
)glsl";

} // namespace kawa::gl_shader
