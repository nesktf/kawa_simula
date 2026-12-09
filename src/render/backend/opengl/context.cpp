#include "render/backend/opengl/context.hpp"

#include "util/logger.hpp"

#define glCheckError(_func)             \
  do {                                  \
    (_func);                            \
    check_gl_error(__FILE__, __LINE__); \
  } while (0)

namespace kawa::rhi {

namespace {

GLenum check_gl_error(const char* file, int line) {
  GLenum errorCode;
  while ((errorCode = glGetError()) != GL_NO_ERROR) {
    const char* error = [&]() {
      switch (errorCode) {
        case GL_INVALID_ENUM:
          return "INVALID_ENUM";
        case GL_INVALID_VALUE:
          return "INVALID_VALUE";
        case GL_INVALID_OPERATION:
          return "INVALID_OPERATION";
        case GL_STACK_OVERFLOW:
          return "STACK_OVERFLOW";
        case GL_STACK_UNDERFLOW:
          return "STACK_UNDERFLOW";
        case GL_OUT_OF_MEMORY:
          return "OUT_OF_MEMORY";
        case GL_INVALID_FRAMEBUFFER_OPERATION:
          return "INVALID_FRAMEBUFFER_OPERATION";
      }
      KAWA_UNREACHABLE();
    }();
    kawa_error("GL ERROR {} @ {}:{}", error, file, line);
  }
  return errorCode;
}

GLenum map_blend_factor(BlendFactor factor) {
  switch (factor) {
    case BlendFactor::Zero:
      return GL_ZERO;
    case BlendFactor::One:
      return GL_ONE;
    case BlendFactor::SrcColor:
      return GL_SRC_COLOR;
    case BlendFactor::OneMinusSrcColor:
      return GL_ONE_MINUS_SRC_COLOR;
    case BlendFactor::SrcAlpha:
      return GL_SRC_ALPHA;
    case BlendFactor::OneMinusSrcAlpha:
      return GL_ONE_MINUS_SRC_ALPHA;
    case BlendFactor::DstAlpha:
      return GL_DST_ALPHA;
    case BlendFactor::OneMinusDstAlpha:
      return GL_ONE_MINUS_DST_ALPHA;
    case BlendFactor::DstColor:
      return GL_DST_COLOR;
    case BlendFactor::OneMinusDstColor:
      return GL_ONE_MINUS_DST_COLOR;
  }
  KAWA_UNREACHABLE();
}

GLenum map_blend_op(BlendOp op) {
  switch (op) {
    case BlendOp::Add:
      return GL_FUNC_ADD;
    case BlendOp::Subtract:
      return GL_FUNC_SUBTRACT;
    case BlendOp::ReverseSubtract:
      return GL_FUNC_REVERSE_SUBTRACT;
    case BlendOp::Min:
      return GL_MIN;
    case BlendOp::Max:
      return GL_MAX;
  }
  KAWA_UNREACHABLE();
}

GLenum map_compare_op(CompareOp op) {
  switch (op) {
    case CompareOp::Never:
      return GL_NEVER;
    case CompareOp::Less:
      return GL_LESS;
    case CompareOp::Equal:
      return GL_EQUAL;
    case CompareOp::LessOrEqual:
      return GL_LEQUAL;
    case CompareOp::Greater:
      return GL_GREATER;
    case CompareOp::NotEqual:
      return GL_NOTEQUAL;
    case CompareOp::GreaterOrEqual:
      return GL_GEQUAL;
    case CompareOp::Always:
      return GL_ALWAYS;
  }
  KAWA_UNREACHABLE();
}

GLenum map_primitive_topology(PrimitiveTopology top) {
  switch (top) {
    case PrimitiveTopology::Triangles:
      return GL_TRIANGLES;
    case PrimitiveTopology::TriangleStrip:
      return GL_TRIANGLE_STRIP;
    case PrimitiveTopology::Lines:
      return GL_LINES;
    case PrimitiveTopology::LineStrip:
      return GL_LINE_STRIP;
    case PrimitiveTopology::Points:
      return GL_POINTS;
  }
  KAWA_UNREACHABLE();
}

struct GLTexFormat {
  GLenum internal_format;
  GLenum gl_format;
  GLenum gl_type;
};

GLTexFormat map_texture_format(TextureFormat format) {
  switch (format) {
    case TextureFormat::RGBA8:
      return {GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE};
    case TextureFormat::RGB8:
      return {GL_RGB8, GL_RGB, GL_UNSIGNED_BYTE};
    case TextureFormat::RG8:
      return {GL_RG8, GL_RG, GL_UNSIGNED_BYTE};
    case TextureFormat::R8:
      return {GL_R8, GL_RED, GL_UNSIGNED_BYTE};
    case TextureFormat::Depth24Stencil8:
      return {GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8};
  }
  KAWA_UNREACHABLE();
}

GLint unpack_alignment_for(TextureFormat format) {
  switch (format) {
    case TextureFormat::RGB8:
      [[fallthrough]];
    case TextureFormat::RG8:
      [[fallthrough]];
    case TextureFormat::R8:
      return 1;
    case TextureFormat::RGBA8:
      [[fallthrough]];
    case TextureFormat::Depth24Stencil8:
      return 4;
  }
  KAWA_UNREACHABLE();
}

struct GLVertexFormat {
  GLint size;
  GLenum type;
  GLboolean normalized;
};

GLVertexFormat map_vertex_format(VertexFormat format) {
  switch (format) {
    case VertexFormat::Float:
      return {1, GL_FLOAT, GL_FALSE};
    case VertexFormat::Float2:
      return {2, GL_FLOAT, GL_FALSE};
    case VertexFormat::Float3:
      return {3, GL_FLOAT, GL_FALSE};
    case VertexFormat::Float4:
      return {4, GL_FLOAT, GL_FALSE};
    case VertexFormat::UByte4Norm:
      return {4, GL_UNSIGNED_BYTE, GL_TRUE};
  }
  KAWA_UNREACHABLE();
}

GLenum map_filter(TextureFilter filter) {
  switch (filter) {
    case TextureFilter::Nearest:
      return GL_NEAREST;
    case TextureFilter::Linear:
      return GL_LINEAR;
    case TextureFilter::NearestMipmapNearest:
      return GL_NEAREST_MIPMAP_NEAREST;
    case TextureFilter::LinearMipmapLinear:
      return GL_LINEAR_MIPMAP_LINEAR;
    case TextureFilter::NearestMipmapLinear:
      return GL_NEAREST_MIPMAP_LINEAR;
    case TextureFilter::LinearMipmapNearest:
      return GL_LINEAR_MIPMAP_NEAREST;
  }
  KAWA_UNREACHABLE();
}

GLenum map_buffer_target(BufferUsage usage) {
  switch (usage) {
    case BufferUsage::Vertex:
    case BufferUsage::DynamicStream:
      return GL_ARRAY_BUFFER;
    case BufferUsage::Index:
      return GL_ELEMENT_ARRAY_BUFFER;
    case BufferUsage::Uniform:
      return GL_UNIFORM_BUFFER;
  }
  KAWA_UNREACHABLE();
}

GLenum map_buffer_usage(BufferUsage usage) {
  return (usage == BufferUsage::DynamicStream || usage == BufferUsage::Uniform) ? GL_DYNAMIC_DRAW
                                                                                : GL_STATIC_DRAW;
}

GLenum map_wrap(TextureWrap wrap) {
  switch (wrap) {
    case TextureWrap::Repeat:
      return GL_REPEAT;
    case TextureWrap::ClampToEdge:
      return GL_CLAMP_TO_EDGE;
    case TextureWrap::MirroredRepeat:
      return GL_MIRRORED_REPEAT;
  }
  KAWA_UNREACHABLE();
}

} // namespace

GLContext::GLContext() {}

GLContext::~GLContext() {
  shutdown();
}

bool GLContext::init(void* proc_loader) {
  if (_initialized) {
    return true;
  }

  if (!gladLoadGLLoader((GLADloadproc)proc_loader)) {
    kawa_error("Failed to initialize GLAD");
    return false;
  }

  _initialized = true;
  return true;
}

void GLContext::shutdown() {
  if (!_initialized) {
    return;
  }
  for (auto& [fbo, entry] : _render_targets) {
    if (entry.depth_rbo != 0) {
      glDeleteRenderbuffers(1, &entry.depth_rbo);
    }
    GLuint id = fbo;
    glDeleteFramebuffers(1, &id);
  }
  _render_targets.clear();

  for (auto& [tex_id, _] : _textures) {
    GLuint id = tex_id;
    glDeleteTextures(1, &id);
  }
  _textures.clear();

  for (auto& entry : _pipelines) {
    if (entry.vao != 0) {
      glDeleteVertexArrays(1, &entry.vao);
      entry.vao = 0;
    }
  }
  _pipelines.clear();

  for (auto& [buf_id, _] : _buffer_targets) {
    GLuint id = buf_id;
    glDeleteBuffers(1, &id);
  }
  _buffer_targets.clear();

  _current_vao = 0;
  _current_vertex_stride = 0;
  _initialized = false;
}

void GLContext::begin_frame() {
  kawa_assert(_initialized);
}

void GLContext::end_frame() {
  kawa_assert(_initialized);
}

void GLContext::set_viewport(u32 x, u32 y, u32 width, u32 height) {
  kawa_assert(_initialized);
  glCheckError(glViewport(x, y, width, height));
}

void GLContext::clear(u32 flags, const Vec4f32& clear_color, f32 clear_depth) {
  kawa_assert(_initialized);
  GLbitfield mask = 0;
  if (flags & CLEAR_COLOR) {
    mask |= GL_COLOR_BUFFER_BIT;
    glClearColor(clear_color.x, clear_color.y, clear_color.z, clear_color.w);
  }
  if (flags & CLEAR_DEPTH) {
    mask |= GL_DEPTH_BUFFER_BIT;
    glClearDepth(clear_depth);
  }
#if 0 // add this later
  if (flags & CLEAR_STENCIL) {
    mask |= GL_STENCIL_BUFFER_BIT;
    glClearStencil(clear_stencil);
  }
#endif
  if (mask != 0) {
    glClear(mask);
  }
}

NullBuffer GLContext::create_buffer(BufferUsage usage, size_t size) {
  kawa_assert(_initialized);
  kawa_assert(size > 0);
  GLuint id = 0;
  glCheckError(glGenBuffers(1, &id));
  if (id == 0) {
    return nullopt;
  }
  const GLenum target = map_buffer_target(usage);
  glCheckError(glBindBuffer(target, id));
  glCheckError(
    glBufferData(target, static_cast<GLsizeiptr>(size), nullptr, map_buffer_usage(usage)));
  glCheckError(glBindBuffer(target, 0));
  _buffer_targets.emplace(id, target);
  return static_cast<Buffer>(id);
}

NullBuffer GLContext::create_buffer(BufferUsage usage, Span<const u8> data) {
  kawa_assert(_initialized);
  kawa_assert(data.size() > 0);
  GLuint id = 0;
  glCheckError(glGenBuffers(1, &id));
  if (id == 0) {
    return nullopt;
  }
  const GLenum target = map_buffer_target(usage);
  glCheckError(glBindBuffer(target, id));
  glCheckError(glBufferData(target, static_cast<GLsizeiptr>(data.size_bytes()), data.data(),
                            map_buffer_usage(usage)));
  glCheckError(glBindBuffer(target, 0));
  _buffer_targets.emplace(id, target);
  return static_cast<Buffer>(id);
}

void GLContext::update_buffer(Buffer buffer, size_t offset, const void* data, size_t size) {
  kawa_assert(buffer != BUFFER_NONE);
  kawa_assert(_initialized);
  kawa_assert(data && size > 0);
  const auto id = static_cast<GLuint>(buffer);
  const auto it = _buffer_targets.find(id);
  const GLenum target = (it != _buffer_targets.end()) ? it->second : GL_ARRAY_BUFFER;
  glCheckError(glBindBuffer(target, id));
  glCheckError(
    glBufferSubData(target, static_cast<GLintptr>(offset), static_cast<GLsizeiptr>(size), data));
  glCheckError(glBindBuffer(target, 0));
}

void GLContext::destroy_buffer(Buffer buffer) {
  kawa_assert(_initialized);
  if (buffer == BUFFER_NONE) {
    return;
  }
  auto id = static_cast<GLuint>(buffer);
  _buffer_targets.erase(id);
  glDeleteBuffers(1, &id);
}

NullTexture GLContext::create_texture(const TextureDesc& desc, const void* data) {
  kawa_assert(_initialized);
  if (desc.width == 0 || desc.height == 0) {
    return nullopt;
  }

  const auto [internal_format, gl_format, gl_type] = map_texture_format(desc.format);

  GLsizei levels = 1;
  if (desc.mipmaps) {
    levels = static_cast<GLsizei>(std::floor(std::log2(std::max(desc.width, desc.height)))) + 1;
  }

  GLuint id = 0;
  glCheckError(glGenTextures(1, &id));
  if (id == 0) {
    return nullopt;
  }

  glCheckError(glBindTexture(GL_TEXTURE_2D, id));
  glCheckError(glTexStorage2D(GL_TEXTURE_2D, levels, internal_format, desc.width, desc.height));
  glCheckError(
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, map_filter(desc.sampler.min_filter)));
  glCheckError(
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, map_filter(desc.sampler.mag_filter)));
  glCheckError(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, map_wrap(desc.sampler.wrap_u)));
  glCheckError(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, map_wrap(desc.sampler.wrap_v)));
  glCheckError(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, levels - 1));

  if (data) {
    const GLint align = unpack_alignment_for(desc.format);
    if (align != 4) {
      glPixelStorei(GL_UNPACK_ALIGNMENT, align);
    }
    glCheckError(
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, desc.width, desc.height, gl_format, gl_type, data));
    if (align != 4) {
      glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    }
    if (desc.mipmaps) {
      glCheckError(glGenerateMipmap(GL_TEXTURE_2D));
    }
  }
  glCheckError(glBindTexture(GL_TEXTURE_2D, 0));

  _textures.emplace(id, TextureEntry{desc.format, desc.mipmaps});
  return static_cast<Texture>(id);
}

