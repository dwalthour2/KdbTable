#pragma once

#include "mode.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
#include <boost/filesystem.hpp>
#include <boost/interprocess/sync/file_lock.hpp>
#include <boost/interprocess/sync/scoped_lock.hpp>
#include <boost/interprocess/sync/sharable_lock.hpp>
#pragma GCC diagnostic pop
#include <unordered_map>
#include <vector>

namespace kdb {

constexpr uint32_t NullSymbol(0x80000000);

class SymbolTable {
  class FileDesc {
    int fd_;

   public:
    explicit FileDesc(int fd) : fd_(fd) {}
    ~FileDesc() {
      if (fd_ >= 0) {
        ::close(fd_);
      }
    }
    bool is_open() const { return (fd_ >= 0); }
    int filedesc() const { return fd_; }
  };

 public:
  SymbolTable(const boost::filesystem::path& basepath, kdb::Mode mode);

  ~SymbolTable();

  template <typename ReturnT, typename FuncT>
  ReturnT lockAndCall(FuncT func) {
    if (read_only_) {
      return func();
    } else if (mode_ == kdb::Mode::READ) {
      boost::interprocess::sharable_lock<boost::interprocess::file_lock> e_lock(
          f_lock);
      return func();
    } else {
      boost::interprocess::scoped_lock<boost::interprocess::file_lock> e_lock(
          f_lock);
      return func();
    }
  }

  void initImpl();

  const size_t BLOCK_SIZE = 32768;

  void mapStrings(const FileDesc& fd);

  size_t size() const { return strings_.size(); }

  const char* operator[](size_t i) const {
    if (i == NullSymbol) {
      return "";
    }
    return strings_[i]->first.c_str();
  }

  uint32_t findSymbol(const char* s);
  void close();

 private:
  size_t fstatLength(int fd) const;
  void touch() const;
  FileDesc openfile(bool* newfile);
  int32_t readcount(const FileDesc& fd);
  void writecount(const FileDesc& fd, int32_t count);

  boost::filesystem::path path_;
  boost::interprocess::file_lock f_lock;
  kdb::Mode mode_;
  std::unordered_map<std::string, uint32_t> indices_;
  std::vector<std::unordered_map<std::string, uint32_t>::iterator> strings_;
  int32_t count_;
  size_t next_;
  bool read_only_;
};

}  // namespace kdb
