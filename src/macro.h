#ifndef KAWA_MACRO_H
#define KAWA_MACRO_H

#include <stdint.h>
#include <stdlib.h>

#define KAWA_NOOP         (void)0
#define KAWA_UNUSED(expr) (void)(true ? KAWA_NOOP : ((void)(expr)))

#ifdef NDEBUG
#define KAWA_ABORT() ::abort()
#else
#ifdef __clang__
#define KAWA_ABORT() __builtin_debugtrap()
#else
#define KAWA_ABORT() __builtin_trap()
#endif
#endif

#if defined(_MSC_VER)
#define KAWA_INLINE   __forceinline
#define KAWA_NOINLINE __declspec((noinline))
#define KAWA_NORETURN __declspec((noreturn))
#elif defined(__GNUC__) || defined(__MINGW32__)
#define KAWA_INLINE   inline __attribute__((__always_inline__))
#define KAWA_NOINLINE __attribute__((__noinline__))
#define KAWA_NORETURN __attribute__((__noreturn__))
#elif defined(__clang__)
#define KAWA_INLINE   __forceinline__
#define KAWA_NOINLINE __noinline__
#define KAWA_NORETURN __noreturn__
#else
#define KAWA_INLINE inline
#define KAWA_NOINLINE
#endif

#define KAWA_APPLY_VA_ARGS_(M, args) M args
#define KAWA_APPLY_VA_ARGS(M, ...)   KAWA_APPLY_VA_ARGS_(M, (__VA_ARGS__))

#define KAWA_NARG_(_0, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, \
                   _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, _29, _30, _31, \
                   _32, _33, ...)                                                             \
  _33

#define KAWA_EMPTY_MACRO
#define KAWA_NARG(...)                                                                            \
  KAWA_APPLY_VA_ARGS(KAWA_NARG_, KAWA_EMPTY_MACRO __VA_OPT__(, ) __VA_ARGS__, 32, 31, 30, 29, 28, \
                     27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9,   \
                     8, 7, 6, 5, 4, 3, 2, 1, 0, KAWA_EMPTY_MACRO)

#define KAWA_JOIN__(lhs, rhs) lhs##rhs
#define KAWA_JOIN_(lhs, rhs)  KAWA_JOIN__(lhs, rhs)
#define KAWA_JOIN(lhs, rhs)   KAWA_JOIN_(lhs, rhs)

#define KAWA_STRINGIFY_(a) #a
#define KAWA_STRINGIFY(a)  KAWA_STRINGIFY_(a)

#define KAWA_LIKELY(_arg)   __builtin_expect(!!(_arg), !0)
#define KAWA_UNLIKELY(_arg) __builtin_expect(!!(_arg), 0)
#define KAWA_UNREACHABLE()  __builtin_unreachable()

#define kawa_panic(_msg)                                                  \
  do {                                                                    \
    ::kawa__panic_handler(__FILE__, __PRETTY_FUNCTION__, __LINE__, _msg); \
  } while (0)

#define kawa_todo_1(_msg) kawa_panic("TODO: " _msg)
#define kawa_todo_0()     kawa_panic("TODO")
#define kawa_todo(...) \
  KAWA_APPLY_VA_ARGS(KAWA_JOIN(kawa_todo_, KAWA_NARG(__VA_ARGS__)), __VA_ARGS__)

#define kawa_assert_2(_cond, _msg)                                       \
  do {                                                                   \
    if (KAWA_UNLIKELY(!(_cond))) {                                       \
      kawa_panic("Assertion failure (" KAWA_STRINGIFY(_cond) ") " _msg); \
    }                                                                    \
  } while (0)

#define kawa_assert_1(_cond)                                       \
  do {                                                             \
    if (KAWA_UNLIKELY(!(_cond))) {                                 \
      kawa_panic("Assertion failure (" KAWA_STRINGIFY(_cond) ")"); \
    }                                                              \
  } while (0)

#define kawa_assert(...) \
  KAWA_APPLY_VA_ARGS(KAWA_JOIN(kawa_assert_, KAWA_NARG(__VA_ARGS__)), __VA_ARGS__)

#define KAWA_NO_MOVE(_typename)    \
  _typename(_typename&&) = delete; \
  _typename& operator=(_typename&&) = delete
#define KAWA_NO_COPY(_typename)         \
  _typename(const _typename&) = delete; \
  _typename& operator=(const _typename&) = delete
#define KAWA_DEFAULT_MOVE(_typename)         \
  _typename(_typename&&) noexcept = default; \
  _typename& operator=(_typename&&) noexcept = default
#define KAWA_DEFAULT_COPY(_typename)              \
  _typename(const _typename&) noexcept = default; \
  _typename& operator=(const _typename&) = default
#define KAWA_ROF_DEFAULT_NO_COPY(_typename) \
  ~_typename() noexcept = default;          \
  KAWA_NO_COPY(_typename);                  \
  KAWA_DEFAULT_MOVE(_typename);

#define KAWA_HANDLE(_typename) typedef struct _typename##_T* _typename
#define KAWA_SIZED_HANDLE(_typename, size_, align_)   \
  namespace detail {                                  \
  static constexpr size_t _typename##_size = size_;   \
  static constexpr size_t _typename##_align = align_; \
  }                                                   \
  struct _typename;                                   \
  using _typename##Buff =                             \
    TypeBuffer<_typename, detail::_typename##_size, detail::_typename##_align>;

#define KAWA_CHECK_HANDLE(_typename)                             \
  static_assert(sizeof(_typename) == detail::_typename##_size,   \
                "Size mismatch in " KAWA_STRINGIFY(_typename));  \
  static_assert(alignof(_typename) <= detail::_typename##_align, \
                "Alignment mismatch in " KAWA_STRINGIFY(_typename))

#ifdef __cplusplus
extern "C" {
#endif

KAWA_NORETURN void kawa__panic_handler(const char* file, const char* func, int line,
                                       const char* msg);

#ifdef __cplusplus
} // extern "C"
#endif

// This allows us to catch thrown `sol::error` messages from `sol::protected_function_result`.
// Maybe we should instead define a custom exception handler in sol. For now this should be fine
// as long as we use LuaJIT AND we have compiler support for exception interop
#define SOL_EXCEPTIONS_SAFE_PROPAGATION 0

#endif // KAWA_MACRO_H
