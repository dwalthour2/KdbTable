#include "kdbtable.h"
#include "kdbtable_dynamic.h"
#include "gtest/gtest.h"
#include <chrono>
#include <limits>
#include <stdlib.h>
#include <string>
#include <vector>

using namespace kdb;

inline std::string randdir(int len) {
  unsigned int seed = (uint32_t)(
    std::chrono::steady_clock::now().time_since_epoch().count() & 0xFFFFFFFFLL);
  std::string result(len, ' ');
  for (int i = 0; i < len; ++i) {
    int n = (rand_r(&seed) % 52) + 65;
    if (n > 90) n += 6;
    result[i] = static_cast<char>(n);
  }
  return "/tmp/" + result + "/";
}

template <char T>
void kdb_atom_test(size_t count,
                   bool compress,
                   const std::string& column,
                   size_t mod = std::numeric_limits<size_t>::max()) {
  kdb::Date date(2000, 01, 01);
  std::string rdir = randdir(6);
  std::string dir = rdir + "kdb_unit_tests" + T;

  KdbColumnFile<T> wtest(dir, date, "unittest", column + T, kdb::Mode::WRITE,
                         compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < count; ++i) {
    wtest.append(static_cast<typename KdbType<T>::ReturnT>(i % mod));
  }

  wtest.close();

  KdbColumnFile<T> rtest(dir, date, "unittest", column + T, kdb::Mode::READ,
                         compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < count; ++i) {
    ASSERT_EQ(static_cast<typename KdbType<T>::ReturnT>(i % mod), rtest[i]);
  }

  rtest.close();

  wtest.open(dir, date, "unittest", column + T, kdb::Mode::APPEND,
             compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < count; ++i) {
    wtest.append(static_cast<typename KdbType<T>::ReturnT>((i + count) % mod));
  }

  wtest.close();

  rtest.open(dir, date, "unittest", column + T, kdb::Mode::READ,
             compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < 2 * count; ++i) {
    ASSERT_EQ(static_cast<typename KdbType<T>::ReturnT>(i % mod), rtest[i]);
  }

  rtest.close();

  boost::filesystem::remove_all(rdir);
}

template <char T>
void kdb_string_test(size_t count, bool compress, const std::string& column) {
  kdb::Date date(2000, 01, 01);
  std::string rdir = randdir(6);
  std::string dir = rdir + "kdb_unit_tests" + T;
  int result = setenv("SCALED_SOURCES_GLOBAL_KDB_SYM_FILE", (dir + "/sym").c_str(), 1);

  ASSERT_EQ(0, result);

  if (result) return;

  std::stringstream s;

  KdbColumnFile<T> wtest(dir, date, "unittest", column + T, kdb::Mode::WRITE,
                         compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < count; ++i) {
    s.str("");
    s << i << '_' << i * i;
    wtest.append(static_cast<typename KdbType<T>::ReturnT>(s.str().c_str()));
  }

  wtest.close();

  KdbColumnFile<T> rtest(dir, date, "unittest", column + T, kdb::Mode::READ,
                         compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < count; ++i) {
    s.str("");
    s << i << '_' << i * i;
    ASSERT_EQ(s.str(), CStringPiece(rtest[i]));
  }

  rtest.close();

  wtest.open(dir, date, "unittest", column + T, kdb::Mode::APPEND,
             compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < count; ++i) {
    size_t j = i + count;
    s.str("");
    s << j << '_' << j * j;
    wtest.append(static_cast<typename KdbType<T>::ReturnT>(s.str().c_str()));
  }

  wtest.close();

  rtest.open(dir, date, "unittest", column + T, kdb::Mode::READ,
             compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < 2 * count; ++i) {
    s.str("");
    s << i << '_' << i * i;
    ASSERT_EQ(s.str(), CStringPiece(rtest[i]));
  }

  rtest.close();

  boost::filesystem::remove_all(rdir);

  KdbColumnFile<T>::clearSymbolTables();
}

