#pragma once

#include "kdbcolumnfile.h"
#include "tuple.h"
#include "misc.h"

namespace kdb {

std::string exec(const char* cmd);
std::vector<kdb::Date> getSplayDates(std::string pathstr);
void syncfiles(const std::string& path,
               boost::filesystem::path* outpath,
               const kdb::Date& date,
               const std::string& tablename,
               const std::vector<std::string>& columnnames);
void syncfiles(const std::string& path,
               boost::filesystem::path* outpath,
               const kdb::Date& date,
               const kdb::Timestamp& tp,
               const std::string& tablename,
               const std::vector<std::string>& columnnames);

template <char... Ts>
class KdbTable {
  struct open_columns_functor {
    const boost::filesystem::path path_;
    const kdb::Date date_;
    const kdb::Timestamp timepoint_;
    const std::string tablename_;
    const std::vector<std::string>& columnnames_;
    kdb::Mode mode_;
    CompressionAlgo compress_;
    size_t size_;

    open_columns_functor(kdb::Mode mode,
                         CompressionAlgo compress,
                         const boost::filesystem::path& path,
                         const kdb::Date& date,
                         const std::string& tablename,
                         const std::vector<std::string>& columnnames)
        : path_(path),
          date_(date),
          timepoint_(),
          tablename_(tablename),
          columnnames_(columnnames),
          mode_(mode),
          compress_(compress),
          size_(0) {}

    open_columns_functor(kdb::Mode mode,
                         CompressionAlgo compress,
                         const boost::filesystem::path& path,
                         const kdb::Date& date,
                         const kdb::Timestamp& tp,
                         const std::string& tablename,
                         const std::vector<std::string>& columnnames)
        : path_(path),
          date_(date),
          timepoint_(tp),
          tablename_(tablename),
          columnnames_(columnnames),
          mode_(mode),
          compress_(compress),
          size_(0) {}

    template <std::size_t I, typename T>
    void operator()(T&& t) {
      if (timepoint_.toNSecs() > 0) {
        t.open(path_, date_, timepoint_, tablename_, columnnames_[I], mode_,
               compress_);
      } else {
        t.open(path_, date_, tablename_, columnnames_[I], mode_, compress_);
      }
      size_t sz = t.size();
      if (size_ == 0)
        size_ = sz;
      else if (size_ != sz)
        size_ = std::numeric_limits<size_t>::max();
    }
  };

  struct check_columns_functor {
    const boost::filesystem::path path_;
    const kdb::Date date_;
    const kdb::Timestamp timepoint_;
    const std::string tablename_;
    const std::vector<std::string>& columnnames_;
    kdb::Mode mode_;
    CompressionAlgo compress_;
    size_t size_;
    std::stringstream* ss_;

    check_columns_functor(kdb::Mode mode,
                          CompressionAlgo compress,
                          const boost::filesystem::path& path,
                          const kdb::Date& date,
                          const std::string& tablename,
                          const std::vector<std::string>& columnnames,
                          std::stringstream* ss)
        : path_(path),
          date_(date),
          timepoint_(),
          tablename_(tablename),
          columnnames_(columnnames),
          mode_(mode),
          compress_(compress),
          size_(0),
          ss_(ss) {}

    template <std::size_t I, typename T>
    void operator()(T&& t) {
      t.check(path_, date_, tablename_, columnnames_[I], mode_, compress_, ss_);
    }
  };

  struct close_functor {
    template <std::size_t I, typename T>
    void operator()(T&& t) {
      t.close();
    }
  };

  struct compress_functor {
    CompressionAlgo algo_;

    explicit compress_functor(CompressionAlgo algo) : algo_(algo) {}

    template <std::size_t I, typename T>
    void operator()(T&& t) {
      t.compressFile(algo_);
    }
  };

  struct write_d_file_functor {
    KxZippedFileMemoryMapping* f_;
    size_t offset_ = 8;
    int32_t count_ = 0;

    explicit write_d_file_functor(KxZippedFileMemoryMapping* f) : f_(f) {}

    template <std::size_t I, typename T>
    void operator()(T&& t) {
      const std::string& s = t.getColumnName();
      std::string::size_type l = s.length() + 1;
      kdb::SimpleWriteableBuffer wbuf = f_->write(offset_, l);
      char* p = wbuf.ensure(l);
      memcpy(p, s.c_str(), l);
      offset_ += l;
      count_ = I + 1;
    }
  };