void GLContext::update_texture(Texture tex, u32 x, u32 y, u32 width, u32 height,
                               const void* data) {

  kawa_assert(_initialized);
  kawa_assert(tex != TEXTURE_NONE);
  if (!data || width == 0 || height == 0) {
    return;
  }

  const auto id = static_cast<GLuint>(tex);
  auto it = _textures.find(id);
  if (it == _textures.end()) {
    return;
  }

  const auto [internal_format, gl_format, gl_type] = map_texture_format(it->second.format);
  glCheckError(glBindTexture(GL_TEXTURE_2D, id));
  const GLint align = unpack_alignment_for(it->second.format);
  if (align != 4) {
    glPixelStorei(GL_UNPACK_ALIGNMENT, align);
  }
  glCheckError(glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, gl_format, gl_type, data));
  if (align != 4) {
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  }
  if (it->second.mipmaps) {
    glCheckError(glGenerateMipmap(GL_TEXTURE_2D));
  }
  glCheckError(glBindTexture(GL_TEXTURE_2D, 0));
}

void GLContext::destroy_texture(Texture tex) {
  kawa_assert(_initialized);
  if (tex == TEXTURE_NONE) {
    return;
  }
  auto id = static_cast<GLuint>(tex);
  glDeleteTextures(1, &id);
  _textures.erase(id);
}

