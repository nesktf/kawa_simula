#pragma once

#include <string_view>

namespace kawa::gl_shader {

constexpr std::string_view SPRITE_QUAD_VERTEX = R"glsl(
#version 330 core

uniform mat4 u_transform;
uniform vec4 u_offset;

out vec2 v_texcoord;

const vec2 positions[4] = vec2[](
  vec2(-1.0, -1.0),  // bottom-left
  vec2( 1.0, -1.0),  // bottom-right
  vec2(-1.0,  1.0),  // top-left
  vec2( 1.0,  1.0)   // top-right
);

const vec2 texcoords[4] = vec2[](
  vec2(0.0, 0.0),
  vec2(1.0, 0.0),
  vec2(0.0, 1.0),
  vec2(1.0, 1.0)
);

void main() {
  vec2 pos = positions[gl_VertexID];
  vec2 uv  = texcoords[gl_VertexID];

  v_texcoord.x = uv.x*u_offset.x + u_offset.z;
  v_texcoord.y = uv.y*u_offset.y + u_offset.w;

  gl_Position = u_transform * vec4(pos, 0.0, 1.0);
}
)glsl";

constexpr std::string_view SPRITE_QUAD_FRAGMENT = R"glsl(
#version 330 core

uniform sampler2D u_texture;

in vec2 v_texcoord;

out vec4 FragColor;

void main() {
  //FragColor = vec4(1.0, 0.0, 0.0, 1.0);
  FragColor = texture(u_texture, v_texcoord);
}
)glsl";

} // namespace kawa::gl_shader
