#pragma once

#include "misc.h"
#include <iostream>

namespace kdb {

template <typename _Ex = std::runtime_error, typename... _Args>
_Ex make_except(const _Args&... args) {
  return _Ex(stringize(args...));
}

template <typename... _Args>
void warn(const _Args&... args) {
  format(std::cerr, "WARNING: ", args...);
  std::cerr << std::endl;
}

[[noreturn]] void ABORT();
[[noreturn]] void ABORT(const char *msg);
[[noreturn]] inline void ABORT(const std::string& msg) { ABORT(msg.c_str()); }

template <typename... _Args>
[[noreturn]] void ABORT(const _Args&... args) {
  ABORT(stringize(args...));
}

template <typename... _Args>
[[noreturn]] void ABORTF(const _Args&... args) {
  ABORT(strprintf(args...));
}

#define MAKE_EXCEPT(args...) make_except(args);

}