NullRenderTarget GLContext::create_render_target(const RenderTargetDesc& desc) {
  kawa_assert(_initialized);
  if (desc.width == 0 || desc.height == 0) {
    return nullopt;
  }

  const TextureDesc color_desc{
    .width = desc.width,
    .height = desc.height,
    .format = desc.color_format,
    .mipmaps = false,
    .sampler = desc.sampler,
  };
  auto color_tex = create_texture(color_desc, nullptr);
  if (!color_tex) {
    return nullopt;
  }

  GLuint fbo = 0;
  glCheckError(glGenFramebuffers(1, &fbo));
  if (fbo == 0) {
    destroy_texture(*color_tex);
    return nullopt;
  }

  glCheckError(glBindFramebuffer(GL_FRAMEBUFFER, fbo));
  glCheckError(glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                                      static_cast<GLuint>(*color_tex), 0));

  GLuint depth_rbo = 0;
  if (desc.has_depth) {
    glCheckError(glGenRenderbuffers(1, &depth_rbo));
    glCheckError(glBindRenderbuffer(GL_RENDERBUFFER, depth_rbo));
    glCheckError(
      glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, desc.width, desc.height));
    glCheckError(glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
                                           GL_RENDERBUFFER, depth_rbo));
    glCheckError(glBindRenderbuffer(GL_RENDERBUFFER, 0));
  }

  const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
  glCheckError(glBindFramebuffer(GL_FRAMEBUFFER, 0));
  if (status != GL_FRAMEBUFFER_COMPLETE) {
    kawa_error("Incomplete framebuffer: 0x{:X}", status);
    if (depth_rbo != 0) {
      glDeleteRenderbuffers(1, &depth_rbo);
    }
    glDeleteFramebuffers(1, &fbo);
    destroy_texture(*color_tex);
    return nullopt;
  }

  _render_targets.emplace(fbo, RenderTargetEntry{*color_tex, depth_rbo, desc.width, desc.height});
  return static_cast<RenderTarget>(fbo);
}