  inline void create_symlink(kdb::Timestamp timepoint,
                             const boost::filesystem::path& path,
                             const boost::filesystem::path& hiddenpath) {
    auto s = kdb::strprintf("%ld", (timepoint.sec()-946684800) / timespec_partition_denominator);
    auto srcpath = ".." / hiddenpath.filename() / s;
    auto link = path / s;
    if (!boost::filesystem::exists(path)) {
      boost::filesystem::create_directories(path);
    }
    if (!boost::filesystem::exists(link)) {
      boost::filesystem::create_symlink(srcpath, link);
    }
    auto symlink = hiddenpath / "sym";
    auto symlinkcopy = path / "sym";
    if (!boost::filesystem::exists(symlinkcopy) &&
        boost::filesystem::exists(symlink)) {
      boost::filesystem::copy_symlink(symlink, symlinkcopy);
    }
  }

  void write_d_file() {
    if (!kdb::isRead(mode_)) {
      boost::filesystem::path path;
      if (timepoint_.toNSecs() > 0) {
        path = hiddenpath_;
        path /= strprintf("%ld", (timepoint_.sec()-946684800) / timespec_partition_denominator);
      } else {
        path = basepath_;
        path /= date_.toString(kdb::DateFormat::Dot).c_str();
      }
      path /= tablename_;
      path /= ".d";
      KxZippedFileMemoryMapping f(path, kdb::Mode::WRITE, NO_COMPRESSION);
      write_d_file_functor functor(&f);
      for_each_in_tuple(cols, functor);
      kdb::SimpleWriteableBuffer wbuf = f.write(0, 8);
      char* p = wbuf.ensure(8);
      p[0] = static_cast<char>(0xff);
      p[1] = static_cast<char>(0x01);
      p[2] = static_cast<char>(0x0b);
      p[3] = static_cast<char>(0x00);
      *(reinterpret_cast<uint32_t*>(p) + 1) = functor.count_;
      f.truncateAndClose(functor.offset_);
      if (timepoint_.toNSecs()) {
        create_symlink(timepoint_, basepath_, hiddenpath_);
      }
    }
  }

  template <typename... As>
  struct append_functor {
    tuple<As...> args;

    template <typename... Us>
    append_functor(Us&&... args)
        : args(std::forward<Us>(args)...) {}

    template <std::size_t I, typename T>
    void operator()(T&& t) {
      t.append(kdb::get<I>(args));
    }
  };

  template <typename... As>
  struct get_functor {
    size_t idx_;
    tuple<As...> args;

    template <typename... Us>
    get_functor(size_t idx, Us&&... args)
        : idx_(idx), args(std::forward<Us>(args)...) {}

    template <std::size_t I, typename T>
    void operator()(T&& t) {
      *kdb::get<I>(args) = t.operator[](idx_);
    }
  };

  struct update_time_splay_functor {
    explicit update_time_splay_functor(const kdb::Timestamp& tp) : timepoint_(tp) {}

    template <std::size_t I, typename T>
    void operator()(T&& t) {
      t.updateTimeSplay(timepoint_);
    }

    kdb::Timestamp timepoint_;
  };

 public:
  KdbTable()
      : basepath_(),
        hiddenpath_(),
        date_(),
        timepoint_(),
        tablename_(),
        mode_(),
        size_(0),
        open_(false) {}

  KdbTable(kdb::Mode mode,
           CompressionAlgo compress,
           const std::string& basepath,
           const kdb::Date& date,
           const std::string& tablename,
           const std::vector<std::string>& columnnames)
      : basepath_(basepath),
        hiddenpath_(basepath_.parent_path() /
                    ("." + basepath_.filename().string())),
        date_(date),
        timepoint_(),
        tablename_(tablename),
        mode_(mode),
        size_(0),
        open_(true) {
    if (kdb::isRead(mode_) && (basepath.find("::") != std::string::npos)) {
      syncfiles(basepath, &basepath_, date_, tablename_, columnnames);
    }
    open_columns_functor f(mode_, compress, basepath_, date_, tablename_,
                           columnnames);
    for_each_in_tuple(cols, f);
    size_ = f.size_;
  }

