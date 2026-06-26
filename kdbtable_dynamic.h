#pragma once

#include "kdbcolumnfile.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
#include <boost/variant.hpp>
#pragma GCC diagnostic pop
#include <type_traits>

namespace kdb {

typedef boost::variant<std::unique_ptr<KdbColumnFile<'x'>>,
                       std::unique_ptr<KdbColumnFile<'h'>>,
                       std::unique_ptr<KdbColumnFile<'i'>>,
                       std::unique_ptr<KdbColumnFile<'j'>>,
                       std::unique_ptr<KdbColumnFile<'e'>>,
                       std::unique_ptr<KdbColumnFile<'f'>>,
                       std::unique_ptr<KdbColumnFile<'p'>>,
                       std::unique_ptr<KdbColumnFile<'s'>>,
                       std::unique_ptr<KdbColumnFile<'C'>>,
                       std::unique_ptr<KdbColumnFile<'c'>>,
                       std::unique_ptr<KdbColumnFile<'l'>>>
    ColumnVariant;

class KdbDynamicTable {
  class CallWriteDFile : public boost::static_visitor<> {
    KxZippedFileMemoryMapping* f_;

   public:
    size_t offset_ = 8;
    int32_t count_ = 0;

    explicit CallWriteDFile(KxZippedFileMemoryMapping* f) : f_(f) {}

    template <typename T>
    void operator()(T& t) {
      const std::string& s = t->getColumnName();
      std::string::size_type l = s.length() + 1;
      kdb::SimpleWriteableBuffer wbuf = f_->write(offset_, l);
      char* p = wbuf.ensure(l);
      memcpy(p, s.c_str(), l);
      offset_ += l;
      count_ += 1;
    }
  };

  class CallClose : public boost::static_visitor<> {
   public:
    template <typename T>
    void operator()(T& t) const {
      t->close();
    }
  };

  template <typename ReturnT>
  class CallGet : public boost::static_visitor<ReturnT> {
    size_t index;

   public:
    explicit CallGet(size_t i) : index(i) {}

    template <typename T>
    typename std::enable_if<
        std::is_same<typename T::element_type::ReturnT, ReturnT>::value == true,
        ReturnT>::type
        operator()(T& t) const {
      return t->operator[](index);
    }

    template <typename T>
    typename std::enable_if<std::is_same<typename T::element_type::ReturnT,
                                         ReturnT>::value == false,
                            ReturnT>::type
        operator()(T&) const {
      return ReturnT();
    }
  };

  template <typename AppendT>
  class CallAppend : public boost::static_visitor<> {
    const AppendT& value;

   public:
    explicit CallAppend(const AppendT& v) : value(v) {}

    template <typename T>
    typename std::enable_if<std::is_same<typename T::element_type::ReturnT,
                                         AppendT>::value == true>::type
        operator()(T& t) const {
      t->append(value);
    }

    template <typename T>
    typename std::enable_if<std::is_same<typename T::element_type::ReturnT,
                                         AppendT>::value == false>::type
        operator()(T&) const {
    }
  };

  void write_d_file() {
    if (mode_ != kdb::Mode::READ) {
      boost::filesystem::path path(basepath_);
      path /= date_.toString(kdb::DateFormat::Dot).c_str();
      path /= tablename_;
      path /= ".d";
      KxZippedFileMemoryMapping f(path, kdb::Mode::WRITE, NO_COMPRESSION);
      CallWriteDFile functor(&f);
      for (size_t i = 0; i < cols.size(); ++i) {
        boost::apply_visitor(functor, cols[i]);
      }
      kdb::SimpleWriteableBuffer wbuf = f.write(0, 8);
      char* p = wbuf.ensure(8);
      p[0] = static_cast<char>(0xff);
      p[1] = static_cast<char>(0x01);
      p[2] = static_cast<char>(0x0b);
      p[3] = static_cast<char>(0x00);
      *(reinterpret_cast<uint32_t*>(p) + 1) = functor.count_;
      f.truncateAndClose(functor.offset_);
    }
  }