void GLContext::destroy_render_target(RenderTarget rt) {
  kawa_assert(_initialized);
  if (rt == RENDER_TARGET_NONE) {
    return;
  }
  const auto fbo = static_cast<GLuint>(rt);
  auto it = _render_targets.find(fbo);
  if (it != _render_targets.end()) {
    if (it->second.depth_rbo != 0) {
      glDeleteRenderbuffers(1, &it->second.depth_rbo);
    }
    destroy_texture(it->second.color_texture);
    _render_targets.erase(it);
  }
  glDeleteFramebuffers(1, &fbo);
}

void GLContext::bind_render_target(NullRenderTarget rt) {
  kawa_assert(_initialized);
  const GLuint fbo = rt ? static_cast<GLuint>(*rt) : 0;
  glCheckError(glBindFramebuffer(GL_FRAMEBUFFER, fbo));
}

NullTexture GLContext::render_target_color_texture(RenderTarget rt) {
  kawa_assert(_initialized);
  auto it = _render_targets.find(static_cast<GLuint>(rt));
  if (it == _render_targets.end()) {
    return nullopt;
  }
  return it->second.color_texture;
}

namespace {

GLuint compile_shader(GLenum type, std::string_view source) {
  auto shader = glCreateShader(type);
  if (shader == 0) {
    return 0;
  }
  const GLchar* src_ptr = source.data();
  const auto src_len = static_cast<GLint>(source.size());
  glShaderSource(shader, 1, &src_ptr, &src_len);
  glCompileShader(shader);

  GLint status;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
  if (status != GL_TRUE) {
    GLint log_len = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_len);
    if (log_len > 0) {
      std::string log(log_len, '\0');
      glGetShaderInfoLog(shader, log_len, nullptr, log.data());
      kawa_error("GLSL shader compilation failed: {}", log);
    }
    glDeleteShader(shader);
    return 0;
  }
  return shader;
}

