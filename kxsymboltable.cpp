#include "kxsymboltable.h"
#include "error.h"
#include "misc.h"

namespace kdb {

SymbolTable::SymbolTable(const boost::filesystem::path& basepath,
                         kdb::Mode mode)
    : path_(basepath),
      f_lock(),
      mode_(mode == kdb::Mode::WRITE ? kdb::Mode::APPEND : mode),
      indices_(),
      strings_(),
      count_(0),
      next_(8),
      read_only_(false) {
  touch();  // make sure the file exists before we create the lock
  try {
    f_lock = boost::interprocess::file_lock(path_.c_str());
  } catch (const boost::interprocess::interprocess_exception& e) {
    if (!boost::filesystem::exists(path_)) {
      throw MAKE_EXCEPT("sym file doesn't exist ", path_, " - ",
                        strerror(errno), " (", errno, ")");
    }
    if (-1 == ::access(path_.c_str(), R_OK)) {
      throw MAKE_EXCEPT("unable to read sym file ", path_, " - ",
                        strerror(errno), " (", errno, ")");
    }
    if (mode_ != kdb::Mode::READ) {
      throw MAKE_EXCEPT("trying to write to read-only sym file ", path_, " - ",
                        strerror(errno), " (", errno, ")");
    }
    read_only_ = true;
  }
  auto func = [this]() -> void {
    bool newfile;
    FileDesc fd = openfile(&newfile);
    if (newfile) {
      char p[8];
      p[0] = static_cast<char>(0xff);
      p[1] = static_cast<char>(0x01);
      p[2] = static_cast<char>(0x0b);
      p[3] = p[4] = p[5] = p[6] = p[7] = 0;
      ssize_t rc = ::write(fd.filedesc(), p, 8);
      if (V_UNLIKELY(rc != 8)) {
        throw MAKE_EXCEPT("failed to write symbol file ", path_, " - ",
                          strerror(errno), " (", errno, ")");
      }
      count_ = 0;
    } else {
      mapStrings(fd);
    }
  };
  lockAndCall<void>(func);
}

SymbolTable::~SymbolTable() { close(); }

void SymbolTable::mapStrings(const FileDesc& fd) {
  if (!fd.is_open()) return;

  ::lseek(fd.filedesc(), 0, SEEK_SET);

  char buf[BLOCK_SIZE];
  ssize_t sz = ::read(fd.filedesc(), buf, BLOCK_SIZE);

  const char* p = buf;

  if (sz < 8 || p[0] != static_cast<char>(0xff) ||
      p[1] != static_cast<char>(0x01) || p[2] != static_cast<char>(0x0b)) {
    throw MAKE_EXCEPT("invalid symbol file: ", path_);
  }

  count_ = *reinterpret_cast<const int32_t*>(p + 4);

  if (count_ == 0) {
    p += 8;
    while (true) {
      ssize_t mx = sz - (p - buf);
      ssize_t l = strnlen(p, mx);
      while (mx <= 0 || l == mx) {
        sz = ::read(fd.filedesc(), buf, BLOCK_SIZE);
        if (sz == 0) break;
        p = buf;
        mx = sz - (p - buf);
        l = strnlen(p, mx);
      }
      if (sz == 0) break;
      p += l + 1;
      ++count_;
    }

    if (count_ > 0 && mode_ != kdb::Mode::READ) {
      writecount(fd, count_);
    }
  }

  strings_.reserve(count_);
  ::lseek(fd.filedesc(), next_, SEEK_SET);
  sz = ::read(fd.filedesc(), buf, BLOCK_SIZE);

  p = buf;
  for (int32_t i = indices_.size(); i < count_; ++i) {
    ssize_t mx = sz - (p - buf);
    ssize_t l = strnlen(p, mx);
    if (mx <= 0 || l == mx) {
      std::string tmp;
      while (mx <= 0 || l == mx) {
        tmp += std::string(p, l);
        next_ += l;
        sz = ::read(fd.filedesc(), buf, BLOCK_SIZE);
        if (sz == 0) break;
        p = buf;
        mx = sz - (p - buf);
        l = strnlen(p, mx);
      }
      if (sz == 0) {
        if (i < count_ && mode_ != kdb::Mode::READ) {
          count_ = i;
          writecount(fd, count_);
        }
        break;
      }
      next_ += l + 1;
      tmp += std::string(p, l);
      strings_.emplace_back(indices_.emplace(std::make_pair(tmp, i)).first);
    } else {
      strings_.emplace_back(
          indices_.emplace(std::make_pair(std::string(p), i)).first);
      next_ += l + 1;
    }
    p += l + 1;
  }
}

uint32_t SymbolTable::findSymbol(const char* s) {
  if (s == nullptr || s[0] == 0) return NullSymbol;
  auto find = indices_.find(s);
  if (find != indices_.end()) return find->second;
  auto func = [this, s]() -> uint32_t {
    bool newfile;
    FileDesc fd = openfile(&newfile);
    if (!fd.is_open()) return NullSymbol;
    if (count_ < readcount(fd)) {
      mapStrings(fd);
      auto find = indices_.find(s);
      if (find != indices_.end()) return find->second;
    }
    if (mode_ == kdb::Mode::READ) return NullSymbol;
    ssize_t l = strlen(s) + 1;
    ::lseek(fd.filedesc(), 0, SEEK_END);
    ssize_t rc = ::write(fd.filedesc(), s, l);
    if (V_UNLIKELY(rc != l)) {
      throw MAKE_EXCEPT("failed to write symbol file ", path_, " - ",
                        strerror(errno), " (", errno, ")");
    }
    auto find =
        indices_.insert(std::make_pair(s, uint32_t(strings_.size()))).first;
    strings_.push_back(find);
    next_ += l;
    count_ += 1;
    writecount(fd, count_);
    return find->second;
  };
  return lockAndCall<uint32_t>(func);
}

void SymbolTable::close() {
  count_ = 0;
  next_ = 0;
  strings_.clear();
  indices_.clear();
}

size_t SymbolTable::fstatLength(int fd) const {
  struct stat sstat;
  if (V_UNLIKELY(-1 == ::fstat(fd, &sstat)))
    throw MAKE_EXCEPT("failed to stat input file ", path_, " - ",
                      strerror(errno), " (", errno, ")");
  return sstat.st_size;
}

void SymbolTable::touch() const {
  if (mode_ != kdb::Mode::READ) {
    int fd = ::open(path_.c_str(), O_WRONLY | O_CREAT | O_NOCTTY | O_NONBLOCK,
                    S_IWUSR | S_IRUSR | S_IWGRP | S_IRGRP | S_IROTH);
    if (fd < 0) {  // Couldn't open that path.
      throw MAKE_EXCEPT("failed to touch input file ", path_, " - ",
                        strerror(errno), " (", errno, ")");
    }
    ::close(fd);
  }
}

SymbolTable::FileDesc SymbolTable::openfile(bool* newfile) {
  kdb::Mode mode = mode_;
  if (mode == kdb::Mode::READ || mode == kdb::Mode::APPEND) {
    int fd =
        ::open(path_.c_str(), (mode == kdb::Mode::READ ? O_RDONLY : O_RDWR));
    if (V_UNLIKELY(-1 == fd)) {
      if (mode == kdb::Mode::READ) {
        throw MAKE_EXCEPT("failed to open input file ", path_, " - ",
                          strerror(errno), " (", errno, ")");
      } else {
        mode = kdb::Mode::WRITE;  // try to open again as write
      }
    } else {
      *newfile = (fstatLength(fd) < 8);
      return FileDesc(fd);
    }
  }
  if (mode == kdb::Mode::WRITE) {
    int fd = ::open(path_.c_str(), O_CREAT | O_TRUNC | O_RDWR,
                    S_IWUSR | S_IRUSR | S_IWGRP | S_IRGRP | S_IROTH);
    if (V_LIKELY(-1 == fd))
      throw MAKE_EXCEPT("failed to create output file ", path_, " - ",
                        strerror(errno), " (", errno, ")");
    *newfile = true;
    return FileDesc(fd);
  }
  throw MAKE_EXCEPT("failed to open output file ", path_, " - ",
                    strerror(errno), " (", errno, ")");
  return FileDesc(-1);
}

int32_t SymbolTable::readcount(const FileDesc& fd) {
  int32_t count = -1;
  if (fd.is_open()) {
    ::lseek(fd.filedesc(), 4, SEEK_SET);
    ssize_t rc = ::read(fd.filedesc(), &count, sizeof(count));
    if (V_UNLIKELY(rc != sizeof(count))) {
      throw MAKE_EXCEPT("failed to read symbol file ", path_, " - ",
                        strerror(errno), " (", errno, ")");
    }
  }
  return count;
}

void SymbolTable::writecount(const FileDesc& fd, int32_t count) {
  if (fd.is_open()) {
    ::lseek(fd.filedesc(), 4, SEEK_SET);
    ssize_t rc = ::write(fd.filedesc(), &count, sizeof(count));
    if (V_UNLIKELY(rc != sizeof(count))) {
      throw MAKE_EXCEPT("failed to write symbol file ", path_, " - ",
                        strerror(errno), " (", errno, ")");
    }
  }
}
}  // namespace kdb
