#pragma once
#include "tags.h"
#include "error.h"
#include "misc.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <memory>

namespace kdb {

class ReadableBuffer;
class WriteableBuffer;

namespace detail {

class StringHandler {
 public:
  virtual ~StringHandler() {}
  virtual void read(ReadableBuffer& buf, std::string&) = 0;
  virtual void write(WriteableBuffer& buf, const std::string&) = 0;
};

template <typename _Mode>
class BufferBase;

template <typename _Mode>
class BufferWindow;

template <>
class BufferWindow<READ> {
 public:
  typedef const char* held;

  virtual ~BufferWindow() {}

  virtual void init(held& ptr, size_t& len, size_t& cur) = 0;
  virtual held ensure(size_t n) = 0;
  virtual void advance(size_t n) = 0;
  virtual void reset() = 0;
  virtual bool empty() const = 0;

  virtual void replenish() = 0;
};

template <>
class BufferWindow<WRITE> {
 public:
  typedef char* held;

  virtual ~BufferWindow() {}

  virtual void init(held& ptr, size_t& len, size_t& cur) = 0;
  virtual void flush(bool done = false) = 0;
  virtual held ensure(size_t n) = 0;
  virtual void advance(size_t n) = 0;
  virtual void reset() = 0;
  virtual size_t physical() const = 0;
  virtual void replenish() = 0;
};

template <typename _Mode>
class BufferBase {
 public:
  typedef BufferWindow<_Mode> window_type;
  typedef typename BufferWindow<_Mode>::held held_type;

  BufferBase(BufferBase&& other)
      : ptr_(other.ptr_),
        len_(other.len_),
        cur_(other.cur_),
        rec_(other.rec_),
        tot_(other.tot_),
        win_(std::move(other.win_)),
        str_(other.str_) {
    if (win_) win_->init(ptr_, len_, cur_);
  }

  BufferBase(std::unique_ptr<window_type> window,
             detail::StringHandler* str = 0)
      : ptr_(0),
        len_(0),
        cur_(0),
        rec_(-1),
        tot_(0),
        win_(std::move(window)),
        str_(str) {
    win_->init(ptr_, len_, cur_);
  }

  BufferBase(held_type ptr,
             size_t len,
             size_t cur = 0,
             detail::StringHandler* str = 0)
      : ptr_(ptr), len_(len), cur_(cur), rec_(-1), tot_(0), str_(str) {}

  BufferBase& operator=(BufferBase&& other) {
    std::swap(ptr_, other.ptr_);
    std::swap(len_, other.len_);
    std::swap(cur_, other.cur_);
    std::swap(rec_, other.rec_);
    std::swap(tot_, other.tot_);
    std::swap(win_, other.win_);
    std::swap(str_, other.str_);

    if (win_) win_->init(ptr_, len_, cur_);

    return *this;
  }

  bool windowed() const { return !!win_; }

  size_t consumed() const { return tot_; }

  size_t windowRemain() const { return len_ - cur_; }

  size_t windowConsumed() const { return cur_; }

  size_t windowSize() const { return len_; }

  size_t recordRemain() const { return rec_ - cur_; }

  held_type ensure(size_t n) { return ensure_simpl(n) ?: win_->ensure(n); }

  held_type unsafe() { return ptr_ + cur_; }

  held_type unsafe(size_t offset) { return ptr_ + offset; }

  void advance(size_t n) {
    if (!ensure_simpl(n)) win_->advance(n);
  }

  void reset() {
    if (win_) {
      win_->reset();
    } else {
      cur_ = 0;
      tot_ = 0;
      rec_ = -1;
    }
  }

  void replenish(size_t n) {
    if (win_ && windowRemain() < n) win_->replenish();
  }

  detail::StringHandler* stringHandler() const { return str_; }

  void stringHandler(detail::StringHandler* str) { str_ = str; }

  void setRecordBoundary(size_t value = -1) { rec_ = value; }

 protected:
  held_type current() { return ptr_ + cur_; }

  held_type ensure_simpl(size_t n) {
    if (tot_ + n > rec_)
      throw MAKE_EXCEPT("attempt to read past record boundary");

    tot_ += n;

    if ((cur_ + n) <= len_) {
      held_type result = ptr_ + cur_;
      cur_ += n;
      return result;
    }

    if (!win_) badSize(n, len_ - cur_);

    return 0;
  }

  void badSize(size_t n, size_t remain) const {
    throw MAKE_EXCEPT("attempted to reserve ", n, " byte(s) when only ", remain,
                      " byte(s) remain");
  }