GLuint link_program(GLuint vert_shader, GLuint frag_shader) {
  auto program = glCreateProgram();
  if (program == 0) {
    return 0;
  }
  glAttachShader(program, vert_shader);
  glAttachShader(program, frag_shader);
  glLinkProgram(program);

  GLint status;
  glGetProgramiv(program, GL_LINK_STATUS, &status);
  if (status != GL_TRUE) {
    GLint log_len = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_len);
    if (log_len > 0) {
      std::string log(log_len, '\0');
      glGetProgramInfoLog(program, log_len, nullptr, log.data());
      kawa_error("GLSL program linking failed: {}", log);
    }
    glDeleteProgram(program);
    return 0;
  }
  return program;
}

GLuint compile_program(std::string_view vert_source, std::string_view frag_source) {
  auto vert = compile_shader(GL_VERTEX_SHADER, vert_source);
  if (vert == 0) {
    return 0;
  }

  auto frag = compile_shader(GL_FRAGMENT_SHADER, frag_source);
  if (frag == 0) {
    glDeleteShader(vert);
    return 0;
  }

  auto program = link_program(vert, frag);
  glDeleteShader(vert);
  glDeleteShader(frag);
  return program;
}

} // namespace

NullShader GLContext::create_shader(std::string_view vert_src, std::string_view frag_src) {
  kawa_assert(_initialized);
  GLuint program = compile_program(vert_src, frag_src);
  if (program == 0) {
    return nullopt;
  }

  return static_cast<Shader>(program);
}