template <char T>
void kdb_list_test(size_t count,
                   size_t lcount,
                   bool compress,
                   const std::string& column,
                   size_t mod = std::numeric_limits<size_t>::max()) {
  kdb::Date date(2000, 01, 01);
  std::string rdir = randdir(6);
  std::string dir = rdir + "kdb_unit_tests" + T;

  KdbColumnFile<T> wtest(dir, date, "unittest", column + T, kdb::Mode::WRITE,
                         compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < count; ++i) {
    std::vector<typename KdbType<T>::ListT> array(lcount);
    for (size_t j = 0; j < lcount; ++j) {
      array[j] = typename KdbType<T>::ListT((i + j) % mod);
    }
    wtest.append(typename KdbType<T>::ReturnT(array.data(), lcount));
  }

  wtest.close();

  KdbColumnFile<T> rtest(dir, date, "unittest", column + T, kdb::Mode::READ,
                         compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < count; ++i) {
    typename KdbType<T>::ReturnT t = rtest[i];
    for (size_t j = 0; j < lcount; ++j) {
      ASSERT_EQ(typename KdbType<T>::ListT((i + j) % mod), t[j]);
    }
  }

  rtest.close();

  wtest.open(dir, date, "unittest", column + T, kdb::Mode::APPEND,
             compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < count; ++i) {
    std::vector<typename KdbType<T>::ListT> array(lcount);
    for (size_t j = 0; j < lcount; ++j) {
      array[j] = typename KdbType<T>::ListT((i + j + count) % mod);
    }
    wtest.append(typename KdbType<T>::ReturnT(array.data(), lcount));
  }

  wtest.close();

  rtest.open(dir, date, "unittest", column + T, kdb::Mode::READ,
             compress ? ZSTD : NO_COMPRESSION);

  for (size_t i = 0; i < 2 * count; ++i) {
    typename KdbType<T>::ReturnT t = rtest[i];
    for (size_t j = 0; j < lcount; ++j) {
      ASSERT_EQ(typename KdbType<T>::ListT((i + j) % mod), t[j]);
    }
  }

  rtest.close();

  boost::filesystem::remove_all(rdir);
}

const size_t short_count = 50;
const size_t mid_count = 10000;
const size_t long_count = 50000;
const size_t string_count = 15000;
const size_t list_count = 10;

// Counts sized so a single COMPRESSED column's data spans more than one 128KB
// (1<<17) block. Used only by *_compressed tests; uncompressed keep the small
// counts above. Small-element types need large counts to clear one block:
//   1-byte atom > 131072 elems; 2-byte > 65536; list/string offset file > 16384.
const size_t mb_1byte = 140000;   // bool/byte/char atoms (1 byte each)
const size_t mb_2byte = 70000;    // short atoms (2 bytes)
const size_t mb_list = 20000;     // bool/byte/short lists (offsets + companion > block)
const size_t mb_string = 20000;   // 'C' strings (offset file + char data > block)
const size_t mb_symbol = 40000;   // 's' symbols (4-byte enum indices > block)

TEST(kdb, b_uncompressed) {
  kdb_atom_test<'b'>(short_count, false, "column", 2);
}

TEST(kdb, b_compressed) { kdb_atom_test<'b'>(mb_1byte, true, "column", 2); }

TEST(kdb, B_uncompressed) {
  kdb_list_test<'B'>(short_count, list_count, false, "column", 2);
}

TEST(kdb, B_compressed) {
  kdb_list_test<'B'>(mb_list, list_count, true, "column", 2);
}

TEST(kdb, x_uncompressed) {
  kdb_atom_test<'x'>(short_count, false, "column", 256);
}

TEST(kdb, x_compressed) {
  kdb_atom_test<'x'>(mb_1byte, true, "column", 256);
}

TEST(kdb, X_uncompressed) {
  kdb_list_test<'X'>(short_count, list_count, false, "column", 256);
}

TEST(kdb, X_compressed) {
  kdb_list_test<'X'>(mb_list, list_count, true, "column", 256);
}

TEST(kdb, h_uncompressed) {
  kdb_atom_test<'h'>(mid_count, false, "column", 65536);
}

TEST(kdb, h_compressed) {
  kdb_atom_test<'h'>(mb_2byte, true, "column", 65536);
}

TEST(kdb, H_uncompressed) {
  kdb_list_test<'H'>(mid_count, list_count, false, "column", 65536);
}

TEST(kdb, H_compressed) {
  kdb_list_test<'H'>(mb_list, list_count, true, "column", 65536);
}

TEST(kdb, i_uncompressed) { kdb_atom_test<'i'>(long_count, false, "column"); }

TEST(kdb, i_compressed) { kdb_atom_test<'i'>(long_count, true, "column"); }

TEST(kdb, I_uncompressed) {
  kdb_list_test<'I'>(long_count, list_count, false, "column");
}

TEST(kdb, I_compressed) {
  kdb_list_test<'I'>(long_count, list_count, true, "column");
}

TEST(kdb, j_uncompressed) { kdb_atom_test<'j'>(long_count, false, "column"); }

