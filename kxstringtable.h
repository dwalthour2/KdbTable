#pragma once

#include "kxzmmap.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
#include <boost/filesystem.hpp>
#pragma GCC diagnostic pop

namespace kdb {

template <typename StorageT>
class ListTable {
 public:
  ListTable(const boost::filesystem::path& path,
            kdb::Mode mode,
            CompressionAlgo compress)
      : path_(path.parent_path() / (path.filename().string() + "#")),
        mode_(mode),
        mapping_(path_, mode_, compress),
        size_(0),
        compress_(compress) {
    if (!kdb::isRead(mode_)) {
      if (mapping_.newfile()) {
        size_ = 0;
      } else {
        size_ = mapping_.getLength();
      }
    } else {
      size_ = mapping_.getLength();
    }
  }

  ~ListTable() { close(); }

  const StorageT* read(size_t offset, size_t length) {
    kdb::SimpleReadableBuffer readbuf = mapping_.read(offset, length);
    return reinterpret_cast<const StorageT*>(readbuf.ensure(length));
  }

  size_t write(size_t begin, const StorageT* s, size_t l) {
    if (begin != size_) return size_t(-1);
    if (l == 0) return size_;
    kdb::SimpleWriteableBuffer writebuf = mapping_.append(size_, l);
    StorageT* writeptr = reinterpret_cast<StorageT*>(writebuf.ensure(l));
    memcpy(writeptr, s, l);
    size_ += l;
    return size_;
  }

  void close() {
    if (mapping_.isOpen()) {
      if (kdb::isRead(mode_)) {
        mapping_.close();
      } else if (compress_ != NO_COMPRESSION) {
        mapping_.truncateAndClose();
      } else {
        mapping_.truncateAndClose(size_);
      }
      size_ = 0;
    }
  }

  std::string getFileName() const { return path_.string(); }

  size_t getFileSize() const { return boost::filesystem::file_size(path_); }

  // Uncompressed byte length of the companion (tracks appended bytes).
  size_t length() const { return size_; }

 private:
  boost::filesystem::path path_;
  kdb::Mode mode_;
  KxZippedFileMemoryMapping mapping_;
  size_t size_;
  CompressionAlgo compress_;
};

}  // namespace kdb
