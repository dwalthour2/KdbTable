#pragma once
#include <type_traits>

namespace kdb {

enum class Mode { READ = 0, WRITE = 1, APPEND = 2 };

typedef std::underlying_type<Mode>::type ModeT;

inline bool isRead(Mode m) { return m == Mode::READ; }
inline bool isWrite(Mode m) { return m == Mode::WRITE; }
inline bool isWriteOrAppend(Mode m) {
  return m == Mode::WRITE || m == Mode::APPEND;
}
inline bool isAppend(Mode m) { return m == Mode::APPEND; }
}  // namespace kdb
