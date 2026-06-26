#pragma once

#include <type_traits>
#include <string>
#include <sstream>
#include <stdexcept>
#include <cstdarg>

#define V_LIKELY(x) __builtin_expect(!!(x), 1)
#define V_UNLIKELY(x) __builtin_expect(!!(x), 0)
#define UNUSED(x) x __attribute__((__unused__))

namespace kdb {

namespace detail {
enum class Nil {};
constexpr Nil nil_dummy = {};
}

#if !defined(__clang__) && __GNUG__ && __GNUC__ < 5
template <typename _T>
using TriviallyCopyableP = std::has_trivial_copy_constructor<_T>;
#else
template <typename _T>
using TriviallyCopyableP = std::is_trivially_copyable<_T>;
#endif

template <typename _Condition>
using VEnableIf = typename std::enable_if<_Condition::value, detail::Nil>::type;
#define ENABLE_IF(_c) kdb::VEnableIf<_c> = kdb::detail::nil_dummy

template <typename _Buf>
inline void format(_Buf&) {}

template <typename _Buf, typename _Head, typename... _Tail>
inline void format(_Buf& buf, const _Head& head, const _Tail&... tail) {
  buf << head;
  format(buf, tail...);
}

template <typename... _Args>
inline std::string stringize(const _Args&... args) {
  std::stringstream buf;
  format(buf, args...);
  return buf.str();
}

inline std::string vsprintf(const char* fmt, va_list& ap) {
  char buf[4096];

  ::vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);

  return buf;
}

inline std::string vsprintf(const std::string& fmt, va_list& ap) {
  return vsprintf(fmt.c_str(), ap);
}

std::string strprintf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

inline std::string strprintf(const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  return vsprintf(fmt, ap);
}

}