  size_t addColumn(const std::string& colname,
                   char type,
                   CompressionAlgo compress) {
    switch (type) {
      case 'x': {
        auto p = std::make_unique<KdbColumnFile<'x'>>();
        p->open(basepath_, date_, tablename_, colname, mode_, compress);
        size_t sz = p->size();
        cols.emplace_back(std::move(p));
        return sz;
      }
      case 'h': {
        auto p = std::make_unique<KdbColumnFile<'h'>>();
        p->open(basepath_, date_, tablename_, colname, mode_, compress);
        size_t sz = p->size();
        cols.emplace_back(std::move(p));
        return sz;
      }
      case 'i': {
        auto p = std::make_unique<KdbColumnFile<'i'>>();
        p->open(basepath_, date_, tablename_, colname, mode_, compress);
        size_t sz = p->size();
        cols.emplace_back(std::move(p));
        return sz;
      }
      case 'j': {
        auto p = std::make_unique<KdbColumnFile<'j'>>();
        p->open(basepath_, date_, tablename_, colname, mode_, compress);
        size_t sz = p->size();
        cols.emplace_back(std::move(p));
        return sz;
      }
      case 'e': {
        auto p = std::make_unique<KdbColumnFile<'e'>>();
        p->open(basepath_, date_, tablename_, colname, mode_, compress);
        size_t sz = p->size();
        cols.emplace_back(std::move(p));
        return sz;
      }
      case 'f': {
        auto p = std::make_unique<KdbColumnFile<'f'>>();
        p->open(basepath_, date_, tablename_, colname, mode_, compress);
        size_t sz = p->size();
        cols.emplace_back(std::move(p));
        return sz;
      }
      case 'p': {
        auto p = std::make_unique<KdbColumnFile<'p'>>();
        p->open(basepath_, date_, tablename_, colname, mode_, compress);
        size_t sz = p->size();
        cols.emplace_back(std::move(p));
        return sz;
      }
      case 's': {
        auto p = std::make_unique<KdbColumnFile<'s'>>();
        p->open(basepath_, date_, tablename_, colname, mode_, compress);
        size_t sz = p->size();
        cols.emplace_back(std::move(p));
        return sz;
      }
      case 'C': {
        auto p = std::make_unique<KdbColumnFile<'C'>>();
        p->open(basepath_, date_, tablename_, colname, mode_, compress);
        size_t sz = p->size();
        cols.emplace_back(std::move(p));
        return sz;
      }
      case 'c': {
        auto p = std::make_unique<KdbColumnFile<'c'>>();
        p->open(basepath_, date_, tablename_, colname, mode_, compress);
        size_t sz = p->size();
        cols.emplace_back(std::move(p));
        return sz;
      }
      case 'l': {
        auto p = std::make_unique<KdbColumnFile<'l'>>();
        p->open(basepath_, date_, tablename_, colname, mode_, compress);
        size_t sz = p->size();
        cols.emplace_back(std::move(p));
        return sz;
      }
      default:
        throw MAKE_EXCEPT("unknown column type ", type);
    }
    return 0;
  }

 public:
  KdbDynamicTable()
      : cols(),
        basepath_(),
        date_(),
        tablename_(),
        mode_(),
        size_(0),
        open_(false) {}

  KdbDynamicTable(kdb::Mode mode,
                  CompressionAlgo compress,
                  const boost::filesystem::path& basepath,
                  const kdb::Date& date,
                  const std::string& tablename,
                  const std::vector<std::pair<std::string, char>>& columns)
      : cols(),
        basepath_(basepath),
        date_(date),
        tablename_(tablename),
        mode_(mode),
        size_(0),
        open_(true) {
    for (size_t i = 0; i < columns.size(); ++i) {
      size_t sz = addColumn(columns[i].first, columns[i].second, compress);
      if (size_ == 0) {
        size_ = sz;
      } else if (sz != size_) {
        throw MAKE_EXCEPT("error in column sizes for table ", tablename);
      }
    }
  }

  KdbDynamicTable(KdbDynamicTable&& o)
      : cols(std::move(o.cols)),
        basepath_(std::move(o.basepath_)),
        date_(std::move(o.date_)),
        tablename_(std::move(o.tablename_)),
        mode_(std::move(o.mode_)),
        size_(std::move(o.size_)),
        open_(std::move(o.open_)) {}

  ~KdbDynamicTable() { close(); }

  size_t column_count() { return cols.size(); }

  void open(kdb::Mode mode,
            CompressionAlgo compress,
            const boost::filesystem::path& basepath,
            const kdb::Date& date,
            const std::string& tablename,
            const std::vector<std::pair<std::string, char>>& columnnames) {
    if (!open_) {
      basepath_ = basepath;
      date_ = date;
      tablename_ = tablename;
      mode_ = mode;
      for (size_t i = 0; i < columnnames.size(); ++i) {
        size_t sz =
            addColumn(columnnames[i].first, columnnames[i].second, compress);
        if (size_ == 0) {
          size_ = sz;
        } else if (sz != size_) {
          throw MAKE_EXCEPT("error in column sizes for table ", tablename);
        }
      }
      open_ = true;
    }
  }

  template <typename T>
  T get(size_t row, size_t col) {
    return boost::apply_visitor(CallGet<T>(row), cols[col]);
  }

  template <typename T>
  void append(size_t col, const T& value) const {
    boost::apply_visitor(CallAppend<T>(value), cols[col]);
  }

  void close() {
    if (open_) {
      write_d_file();
      for (size_t i = 0; i < cols.size(); ++i) {
        boost::apply_visitor(CallClose(), cols[i]);
      }
      open_ = false;
    }
  }

  size_t size() const { return size_; }
  bool is_open() const { return open_; }

 private:
  std::vector<ColumnVariant> cols;
  boost::filesystem::path basepath_;
  kdb::Date date_;
  std::string tablename_;
  kdb::Mode mode_;
  size_t size_;
  bool open_;
};

}  // namespace kdb
