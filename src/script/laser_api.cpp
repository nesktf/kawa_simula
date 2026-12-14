#include "script/context_impl.hpp"

namespace kawa {

void LuaContext::register_laser(const NamespacedKey& id, sol::table args) {
  KAWA_UNUSED(id);
  KAWA_UNUSED(args);
}

} // namespace kawa