void GLContext::destroy_shader(Shader shader) {
  kawa_assert(_initialized);
  if (shader == SHADER_NONE) {
    return;
  }
  auto id = static_cast<GLuint>(shader);
  glDeleteProgram(id);
}

NullPipeline GLContext::create_pipeline(const PipelineDesc& desc) {
  kawa_assert(_initialized);
  GLuint vao = 0;
  glCheckError(glGenVertexArrays(1, &vao));
  if (vao == 0) {
    return nullopt;
  }

  glCheckError(glBindVertexArray(vao));
  for (const auto& attr : desc.vertex_layout.attributes) {
    const auto fmt = map_vertex_format(attr.format);
    glCheckError(glEnableVertexAttribArray(attr.location));
    glCheckError(
      glVertexAttribFormat(attr.location, fmt.size, fmt.type, fmt.normalized, attr.offset));
    glCheckError(glVertexAttribBinding(attr.location, 0));
  }
  glCheckError(glBindVertexArray(_current_vao));

  _pipelines.emplace_back(
    PipelineEntry{desc, static_cast<GLuint>(desc.shader), vao, desc.vertex_layout.stride});
  return static_cast<Pipeline>(_pipelines.size());
}

void GLContext::destroy_pipeline(Pipeline pip) {
  kawa_assert(_initialized);
  if (pip == PIPELINE_NONE) {
    return;
  }
  const auto idx = static_cast<size_t>(pip);
  kawa_assert(idx <= _pipelines.size());
  auto& entry = _pipelines[idx - 1];
  if (entry.vao != 0) {
    glDeleteVertexArrays(1, &entry.vao);
    entry.vao = 0;
  }
  entry.program_id = 0;
}

