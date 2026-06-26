#include "mmap.h"
//#include "base/compiler.h"
#include "error.h"

#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <iostream>
#include <string.h>
#include <unistd.h>

namespace kdb {

size_t pad_to_page_boundary(size_t size) {
  static size_t page = sysconf(_SC_PAGE_SIZE);
  return (size + page - 1) & ~(page - 1);
}

size_t floor_to_page_boundary(size_t size) {
  static size_t page = sysconf(_SC_PAGE_SIZE);
  return size & ~(page - 1);
}

FileMemoryMapping::FileMemoryMapping()
    : path_(),
      fd_(-1),
      ptr_(nullptr),
      len_(0),
      mode_(Mode::READ),
      newfile_(false) {}

FileMemoryMapping::FileMemoryMapping(const boost::filesystem::path& path,
                                     Mode mode,
                                     size_t size)
    : path_(path),
      fd_(-1),
      ptr_(nullptr),
      len_(0),
      append_point_(0),
      mode_(mode),
      newfile_(false) {
  if (!(isRead(mode) || isAppend(mode) || size > 0)) {
    throw MAKE_EXCEPT("FileMemoryMapping size, when writing, must be greater than 0: ", size);
  }

  void* mapped = 0;

  if (isRead(mode) || isAppend(mode)) {
    fd_ = ::open(path.c_str(), (isRead(mode) ? O_RDONLY : O_RDWR));
    if (V_UNLIKELY(-1 == fd_)) {
      if (isRead(mode)) {
        throw MAKE_EXCEPT("failed to open input file ", path, " - ",
                          strerror(errno), " (", errno, ")");
      } else {
        mode = Mode::WRITE;  // try to open again as write
        if (!size) size = pad_to_page_boundary(1 << 12);
      }
    } else {
      size_t sz = fstatLength();
      if (!size || size < sz || isRead(mode)) size = sz;
      if (!size) throw MAKE_EXCEPT(path, " is empty");
      if (isAppend(mode)) {
        append_point_ = sz;
        size = pad_to_page_boundary(size);
        if (sz < size) {
          char dummy = 0;
          if (V_UNLIKELY((-1 == ::lseek(fd_, size - 1, SEEK_SET)) ||
                         (-1 == ::write(fd_, &dummy, 1))))
            throw MAKE_EXCEPT("failed to size output file ", path, " - ",
                              strerror(errno), " (", errno, ")");
        }
      }

      mapped = ::mmap(nullptr, pad_to_page_boundary(size),
                      (isRead(mode) ? PROT_READ : PROT_WRITE | PROT_READ),
                      (isRead(mode) ? MAP_PRIVATE | MAP_NORESERVE
                                    : MAP_SHARED | MAP_NORESERVE),
                      fd_, 0);
      if (V_UNLIKELY(MAP_FAILED == mapped))
        throw MAKE_EXCEPT("failed to mmap input file ", path, " ", size, " - ",
                          strerror(errno), " (", errno, ")");
    }
  }
  if (isWrite(mode)) {
    fd_ = ::open(path.c_str(), O_CREAT | O_TRUNC | O_RDWR,
                 S_IWUSR | S_IRUSR | S_IWGRP | S_IRGRP | S_IROTH);
    if (V_LIKELY(-1 == fd_))
      throw MAKE_EXCEPT("failed to create output file ", path, " - ",
                        strerror(errno), " (", errno, ")");

    if (!size) size = 1LL << 12;  // 4 kB
    len_ = pad_to_page_boundary(size);

    char dummy = 0;
    if (V_UNLIKELY((-1 == ::lseek(fd_, size - 1, SEEK_SET)) ||
                   (-1 == ::write(fd_, &dummy, 1))))
      throw MAKE_EXCEPT("failed to size output file ", path, " - ",
                        strerror(errno), " (", errno, ")");

    mapped = ::mmap(nullptr, len_, PROT_WRITE | PROT_READ,
                    MAP_SHARED | MAP_NORESERVE, fd_, 0);
    if (V_UNLIKELY(MAP_FAILED == mapped))
      throw MAKE_EXCEPT("failed to mmap output file ", path, " - ",
                        strerror(errno), " (", errno, ")");

    newfile_ = true;
  }

  ptr_ = reinterpret_cast<char*>(mapped);
  len_ = size;
}

FileMemoryMapping::FileMemoryMapping(FileMemoryMapping&& other)
    : path_(other.path_),
      fd_(other.fd_),
      ptr_(other.ptr_),
      len_(other.len_),
      mode_(other.mode_),
      newfile_(other.newfile_) {
  other.fd_ = -1;
  other.ptr_ = nullptr;
  other.len_ = 0;
}

FileMemoryMapping::~FileMemoryMapping() {
  if (ptr_) ::munmap(ptr_, len_);

  if (fd_ >= 0) ::close(fd_);
}

FileMemoryMapping& FileMemoryMapping::operator=(FileMemoryMapping&& other) {
  if (ptr_) {
    ::munmap(ptr_, len_);
    ptr_ = nullptr;
  }

  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }

  std::swap(path_, other.path_);
  std::swap(fd_, other.fd_);
  std::swap(ptr_, other.ptr_);
  std::swap(len_, other.len_);
  std::swap(mode_, other.mode_);
  std::swap(newfile_, other.newfile_);

  return *this;
}

size_t FileMemoryMapping::fstatLength() const {
  struct stat sstat;
  if (V_UNLIKELY(-1 == ::fstat(fd_, &sstat)))
    throw MAKE_EXCEPT("failed to stat input file ", path_, " - ",
                      strerror(errno), " (", errno, ")");
  return sstat.st_size;
}

bool FileMemoryMapping::remap() {
  size_t size = fstatLength();

  if (len_ == size) {
    return false;
  }

  void* mapped =
      ::mremap(ptr_, len_, pad_to_page_boundary(size), MREMAP_MAYMOVE);

  if (V_UNLIKELY(MAP_FAILED == mapped))
    throw MAKE_EXCEPT("failed to mmap output file ", path_, " - ",
                      strerror(errno), " (", errno, ")");

  ptr_ = reinterpret_cast<char*>(mapped);
  len_ = size;
  return true;
}

void FileMemoryMapping::close() {
  if (ptr_) ::munmap(ptr_, len_);

  if (fd_ >= 0) ::close(fd_);

  ptr_ = nullptr;
  fd_ = -1;
}

void FileMemoryMapping::truncateAndClose(size_t len) {
  if (len == 0) len = append_point_;

  if (ptr_) ::munmap(ptr_, len_);

  if (fd_ >= 0) {
    if (::ftruncate(fd_, len) < 0) {
      throw MAKE_EXCEPT("ftruncate failed with ", strerror(errno));
    }
    ::close(fd_);
  }

  ptr_ = nullptr;
  fd_ = -1;
}

void FileMemoryMapping::sync() {
  if (ptr_) ::msync(ptr_, len_, MS_SYNC);
}

void FileMemoryMapping::growCapacity(size_t capacity) {
  if (mode_ != Mode::WRITE && mode_ != Mode::APPEND) {
    throw MAKE_EXCEPT(
        "attempting to growCapacity on a mapping is not writable");
  }

  if (ptr_) {
    ::munmap(ptr_, len_);
  }

  while (len_ < capacity) len_ = static_cast<size_t>(1.25 * len_);

  len_ = pad_to_page_boundary(len_);

  char dummy = 0;
  if (V_UNLIKELY((-1 == ::lseek(fd_, len_ - 1, SEEK_SET)) ||
                 (-1 == ::write(fd_, &dummy, 1))))
    throw MAKE_EXCEPT("failed to resize output file ", path_, " - ",
                      strerror(errno), " (", errno, ")");

  void* mapped = ::mmap(nullptr, len_, PROT_WRITE | PROT_READ,
                        MAP_SHARED | MAP_NORESERVE, fd_, 0);
  if (V_UNLIKELY(MAP_FAILED == mapped))
    throw MAKE_EXCEPT("failed to mmap output file ", path_, " - ",
                      strerror(errno), " (", errno, ")");

  ptr_ = reinterpret_cast<char*>(mapped);
}

}  // namespace kdb
