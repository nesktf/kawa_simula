#pragma once

#include "core.hpp"

namespace kawa::rhi {

KAWA_NON_NULL_ENUM_HANDLE(Texture, TEXTURE_NONE, u32,
                          0); // 0 to match opengl, this handle is just GLuint
KAWA_NON_NULL_ENUM_HANDLE(Buffer, BUFFER_NONE, u32,
                          0); // 0 to match opengl, this handle is just GLuint
KAWA_NON_NULL_ENUM_HANDLE(Pipeline, PIPELINE_NONE, u32,
                          0); // 0 to match opengl, this handle is just GLuint
KAWA_NON_NULL_ENUM_HANDLE(Shader, SHADER_NONE, u32,
                          0); // 0 to match opengl, this handle is just GLuint
KAWA_NON_NULL_ENUM_HANDLE(RenderTarget, RENDER_TARGET_NONE, u32,
                          0); // 0 to match opengl, this handle is just GLuint

using Mat4f32 = ran::Mat4f32;
using Vec4f32 = ran::Vec4f32;
using Vec3f32 = ran::Vec3f32;
using Vec2f32 = ran::Vec2f32;

enum class BufferUsage : u8 {
  Vertex,
  Index,
  Uniform,
  DynamicStream,
};

enum class TextureFormat : u8 {
  RGBA8,
  RGB8,
  RG8,
  R8,
  Depth24Stencil8,
};

enum class VertexFormat : u8 {
  Float,
  Float2,
  Float3,
  Float4,
  UByte4Norm,
};

struct VertexAttribute {
  u32 location = 0;
  VertexFormat format = VertexFormat::Float2;
  u32 offset = 0;
};

struct VertexLayout {
  u32 stride = 0;
  InlineVec<VertexAttribute, 8> attributes{};
};

enum class TextureFilter : u8 {
  Nearest,
  Linear,
  NearestMipmapNearest,
  LinearMipmapLinear,
  NearestMipmapLinear,
  LinearMipmapNearest,
};

enum class TextureWrap : u8 {
  Repeat,
  ClampToEdge,
  MirroredRepeat,
};

enum class PrimitiveTopology : u8 {
  Triangles,
  TriangleStrip,
  Lines,
  LineStrip,
  Points,
};

enum class CullMode : u8 {
  None,
  Front,
  Back,
};

enum class FrontFace : u8 {
  CounterClockwise,
  Clockwise,
};

enum class BlendFactor : u8 {
  Zero,
  One,
  SrcColor,
  OneMinusSrcColor,
  SrcAlpha,
  OneMinusSrcAlpha,
  DstAlpha,
  OneMinusDstAlpha,
  DstColor,
  OneMinusDstColor,
};

enum class BlendOp : u8 {
  Add,
  Subtract,
  ReverseSubtract,
  Min,
  Max,
};

enum class CompareOp : u8 {
  Never,
  Less,
  Equal,
  LessOrEqual,
  Greater,
  NotEqual,
  GreaterOrEqual,
  Always,
};

struct RasterizerDesc {
  CullMode cull_mode = CullMode::Back;
  FrontFace front_face = FrontFace::CounterClockwise;
  f32 line_width = 1.0f;
  f32 polygon_offset_factor = 0.0f;
  f32 polygon_offset_units = 0.0f;
  bool polygon_offset_enabled = false;
};

struct BlendDesc {
  bool enabled = false;
  BlendFactor src_color = BlendFactor::SrcAlpha;
  BlendFactor dst_color = BlendFactor::OneMinusSrcAlpha;
  BlendOp color_op = BlendOp::Add;
  BlendFactor src_alpha = BlendFactor::One;
  BlendFactor dst_alpha = BlendFactor::Zero;
  BlendOp alpha_op = BlendOp::Add;
};

struct DepthStencilDesc {
  bool depth_test = true;
  bool depth_write = true;
  CompareOp depth_func = CompareOp::LessOrEqual;
};

struct PipelineDesc {
  Shader shader;
  PrimitiveTopology topology = PrimitiveTopology::Triangles;
  VertexLayout vertex_layout{};
  RasterizerDesc rasterizer{};
  BlendDesc blend{};
  DepthStencilDesc depth_stencil{};
};

struct SamplerDesc {
  TextureFilter min_filter = TextureFilter::NearestMipmapLinear;
  TextureFilter mag_filter = TextureFilter::Nearest;
  TextureWrap wrap_u = TextureWrap::Repeat;
  TextureWrap wrap_v = TextureWrap::Repeat;
  bool mipmaps = false;
};

struct TextureDesc {
  u32 width = 0;
  u32 height = 0;
  TextureFormat format = TextureFormat::RGBA8;
  bool mipmaps = false;
  SamplerDesc sampler{};
};

struct RenderTargetDesc {
  u32 width = 0;
  u32 height = 0;
  TextureFormat color_format = TextureFormat::RGBA8;
  bool has_depth = false;
  SamplerDesc sampler{
    .min_filter = TextureFilter::Linear,
    .mag_filter = TextureFilter::Linear,
    .wrap_u = TextureWrap::ClampToEdge,
    .wrap_v = TextureWrap::ClampToEdge,
    .mipmaps = false,
  };
};

enum ClearFlags {
  CLEAR_COLOR = 0x01,
  CLEAR_DEPTH = 0x02,
  CLEAR_STENCIL = 0x04,
};

enum class RenderBackend {
  CoreOpenGL,
};

class IRenderDevice {
public:
  static Unq<IRenderDevice> create_device(RenderBackend type);

public:
  virtual ~IRenderDevice() = default;

public:
  virtual bool init(void* proc_loader) = 0;
  virtual void shutdown() = 0;
  virtual void begin_frame() = 0;
  virtual void end_frame() = 0;
  virtual void set_viewport(u32 x, u32 y, u32 width, u32 height) = 0;
  virtual void clear(u32 flags, const Vec4f32& clear_color, f32 clear_depth = 1.f) = 0;

public:
  virtual NullBuffer create_buffer(BufferUsage usage, size_t size) = 0;
  virtual NullBuffer create_buffer(BufferUsage usage, Span<const u8> data) = 0;
  virtual void update_buffer(Buffer buffer, size_t offset, const void* data, size_t size) = 0;
  virtual void destroy_buffer(Buffer buffer) = 0;

public:
  virtual NullTexture create_texture(const TextureDesc& desc, const void* data) = 0;
  virtual void update_texture(Texture tex, u32 x, u32 y, u32 width, u32 height,
                              const void* data) = 0;
  virtual void destroy_texture(Texture tex) = 0;

public:
  virtual NullRenderTarget create_render_target(const RenderTargetDesc& desc) = 0;
  virtual void destroy_render_target(RenderTarget rt) = 0;
  virtual void bind_render_target(NullRenderTarget rt) = 0;
  virtual NullTexture render_target_color_texture(RenderTarget rt) = 0;

public:
  virtual NullShader create_shader(std::string_view vert_src, std::string_view frag_src) = 0;
  virtual void destroy_shader(Shader shader) = 0;

public:
  virtual NullPipeline create_pipeline(const PipelineDesc& desc) = 0;
  virtual void destroy_pipeline(Pipeline pip) = 0;

public:
  virtual void bind_pipeline(Pipeline pip) = 0;
  virtual void bind_vertex(Buffer buff, size_t offset) = 0;
  virtual void bind_index(Buffer buff, size_t offset) = 0;
  virtual void bind_uniform_buffer(u32 slot, Buffer buff, size_t offset, size_t size) = 0;
  virtual void bind_texture(u32 slot, Texture tex) = 0;

public:
  virtual void draw(u32 vert_start, u32 vert_count) = 0;
  virtual void draw_indexed(u32 idx_start, u32 idx_count) = 0;

public:
  virtual RenderBackend type() = 0;
  virtual std::string_view name() = 0;
};

} // namespace kawa::rhi