  held_type ptr_;
  size_t len_;
  size_t cur_;
  size_t rec_;
  size_t tot_;
  std::unique_ptr<window_type> win_;
  detail::StringHandler* str_;
};

template <typename _Mode>
class SimpleBufferBase {
 public:
  typedef BufferWindow<_Mode> window_type;
  typedef typename BufferWindow<_Mode>::held held_type;

  SimpleBufferBase(SimpleBufferBase&& other)
      : ptr_(other.ptr_),
        len_(other.len_),
        cur_(other.cur_),
        rec_(other.rec_),
        tot_(other.tot_),
        str_(other.str_) {}

  SimpleBufferBase(held_type ptr,
                   size_t len,
                   size_t cur = 0,
                   detail::StringHandler* str = 0)
      : ptr_(ptr), len_(len), cur_(cur), rec_(-1), tot_(0), str_(str) {}

  SimpleBufferBase& operator=(SimpleBufferBase&& other) {
    std::swap(ptr_, other.ptr_);
    std::swap(len_, other.len_);
    std::swap(cur_, other.cur_);
    std::swap(rec_, other.rec_);
    std::swap(tot_, other.tot_);
    std::swap(str_, other.str_);

    return *this;
  }

  bool windowed() const { return false; }

  size_t consumed() const { return tot_; }

  size_t windowRemain() const { return len_ - cur_; }

  size_t windowConsumed() const { return cur_; }

  size_t windowSize() const { return len_; }

  size_t recordRemain() const { return rec_ - cur_; }

  held_type ensure(size_t n) { return ensure_simpl(n); }

  held_type unsafe() { return ptr_ + cur_; }

  held_type unsafe(size_t offset) { return ptr_ + offset; }

  void reset() {
    cur_ = 0;
    tot_ = 0;
    rec_ = -1;
  }

  detail::StringHandler* stringHandler() const { return str_; }

  void stringHandler(detail::StringHandler* str) { str_ = str; }

  void setRecordBoundary(size_t value = -1) { rec_ = value; }

 protected:
  held_type current() { return ptr_ + cur_; }

  held_type ensure_simpl(size_t n) {
    if (tot_ + n > rec_)
      throw MAKE_EXCEPT("attempt to read past record boundary");

    tot_ += n;

    if ((cur_ + n) <= len_) {
      held_type result = ptr_ + cur_;
      cur_ += n;
      return result;
    }

    badSize(n, len_ - cur_);

    return 0;
  }

  void badSize(size_t n, size_t remain) const {
    throw MAKE_EXCEPT("attempted to reserve ", n, " byte(s) when only ", remain,
                      " byte(s) remain");
  }

  held_type ptr_;
  size_t len_;
  size_t cur_;
  size_t rec_;
  size_t tot_;
  detail::StringHandler* str_;
};

}  // namespace detail

class ReadableBuffer : public detail::BufferBase<READ> {
 public:
  typedef detail::BufferBase<READ> base;
  typedef typename base::window_type window_type;
  typedef typename base::held_type held_type;
  static constexpr bool readable = true;
  static constexpr bool writeable = false;

  using base::base;

  ReadableBuffer child(size_t offset, size_t len, bool rebase = true) const {
    if (base::windowed())
      throw MAKE_EXCEPT("windowed buffer cannot have children");
    if (len > base::len_ - offset) badSize(len, base::len_ - offset);
    if (rebase) return ReadableBuffer(ptr_ + offset, len, 0, str_);
    return ReadableBuffer(ptr_, len + offset, offset, str_);
  }

  bool empty() const { return !windowRemain() && (!win_ || win_->empty()); }

  void bytes(char* bytes, size_t n) {
    ::memcpy(bytes, base::ensure(n), n);
  }

  template <typename _T, ENABLE_IF(TriviallyCopyableP<_T>)>
  void read(_T& val) {
    bytes(static_cast<char*>(&val), sizeof(_T));
  }

  template <typename _T, ENABLE_IF(TriviallyCopyableP<_T>)>
  _T read() {
    _T val;
    read(val);
    return val;
  }

  template <typename _T>
  const _T* ref() {
    return reinterpret_cast<const _T*>(base::ensure(sizeof(_T)));
  }
};

inline ReadableBuffer& get_buf(ReadableBuffer* buf) { return *buf; }

inline const ReadableBuffer& get_buf(const ReadableBuffer* buf) { return *buf; }

/* ************************************* *
 *                                       *
 * ************************************* */
class WriteableBuffer : public detail::BufferBase<WRITE> {
 public:
  typedef detail::BufferBase<WRITE> base;
  typedef typename base::window_type window_type;
  typedef typename base::held_type held_type;
  static constexpr bool readable = false;
  static constexpr bool writeable = true;

  using base::base;

