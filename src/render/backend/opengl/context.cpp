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
    case TextureFormat::R8:
      return {GL_R8, GL_RED, GL_UNSIGNED_BYTE};
    case TextureFormat::Depth24Stencil8:
      return {GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8};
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
  _initialized = false;
}

void GLContext::begin_frame() {
  kawa_assert(_initialized);
  glBindVertexArray(_vao);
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
  glCheckError(glCreateBuffers(1, &id));
  if (id == 0) {
    return nullopt;
  }
  const GLbitfield flags = (usage == BufferUsage::DynamicStream) ? GL_DYNAMIC_STORAGE_BIT : 0;
  glCheckError(glNamedBufferStorage(id, size, nullptr, flags));
  return static_cast<Buffer>(id);
}

NullBuffer GLContext::create_buffer(BufferUsage usage, Span<const u8> data) {
  kawa_assert(_initialized);
  kawa_assert(data.size() > 0);
  GLuint id = 0;
  glCheckError(glCreateBuffers(1, &id));
  if (id == 0) {
    return nullopt;
  }
  const GLbitfield flags = (usage == BufferUsage::DynamicStream) ? GL_DYNAMIC_STORAGE_BIT : 0;
  glCheckError(glNamedBufferStorage(id, data.size_bytes(), data.data(), flags));
  return static_cast<Buffer>(id);
}

void GLContext::update_buffer(Buffer buffer, size_t offset, const void* data, size_t size) {
  kawa_assert(buffer != BUFFER_NONE);
  kawa_assert(_initialized);
  kawa_assert(data && size > 0);
  glNamedBufferSubData(static_cast<GLuint>(buffer), offset, size, data);
}

void GLContext::destroy_buffer(Buffer buffer) {
  kawa_assert(_initialized);
  if (buffer == BUFFER_NONE) {
    return;
  }
  auto id = static_cast<GLuint>(buffer);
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
  glCheckError(glCreateTextures(GL_TEXTURE_2D, 1, &id));
  if (id == 0) {
    return nullopt;
  }

  glCheckError(glTextureStorage2D(id, levels, internal_format, desc.width, desc.height));
  glCheckError(
    glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, map_filter(desc.sampler.min_filter)));
  glCheckError(
    glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, map_filter(desc.sampler.mag_filter)));
  glCheckError(glTextureParameteri(id, GL_TEXTURE_WRAP_S, map_wrap(desc.sampler.wrap_u)));
  glCheckError(glTextureParameteri(id, GL_TEXTURE_WRAP_T, map_wrap(desc.sampler.wrap_v)));
  glCheckError(glTextureParameteri(id, GL_TEXTURE_MAX_LEVEL, levels - 1));

  if (data) {
    glCheckError(
      glTextureSubImage2D(id, 0, 0, 0, desc.width, desc.height, gl_format, gl_type, data));
    if (desc.mipmaps) {
      glCheckError(glGenerateTextureMipmap(id));
    }
  }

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
  glCheckError(glTextureSubImage2D(id, 0, x, y, width, height, gl_format, gl_type, data));
  if (it->second.mipmaps) {
    glCheckError(glGenerateTextureMipmap(id));
  }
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
  _pipelines.emplace_back(desc, desc.shader);
  return static_cast<Pipeline>(_pipelines.size());
}

void GLContext::destroy_pipeline(Pipeline pip) {
  kawa_assert(_initialized);
  if (pip == PIPELINE_NONE) {
    return;
  }
  const auto idx = static_cast<size_t>(pip);
  kawa_assert(idx <= _pipelines.size());
  _pipelines[idx - 1].program_id = 0;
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
  KAWA_UNUSED(offset);
  // TODO: define buffer format
  // glVertexArrayVertexBuffer(_vao, 0, static_cast<GLuint>(buff), offset, sizeof(Vertex));
}

void GLContext::bind_index(Buffer buff, size_t offset) {
  kawa_assert(_initialized);
  kawa_assert(buff != BUFFER_NONE);
  KAWA_UNUSED(offset);
  glCheckError(glVertexArrayElementBuffer(_vao, static_cast<GLuint>(buff)));
}

void GLContext::bind_texture(u32 slot, Texture tex) {
  kawa_assert(_initialized);
  kawa_assert(tex != TEXTURE_NONE);
  glCheckError(glBindTextureUnit(slot, static_cast<GLuint>(tex)));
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