  KdbTable(kdb::Mode mode,
           CompressionAlgo compress,
           const std::string& basepath,
           const kdb::Date& date,
           const kdb::Timestamp& tp,
           const std::string& tablename,
           const std::vector<std::string>& columnnames)
      : basepath_(basepath),
        hiddenpath_(basepath_.parent_path() /
                    ("." + basepath_.filename().string())),
        date_(date),
        timepoint_(tp),
        tablename_(tablename),
        mode_(mode),
        size_(0),
        open_(true) {
    if (kdb::isRead(mode_) && (basepath.find("::") != std::string::npos)) {
      syncfiles(basepath, &basepath_, date_, timepoint_, tablename_,
                columnnames);
    }
    open_columns_functor f(mode_, compress, hiddenpath_, date_, timepoint_,
                           tablename_, columnnames);
    for_each_in_tuple(cols, f);
    size_ = f.size_;
  }

  KdbTable(KdbTable&& o)
      : cols(std::move(o.cols)),
        basepath_(std::move(o.basepath_)),
        hiddenpath_(std::move(o.hiddenpath_)),
        date_(std::move(o.date_)),
        timepoint_(std::move(o.timepoint_)),
        tablename_(std::move(o.tablename_)),
        mode_(std::move(o.mode_)),
        size_(std::move(o.size_)),
        open_(std::move(o.open_)) {}

  ~KdbTable() { close(); }

  static constexpr size_t column_count() { return sizeof...(Ts); }

  void open(kdb::Mode mode,
            CompressionAlgo compress,
            const std::string& basepath,
            const kdb::Date& date,
            const std::string& tablename,
            const std::vector<std::string>& columnnames) {
    if (!open_) {
      basepath_ = basepath;
      hiddenpath_ =
          (basepath_.parent_path() / ("." + basepath_.filename().string()));
      date_ = date;
      timepoint_ = kdb::Timestamp();
      tablename_ = tablename;
      mode_ = mode;
      if (kdb::isRead(mode_) && (basepath.find("::") != std::string::npos)) {
        syncfiles(basepath, &basepath_, date_, tablename_, columnnames);
      }
      open_columns_functor f(mode_, compress, basepath_, date_, tablename_,
                             columnnames);
      for_each_in_tuple(cols, f);
      size_ = f.size_;
      open_ = true;
    }
  }

  void open(kdb::Mode mode,
            CompressionAlgo compress,
            const std::string& basepath,
            const kdb::Date& date,
            const kdb::Timestamp& tp,
            const std::string& tablename,
            const std::vector<std::string>& columnnames) {
    if (!open_) {
      basepath_ = basepath;
      hiddenpath_ =
          (basepath_.parent_path() / ("." + basepath_.filename().string()));
      date_ = date;
      timepoint_ = tp;
      tablename_ = tablename;
      mode_ = mode;
      if (kdb::isRead(mode_) && (basepath.find("::") != std::string::npos)) {
        syncfiles(basepath, &basepath_, date_, timepoint_, tablename_,
                  columnnames);
      }
      open_columns_functor f(mode_, compress, hiddenpath_, date_, timepoint_,
                             tablename_, columnnames);
      for_each_in_tuple(cols, f);
      size_ = f.size_;
      open_ = true;
    }
  }

  bool check(kdb::Mode mode,
             CompressionAlgo compress,
             const std::string& basepath,
             const kdb::Date& date,
             const std::string& tablename,
             const std::vector<std::string>& columnnames,
             std::stringstream* ss) {
    auto l1 = ss->tellp();
    if (!open_) {
      basepath_ = basepath;
      hiddenpath_ =
          (basepath_.parent_path() / ("." + basepath_.filename().string()));
      date_ = date;
      timepoint_ = kdb::Timestamp();
      tablename_ = tablename;
      mode_ = mode;
      if (kdb::isRead(mode_) && (basepath.find("::") != std::string::npos)) {
        syncfiles(basepath, &basepath_, date_, tablename_, columnnames);
      }
      check_columns_functor f(mode_, compress, basepath_, date_, tablename_,
                              columnnames, ss);
      for_each_in_tuple(cols, f);
    }
    auto l2 = ss->tellp();
    return (l2 == l1);
  }

  template <size_t k>
  auto& get() {
    return kdb::get<k>(cols);
  }

  template <size_t k>
  const auto& get() const {
    return get<k>(cols);
  }

  void close() {
    if (open_) {
      write_d_file();
      for_each_in_tuple(cols, close_functor());
      open_ = false;
    }
  }

  void compressTable(CompressionAlgo algo) {
    for_each_in_tuple(cols, compress_functor(algo));
  }