TEST(kdb, j_compressed) { kdb_atom_test<'j'>(long_count, true, "column"); }

TEST(kdb, J_uncompressed) {
  kdb_list_test<'J'>(long_count, list_count, false, "column");
}

TEST(kdb, J_compressed) {
  kdb_list_test<'J'>(long_count, list_count, true, "column");
}

TEST(kdb, e_uncompressed) { kdb_atom_test<'e'>(long_count, false, "column"); }

TEST(kdb, e_compressed) { kdb_atom_test<'e'>(long_count, true, "column"); }

TEST(kdb, E_uncompressed) {
  kdb_list_test<'E'>(long_count, list_count, false, "column");
}

TEST(kdb, E_compressed) {
  kdb_list_test<'E'>(long_count, list_count, true, "column");
}

TEST(kdb, f_uncompressed) { kdb_atom_test<'f'>(long_count, false, "column"); }

TEST(kdb, f_compressed) { kdb_atom_test<'f'>(long_count, true, "column"); }

TEST(kdb, F_uncompressed) {
  kdb_list_test<'F'>(long_count, list_count, false, "column");
}

TEST(kdb, F_compressed) {
  kdb_list_test<'F'>(long_count, list_count, true, "column");
}

TEST(kdb, p_uncompressed) { kdb_atom_test<'p'>(long_count, false, "column"); }

TEST(kdb, p_compressed) { kdb_atom_test<'p'>(long_count, true, "column"); }

TEST(kdb, P_uncompressed) {
  kdb_list_test<'P'>(long_count, list_count, false, "column");
}

TEST(kdb, P_compressed) {
  kdb_list_test<'P'>(long_count, list_count, true, "column");
}

TEST(kdb, c_uncompressed) { kdb_atom_test<'c'>(short_count, false, "column"); }

TEST(kdb, c_compressed) { kdb_atom_test<'c'>(mb_1byte, true, "column"); }

TEST(kdb, C_uncompressed) {
  kdb_string_test<'C'>(string_count, false, "column");
}

TEST(kdb, C_compressed) { kdb_string_test<'C'>(mb_string, true, "column"); }

TEST(kdb, s_uncompressed) {
  kdb_string_test<'s'>(string_count, false, "column");
}

TEST(kdb, s_compressed) { kdb_string_test<'s'>(mb_symbol, true, "column"); }

TEST(kdb, l_uncompressed) {
  kdb_atom_test<'l'>(long_count, false, "column->test");
}

TEST(kdb, l_compressed) {
  kdb_atom_test<'l'>(long_count, true, "column->test");
}

TEST(kdb, J_biglist_uncompressed) {
  kdb_list_test<'J'>(list_count, long_count, false, "column");
}

TEST(kdb, J_biglist_compressed) {
  kdb_list_test<'J'>(list_count, long_count, true, "column");
}

#define TABLE1(FIRST, ENTRY)                                  \
  FIRST(c1, p, )                                              \
  ENTRY(c2, x, )                                              \
  ENTRY(c3, h, )                                              \
      ENTRY(c4, i, ) ENTRY(c5, j, ) ENTRY(c6, e, )            \
      ENTRY(c7, f, ) ENTRY(c8, c, ) ENTRY(c9, C, )            \
      ENTRY(c10, s, )

DECLARE_KDB_TABLE(Table1, TABLE1);

