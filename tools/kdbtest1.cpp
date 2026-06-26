#include "kdbtable.h"
#include "kdbtable_dynamic.h"
#include <iostream>
#include <utility>
#include <vector>

using namespace kdb;

#define TEST_TABLE(FIRST, ENTRY)                                        \
  FIRST(c1, p, )                                                        \
  ENTRY(c2, x, ) ENTRY(c3, h, ) ENTRY(c4, i, )                          \
  ENTRY(c5, j, )                                                        \
  ENTRY(c6, e, ) ENTRY(c7, f, ) ENTRY(c8, c, ) ENTRY(c9, C, )           \
  ENTRY(c10, s, )

DECLARE_KDB_TABLE(MacroTable, TEST_TABLE);

#define TEST1_TABLE(FIRST, ENTRY)                                       \
  FIRST(c1, p, )                                                        \
  ENTRY(c2, x, ) ENTRY(c3, h, ) ENTRY(c10, s, )                         \
  ENTRY(c11, l, ->tm2abcdef) ENTRY(c12, l, ->tm3abcdef)                 \
  ENTRY(c13, l, ->tm4abcdef) ENTRY(c14, l, ->tm5abcdef)                 \
  ENTRY(c15, l, ->tm6abcdef) ENTRY(c16, l, ->tm7abcdef)                 \
  ENTRY(c4, i, ) ENTRY(c5, j, ) ENTRY(c6, e, ) ENTRY(c7, f, )           \
  ENTRY(c8, c, ) ENTRY(c9, C, )

DECLARE_KDB_TABLE(Macro1Table, TEST1_TABLE);

#define TEST2_TABLE(FIRST, ENTRY)                                  \
  FIRST(c1, p, )                                                   \
  ENTRY(c2, x, ) ENTRY(c3, h, ) ENTRY(c4, i, )                     \
  ENTRY(c5, j, )                                                   \
  ENTRY(c6, e, ) ENTRY(c7, f, ) ENTRY(c8, c, ) ENTRY(c9, C, )      \
  ENTRY(c10, s, ) ENTRY(c11, l, ->tm1abcdef)

DECLARE_KDB_TABLE(Macro2Table, TEST2_TABLE);

#define TEST3_TABLE(FIRST, ENTRY)                                  \
  FIRST(c1, p, )                                                   \
  ENTRY(c2, x, ) ENTRY(c3, h, ) ENTRY(c4, i, )                     \
  ENTRY(c5, j, )                                                   \
  ENTRY(c6, e, ) ENTRY(c7, f, ) ENTRY(c8, c, ) ENTRY(c9, C, )      \
  ENTRY(c10, s, ) ENTRY(c11, l, ->tm1abcdef)

DECLARE_KDB_TABLE(Macro3Table, TEST3_TABLE);

#define TEST4_TABLE(FIRST, ENTRY)                                  \
  FIRST(c1, p, )                                                   \
  ENTRY(c2, x, ) ENTRY(c3, h, ) ENTRY(c4, i, )                     \
  ENTRY(c5, j, )                                                   \
  ENTRY(c6, e, ) ENTRY(c7, f, ) ENTRY(c8, c, ) ENTRY(c9, C, )      \
  ENTRY(c10, s, ) ENTRY(c11, l, ->tm1abcdef)

DECLARE_KDB_TABLE(Macro4Table, TEST4_TABLE);

#define TEST5_TABLE(FIRST, ENTRY)                                  \
  FIRST(c1, p, )                                                   \
  ENTRY(c2, x, ) ENTRY(c3, h, ) ENTRY(c4, i, )                     \
  ENTRY(c5, j, )                                                   \
  ENTRY(c6, e, ) ENTRY(c7, f, ) ENTRY(c8, c, ) ENTRY(c9, C, )      \
  ENTRY(c10, s, ) ENTRY(c11, l, ->tm1abcdef)

DECLARE_KDB_TABLE(Macro5Table, TEST5_TABLE);

