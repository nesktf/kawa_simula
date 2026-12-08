#pragma once

#include "render/device.hpp"

#include <glad/glad.h>

#include <unordered_map>

namespace kawa::rhi {

class GLContext final : public IRenderDevice {
public:
  struct PipelineEntry {
    PipelineDesc desc;
    GLuint program_id;
  };

  struct TextureEntry {
    TextureFormat format;
    bool mipmaps;
  };

public:
  GLContext();
  ~GLContext() override;
  KAWA_NO_MOVE(GLContext);
  KAWA_NO_COPY(GLContext);

public:
  bool init(void* proc_loader) override;
  void shutdown() override;
  void begin_frame() override;
  void end_frame() override;
  void set_viewport(u32 x, u32 y, u32 width, u32 height) override;
  void clear(u32 flags, const Vec4f32& clear_color, f32 clear_depth = 1.f) override;

public:
  NullBuffer create_buffer(BufferUsage usage, size_t size) override;
  NullBuffer create_buffer(BufferUsage usage, Span<const u8> data) override;
  void update_buffer(Buffer buffer, size_t offset, const void* data, size_t size) override;
  void destroy_buffer(Buffer buffer) override;

public:
  NullTexture create_texture(const TextureDesc& desc, const void* data) override;
  void update_texture(Texture tex, u32 x, u32 y, u32 width, u32 height, const void* data) override;
  void destroy_texture(Texture tex) override;

public:
  NullShader create_shader(std::string_view vert_src, std::string_view frag_src) override;
  void destroy_shader(Shader shader) override;

public:
  NullPipeline create_pipeline(const PipelineDesc& desc) override;
  void destroy_pipeline(Pipeline pip) override;

public:
  void bind_pipeline(Pipeline pip) override;
  void bind_vertex(Buffer buff, size_t offset) override;
  void bind_index(Buffer buff, size_t offset) override;
  void bind_texture(u32 slot, Texture tex) override;

public:
  void draw(u32 vert_start, u32 vert_count) override;
  void draw_indexed(u32 idx_start, u32 idx_count) override;

public:
  RenderBackend type() override { return RenderBackend::CoreOpenGL; }

  std::string_view name() override { return "OpengGL 4.6"; }

private:
  std::unordered_map<GLuint, TextureEntry> _textures;
  Vec<PipelineEntry> _pipelines;
  PrimitiveTopology _topology{};
  GLuint _vao{};
  bool _initialized = false;
};

} // namespace kawa::rhi
