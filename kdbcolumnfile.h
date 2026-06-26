#pragma once

#include "anymap.h"
#include "kxstringtable.h"
#include "kxsymboltable.h"
#include "kxzmmap.h"
#include "stringpiece.h"
#include <assert.h>
#include <cstdlib>
#include <limits>
#include <stdint.h>
#include <type_traits>
#include "datetime.h"

namespace kdb {

constexpr kdb::Timestamp KdbTimeOffset(946684800000000000LL);
constexpr uint64_t timespec_partition_denominator = 15*60;

using CInt8List = BasicStringPiece<const int8_t>;
using CInt16List = BasicStringPiece<const int16_t>;
using CInt32List = BasicStringPiece<const int32_t>;
using CInt64List = BasicStringPiece<const int64_t>;
using CFloatList = BasicStringPiece<const float>;
using CDoubleList = BasicStringPiece<const double>;
using CTimestampList = BasicStringPiece<const kdb::Timestamp>;

template <char T>
struct KdbType {
  using StorageT = void;
  using ListT = void;
  using ReturnT = void;
  static constexpr ReturnT null() {}
  static constexpr char type_value() { return 0; }
  static constexpr size_t header_size() { return 0; }
};

template <>
struct KdbType<'b'> {
  using StorageT = int8_t;
  using ListT = void;
  using ReturnT = bool;
  static constexpr ReturnT null() { return false; }
  static constexpr char type_value() { return 1; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'B'> {
  using StorageT = int64_t;
  using ListT = KdbType<'b'>::StorageT;
  using ReturnT = BasicStringPiece<const ListT>;
  static constexpr ReturnT null() { return BasicStringPiece<const ListT>(); }
  static constexpr char type_value() { return KdbType<'b'>::type_value() + 77; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'x'> {
  using StorageT = int8_t;
  using ListT = void;
  using ReturnT = int8_t;
  static constexpr ReturnT null() { return 0x00; }
  static constexpr char type_value() { return 4; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'X'> {
  using StorageT = int64_t;
  using ListT = KdbType<'x'>::StorageT;
  using ReturnT = BasicStringPiece<const ListT>;
  static constexpr ReturnT null() { return BasicStringPiece<const ListT>(); }
  static constexpr char type_value() { return KdbType<'x'>::type_value() + 77; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'h'> {
  using StorageT = int16_t;
  using ListT = void;
  using ReturnT = int16_t;
  static constexpr ReturnT null() { return 0x8000; }
  static constexpr char type_value() { return 5; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'H'> {
  using StorageT = int64_t;
  using ListT = KdbType<'h'>::StorageT;
  using ReturnT = BasicStringPiece<const ListT>;
  static constexpr ReturnT null() { return BasicStringPiece<const ListT>(); }
  static constexpr char type_value() { return KdbType<'h'>::type_value() + 77; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'i'> {
  using StorageT = int32_t;
  using ListT = void;
  using ReturnT = int32_t;
  static constexpr ReturnT null() { return 0x80000000; }
  static constexpr char type_value() { return 6; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'I'> {
  using StorageT = int64_t;
  using ListT = KdbType<'i'>::StorageT;
  using ReturnT = BasicStringPiece<const ListT>;
  static constexpr ReturnT null() { return BasicStringPiece<const ListT>(); }
  static constexpr char type_value() { return KdbType<'i'>::type_value() + 77; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'j'> {
  using StorageT = int64_t;
  using ListT = void;
  using ReturnT = int64_t;
  static constexpr ReturnT null() { return 0x8000000000000000; }
  static constexpr char type_value() { return 7; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'J'> {
  using StorageT = int64_t;
  using ListT = KdbType<'j'>::StorageT;
  using ReturnT = BasicStringPiece<const ListT>;
  static constexpr ReturnT null() { return BasicStringPiece<const ListT>(); }
  static constexpr char type_value() { return KdbType<'j'>::type_value() + 77; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'e'> {
  using StorageT = float;
  using ListT = void;
  using ReturnT = float;
  static constexpr ReturnT null() {
    return std::numeric_limits<float>::quiet_NaN();
  }
  static constexpr char type_value() { return 8; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'E'> {
  using StorageT = int64_t;
  using ListT = KdbType<'e'>::StorageT;
  using ReturnT = BasicStringPiece<const ListT>;
  static constexpr ReturnT null() { return BasicStringPiece<const ListT>(); }
  static constexpr char type_value() { return KdbType<'e'>::type_value() + 77; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'f'> {
  using StorageT = double;
  using ListT = void;
  using ReturnT = double;
  static constexpr ReturnT null() {
    return std::numeric_limits<double>::quiet_NaN();
  }
  static constexpr char type_value() { return 9; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'F'> {
  using StorageT = int64_t;
  using ListT = KdbType<'f'>::StorageT;
  using ReturnT = BasicStringPiece<const ListT>;
  static constexpr ReturnT null() { return BasicStringPiece<const ListT>(); }
  static constexpr char type_value() { return KdbType<'f'>::type_value() + 77; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'p'> {
  using StorageT = kdb::Timestamp;
  using ListT = void;
  using ReturnT = kdb::Timestamp;
  static constexpr ReturnT null() {
    return kdb::Timestamp(0x8000000000000000) + KdbTimeOffset;
  }
  static constexpr char type_value() { return 12; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'P'> {
  using StorageT = int64_t;
  using ListT = KdbType<'p'>::StorageT;
  using ReturnT = BasicStringPiece<const ListT>;
  static constexpr ReturnT null() { return BasicStringPiece<const ListT>(); }
  static constexpr char type_value() { return KdbType<'p'>::type_value() + 77; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'s'> {
  using StorageT = int32_t;
  using ListT = void;
  using ReturnT = const char*;
  static constexpr ReturnT null() { return nullptr; }
  static constexpr char type_value() { return 11; }
  static constexpr size_t header_size() { return 24; }
};

template <>
struct KdbType<'c'> {
  using StorageT = char;
  using ListT = void;
  using ReturnT = char;
  static constexpr ReturnT null() { return 0x00; }
  static constexpr char type_value() { return 10; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'C'> {
  using StorageT = int64_t;
  using ListT = KdbType<'c'>::StorageT;
  using ReturnT = BasicStringPiece<const ListT>;
  static constexpr ReturnT null() { return BasicStringPiece<const ListT>(); }
  static constexpr char type_value() { return KdbType<'c'>::type_value() + 77; }
  static constexpr size_t header_size() { return 16; }
};

template <>
struct KdbType<'l'> {
  // kx "link" column: row-indices into a foreign splayed table. KDB-X 5.0 writes
  // these as 8-byte LONG indices in the page-aligned anymap-era format
  // (header 0xfd 0x20, foreign-table name at 0x10, indices at 0x1000).
  using StorageT = int64_t;
  using ListT = void;
  using ReturnT = int64_t;
  static constexpr ReturnT null() { return static_cast<int64_t>(0x8000000000000000ULL); }
  static constexpr char type_value() { return 7; }  // long; not written in the fd20 header
  static constexpr size_t header_size() { return 4096; }  // page-aligned payload at 0x1000
};

template <char KdbT>
class KdbColumnFile {
 public:
  using StorageT = typename KdbType<KdbT>::StorageT;
  using ReturnT = typename KdbType<KdbT>::ReturnT;
  using ListT = typename KdbType<KdbT>::ListT;

  static_assert(std::is_void<StorageT>::value == false, "invalid column type");
  static_assert(std::is_void<ReturnT>::value == false, "invalid column type");
  static_assert(KdbType<KdbT>::type_value() != 0, "invalid type value");
  static_assert(KdbType<KdbT>::header_size() != 0, "invalid header size");

 private:
  boost::filesystem::path relative(const boost::filesystem::path& p,
                                   const boost::filesystem::path& base) {
    using boost::filesystem::path;

    // if everything is the same, return nothing as no link is needed
    if (p == base) return path();

    path output;

    path::iterator path_it = p.begin(), path_end = p.end();
    path::iterator base_it = base.begin(), base_end = base.end();

    // check for emptiness
    if ((path_it == path_end) || (base_it == base_end))
      throw MAKE_EXCEPT(
          "path or base was empty;"
          " couldn't generate relative path");

    // if nothing is the same, return the full path
    if (*path_it != *base_it) return p;

    const char* _dot = ".";
    const char* _dots = "../";
    const char* _sep = "/";

    // iterate over path and base
    while (true) {
      while (path_it != path_end && (path_it->empty() || *path_it == _dot))
        ++path_it;
      while (base_it != base_end && (base_it->empty() || *base_it == _dot))
        ++base_it;

      // compare all elements so far of path and base to find
      // greatest common root; when elements of path and base
      // differ, or run out:
      if ((path_it == path_end) || (base_it == base_end) ||
          (*path_it != *base_it)) {
        // write to output, ../ times the number of remaining
        // elements in base; this is how far we've had to come
        // down the tree from base to get to the common root
        for (; base_it != base_end; ++base_it) {
          if (*base_it == _dot)
            continue;
          else if (*base_it == _sep)
            continue;
          else if (*base_it == base.filename())
            continue;
          output /= _dots;
        }

        // write to output, the remaining elements in path;
        // this is the path relative from the common root
        path::iterator path_it_start = path_it;
        for (; path_it != path_end; ++path_it) {
          if (path_it != path_it_start) output /= _sep;
          if (*path_it == _dot) continue;
          if (*path_it == _sep) continue;
          output /= *path_it;
        }
        break;
      }
      ++path_it, ++base_it;
    }
    return output;
  }

  static void checkPath(const boost::filesystem::path& path, kdb::Mode mode) {
    if (!exists(path)) {
      if (!kdb::isRead(mode)) {
        create_directories(path);
      } else {
        throw MAKE_EXCEPT("path doesn't exist: ", path);
      }
    }
    if (!is_directory(path)) {
      throw MAKE_EXCEPT("path isn't a directory: ", path);
    }
  }

  static boost::filesystem::path buildPath(
      const boost::filesystem::path& basepath,
      const kdb::Date& date,
      const kdb::Timestamp& timepoint,
      const std::string& tablename,
      const std::string& columnname,
      kdb::Mode mode) {
    boost::filesystem::path path(basepath);

    checkPath(path, mode);

    if (timepoint.toNSecs() != 0) {
      std::string tmp = strprintf("%ld", (timepoint.sec()-946684800) / timespec_partition_denominator);
      path /= tmp;
      checkPath(path, mode);
    } else {
      std::string tmp = date.toString(kdb::DateFormat::Dot).c_str();
      if (tmp.empty()) {
        throw MAKE_EXCEPT("date splay invalid");
      }
      path /= tmp;
      checkPath(path, mode);
    }

    if (tablename.empty()) {
      throw MAKE_EXCEPT("tablename splay invalid: ", tablename);
    }
    path /= tablename;
    checkPath(path, mode);

    size_t pos1 = 0;
    size_t pos2 = columnname.find("|", pos1);
    if (pos2 == std::string::npos) {
      if (columnname.empty()) {
        throw MAKE_EXCEPT("columnname splay invalid: ", columnname);
      }
      path /= columnname;
      if (!exists(path)) {
        if (kdb::isRead(mode)) {
          throw MAKE_EXCEPT("file doesn't exist: ", path);
        }
      } else if (!is_regular_file(path)) {
        throw MAKE_EXCEPT("path isn't a file: ", path);
      }
    } else {
      if (!kdb::isRead(mode)) {
        throw MAKE_EXCEPT(
            "using alternate column names in write or append mode ",
            columnname);
      }
      do {
        std::string cn = columnname.substr(pos1, (pos2 - pos1));
        if (!cn.empty()) {
          boost::filesystem::path path2(path);
          path2 /= cn;
          if (exists(path2)) {
            if (!is_regular_file(path2)) {
              throw MAKE_EXCEPT("path isn't a file: ", path2);
            }
            path = path2;
            break;
          }
        }
        pos1 = pos2 + 1;
        pos2 = columnname.find("|", pos1);
        if (pos2 == std::string::npos) {
          pos2 = columnname.length();
        }
      } while (pos1 < columnname.length());
      if (pos1 >= columnname.length()) {
        throw MAKE_EXCEPT("none of the alternat files exist: ",
                          path / columnname);
      }
    }
    return path;
  }

  boost::filesystem::path buildSymFilePath(
      const boost::filesystem::path& basepath,
      kdb::Mode mode) {
    const char* env_p = std::getenv("SCALED_SOURCES_GLOBAL_KDB_SYM_FILE");
    boost::filesystem::path result = basepath / "sym";
    if (kdb::isRead(mode)) {
      if (exists(result)) {
        return result;
      } else if (env_p != nullptr) {
        result = env_p;
        checkPath(result.parent_path(), mode);
        return result;
      } else {
        throw MAKE_EXCEPT("can't find valid symbol file!");
      }
    } else {
      if (env_p == nullptr) {
        throw MAKE_EXCEPT("undefined env var SCALED_SOURCES_GLOBAL_KDB_SYM_FILE");
      }
      if (strlen(env_p) > 0) {
        result = env_p;
        checkPath(result.parent_path(), mode);
      }
      return result;
    }
  }

  SymbolTable* createSymFile() {
    boost::filesystem::path sympath = buildSymFilePath(basepath_, mode_);
    std::string key = sympath.string();
    auto find = symbolTable.find(key);
    if (find == symbolTable.end()) {
      find = symbolTable
                 .emplace(key, std::make_unique<SymbolTable>(sympath, mode_))
                 .first;
    }
    boost::filesystem::path basepath_sym = basepath_ / "sym";
    if (sympath != basepath_sym) {
      if (exists(sympath)) {
        if (!exists(basepath_sym)) {
          basepath_sym = absolute(basepath_sym);
          sympath = absolute(sympath);
          boost::filesystem::path relsympath = relative(sympath, basepath_sym);
          if (!relsympath.empty()) {
            boost::filesystem::create_symlink(relsympath, basepath_sym);
          }
        } else if (!is_symlink(basepath_sym)) {
          throw MAKE_EXCEPT("expecting sym file to be a link: ", basepath_sym);
        }
      } else {
        throw MAKE_EXCEPT("sym file doesn't exist: ", sympath);
      }
    }
    return find->second.get();
  }

  void loadStringTable() {
    pStrings_ = std::is_void<ListT>::value ? nullptr
                                           : std::make_unique<ListTable<ListT>>(
                                                 fullpath_, mode_, compress_);
    // For an anymap list-write companion, seed `prev` (the running companion byte
    // offset where the next cell goes): a fresh companion gets its page header and
    // starts at 0x1000; an append continues after the existing cells.
    if constexpr (!std::is_void<ListT>::value) {
      if (pStrings_ && !kdb::isRead(mode_)) {
        if (pStrings_->length() == 0) {
          char hdr[anymap::kPayload];
          anymap::writePageHeader(hdr, anymap::kCompDesc1, anymap::kCompDesc2);
          pStrings_->write(0, reinterpret_cast<const ListT*>(hdr), anymap::kPayload);
          prev = anymap::kPayload;
        } else {
          prev = pStrings_->length();
        }
      }
    }
  }

  void initializeForReading() {
    kdb::SimpleReadableBuffer buf = mapping_.read(0, 4);
    if (buf.unsafe() == nullptr) {
      throw MAKE_EXCEPT(
          "invalid column file, "
          "error unpacking first 4 bytes: ",
          fullpath_);
    }
    const char* rptr = buf.ensure(4);

    // kx "anymap" nested column (header 0xfd 0x20) — the format KDB-X 5.0 writes
    // for every nested/list column. Read it via AnymapReader; the old per-type
    // 0xfe nested format below is only for files our own writer produced.
    if constexpr (!std::is_void<ListT>::value) {
      if (rptr[0] == static_cast<char>(0xfd) && rptr[1] == static_cast<char>(0x20)) {
        anymap_ = std::make_unique<AnymapReader>(fullpath_, mode_, compress_);
        size_ = anymap_->size();
        headersize_ = 4096;  // page-aligned payload; informational only here
        return;
      }
    }

    // kx link column (header 0xfd 0x20): foreign-table name (null-terminated) at
    // 0x10, long indices at 0x1000. With headersize_=4096 the atom-read path
    // reads the indices directly.
    if constexpr (KdbT == 'l') {
      if (rptr[0] == static_cast<char>(0xfd) && rptr[1] == static_cast<char>(0x20)) {
        const size_t nameMax =
            std::min(mapping_.getLength(), size_t(0x0ff0)) - 0x10;
        kdb::SimpleReadableBuffer nb = mapping_.read(0x10, nameMax);
        const char* np = nb.ensure(nameMax);
        size_t nlen = 0;
        while (nlen < nameMax && np[nlen] != '\0') ++nlen;
        linkname_.assign(np, nlen);
        headersize_ = 4096;
        size_ = (mapping_.getLength() - headersize_) / sizeof(StorageT);
        return;
      }
    }

    if (rptr[0] != static_cast<char>(0xfe)) {
      throw MAKE_EXCEPT("invalid column file, doesn't start with 0xfe: ",
                        fullpath_);
    }

    if (rptr[1] == static_cast<char>(0x20)) {  // regular column file
      if (rptr[2] != KdbType<KdbT>::type_value()) {
        throw MAKE_EXCEPT("invalid column file, type mismatch: ", fullpath_);
      }
      headersize_ = 16;
      size_ = (mapping_.getLength() - headersize_) / sizeof(StorageT);
    } else if (rptr[1] == 's' && rptr[2] == 'y' && rptr[3] == 'm') {
      pTable_ = createSymFile();
      headersize_ = 24;
      size_ = (mapping_.getLength() - headersize_) / sizeof(StorageT);
    } else {  // treat as a link column
      if (getKdbType() != 'l') {
        throw MAKE_EXCEPT(
            "invalid type ", getKdbType(),
            ", should by type 'l', type is incorrect for a link file: ",
            fullpath_);
      }
      if (!isalnum(rptr[1])) {
        throw MAKE_EXCEPT(
            "invalid column file, link name is incorrect for a link file: ",
            fullpath_);
      }
      headersize_ = 24;
      buf = mapping_.read(0, std::min(mapping_.getLength(), size_t(256)));
      if (buf.unsafe() == nullptr) {
        throw MAKE_EXCEPT(
            "invalid column file, "
            "error unpacking header: ",
            fullpath_);
      }
      rptr = buf.ensure(std::min(mapping_.getLength(), size_t(256)));
      linkname_ = std::string(rptr + 1);
      while (!linkname_.empty() && linkname_.length() > (headersize_ - 15)) {
        headersize_ += 8;
      }
      size_ = (mapping_.getLength() - headersize_) / sizeof(StorageT);
    }
    loadStringTable();
  }

  void initializeNewFileHeader(const std::string& /*linkname: only the 'l' specialization uses it*/) {
    // List/nested columns write the anymap page-aligned index header; atoms keep
    // the 0xfe column header. (Link 'l' is an atom here and is specialized below.)
    size_t hsz = KdbType<KdbT>::header_size();
    if constexpr (!std::is_void<ListT>::value) hsz = anymap::kPayload;

    kdb::SimpleWriteableBuffer buf = mapping_.append(0, hsz);

    if (mapping_.getLength() < hsz) {
      throw MAKE_EXCEPT("invalid file size: ", fullpath_);
    }
    char* p = buf.ensure(hsz);

    if constexpr (!std::is_void<ListT>::value) {
      anymap::writePageHeader(p, anymap::kIndexDesc1, anymap::kIndexDesc2);
    } else {
      memset(p, 0, hsz);
      p[0] = static_cast<char>(0xfe);
      p[1] = static_cast<char>(0x20);
      p[2] = KdbType<KdbT>::type_value();
    }
    headersize_ = hsz;
  }

  void initializeExistingFile(const std::string&) {
    size_t hsz = KdbType<KdbT>::header_size();
    if constexpr (!std::is_void<ListT>::value) hsz = anymap::kPayload;

    kdb::SimpleReadableBuffer buf = mapping_.read(0, hsz);
    const char* p = buf.ensure(hsz);

    if constexpr (!std::is_void<ListT>::value) {
      if (p[0] != static_cast<char>(0xfd) || p[1] != static_cast<char>(0x20)) {
        throw MAKE_EXCEPT("invalid anymap list column for Mode::APPEND: ", fullpath_);
      }
    } else if (p[0] != static_cast<char>(0xfe) || p[1] != static_cast<char>(0x20) ||
               p[2] != KdbType<KdbT>::type_value()) {
      throw MAKE_EXCEPT("invalid column file for Mode::APPEND: ", fullpath_);
    }
    headersize_ = hsz;
  }

  void initializeForWriting(const std::string& linkname) {
    if (mapping_.newfile()) {
      initializeNewFileHeader(linkname);
    } else {
      initializeExistingFile(linkname);
    }
    size_ = mapping_.newfile()
                ? 0
                : (mapping_.getLength() - headersize_) / sizeof(StorageT);
    loadStringTable();
  }

  bool ensure(size_t i) {
    if (mode_ == kdb::Mode::READ || i > size_) {
      return false;
    }
    if (i == size_) {
      size_ = i + 1;
    }
    return true;
  }

  struct IsList {};
  struct IsAtom {};

  using IsListT = typename std::conditional<(KdbT < 'a'), IsList, IsAtom>::type;

  ReturnT read(size_t i, IsAtom) {
    kdb::SimpleReadableBuffer buf =
        mapping_.read(headersize_ + i * sizeof(StorageT), sizeof(StorageT));
    return *(reinterpret_cast<const StorageT*>(buf.ensure(sizeof(StorageT))));
  }

  ReturnT read(size_t i, IsList) {
    if (anymap_) return anymap_->template cell<ListT>(i);
    kdb::SimpleReadableBuffer buf =
        mapping_.read(headersize_ + i * sizeof(StorageT) - sizeof(StorageT),
                      2 * sizeof(StorageT));
    const StorageT* readptr =
        reinterpret_cast<const StorageT*>(buf.ensure(2 * sizeof(StorageT)));
    uint64_t o1 = i > 0 ? readptr[0] : 0;
    uint64_t o2 = readptr[1];
    if (o2 == o1 || pStrings_ == nullptr) return ReturnT();
    return ReturnT(
        pStrings_->read(o1 * sizeof(ListT), (o2 - o1) * sizeof(ListT)),
        (o2 - o1));
  }

  bool append(ReturnT value, IsAtom) {
    size_t i = size_;
    if (!ensure(i)) return false;
    kdb::SimpleWriteableBuffer buf =
        mapping_.append(headersize_ + i * sizeof(StorageT), sizeof(StorageT));
    *reinterpret_cast<StorageT*>(buf.ensure(sizeof(StorageT))) = value;
    return true;
  }

  bool append(ReturnT value, IsList) {
    size_t i = size_;
    if (!pStrings_ || !ensure(i)) return false;
    const size_t count = value.size();
    const uint8_t kdbType = KdbType<KdbT>::type_value() - 77;  // element type code
    const bool compact = count <= anymap::kCompactMax;
    // index entry = this cell's payload byte offset (prev is absolute, incl. header)
    const uint64_t entry = anymap::indexEntry(prev - anymap::kPayload, compact);
    // serialize the cell (marker/count header + data) and append to the companion
    const size_t bytes = anymap::cellBytes(count, sizeof(ListT));
    cellBuf_.resize(bytes);
    anymap::serializeCell(cellBuf_.data(), kdbType, value.data(), count, sizeof(ListT));
    uint64_t result =
        pStrings_->write(prev, reinterpret_cast<const ListT*>(cellBuf_.data()), bytes);
    if (result == size_t(-1)) return false;
    prev = result;
    kdb::SimpleWriteableBuffer wbuf =
        mapping_.append(headersize_ + i * sizeof(StorageT), sizeof(StorageT));
    memcpy(wbuf.ensure(sizeof(StorageT)), &entry, sizeof(entry));
    return true;
  }

 public:
  KdbColumnFile()
      : basepath_(),
        date_(),
        time_(),
        tablename_(),
        columnname_(),
        linkname_(),
        mode_(),
        fullpath_(),
        mapping_(),
        size_(0),
        headersize_(0),
        compress_() {}

  explicit KdbColumnFile(const boost::filesystem::path& basepath,
                         const kdb::Date& date,
                         const std::string& tablename,
                         const std::string& columnname,
                         kdb::Mode mode,
                         CompressionAlgo compress)
      : basepath_(basepath),
        date_(date),
        time_(),
        tablename_(tablename),
        columnname_(columnname),
        linkname_(),
        mode_(mode),
        fullpath_(),
        mapping_(),
        size_(0),
        headersize_(0),
        compress_(compress),
        prev(0) {
    open();
  }

  explicit KdbColumnFile(const boost::filesystem::path& basepath,
                         const kdb::Date& date,
                         const kdb::Timestamp& timepoint,
                         const std::string& tablename,
                         const std::string& columnname,
                         kdb::Mode mode,
                         CompressionAlgo compress)
      : basepath_(basepath),
        date_(date),
        time_(timepoint),
        tablename_(tablename),
        columnname_(columnname),
        linkname_(),
        mode_(mode),
        fullpath_(),
        mapping_(),
        size_(0),
        headersize_(0),
        compress_(compress),
        prev(0) {
    open();
  }

  KdbColumnFile(const KdbColumnFile&) = delete;

  KdbColumnFile(KdbColumnFile&& o)
      : basepath_(std::move(o.basepath_)),
        date_(std::move(o.date_)),
        time_(std::move(o.time_)),
        tablename_(std::move(o.tablename_)),
        columnname_(std::move(o.columnname_)),
        linkname_(std::move(o.linkname_)),
        mode_(std::move(o.mode_)),
        fullpath_(std::move(o.fullpath_)),
        mapping_(std::move(o.mapping_)),
        size_(std::move(o.size_)),
        headersize_(std::move(o.headersize_)),
        compress_(std::move(o.compress_)),
        pTable_(std::move(o.pTable_)),
        pStrings_(std::move(o.pStrings_)),
        anymap_(std::move(o.anymap_)),
        prev(std::move(o.prev)) {}

  void open(const boost::filesystem::path& basepath,
            const kdb::Date& date,
            const std::string& tablename,
            const std::string& columnname,
            kdb::Mode mode,
            CompressionAlgo compress) {
    basepath_ = basepath;
    date_ = date;
    tablename_ = tablename;
    columnname_ = columnname;
    mode_ = mode;
    compress_ = compress;
    open();
  }

  void check(const boost::filesystem::path& basepath,
             const kdb::Date& date,
             const std::string& tablename,
             const std::string& columnname,
             kdb::Mode mode,
             CompressionAlgo compress,
             std::stringstream* ss) {
    basepath_ = basepath;
    date_ = date;
    tablename_ = tablename;
    columnname_ = columnname;
    mode_ = mode;
    compress_ = compress;
    check(ss);
  }

  void open(const boost::filesystem::path& basepath,
            const kdb::Date& date,
            const kdb::Timestamp& timepoint,
            const std::string& tablename,
            const std::string& columnname,
            kdb::Mode mode,
            CompressionAlgo compress) {
    basepath_ = basepath;
    date_ = date;
    time_ = timepoint;
    tablename_ = tablename;
    columnname_ = columnname;
    mode_ = mode;
    compress_ = compress;
    open();
  }

  void open() {
    size_t pos = columnname_.find("->", 0);
    if (pos == std::string::npos) {
      if (getKdbType() == 'l') {
        throw MAKE_EXCEPT("missing link column reference for column name ",
                          columnname_);
      }
    } else {
      if (getKdbType() != 'l') {
        throw MAKE_EXCEPT("link column reference for non-link column ",
                          columnname_);
      }
      linkname_ = columnname_.substr(pos + 2);
      columnname_ = columnname_.substr(0, pos);
      if (linkname_.empty()) {
        throw MAKE_EXCEPT("missing link column reference for column name ",
                          columnname_);
      }
    }
    fullpath_ =
        buildPath(basepath_, date_, time_, tablename_, columnname_, mode_);
    mapping_ = KxZippedFileMemoryMapping(fullpath_, mode_, compress_);
    if (kdb::isRead(mode_)) {
      initializeForReading();
    } else {
      initializeForWriting(linkname_);
    }
  }

  void check(std::stringstream* ss) {
    size_t pos = columnname_.find("->", 0);
    if (pos == std::string::npos) {
      if (getKdbType() == 'l') {
        throw MAKE_EXCEPT("missing link column reference for column name ",
                          columnname_);
      }
    } else {
      if (getKdbType() != 'l') {
        throw MAKE_EXCEPT("link column reference for non-link column ",
                          columnname_);
      }
      linkname_ = columnname_.substr(pos + 2);
      columnname_ = columnname_.substr(0, pos);
      if (linkname_.empty()) {
        throw MAKE_EXCEPT("missing link column reference for column name ",
                          columnname_);
      }
    }
    fullpath_ =
        buildPath(basepath_, date_, time_, tablename_, columnname_, mode_);
    KxZippedFileMemoryMapping::check(fullpath_, mode_, ss);
  }

  static constexpr char getKdbType() { return KdbT; }
  static constexpr ReturnT null() { return KdbType<KdbT>::null(); }

  size_t size() const { return size_; }

  ReturnT operator[](size_t i) { return read(i, IsListT()); }

  bool append(ReturnT value) { return append(value, IsListT()); }

  void close() {
    if (mapping_.isOpen()) {
      if (kdb::isRead(mode_)) {
        mapping_.close();
      } else if (compress_ != NO_COMPRESSION) {
        mapping_.truncateAndClose();
      } else {
        size_t length = size_ * sizeof(StorageT) + headersize_;
        mapping_.truncateAndClose(length);
      }
      size_ = 0;
      headersize_ = 0;
      pTable_ = nullptr;
      if (pStrings_) {
        pStrings_->close();
        pStrings_.reset();
      }
      if (getKdbType() == 'l') {
        columnname_ += "->" + linkname_;
        linkname_ = "";
      }
    }
  }

  const std::string& getColumnName() const { return columnname_; }

  const char* getLinkName() const { return linkname_.c_str(); }

  static void clearSymbolTables() { symbolTable.clear(); }

  void updateTimeSplay(const kdb::Timestamp& tp) {
    if ((tp.sec() / timespec_partition_denominator) != (time_.sec() / timespec_partition_denominator)) {
      bool is_open = mapping_.isOpen();
      if (is_open) close();
      time_ = tp;
      if (is_open) {
        open();
      }
    }
  }

  std::string getFileName() const { return fullpath_.string(); }

  size_t getFileSize() const {
    if (pStrings_) {
      return boost::filesystem::file_size(fullpath_) + pStrings_->getFileSize();
    } else {
      return boost::filesystem::file_size(fullpath_);
    }
  }

  void compressFile(CompressionAlgo algo) {
    if (mapping_.isOpen()) {
      close();
      kdb::compressFile(getFileName(), algo);
      if (getKdbType() == 'l') {
        columnname_ += "->" + linkname_;
      }
      open();
    } else {
      auto filename = getFileName();
      if (!filename.empty()) {
        kdb::compressFile(filename, algo);
      }
    }
  }

 private:
  boost::filesystem::path basepath_;
  kdb::Date date_;
  kdb::Timestamp time_;
  std::string tablename_;
  std::string columnname_;
  std::string linkname_;
  kdb::Mode mode_;
  boost::filesystem::path fullpath_;
  KxZippedFileMemoryMapping mapping_;
  size_t size_;  // count of rows
  size_t size_since_last_compress_ = 0;
  size_t headersize_;  // size of the file header
  CompressionAlgo compress_;

  SymbolTable* pTable_ = nullptr;
  std::unique_ptr<ListTable<ListT>> pStrings_ = nullptr;
  std::unique_ptr<AnymapReader> anymap_ = nullptr;  // set when reading anymap nested cols
  std::vector<uint8_t> cellBuf_;  // reused to build an anymap cell on list-write

  uint64_t prev = 0;

  static std::map<std::string, std::unique_ptr<SymbolTable>> symbolTable;
};

template <char KdbT>
std::map<std::string, std::unique_ptr<SymbolTable>>
    KdbColumnFile<KdbT>::symbolTable;

template <>
inline kdb::Timestamp KdbColumnFile<'p'>::operator[](size_t i) {
  kdb::SimpleReadableBuffer buf =
      mapping_.read(headersize_ + i * sizeof(StorageT), sizeof(StorageT));
  return *(reinterpret_cast<const StorageT*>(buf.ensure(sizeof(StorageT)))) +
         KdbTimeOffset;
}

template <>
inline bool KdbColumnFile<'p'>::append(kdb::Timestamp value) {
  size_t i = size_;
  if (!ensure(i)) return false;
  kdb::SimpleWriteableBuffer buf =
      mapping_.append(headersize_ + i * sizeof(StorageT), sizeof(StorageT));
  *reinterpret_cast<StorageT*>(buf.ensure(sizeof(StorageT))) =
      (value - KdbTimeOffset);
  return true;
}

// kx link column (KDB-X 5.0): page-aligned, header 0xfd 0x20, foreign-table name
// (null-terminated) at 0x10, descriptor fd 00 14 at 0x0ff0; long indices at 0x1000.
template <>
inline void KdbColumnFile<'l'>::initializeNewFileHeader(
    const std::string& linkname) {
  size_t hsz = KdbType<'l'>::header_size();  // 4096, page-aligned

  kdb::SimpleWriteableBuffer buf = mapping_.append(0, hsz);

  if (mapping_.getLength() < hsz) {
    throw MAKE_EXCEPT("invalid file size: ", fullpath_);
  }
  char* p = buf.ensure(hsz);

  memset(p, 0, hsz);
  p[0] = static_cast<char>(0xfd);
  p[1] = static_cast<char>(0x20);
  memcpy(p + 0x10, linkname.data(), linkname.size());  // NUL already from memset
  p[0x0ff0] = static_cast<char>(0xfd);
  p[0x0ff2] = static_cast<char>(0x14);
  headersize_ = hsz;
}

template <>
inline void KdbColumnFile<'l'>::initializeExistingFile(
    const std::string& linkname) {
  size_t hsz = KdbType<'l'>::header_size();

  kdb::SimpleReadableBuffer buf = mapping_.read(0, hsz);
  const char* p = buf.ensure(hsz);

  if (p[0] != static_cast<char>(0xfd) || p[1] != static_cast<char>(0x20)) {
    throw MAKE_EXCEPT("invalid link column file for Mode::APPEND: ", fullpath_);
  }

  if (strncmp(p + 0x10, linkname.c_str(), linkname.length() + 1) != 0) {
    throw MAKE_EXCEPT("invalid link name for: ", fullpath_);
  }

  headersize_ = hsz;
}

template <>
inline void KdbColumnFile<'s'>::initializeNewFileHeader(const std::string&) {
  size_t hsz = KdbType<'s'>::header_size();

  kdb::SimpleWriteableBuffer buf = mapping_.append(0, hsz);

  if (mapping_.getLength() < hsz) {
    throw MAKE_EXCEPT("invalid file size: ", fullpath_);
  }
  char* p = buf.ensure(hsz);

  memset(p, 0, hsz);
  p[0] = static_cast<char>(0xfe);
  p[1] = static_cast<char>(0x73);
  p[2] = static_cast<char>(0x79);
  p[3] = static_cast<char>(0x6d);
  headersize_ = hsz;
  pTable_ = createSymFile();
}

template <>
inline void KdbColumnFile<'s'>::initializeExistingFile(const std::string&) {
  size_t hsz = KdbType<'s'>::header_size();

  kdb::SimpleReadableBuffer buf = mapping_.read(0, hsz);
  const char* p = buf.ensure(hsz);

  if (p[0] != static_cast<char>(0xfe) || p[1] != static_cast<char>(0x73) ||
      p[2] != static_cast<char>(0x79) || p[3] != static_cast<char>(0x6d)) {
    throw MAKE_EXCEPT("invalid column file for Mode::APPEND: ", fullpath_);
  }
  headersize_ = hsz;
  pTable_ = createSymFile();
}

template <>
inline const char* KdbColumnFile<'s'>::operator[](size_t i) {
  if (pTable_ == nullptr) return "";
  kdb::SimpleReadableBuffer buf =
      mapping_.read(headersize_ + i * sizeof(StorageT), sizeof(StorageT));
  uint32_t e =
      *(reinterpret_cast<const StorageT*>(buf.ensure(sizeof(StorageT))));
  return pTable_->operator[](e);
}

template <>
inline bool KdbColumnFile<'s'>::append(const char* value) {
  size_t i = size_;
  if (pTable_ == nullptr || !ensure(i)) return false;
  kdb::SimpleWriteableBuffer buf =
      mapping_.append(headersize_ + i * sizeof(StorageT), sizeof(StorageT));
  *reinterpret_cast<StorageT*>(buf.ensure(sizeof(StorageT))) =
      pTable_->findSymbol(value);
  return true;
}

}  // namespace kdb