#define TEST6_TABLE(FIRST, ENTRY)                                  \
  FIRST(c1, p, )                                                   \
  ENTRY(c2, x, ) ENTRY(c3, h, ) ENTRY(c4, i, )                     \
  ENTRY(c5, j, )                                                   \
  ENTRY(c6, e, ) ENTRY(c7, f, ) ENTRY(c8, c, ) ENTRY(c9, C, )      \
  ENTRY(c10, s, ) ENTRY(c11, l, ->tm1abcdef)

DECLARE_KDB_TABLE(Macro6Table, TEST6_TABLE);

#define TEST7_TABLE(FIRST, ENTRY)                                  \
  FIRST(c1, p, )                                                   \
  ENTRY(c2, x, ) ENTRY(c3, h, ) ENTRY(c4, i, )                     \
  ENTRY(c5, j, )                                                   \
  ENTRY(c6, e, ) ENTRY(c7, f, ) ENTRY(c8, c, ) ENTRY(c9, C, )      \
  ENTRY(c10, s, ) ENTRY(c11, l, ->tm1abcdef)

DECLARE_KDB_TABLE(Macro7Table, TEST7_TABLE);

#define CME_TABLE(FIRST, ENTRY)                      \
  FIRST(VLTimeStamp, p, )                            \
  ENTRY(Line, s, )                                   \
  ENTRY(MsgSeqNum, i, ) ENTRY(MsgSubIndex, h, )

DECLARE_KDB_TABLE(CmeTable, CME_TABLE);

#define TABLE1(FIRST, ENTRY)                        \
  FIRST(c1, p, )                                    \
  ENTRY(c2, x, ) ENTRY(c3, h, )                     \
  ENTRY(c4, i, ) ENTRY(c5, j, ) ENTRY(c6, e, )      \
  ENTRY(c7, f, ) ENTRY(c8, c, ) ENTRY(c9, C, )      \
  ENTRY(c10, s, )

DECLARE_KDB_TABLE(Table1, TABLE1);

#define LIST_TABLE(FIRST, ENTRY)                \
  FIRST(c1, p, )                                \
  ENTRY(c2, X, ) ENTRY(c3, H, ) ENTRY(c4, I, )  \
  ENTRY(c5, J, )                                \
  ENTRY(c6, E, ) ENTRY(c7, F, )

DECLARE_KDB_TABLE(ListTable1, LIST_TABLE);

