#pragma once

#include <cstring>
#include <string>
#include <iostream>
#include <algorithm>

namespace kdb {

// (char *, size_t) pair that walks and talks like a const std::string &, but
// (1) It does not own the underlying data.
// (2) .data() is not necessarily null-terminated.
template <typename T>
class BasicStringPiece {
  template <typename>
  struct int_ {
    typedef int type;
  };

  static constexpr bool kIsConst = std::is_const<T>::value;

 public:
  using iterator = T*;

  constexpr BasicStringPiece() noexcept : p_{nullptr}, len_{0} {}

  BasicStringPiece(T* p) noexcept : p_{p}, len_{strlen(p)} {}
  template <size_t N>
  BasicStringPiece(T(&arr)[N]) noexcept : p_{arr}, len_{N - 1} {}
  BasicStringPiece(T* p, size_t len) noexcept : p_{p}, len_{len} {}
  template <typename U,
            typename int_<decltype(std::declval<U>().begin())>::type = 0,
            typename = std::enable_if_t<!std::is_const<U>::value || kIsConst>>
  BasicStringPiece(U&& u) noexcept
      : BasicStringPiece{u.begin(), u.end()} {}

  template <typename Iterator>
  BasicStringPiece(Iterator begin, Iterator end) noexcept : p_{&*begin},
                                                            len_(end - begin) {}

  T* data() const { return p_; }
  size_t size() const { return len_; }
  T& operator[](ssize_t i) const { return p_[i]; }

  bool empty() const { return len_ == 0; }
  iterator begin() const { return p_; }
  iterator end() const { return p_ + len_; }

  auto rbegin() const { return std::reverse_iterator<T*>(end()); }
  auto rend() const { return std::reverse_iterator<T*>(begin()); }

  std::string toString() const { return std::string{}; }

  bool startsWith(BasicStringPiece<const T> s) const {
    if (s.size() > size()) return false;
    return std::memcmp(p_, s.data(), s.size() * sizeof(T)) == 0;
  }

  BasicStringPiece drop(size_t n) const {
    return BasicStringPiece{p_ + n, len_ - n};
  }
  BasicStringPiece rdrop(size_t n) const {
    return BasicStringPiece{p_, len_ - n};
  }
  BasicStringPiece take(size_t n) const { return BasicStringPiece{p_, n}; }
  iterator find(T c) const { return std::find(begin(), end(), c); }

 private:
  T* p_;
  size_t len_;
};

template <>
inline std::string BasicStringPiece<char>::toString() const {
  return std::string{p_, p_ + len_};
}

template <>
inline std::string BasicStringPiece<const char>::toString() const {
  return std::string{p_, p_ + len_};
}

template <typename T>
inline std::ostream& operator<<(std::ostream& os, BasicStringPiece<T> s) {
  if (!s.empty()) {
    std::string delim;
    for (auto v : s) {
      os << delim << v;
      delim = ',';
    }
    return os;
  } else {
    return os;
  }
}

template <>
inline std::ostream& operator<<(std::ostream& os,
                                BasicStringPiece<char> s) {
  if (!s.empty())
    return os.write(s.data(), s.size());
  else
    return os;
}

template <>
inline std::ostream& operator<<(std::ostream& os,
                                BasicStringPiece<const char> s) {
  if (!s.empty())
    return os.write(s.data(), s.size());
  else
    return os;
}

template <typename T>
inline bool operator==(BasicStringPiece<T> a, BasicStringPiece<T> s) {
  if (a.size() != s.size()) return false;
  return !memcmp(a.data(), s.data(), a.size() * sizeof(T));
}

template <typename T>
inline bool operator<(BasicStringPiece<T> a, BasicStringPiece<T> s) {
  size_t shorter = std::min(a.size(), s.size());
  int m = memcmp(a.data(), s.data(), shorter * sizeof(T));
  if (m) return m < 0;
  return a.size() < s.size();
}

template <typename T>
inline bool operator<=(BasicStringPiece<T> a, BasicStringPiece<T> s) {
  size_t shorter = std::min(a.size(), s.size());
  int m = memcmp(a.data(), s.data(), shorter * sizeof(T));
  if (m) return m < 0;
  return shorter == a.size();
}

template <typename T>
inline bool operator>(BasicStringPiece<T> a, BasicStringPiece<T> s) {
  return s < a;
}
template <typename T>
inline bool operator>=(BasicStringPiece<T> a, BasicStringPiece<T> s) {
  return s <= a;
}
template <typename T>
inline bool operator!=(BasicStringPiece<T> a, BasicStringPiece<T> s) {
  return !(a == s);
}

template <typename T>
inline bool operator==(BasicStringPiece<T> a, const std::string& s) {
  return a == BasicStringPiece<T>(s);
}
template <typename T>
inline bool operator==(BasicStringPiece<T> a, const char* s) {
  return a == BasicStringPiece<T>(s);
}
template <typename T>
inline bool operator!=(BasicStringPiece<T> a, const std::string& s) {
  return a != BasicStringPiece<T>(s);
}
template <typename T>
inline bool operator!=(BasicStringPiece<T> a, const char* s) {
  return a != BasicStringPiece<T>(s);
}
template <typename T>
inline bool operator<=(BasicStringPiece<T> a, const std::string& s) {
  return a <= BasicStringPiece<T>(s);
}
template <typename T>
inline bool operator<=(BasicStringPiece<T> a, const char* s) {
  return a <= BasicStringPiece<T>(s);
}
template <typename T>
inline bool operator>=(BasicStringPiece<T> a, const std::string& s) {
  return a >= BasicStringPiece<T>(s);
}
template <typename T>
inline bool operator>=(BasicStringPiece<T> a, const char* s) {
  return a >= BasicStringPiece<T>(s);
}
template <typename T>
inline bool operator<(BasicStringPiece<T> a, const std::string& s) {
  return a < BasicStringPiece<T>(s);
}
template <typename T>
inline bool operator<(BasicStringPiece<T> a, const char* s) {
  return a < BasicStringPiece<T>(s);
}
template <typename T>
inline bool operator>(BasicStringPiece<T> a, const std::string& s) {
  return a > BasicStringPiece<T>(s);
}
template <typename T>
inline bool operator>(BasicStringPiece<T> a, T* s) {
  return a > BasicStringPiece<T>(s);
}

template <typename T>
inline bool operator==(const std::string& a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) == s;
}
template <typename T>
inline bool operator==(const char* a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) == s;
}
template <typename T>
inline bool operator!=(const std::string& a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) != s;
}
template <typename T>
inline bool operator!=(const char* a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) != s;
}
template <typename T>
inline bool operator<=(const std::string& a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) <= s;
}
template <typename T>
inline bool operator<=(const char* a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) <= s;
}
template <typename T>
inline bool operator>=(const std::string& a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) >= s;
}
template <typename T>
inline bool operator>=(const char* a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) >= s;
}
template <typename T>
inline bool operator<(const std::string& a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) < s;
}
template <typename T>
inline bool operator<(const char* a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) < s;
}
template <typename T>
inline bool operator>(const std::string& a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) > s;
}
template <typename T>
inline bool operator>(const char* a, BasicStringPiece<T> s) {
  return BasicStringPiece<T>(a) > s;
}

using StringPiece = BasicStringPiece<char>;
using CStringPiece = BasicStringPiece<const char>;

}