  WriteableBuffer child(size_t offset, size_t len) const {
    if (base::windowed())
      throw MAKE_EXCEPT("windowed buffer cannot have children");
    if (len > base::len_ - offset) badSize(len, base::len_ - offset);
    return WriteableBuffer(ptr_ + offset, len, 0, str_);
  }

  void flush(bool done = false) {
    if (win_) win_->flush(done);
  }

  size_t physical() const { return win_ ? win_->physical() : tot_; }

  void bytes(const char* bytes, size_t n) {
    ::memcpy(base::ensure(n), bytes, n);
  }

  template <typename _T, ENABLE_IF(TriviallyCopyableP<_T>)>
  void write(const _T& val, unsigned n = 1) {
    for (unsigned i = 0; i < n; ++i) bytes((const char*)&val, sizeof(_T));
  }

  void write(char val, unsigned n) {
    ::memset(base::ensure(n), val, n);
  }

  char* ensure(size_t n) { return base::ensure(n); }

  template <typename _T>
  _T* ensure() {
    return reinterpret_cast<_T*>(base::ensure(sizeof(_T)));
  }
};

inline WriteableBuffer& get_buf(WriteableBuffer* buf) { return *buf; }

inline const WriteableBuffer& get_buf(const WriteableBuffer* buf) {
  return *buf;
}

class SimpleReadableBuffer : public detail::SimpleBufferBase<READ> {
 public:
  typedef detail::SimpleBufferBase<READ> base;
  typedef typename base::window_type window_type;
  typedef typename base::held_type held_type;
  static constexpr bool readable = true;
  static constexpr bool writeable = false;

  using base::base;

  SimpleReadableBuffer child(size_t offset,
                             size_t len,
                             bool rebase = true) const {
    if (base::windowed())
      throw MAKE_EXCEPT("windowed buffer cannot have children");
    if (len > base::len_ - offset) badSize(len, base::len_ - offset);
    if (rebase) return SimpleReadableBuffer(ptr_ + offset, len, 0, str_);
    return SimpleReadableBuffer(ptr_, len + offset, offset, str_);
  }

  bool empty() const { return !windowRemain(); }

  void bytes(char* bytes, size_t n) {
    ::memcpy(bytes, base::ensure(n), n);
  }

  template <typename _T, ENABLE_IF(TriviallyCopyableP<_T>)>
  void read(_T& val) {
    bytes(static_cast<char*>(&val), sizeof(_T));
  }

  template <typename _T, ENABLE_IF(TriviallyCopyableP<_T>)>
  _T read() {
    _T val;
    read(val);
    return val;
  }

  template <typename _T>
  const _T* ref() {
    return reinterpret_cast<const _T*>(base::ensure(sizeof(_T)));
  }
};

inline SimpleReadableBuffer& get_buf(SimpleReadableBuffer* buf) { return *buf; }

inline const SimpleReadableBuffer& get_buf(const SimpleReadableBuffer* buf) {
  return *buf;
}

/* ************************************* *
 *                                       *
 * ************************************* */
class SimpleWriteableBuffer : public detail::SimpleBufferBase<WRITE> {
 public:
  typedef detail::SimpleBufferBase<WRITE> base;
  typedef typename base::window_type window_type;
  typedef typename base::held_type held_type;
  static constexpr bool readable = false;
  static constexpr bool writeable = true;

  using base::base;

  SimpleWriteableBuffer child(size_t offset, size_t len) const {
    if (base::windowed())
      throw MAKE_EXCEPT("windowed buffer cannot have children");
    if (len > base::len_ - offset) badSize(len, base::len_ - offset);
    return SimpleWriteableBuffer(ptr_ + offset, len, 0, str_);
  }

  void flush(bool /*done = false*/) {}

  size_t physical() const { return tot_; }

  void bytes(const char* bytes, size_t n) {
    ::memcpy(base::ensure(n), bytes, n);
  }

  template <typename _T, ENABLE_IF(TriviallyCopyableP<_T>)>
  void write(const _T& val, unsigned n = 1) {
    for (unsigned i = 0; i < n; ++i) bytes((const char*)&val, sizeof(_T));
  }

  void write(char val, unsigned n) {
    ::memset(base::ensure(n), val, n);
  }

  char* ensure(size_t n) { return base::ensure(n); }

  template <typename _T>
  _T* ensure() {
    return reinterpret_cast<_T*>(base::ensure(sizeof(_T)));
  }
};

inline SimpleWriteableBuffer& get_buf(SimpleWriteableBuffer* buf) {
  return *buf;
}

inline const SimpleWriteableBuffer& get_buf(const SimpleWriteableBuffer* buf) {
  return *buf;
}

}  // namespace kdb