int main(int argc, char* argv[]) {
  if (argc<2) return 0;

  int result = setenv("SCALED_SOURCES_GLOBAL_KDB_SYM_FILE", "", 1);

  if (result) exit(0);

  kdb::Date date(argv[1], kdb::DateFormat::Short);

  const std::string basepath3("/home/dwalt/datadir");

  size_t nrows = 1000000;

  ListTable1 ltable(kdb::Mode::WRITE, kdb::ZSTD, basepath3, date, "lt");

  ListTable1Row lrow;

  for (size_t i = 0; i < nrows; ++i) {
    lrow.c1 = kdb::Timestamp(int64_t(i + 1)) + kdb::KdbTimeOffset;
    std::vector<int8_t> c2(10, 0);
    std::vector<int16_t> c3(10, 0);
    std::vector<int32_t> c4(10, 0);
    std::vector<int64_t> c5(10, 0);
    std::vector<float> c6(10, 0);
    std::vector<double> c7(10, 0);
    for (size_t j = 0; j < 10; ++j) {
      c2[j] = i + j;
      c3[j] = i + j;
      c4[j] = i + j;
      c5[j] = i + j;
      c6[j] = i + j;
      c7[j] = i + j;
    }
    lrow.c2 = CInt8List(c2.data(), 10);
    lrow.c3 = CInt16List(c3.data(), 10);
    lrow.c4 = CInt32List(c4.data(), 10);
    lrow.c5 = CInt64List(c5.data(), 10);
    lrow.c6 = CFloatList(c6.data(), 10);
    lrow.c7 = CDoubleList(c7.data(), 10);
    ltable.appendRow(lrow);
  }

  ltable.close();

  std::vector<std::pair<std::string, char>> cols = {
      {"c1", 'p'}, {"c2", 'x'}, {"c3", 'h'}, {"c4", 'i'}, {"c5", 'j'},
      {"c6", 'e'}, {"c7", 'f'}, {"c8", 'c'}, {"c9", 'C'}, {"c10", 's'}};

  const boost::filesystem::path basepath1("/tmp/kdb_unit_tests");
  kdb::Date ddate(2000, 01, 01);

  KdbDynamicTable wtable(kdb::Mode::WRITE, kdb::ZSTD, basepath1.string(),
                         ddate, "t", cols);

  for (size_t j = 0; j < nrows; ++j) {
    size_t i = j % 20;
    std::stringstream s;
    s << i << '_' << i * i << '_' << i * i * i;
    wtable.append(
        0, (kdb::Timestamp(int64_t(i + 1)) + kdb::KdbTimeOffset));
    wtable.append(1, int8_t(i + 1));
    wtable.append(2, int16_t(i + 1));
    wtable.append(3, int32_t(i + 1));
    wtable.append(4, int64_t(i + 1));
    wtable.append(5, static_cast<float>(i + 1));
    wtable.append(6, static_cast<double>(i + 1));
    wtable.append(7, static_cast<char>(i + 'A'));
    wtable.append(8, CStringPiece(s.str().c_str()));
    wtable.append(9, s.str().c_str());
  }

  wtable.close();

  KdbDynamicTable rtable(kdb::Mode::READ, kdb::ZSTD, basepath1.string(),
                         ddate, "t", cols);

  size_t sz = rtable.size();
  assert(nrows == sz);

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

    assert(row.c1 ==
           (kdb::Timestamp(int64_t(i + 1)) + kdb::KdbTimeOffset));
    assert(row.c2 == (signed)i + 1);
    assert(row.c3 == (signed)i + 1);
    assert(row.c4 == (signed)i + 1);
    assert(row.c5 == (signed)i + 1);
    assert(row.c6 == i + 1);
    assert(row.c7 == i + 1);
    assert(row.c8 == (signed)i + 'A');
    assert(row.c9 == s.str());
    assert(row.c10 == s.str());
  }

  rtable.close();

  boost::filesystem::remove_all("/tmp/kdb_unit_tests");
  if (boost::filesystem::exists("/tmp/sym")) {
    KdbColumnFile<'s'>::clearSymbolTables();
    boost::filesystem::remove_all("/tmp/sym");
  }

  if (argc < 2) {
    std::cout << "invalid number of arguments\n" << std::endl;
    return 0;
  }

  // size_t nrows = 1000000;

  kdb::KdbTable<'p', 'x', 'h', 'i', 'j', 'e', 'f', 'c', 'C', 's'>
      emptytable(kdb::Mode::WRITE, kdb::ZSTD, basepath3, date, "emptyt",
                 {"c1", "c2", "c3", "c4", "c5", "c6", "c7", "c8", "c9", "c10"});

  emptytable.close();

  kdb::KdbTable<'p', 'x', 'h', 'i', 'j', 'e', 'f', 'c', 'C', 's'>
      nulltable(kdb::Mode::WRITE, kdb::NO_COMPRESSION, basepath3, date,
                "nullt",
                {"c1", "c2", "c3", "c4", "c5", "c6", "c7", "c8", "c9", "c10"});

  nulltable.append(
      kdb::KdbType<'p'>::null(), kdb::KdbType<'x'>::null(),
      kdb::KdbType<'h'>::null(), kdb::KdbType<'i'>::null(),
      kdb::KdbType<'j'>::null(), kdb::KdbType<'e'>::null(),
      kdb::KdbType<'f'>::null(), kdb::KdbType<'c'>::null(),
      kdb::KdbType<'C'>::null(), kdb::KdbType<'s'>::null());

  nulltable.close();

  kdb::KdbTable<'p', 'x', 'h', 'i', 'j', 'e', 'f', 'c', 'C', 's'> table(
      kdb::Mode::WRITE, kdb::ZSTD, basepath3, date, "t",
      {"c1", "c2", "c3", "c4", "c5", "c6", "c7", "c8", "c9", "c10"});

  for (size_t j = 0; j < nrows; ++j) {
    size_t i = j % 20;
    std::stringstream s;
    s << i << '_' << i * i << '_' << i * i * i;
    table.append(kdb::Timestamp(int64_t(i + 1)) + kdb::KdbTimeOffset,
                 i + 1, i + 1, i + 1, i + 1, i + 1, i + 1, 'A' + i,
                 CStringPiece(s.str().c_str()), s.str().c_str());
  }

  table.close();

  kdb::KdbTable<'p', 'x', 'h', 'i', 'j', 'e', 'f', 'c', 'C', 's'> table2(
      kdb::Mode::READ, kdb::ZSTD, basepath3, date, "t",
      {"c1", "c2", "c3", "c4", "c5", "c6", "c7", "c8", "c9", "c10"});

  sz = table2.size();
  if (sz == std::numeric_limits<size_t>::max()) {
    std::cout << "mismatch in row sizes for table 't'" << std::endl;
    exit(1);
  }

  for (size_t j = 0; j < sz; ++j) {
    size_t i = j % 20;

    kdb::Timestamp tt;
    int8_t xx;
    int16_t hh;
    int32_t ii;
    int64_t jj;
    float ee;
    double ff;
    char cc;
    CStringPiece CC;
    const char* ss;

    table2.get(i, &tt, &xx, &hh, &ii, &jj, &ee, &ff, &cc, &CC, &ss);

    std::stringstream s;
    s << i << '_' << i * i << '_' << i * i * i;

    bool test = (tt == (kdb::Timestamp(int64_t(i + 1)) +
                        kdb::KdbTimeOffset)) &&
                (xx == (signed)i + 1) && (hh == (signed)i + 1) &&
                (ii == (signed)i + 1) && (jj == (signed)i + 1) &&
                (ee == i + 1) && (ff == i + 1) && (cc == (signed)i + 'A') &&
                (strncmp(CC.data(), s.str().c_str(), CC.size()) == 0) &&
                (ss == s.str());

    if (!test) {
      std::cout << j << ' ' << i << ' ' << tt << '|'
                << (kdb::Timestamp(int64_t(i + 1)) +
                    kdb::KdbTimeOffset)
                << '|' << int32_t(xx) << '|' << i + 1 << '|' << hh << '|'
                << i + 1 << '|' << ii << '|' << i + 1 << '|' << jj << '|'
                << i + 1 << '|' << ee << '|' << i + 1 << '|' << ff << '|'
                << i + 1 << '|' << cc << '|' << char('A' + i) << '|'
                << std::string(CC.data(), CC.size()) << '|' << s.str() << '|'
                << ss << '|' << s.str() << std::endl;
    }
  }

  table2.close();

  kdb::KdbTable<'s', 'j'> t1(kdb::Mode::WRITE,
                                    kdb::NO_COMPRESSION, basepath3, date, "t1",
                                    {"c1", "c2"});

  t1.append(static_cast<const char*>("c"), 10);
  t1.append(static_cast<const char*>("b"), 20);
  t1.append(static_cast<const char*>("a"), 30);

  t1.close();

  kdb::KdbTable<'s', 'f', 'l'> t2(kdb::Mode::WRITE,
                                         kdb::NO_COMPRESSION, basepath3, date,
                                         "t2", {"c3", "c4", "t1link->t1"});

  t2.append(static_cast<const char*>("a"), 1, 2);
  t2.append(static_cast<const char*>("b"), 2, 1);
  t2.append(static_cast<const char*>("a"), 3, 2);
  t2.append(static_cast<const char*>("c"), 4, 0);

  t2.close();

  kdb::KdbTable<'j'> ti(kdb::Mode::WRITE, kdb::NO_COMPRESSION,
                               basepath3, date, "ti", {"c1"});

  for (size_t i = 0; i < nrows; ++i) {
    ti.append(static_cast<int64_t>(i));
  }

  ti.close();

  kdb::KdbTable<'j'> ti2(kdb::Mode::WRITE, kdb::ZSTD, basepath3,
                                date, "ti", {"z1"});

  for (size_t i = 0; i < nrows; ++i) {
    ti2.append(static_cast<int64_t>(i));
  }

  ti2.close();

  kdb::KdbTable<'j'> ti3(kdb::Mode::READ, kdb::ZSTD, basepath3,
                                date, "ti", {"z1"});

  uint64_t sum = 0;
  for (size_t i = 0; i < nrows; ++i) {
    uint64_t v;
    ti3.get(i, &v);
    sum += v;
  }
  uint64_t answer = ((nrows & 1) == 0) ? (nrows / 2) * (nrows - 1)
                                       : nrows * ((nrows - 1) / 2);
  std::cout << sum << ' ' << answer << ' ' << (sum - answer) << std::endl;

  ti3.close();

  MacroTable mtable1(kdb::Mode::WRITE, kdb::ZSTD, basepath3, date, "tm");

  MacroTableRow row;

  for (size_t j = 0; j < nrows; ++j) {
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
    row.c8 = 'A' + i;
    row.c9 = CStringPiece(s.c_str());
    row.c10 = s.c_str();
    mtable1.appendRow(row);
  }

  mtable1.close();

  MacroTable mtable2(kdb::Mode::READ, kdb::ZSTD, basepath3, date, "tm");

  sz = mtable2.size();
  if (sz == std::numeric_limits<size_t>::max()) {
    std::cout << "mismatch in row sizes for table 't'" << std::endl;
    exit(1);
  }

  for (size_t j = 0; j < sz; ++j) {
    size_t i = j % 20;

    mtable2.getRow(i, row);

    std::stringstream ss;
    ss << i << '_' << i * i << '_' << i * i * i;
    std::string s = ss.str();

    bool test =
        (row.c1 ==
         (kdb::Timestamp(int64_t(i + 1)) + kdb::KdbTimeOffset)) &&
        (row.c2 == (signed)i + 1) && (row.c3 == (signed)i + 1) &&
        (row.c4 == (signed)i + 1) && (row.c5 == (signed)i + 1) &&
        (row.c6 == i + 1) && (row.c7 == i + 1) && (row.c8 == (signed)i + 'A') &&
        (strncmp(row.c9.data(), s.c_str(), row.c9.size()) == 0) &&
        (row.c10 == s);

    if (!test) {
      std::cout << j << ' ' << i << ' ' << row.c1 << '|'
                << (kdb::Timestamp(int64_t(i + 1)) +
                    kdb::KdbTimeOffset)
                << '|' << int32_t(row.c2) << '|' << i + 1 << '|' << row.c3
                << '|' << i + 1 << '|' << row.c4 << '|' << i + 1 << '|'
                << row.c5 << '|' << i + 1 << '|' << row.c6 << '|' << i + 1
                << '|' << row.c7 << '|' << i + 1 << '|' << row.c8 << '|'
                << char('A' + i) << '|'
                << std::string(row.c9.data(), row.c9.size()) << '|' << s << '|'
                << row.c10 << '|' << s << std::endl;
    }
  }

  mtable2.close();

  Macro1Table m1table(kdb::Mode::WRITE, kdb::ZSTD, basepath3, date,
                      "tm1abcdef");

  Macro2Table m2table(kdb::Mode::WRITE, kdb::ZSTD, basepath3, date,
                      "tm2abcdef");

  Macro3Table m3table(kdb::Mode::WRITE, kdb::ZSTD, basepath3, date,
                      "tm3abcdef");

  Macro4Table m4table(kdb::Mode::WRITE, kdb::ZSTD, basepath3, date,
                      "tm4abcdef");

  Macro5Table m5table(kdb::Mode::WRITE, kdb::ZSTD, basepath3, date,
                      "tm5abcdef");

  Macro6Table m6table(kdb::Mode::WRITE, kdb::ZSTD, basepath3, date,
                      "tm6abcdef");

  Macro7Table m7table(kdb::Mode::WRITE, kdb::ZSTD, basepath3, date,
                      "tm7abcdef");

  for (size_t j = 0; j < nrows; ++j) {
    Macro1TableRow row;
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
    row.c8 = 'A' + i;
    row.c9 = CStringPiece(s.c_str());
    row.c10 = s.c_str();
    m1table.appendRow(row);
  }

  m1table.close();
  m2table.close();
  m3table.close();
  m4table.close();
  m5table.close();
  m6table.close();
  m7table.close();

  return 0;
}