TEST(kdb, table1) {
  std::string rdir = randdir(6);
  std::string dir = rdir + "kdb_unit_tests_table1";
  int result = setenv("SCALED_SOURCES_GLOBAL_KDB_SYM_FILE", (dir + "/sym").c_str(), 1);
  ASSERT_EQ(0, result);

  if (result) return;

  size_t nrows = long_count;

  const boost::filesystem::path basepath3(dir);
  kdb::Date date(2000, 01, 01);

  Table1 wtable(kdb::Mode::WRITE, kdb::ZSTD, basepath3.string(), date,
                "t");

  for (size_t j = 0; j < nrows; ++j) {
    Table1Row row;
    size_t i = j % 20;
    std::stringstream ss;
    ss << i << '_' << i * i << '_' << i * i * i;
    std::string s = ss.str();
    row.c1 = kdb::Timestamp(int64_t(i + 1)) + kdb::KdbTimeOffset;
    row.c2 = i + 1;
    row.c3 = i + 1;
    row.c4 = i + 1;
    row.c5 = i + 1;
    row.c6 = i + 1;
    row.c7 = i + 1;
    row.c8 = i + 'A';
    row.c9 = CStringPiece(s.c_str());
    row.c10 = s.c_str();
    wtable.appendRow(row);
  }

  wtable.close();

  KdbColumnFile<'s'>::clearSymbolTables();

  Table1 rtable(kdb::Mode::READ, kdb::ZSTD, basepath3.string(), date,
                "t");

  size_t sz = rtable.size();
  ASSERT_EQ(nrows, sz);

  for (size_t j = 0; j < sz; ++j) {
    size_t i = j % 20;

    Table1Row row;
    rtable.getRow(i, row);

    std::stringstream ss;
    ss << i << '_' << i * i << '_' << i * i * i;

    ASSERT_EQ(row.c1,
              (kdb::Timestamp(int64_t(i + 1)) + kdb::KdbTimeOffset));
    ASSERT_EQ(row.c2, (signed)i + 1);
    ASSERT_EQ(row.c3, (signed)i + 1);
    ASSERT_EQ(row.c4, (signed)i + 1);
    ASSERT_EQ(row.c5, (signed)i + 1);
    ASSERT_EQ(row.c6, i + 1);
    ASSERT_EQ(row.c7, i + 1);
    ASSERT_EQ(row.c8, (signed)i + 'A');
    ASSERT_EQ(row.c9, ss.str());
    ASSERT_EQ(row.c10, ss.str());
  }

  rtable.close();

  KdbColumnFile<'s'>::clearSymbolTables();
  boost::filesystem::remove_all(rdir);
  if (boost::filesystem::exists(dir + "/sym")) {
    boost::filesystem::remove_all(dir + "/sym");
  }
}

TEST(kdb, table2) {
  std::string rdir = randdir(6);
  std::string dir = rdir + "kdb_unit_tests_table2";
  int result = setenv("SCALED_SOURCES_GLOBAL_KDB_SYM_FILE", (dir + "/sym").c_str(), 1);
  ASSERT_EQ(0, result);

  if (result) return;

  size_t nrows = long_count;

  std::vector<std::pair<std::string, char>> cols = {
      {"c1", 'p'}, {"c2", 'x'}, {"c3", 'h'}, {"c4", 'i'}, {"c5", 'j'},
      {"c6", 'e'}, {"c7", 'f'}, {"c8", 'c'}, {"c9", 'C'}, {"c10", 's'}};

  const boost::filesystem::path basepath3(dir);
  kdb::Date date(2000, 01, 01);

  KdbDynamicTable wtable(kdb::Mode::WRITE, kdb::ZSTD,
                         basepath3.string(), date, "t", cols);

  for (size_t j = 0; j < nrows; ++j) {
    size_t i = j % 20;
    std::stringstream s;
    s << i << '_' << i * i << '_' << i * i * i;
    wtable.append(0, (kdb::Timestamp(int64_t(i + 1)) + kdb::KdbTimeOffset));
    wtable.append(1, static_cast<int8_t>(i + 1));
    wtable.append(2, static_cast<int16_t>(i + 1));
    wtable.append(3, static_cast<int32_t>(i + 1));
    wtable.append(4, static_cast<int64_t>(i + 1));
    wtable.append(5, static_cast<float>(i + 1));
    wtable.append(6, static_cast<double>(i + 1));
    wtable.append(7, static_cast<char>(i + 'A'));
    wtable.append(8, CStringPiece(s.str().c_str()));
    wtable.append(9, s.str().c_str());
  }

  wtable.close();

  KdbColumnFile<'s'>::clearSymbolTables();

  KdbDynamicTable rtable(kdb::Mode::READ, kdb::ZSTD, basepath3.string(),
                         date, "t", cols);

  size_t sz = rtable.size();
  ASSERT_EQ(nrows, sz);

  for (size_t j = 0; j < sz; ++j) {
    size_t i = j % 20;

    Table1Row row;
    row.c1 = rtable.get<kdb::Timestamp>(i, 0);
    row.c2 = rtable.get<int8_t>(i, 1);
    row.c3 = rtable.get<int16_t>(i, 2);
    row.c4 = rtable.get<int32_t>(i, 3);
    row.c5 = rtable.get<int64_t>(i, 4);
    row.c6 = rtable.get<float>(i, 5);
    row.c7 = rtable.get<double>(i, 6);
    row.c8 = rtable.get<char>(i, 7);
    row.c9 = rtable.get<CStringPiece>(i, 8);
    row.c10 = rtable.get<const char*>(i, 9);

    std::stringstream s;
    s << i << '_' << i * i << '_' << i * i * i;

    ASSERT_EQ(row.c1,
              (kdb::Timestamp(int64_t(i + 1)) + kdb::KdbTimeOffset));
    ASSERT_EQ(row.c2, (signed)i + 1);
    ASSERT_EQ(row.c3, (signed)i + 1);
    ASSERT_EQ(row.c4, (signed)i + 1);
    ASSERT_EQ(row.c5, (signed)i + 1);
    ASSERT_EQ(row.c6, i + 1);
    ASSERT_EQ(row.c7, i + 1);
    ASSERT_EQ(row.c8, (signed)i + 'A');
    ASSERT_EQ(row.c9, s.str());
    ASSERT_EQ(row.c10, s.str());
  }

  rtable.close();

  KdbColumnFile<'s'>::clearSymbolTables();
  boost::filesystem::remove_all(rdir);
  if (boost::filesystem::exists(dir + "/sym")) {
    boost::filesystem::remove_all(dir + "/sym");
  }
}