  template <typename... As>
  void append(As&&... args) {
    append_functor<As...> f(std::forward<As>(args)...);
    for_each_in_tuple(cols, f);
  }

  template <typename... As>
  void get(size_t i, As&&... args) {
    get_functor<As...> f(i, std::forward<As>(args)...);
    for_each_in_tuple(cols, f);
  }

  size_t size() const { return size_; }
  bool is_open() const { return open_; }
  const std::string& tablename() const { return tablename_; }

  void updateTimeSplay(const kdb::Timestamp& tp) {
    if ((tp.sec() / timespec_partition_denominator) != (timepoint_.sec() / timespec_partition_denominator)) {
      if (open_) {
        write_d_file();
      }
      timepoint_ = tp;
      for_each_in_tuple(cols, update_time_splay_functor(tp));
    }
  }

 private:
  tuple<KdbColumnFile<Ts>...> cols;
  boost::filesystem::path basepath_;
  boost::filesystem::path hiddenpath_;
  kdb::Date date_;
  kdb::Timestamp timepoint_;
  std::string tablename_;
  kdb::Mode mode_;
  size_t size_;
  bool open_;
};

#define GET_FIRST_KDBTYPE(name, kdbtype, linktable) #kdbtype[0]
#define GET_KDBTYPE(name, kdbtype, linktable) , #kdbtype[0]
#define GET_VAR_DEF(name, kdbtype, linktable)            \
  kdb::KdbColumnFile<#kdbtype[0]>::ReturnT name = \
      kdb::KdbColumnFile<#kdbtype[0]>::null();
#define GET_VAR_CLEAR(name, kdbtype, linktable) \
  name = kdb::KdbColumnFile<#kdbtype[0]>::null();
#define GET_FIRST_ENUM(name, kdbtype, linktable) name
#define GET_ENUM(name, kdbtype, linktable) , name
#define GET_FIRST_ROW_VAR(name, kdbtype, linktable) row.name
#define GET_ROW_VAR(name, kdbtype, linktable) , row.name
#define GET_FIRST_ROW_VAR_ADR(name, kdbtype, linktable) &row.name
#define GET_ROW_VAR_ADR(name, kdbtype, linktable) , &row.name
#define GET_FIRST_STR(name, kdbtype, linktable) #name #linktable
#define GET_STR(name, kdbtype, linktable) , #name #linktable
#define GET_GET(name, kdbtable, linktable) \
  row.name = BaseT::get<name>().operator[](i);
#define GET_APPEND(name, kdbtable, linktable) \
  BaseT::get<name>().append(row.name);
#define GET_FILENAME(name, kdbtype, linktable) \
  results.push_back((path / datestr / tablename / #name).string());
#define PRINT_FIRST_VAR(name, kdbtable, linktable) #name << '=' << name
#define PRINT_VAR(name, kdbtable, linktable) << ',' << #name << '=' << name

#define DECLARE_KDB_TABLE(TABLE_NAME, TABLE_DEF)                               \
  struct TABLE_NAME##Row {                                                     \
    TABLE_DEF(GET_VAR_DEF, GET_VAR_DEF)                                        \
    void clear() { TABLE_DEF(GET_VAR_CLEAR, GET_VAR_CLEAR) }                   \
    void print() {                                                             \
      std::cout << TABLE_DEF(PRINT_FIRST_VAR, PRINT_VAR) << std::endl;         \
    }                                                                          \
  };                                                                           \
                                                                               \
  class TABLE_NAME : public kdb::KdbTable<TABLE_DEF(GET_FIRST_KDBTYPE,         \
                                                           GET_KDBTYPE)> {     \
    using BaseT =                                                              \
        kdb::KdbTable<TABLE_DEF(GET_FIRST_KDBTYPE, GET_KDBTYPE)>;              \
    using BaseT::column_count;                                                 \
                                                                               \
    class Small {};                                                            \
    class Large {};                                                            \
                                                                               \
    using SizeT =                                                              \
        std::conditional<(column_count() <= 250), Small, Large>::type;         \
                                                                               \
   public:                                                                     \
    enum Column { TABLE_DEF(GET_FIRST_ENUM, GET_ENUM) };                       \
                                                                               \
    TABLE_NAME() : BaseT() {}                                                  \
                                                                               \
    TABLE_NAME(kdb::Mode mode,                                                 \
               kdb::CompressionAlgo compress,                                  \
               const std::string& path,                                        \
               const kdb::Date& date,                                         \
               const std::string& tablename)                                   \
        : BaseT(mode,                                                          \
                compress,                                                      \
                path,                                                          \
                date,                                                          \
                tablename,                                                     \
                {TABLE_DEF(GET_FIRST_STR, GET_STR)}) {}                        \
                                                                               \
    TABLE_NAME(kdb::Mode mode,                                                 \
               kdb::CompressionAlgo compress,                                  \
               const std::string& path,                                        \
               const kdb::Date& date,                                         \
               const kdb::Timestamp& tp,                                       \
               const std::string& tablename)                                   \
        : BaseT(mode,                                                          \
                compress,                                                      \
                path,                                                          \
                date,                                                          \
                tp,                                                            \
                tablename,                                                     \
                {TABLE_DEF(GET_FIRST_STR, GET_STR)}) {}                        \
                                                                               \
    void open(kdb::Mode mode,                                                  \
              kdb::CompressionAlgo compress,                                   \
              const std::string& path,                                         \
              const kdb::Date& date,                                          \
              const std::string& tablename) {                                  \
      BaseT::open(mode, compress, path, date, tablename,                       \
                  {TABLE_DEF(GET_FIRST_STR, GET_STR)});                        \
    }                                                                          \
                                                                               \
    void open(kdb::Mode mode,                                                  \
              kdb::CompressionAlgo compress,                                   \
              const std::string& path,                                         \
              const kdb::Date& date,                                          \
              const kdb::Timestamp& tp,                                        \
              const std::string& tablename) {                                  \
      BaseT::open(mode, compress, path, date, tp, tablename,                   \
                  {TABLE_DEF(GET_FIRST_STR, GET_STR)});                        \
    }                                                                          \
                                                                               \
    bool check(kdb::Mode mode,                                                 \
               kdb::CompressionAlgo compress,                                  \
               const std::string& path,                                        \
               const kdb::Date& date,                                         \
               const std::string& tablename,                                   \
               std::stringstream* ss) {                                        \
      return BaseT::check(mode, compress, path, date, tablename,               \
                          {TABLE_DEF(GET_FIRST_STR, GET_STR)}, ss);            \
    }                                                                          \
                                                                               \
    std::vector<std::string> getFilenames(const boost::filesystem::path& path, \
                                          const kdb::Date& date,              \
                                          const std::string& tablename) {      \
      std::string datestr = date.toString(kdb::DateFormat::Dot).c_str();       \
      std::vector<std::string> results;                                        \
      TABLE_DEF(GET_FILENAME, GET_FILENAME)                                    \
      return results;                                                          \
    }                                                                          \
                                                                               \
    std::vector<std::string> getFilenames(const boost::filesystem::path& path, \
                                          const kdb::Timestamp& tp,            \
                                          const std::string& tablename) {      \
      std::string datestr =                                                    \
        (kdb::Date(tp).toString(kdb::DateFormat::Dot)+"/").c_str();           \
      datestr += kdb::strprintf("%ld", (tp.sec()-946684800) / kdb::timespec_partition_denominator);             \
      std::vector<std::string> results;                                        \
      TABLE_DEF(GET_FILENAME, GET_FILENAME)                                    \
      return results;                                                          \
    }                                                                          \
                                                                               \
    void getRow(size_t i, TABLE_NAME##Row& row) {                              \
      getRowImpl(i, row, SizeT());                                             \
    }                                                                          \
                                                                               \
    void appendRow(TABLE_NAME##Row& row) { appendRowImpl(row, SizeT()); }      \
                                                                               \
   private:                                                                    \
    void getRowImpl(size_t i, TABLE_NAME##Row& row, Small) {                   \
      BaseT::get(i, TABLE_DEF(GET_FIRST_ROW_VAR_ADR, GET_ROW_VAR_ADR));        \
    }                                                                          \
                                                                               \
    void getRowImpl(size_t i, TABLE_NAME##Row& row, Large) {                   \
      TABLE_DEF(GET_GET, GET_GET)                                              \
    }                                                                          \
                                                                               \
    void appendRowImpl(const TABLE_NAME##Row& row, Small) {                    \
      BaseT::append(TABLE_DEF(GET_FIRST_ROW_VAR, GET_ROW_VAR));                \
    }                                                                          \
                                                                               \
    void appendRowImpl(const TABLE_NAME##Row& row, Large) {                    \
      TABLE_DEF(GET_APPEND, GET_APPEND)                                        \
    }                                                                          \
  }

}  // namespace kdb