void GLContext::bind_pipeline(Pipeline pip) {
  kawa_assert(_initialized);
  kawa_assert(pip != PIPELINE_NONE);
  const auto idx = static_cast<size_t>(pip);
  kawa_assert(idx <= _pipelines.size());

  const auto& entry = _pipelines[idx - 1];
  if (!entry.program_id) {
    return; // deleted
  }

  _topology = entry.desc.topology;
  _current_vao = entry.vao;
  _current_vertex_stride = entry.vertex_stride;
  glCheckError(glBindVertexArray(entry.vao));
  glCheckError(glUseProgram(entry.program_id));

  // rasterizer
  if (entry.desc.rasterizer.cull_mode == CullMode::None) {
    glCheckError(glDisable(GL_CULL_FACE));
  } else {
    glCheckError(glEnable(GL_CULL_FACE));
    glCheckError(
      glCullFace(entry.desc.rasterizer.cull_mode == CullMode::Front ? GL_FRONT : GL_BACK));
  }
  glCheckError(
    glFrontFace(entry.desc.rasterizer.front_face == FrontFace::CounterClockwise ? GL_CCW : GL_CW));

  if (entry.desc.rasterizer.polygon_offset_enabled) {
    glCheckError(glEnable(GL_POLYGON_OFFSET_FILL));
    glCheckError(glPolygonOffset(entry.desc.rasterizer.polygon_offset_factor,
                                 entry.desc.rasterizer.polygon_offset_units));
  } else {
    glCheckError(glDisable(GL_POLYGON_OFFSET_FILL));
  }

  // depth/stencil
  if (entry.desc.depth_stencil.depth_test) {
    glCheckError(glEnable(GL_DEPTH_TEST));
  } else {
    glCheckError(glDisable(GL_DEPTH_TEST));
  }
  glCheckError(glDepthMask(entry.desc.depth_stencil.depth_write ? GL_TRUE : GL_FALSE));
  glCheckError(glDepthFunc(map_compare_op(entry.desc.depth_stencil.depth_func)));

  // blend
  if (entry.desc.blend.enabled) {
    glCheckError(glEnable(GL_BLEND));
    glCheckError(glBlendFuncSeparate(
      map_blend_factor(entry.desc.blend.src_color), map_blend_factor(entry.desc.blend.dst_color),
      map_blend_factor(entry.desc.blend.src_alpha), map_blend_factor(entry.desc.blend.dst_alpha)));
    glCheckError(glBlendEquationSeparate(map_blend_op(entry.desc.blend.color_op),
                                         map_blend_op(entry.desc.blend.alpha_op)));
  } else {
    glCheckError(glDisable(GL_BLEND));
  }
}

void GLContext::bind_vertex(Buffer buff, size_t offset) {
  kawa_assert(_initialized);
  kawa_assert(buff != BUFFER_NONE);
  kawa_assert(_current_vao != 0);
  glCheckError(glBindVertexBuffer(0, static_cast<GLuint>(buff), static_cast<GLintptr>(offset),
                                  static_cast<GLsizei>(_current_vertex_stride)));
}

void GLContext::bind_index(Buffer buff, size_t offset) {
  kawa_assert(_initialized);
  kawa_assert(buff != BUFFER_NONE);
  kawa_assert(_current_vao != 0);
  KAWA_UNUSED(offset);
  glCheckError(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLuint>(buff)));
}

void GLContext::bind_uniform_buffer(u32 slot, Buffer buff, size_t offset, size_t size) {
  kawa_assert(_initialized);
  kawa_assert(buff != BUFFER_NONE);
  kawa_assert(size > 0);
  glCheckError(glBindBufferRange(GL_UNIFORM_BUFFER, slot, static_cast<GLuint>(buff),
                                 static_cast<GLintptr>(offset), static_cast<GLsizeiptr>(size)));
}

void GLContext::bind_texture(u32 slot, Texture tex) {
  kawa_assert(_initialized);
  kawa_assert(tex != TEXTURE_NONE);
  glCheckError(glActiveTexture(GL_TEXTURE0 + slot));
  glCheckError(glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(tex)));
}

void GLContext::draw(u32 vert_start, u32 vert_count) {
  kawa_assert(_initialized);
  glCheckError(glDrawArrays(map_primitive_topology(_topology), vert_start, vert_count));
}

void GLContext::draw_indexed(u32 idx_start, u32 idx_count) {
  kawa_assert(_initialized);
  glCheckError(
    glDrawElements(map_primitive_topology(_topology), idx_count, GL_UNSIGNED_INT,
                   reinterpret_cast<void*>(static_cast<uintptr_t>(idx_start * sizeof(u32)))));
}

} // namespace kawa::rhi