TEST(kdb, table1_read_only) {
  using boost::filesystem::add_perms;
  using boost::filesystem::exists;
  using boost::filesystem::group_write;
  using boost::filesystem::others_write;
  using boost::filesystem::owner_write;
  using boost::filesystem::path;
  using boost::filesystem::permissions;
  using boost::filesystem::recursive_directory_iterator;
  using boost::filesystem::remove_all;
  using boost::filesystem::remove_perms;
  using boost::system::error_code;

  std::string rdir = randdir(6);
  std::string dir = rdir + "kdb_unit_tests_table1ro";
  int result = setenv("SCALED_SOURCES_GLOBAL_KDB_SYM_FILE", (dir + "/sym").c_str(), 1);
  ASSERT_EQ(0, result);

  if (result) return;

  size_t nrows = long_count;

  const path basepath3(dir);
  kdb::Date date(2000, 01, 01);

  Table1 wtable(kdb::Mode::WRITE, kdb::ZSTD, basepath3.string(),
                date, "t");

  for (size_t j = 0; j < nrows; ++j) {
    Table1Row row;
    size_t i = j % 20;
    std::stringstream ss;
    ss << i << '_' << i * i << '_' << i * i * i;
    std::string s = ss.str();
    row.c1 = kdb::Timestamp(int64_t(i + 1)) + kdb::KdbTimeOffset;
    row.c2 = i + 1;
    row.c3 = i + 1;
    row.c4 = i + 1;
    row.c5 = i + 1;
    row.c6 = i + 1;
    row.c7 = i + 1;
    row.c8 = i + 'A';
    row.c9 = CStringPiece(s.c_str());
    row.c10 = s.c_str();
    wtable.appendRow(row);
  }

  wtable.close();

  recursive_directory_iterator dirit(basepath3), end;
  for (; dirit != end; ++dirit) {
    error_code ec;
    permissions(dirit->path(),
                remove_perms | owner_write | group_write | others_write, ec);
  }

  KdbColumnFile<'s'>::clearSymbolTables();

  Table1 rtable(kdb::Mode::READ, kdb::ZSTD, basepath3.string(), date,
                "t");

  size_t sz = rtable.size();
  ASSERT_EQ(nrows, sz);

  for (size_t j = 0; j < sz; ++j) {
    size_t i = j % 20;

    Table1Row row;
    rtable.getRow(i, row);

    std::stringstream ss;
    ss << i << '_' << i * i << '_' << i * i * i;

    ASSERT_EQ(row.c1,
              (kdb::Timestamp(int64_t(i + 1)) + kdb::KdbTimeOffset));
    ASSERT_EQ(row.c2, (signed)i + 1);
    ASSERT_EQ(row.c3, (signed)i + 1);
    ASSERT_EQ(row.c4, (signed)i + 1);
    ASSERT_EQ(row.c5, (signed)i + 1);
    ASSERT_EQ(row.c6, i + 1);
    ASSERT_EQ(row.c7, i + 1);
    ASSERT_EQ(row.c8, (signed)i + 'A');
    ASSERT_EQ(row.c9, ss.str());
    ASSERT_EQ(row.c10, ss.str());
  }

  rtable.close();

  dirit = recursive_directory_iterator(basepath3);
  for (; dirit != end; ++dirit) {
    error_code ec;
    permissions(dirit->path(),
                add_perms | owner_write | group_write | others_write, ec);
  }

  KdbColumnFile<'s'>::clearSymbolTables();
  remove_all(rdir);
  if (exists(dir + "/sym")) {
    remove_all(dir + "/sym");
  }
}
