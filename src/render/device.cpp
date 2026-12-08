#include "render/device.hpp"

#include "render/backend/opengl/context.hpp"

namespace kawa::rhi {

Unq<IRenderDevice> IRenderDevice::create_device(RenderBackend type) {
  switch (type) {
    case RenderBackend::CoreOpenGL:
      return std::make_unique<GLContext>();
  }
  KAWA_UNREACHABLE();
}

} // namespace kawa::rhi
