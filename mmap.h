#pragma once
#include "buffer.h"
#include "mode.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
#include <boost/filesystem.hpp>
#include <boost/utility.hpp>
#pragma GCC diagnostic pop

namespace kdb {

class FileMemoryMapping : public boost::noncopyable {
 public:
  FileMemoryMapping();
  explicit FileMemoryMapping(const boost::filesystem::path& path,
                             Mode mode,
                             size_t size);
  FileMemoryMapping(FileMemoryMapping&& other);
  ~FileMemoryMapping();
  FileMemoryMapping& operator=(FileMemoryMapping&& other);

  void close();
  void truncateAndClose(size_t length = 0);
  void sync();

  template <typename WriteableT>
  WriteableT write(size_t offset = 0, size_t length = 0);

  template <typename ReadableT>
  ReadableT read(size_t offset = 0, size_t length = 0) const;

  const char* readRaw() const;
  char* writeRaw();

  size_t getLength() const { return len_; }
  size_t fstatLength() const;
  bool newfile() const { return newfile_; }

  void growCapacity(size_t capacity);
  bool remap();

  bool isOpen() const { return fd_ >= 0; }
  Mode getMode() const { return mode_; }

  size_t getAppendPoint() const { return append_point_; }

 protected:
  boost::filesystem::path path_;
  int fd_;
  char* ptr_;
  size_t len_;
  size_t append_point_;
  Mode mode_;
  bool newfile_;
};

template <typename ReadableT>
ReadableT FileMemoryMapping::read(size_t offset, size_t length) const {
  if (!length) length = len_ - offset;

  if (offset + length > len_)
    throw MAKE_EXCEPT("request extends past end of buffer");

  return ReadableT(ptr_ + offset, length);
}

template <typename WriteableT>
WriteableT FileMemoryMapping::write(size_t offset, size_t length) {
  if (!isWriteOrAppend(mode_)) {
    throw MAKE_EXCEPT("mapping is not writable");
  }

  if (!length) length = len_ - offset;

  append_point_ = offset + length;

  if (append_point_ > len_) {
    growCapacity(append_point_);
  }

  return WriteableT(ptr_ + offset, length);
}

inline const char* FileMemoryMapping::readRaw() const {
  // if (!isRead(mode_))
  //  throw MAKE_EXCEPT( "mapping is not readable" );
  return ptr_;
}

inline char* FileMemoryMapping::writeRaw() {
  if (mode_ != Mode::WRITE && mode_ != Mode::APPEND) {
    throw MAKE_EXCEPT("mapping is not writable");
  }
  return ptr_;
}

}  // namespace kdb
