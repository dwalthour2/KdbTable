// Interop tests against a real kdb+/q binary. Every test self-skips (GTEST_SKIP)
// when q can't be found, so the suite stays green on machines without kdb.
//
// Two directions:
//   (1) q writes splayed column files / tables  -> our library reads them.
//   (2) our library writes splayed column files -> q reads them.
// Each exercised uncompressed and zstd-compressed.
//
// q is located via $KDB_Q_BINARY, then ~/.kx/bin/q, then $QHOME, then PATH.

#include "anymap.h"
#include "kdbcolumnfile.h"
#include "kdbtable.h"
#include "kdbtable_dynamic.h"

#include "gtest/gtest.h"

#include <boost/filesystem.hpp>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

// All-types table for comprehensive interop: timestamp, byte, short, int, long,
// real, float, char, string(char-list), symbol. (Links tested separately.)
#define ALLTYPES(FIRST, ENTRY)                                              \
  FIRST(c_p, p, ) ENTRY(c_x, x, ) ENTRY(c_h, h, ) ENTRY(c_i, i, )           \
  ENTRY(c_j, j, ) ENTRY(c_e, e, ) ENTRY(c_f, f, ) ENTRY(c_c, c, )           \
  ENTRY(c_str, C, ) ENTRY(c_sym, s, )
DECLARE_KDB_TABLE(AllTypes, ALLTYPES);

namespace {
namespace bfs = boost::filesystem;
using namespace kdb;

// ---- locating + driving q -------------------------------------------------

std::string find_q() {
  auto ok = [](const std::string& p) { return !p.empty() && access(p.c_str(), X_OK) == 0; };
  if (const char* e = std::getenv("KDB_Q_BINARY"); e && ok(e)) return e;
  if (const char* home = std::getenv("HOME")) {
    std::string p = std::string(home) + "/.kx/bin/q";
    if (ok(p)) return p;
  }
  if (const char* qhome = std::getenv("QHOME")) {
    for (const char* sub : {"/l64/q", "/m64/q", "/q"}) {
      std::string p = std::string(qhome) + sub;
      if (ok(p)) return p;
    }
  }
  if (FILE* f = popen("command -v q 2>/dev/null", "r")) {
    char buf[4096];
    std::string out;
    while (fgets(buf, sizeof(buf), f)) out += buf;
    pclose(f);
    while (!out.empty() && (out.back() == '\n' || out.back() == ' ')) out.pop_back();
    if (ok(out)) return out;
  }
  return "";
}

struct QResult {
  int exit_code = -1;
  std::string out;
};

// Run a q script (its text) with working directory `cwd`. The script should end
// with an explicit `exit <code>`; that code is returned. stdout+stderr captured.
QResult run_q(const std::string& q, const std::string& script, const bfs::path& cwd) {
  const bfs::path sf = cwd / "_script.q";
  {
    std::ofstream o(sf.string());
    o << script;
  }
  const std::string cmd =
      "cd '" + cwd.string() + "' && '" + q + "' '" + sf.filename().string() + "' -q 2>&1";
  QResult r;
  if (FILE* f = popen(cmd.c_str(), "r")) {
    char buf[8192];
    while (fgets(buf, sizeof(buf), f)) r.out += buf;
    int status = pclose(f);
    r.exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
  }
  return r;
}

// A fresh unique scratch directory; removed by the fixture teardown.
bfs::path make_scratch() {
  static int counter = 0;
  bfs::path d = bfs::temp_directory_path() /
                ("kdb_qinterop_" + std::to_string(getpid()) + "_" + std::to_string(counter++));
  bfs::remove_all(d);
  bfs::create_directories(d);
  return d;
}

// Common fixture: locate q once, skip if absent, manage a scratch dir.
class QInterop : public ::testing::Test {
 protected:
  void SetUp() override {
    q_ = find_q();
    if (q_.empty()) GTEST_SKIP() << "q binary not found (set KDB_Q_BINARY or install at ~/.kx/bin/q)";
    dir_ = make_scratch();
  }
  void TearDown() override {
    if (!dir_.empty()) {
      boost::system::error_code ec;
      bfs::remove_all(dir_, ec);
    }
    KdbColumnFile<'i'>::clearSymbolTables();
    KdbColumnFile<'s'>::clearSymbolTables();
  }
  std::string q_;
  bfs::path dir_;
};

const Date kDate{2024, 1, 1};  // -> partition "2024.01.01"

}  // namespace

// ===========================================================================
// Direction 1: q writes, our library reads
// ===========================================================================

TEST_F(QInterop, q_writes_int_uncompressed_we_read) {
  auto r = run_q(q_,
                 "t:([] a:10 20 30i);\n"
                 "`:db/2024.01.01/trades/ set .Q.en[`:db] t;\n"
                 "exit 0\n",
                 dir_);
  ASSERT_EQ(r.exit_code, 0) << r.out;

  KdbColumnFile<'i'> col((dir_ / "db").string(), kDate, "trades", "a", Mode::READ, NO_COMPRESSION);
  ASSERT_EQ(col.size(), 3u);
  EXPECT_EQ(col[0], 10);
  EXPECT_EQ(col[1], 20);
  EXPECT_EQ(col[2], 30);
}

TEST_F(QInterop, q_writes_int_zstd_we_read) {
  auto r = run_q(q_,
                 "t:([] a:\"i\"$10+til 5000);\n"  // cast to int (10+til is long otherwise)
                 ".z.zd:(17;5;6);\n"              // zstd, level 6, 2^17 block
                 "`:db/2024.01.01/trades/ set .Q.en[`:db] t;\n"
                 "exit 0\n",
                 dir_);
  ASSERT_EQ(r.exit_code, 0) << r.out;

  KdbColumnFile<'i'> col((dir_ / "db").string(), kDate, "trades", "a", Mode::READ, NO_COMPRESSION);
  ASSERT_EQ(col.size(), 5000u);
  EXPECT_EQ(col[0], 10);
  EXPECT_EQ(col[4999], 5009);
}

// ===========================================================================
// Direction 2: our library writes, q reads
// ===========================================================================

TEST_F(QInterop, we_write_int_uncompressed_q_reads) {
  {
    KdbColumnFile<'i'> col((dir_ / "db").string(), kDate, "trades", "a", Mode::WRITE, NO_COMPRESSION);
    col.append(10);
    col.append(20);
    col.append(30);
    col.close();
  }
  auto r = run_q(q_,
                 "a:get `:db/2024.01.01/trades/a;\n"
                 "exit $[a ~ 10 20 30i; 0; 1]\n",
                 dir_);
  EXPECT_EQ(r.exit_code, 0) << r.out;
}

TEST_F(QInterop, we_write_int_zstd_q_reads) {
  {
    KdbColumnFile<'i'> col((dir_ / "db").string(), kDate, "trades", "a", Mode::WRITE, ZSTD);
    for (int i = 0; i < 5000; ++i) col.append(10 + i);
    col.close();
  }
  auto r = run_q(q_,
                 "a:get `:db/2024.01.01/trades/a;\n"
                 "exit $[(count[a]=5000) and (a ~ \"i\"$10+til 5000); 0; 1]\n",
                 dir_);
  EXPECT_EQ(r.exit_code, 0) << r.out;
}

// ===========================================================================
// Comprehensive: all types in one table, large enough to span multiple
// compressed blocks. THIS is where the row-count-under-compression deficiency
// (a simple `count`/length query) is most likely to surface.
// ===========================================================================

TEST_F(QInterop, we_write_alltypes_multiblock_q_reads) {
  const size_t N = 50000;  // 8-byte columns (p/j/f) span >1 compressed block
  const bfs::path db = dir_ / "db";
  setenv("SCALED_SOURCES_GLOBAL_KDB_SYM_FILE", (db / "sym").string().c_str(), 1);

  {
    AllTypes wt(Mode::WRITE, ZSTD, db.string(), kDate, "t");
    for (size_t j = 0; j < N; ++j) {
      size_t i = j % 20;
      std::ostringstream ss;
      ss << i << '_' << i * i << '_' << i * i * i;
      std::string s = ss.str();
      AllTypesRow row;
      row.c_p = Timestamp(int64_t(i + 1)) + KdbTimeOffset;
      row.c_x = i + 1;
      row.c_h = i + 1;
      row.c_i = i + 1;
      row.c_j = i + 1;
      row.c_e = i + 1;
      row.c_f = i + 1;
      row.c_c = i + 'A';
      row.c_str = CStringPiece(s.c_str());
      row.c_sym = s.c_str();
      wt.appendRow(row);
    }
    wt.close();
  }
  KdbColumnFile<'s'>::clearSymbolTables();

  // q loads the splayed db and checks the length query first (the deficiency),
  // then the columns. Distinct exit codes pinpoint what (if anything) diverges.
  auto r = run_q(q_,
                 "\\l db\n"
                 "n:50000;\n"
                 "if[not count[t]=n; exit 2];\n"            // length-query deficiency
                 "r:select from t;\n"
                 "if[not count[r]=n; exit 3];\n"
                 "row0:r 0;\n"
                 "if[not row0[`c_i]=1i; exit 4];\n"
                 "if[not row0[`c_j]=1; exit 5];\n"
                 "if[not row0[`c_c]=\"A\"; exit 6];\n"
                 "if[not row0[`c_str]~\"0_0_0\"; exit 7];\n"
                 "if[not row0[`c_sym]=`0_0_0; exit 8];\n"
                 "if[not row0[`c_p]=2000.01.01D00:00:00.000000001; exit 9];\n"
                 "exit 0\n",
                 dir_);
  EXPECT_EQ(r.exit_code, 0)
      << "q exit " << r.exit_code
      << " (2=count/length 3=materialize 4=int 5=long 6=char 7=string 8=symbol 9=timestamp)\n"
      << r.out;
}


// ===========================================================================
// q writes nested list columns as anymap (0xfd 0x20); KdbColumnFile reads them
// directly via the wired-in AnymapReader (its old 0xfe path can't, but anymap
// is detected and dispatched transparently).
// ===========================================================================

TEST_F(QInterop, q_writes_lists_as_anymap_kdbcolumnfile_reads) {
  const bfs::path db = dir_ / "db";
  auto r = run_q(q_,
                 "`:db/2024.01.01/t/ set ([] li:(\"i\"$1 2 3;\"i\"$4 5));\n"
                 "exit 0\n",
                 dir_);
  ASSERT_EQ(r.exit_code, 0) << r.out;

  // q writes the nested column as anymap -> header is 0xfd 0x20, not 0xfe.
  unsigned char hdr[2] = {0, 0};
  {
    std::ifstream f((db / "2024.01.01" / "t" / "li").string(), std::ios::binary);
    f.read(reinterpret_cast<char*>(hdr), 2);
  }
  EXPECT_EQ(hdr[0], 0xfd) << "q's nested int-list column should be anymap (0xfd 0x20)";
  EXPECT_EQ(hdr[1], 0x20);

  // KdbColumnFile detects anymap and reads it through the public interface.
  KdbColumnFile<'I'> c(db.string(), kDate, "t", "li", Mode::READ, NO_COMPRESSION);
  ASSERT_EQ(c.size(), 2u);
  auto c0 = c[0];
  ASSERT_EQ(c0.size(), 3u);
  EXPECT_EQ(c0[0], 1);
  EXPECT_EQ(c0[1], 2);
  EXPECT_EQ(c0[2], 3);
  auto c1 = c[1];
  ASSERT_EQ(c1.size(), 2u);
  EXPECT_EQ(c1[0], 4);
  EXPECT_EQ(c1[1], 5);
}

// ===========================================================================
// AnymapReader: decode kx's anymap nested columns (the format q writes now).
// ===========================================================================

TEST_F(QInterop, q_writes_nested_anymap_reader_decodes) {
  const bfs::path db = dir_ / "db";
  for (bool zip : {false, true}) {
    bfs::remove_all(db);
    std::string zd = zip ? ".z.zd:(17;5;6);\n" : "";
    auto r = run_q(q_,
                   zd +
                   "`:db/2024.01.01/t/ set ([] "
                   "li:(\"i\"$1 2 3; \"i\"$enlist 4; \"i\"$5 6 7 8); "
                   "lng:(10 20j; 30 40 50j; enlist 60j); "  // 'lj' is q's left-join verb
                   "ls:(\"ab\";\"cde\";\"f\"); "
                   "big:(\"i\"$til 1000; \"i\"$til 2; \"i\"$til 3));\n"
                   "exit 0\n",
                   dir_);
    ASSERT_EQ(r.exit_code, 0) << r.out;
    const auto algo = zip ? ZSTD : NO_COMPRESSION;
    const std::string ctx = zip ? "[zstd] " : "[plain] ";

    {  // int-list
      AnymapReader ar(db / "2024.01.01" / "t" / "li", Mode::READ, algo);
      ASSERT_EQ(ar.size(), 3u) << ctx;
      auto c0 = ar.cell<int>(0);
      ASSERT_EQ(c0.size(), 3u) << ctx;
      EXPECT_EQ(c0[0], 1); EXPECT_EQ(c0[1], 2); EXPECT_EQ(c0[2], 3);
      EXPECT_EQ(ar.cell<int>(1).size(), 1u) << ctx;
      EXPECT_EQ(ar.cell<int>(1)[0], 4);
      EXPECT_EQ(ar.cell<int>(2).size(), 4u) << ctx;
      EXPECT_EQ(ar.cell<int>(2)[3], 8);
    }
    {  // long-list
      AnymapReader ar(db / "2024.01.01" / "t" / "lng", Mode::READ, algo);
      ASSERT_EQ(ar.size(), 3u) << ctx;
      auto c0 = ar.cell<int64_t>(0);
      ASSERT_EQ(c0.size(), 2u) << ctx;
      EXPECT_EQ(c0[0], 10); EXPECT_EQ(c0[1], 20);
      EXPECT_EQ(ar.cell<int64_t>(2)[0], 60);
    }
    {  // string (char-list)
      AnymapReader ar(db / "2024.01.01" / "t" / "ls", Mode::READ, algo);
      ASSERT_EQ(ar.size(), 3u) << ctx;
      auto c1 = ar.cell<char>(1);
      EXPECT_EQ(std::string(c1.data(), c1.size()), "cde") << ctx;
    }
    {  // big cell -> full (fb) encoding path
      AnymapReader ar(db / "2024.01.01" / "t" / "big", Mode::READ, algo);
      ASSERT_EQ(ar.size(), 3u) << ctx;
      auto c0 = ar.cell<int>(0);
      ASSERT_EQ(c0.size(), 1000u) << ctx << "full-form count";
      EXPECT_EQ(c0[0], 0); EXPECT_EQ(c0[999], 999);
    }
  }
}

// ===========================================================================
// Link columns: a column of long row-indices into a foreign splayed table.
// KDB-X 5.0 writes these in the fd20 page-aligned format (foreign-table name
// at 0x10, long indices at 0x1000). Both directions through real q.
// ===========================================================================

TEST_F(QInterop, q_writes_link_we_read) {
  const bfs::path db = dir_ / "db";
  auto r = run_q(q_,
                 "`:db/s/ set .Q.en[`:db] ([] a:`x`y`z; v:10 20 30);\n"
                 "`:db/2024.01.01/t/ set ([] k:1 2 3 4; lnk:`s!2 0 1 2);\n"
                 "exit 0\n",
                 dir_);
  ASSERT_EQ(r.exit_code, 0) << r.out;

  KdbColumnFile<'l'> c(db.string(), kDate, "t", "lnk->s", Mode::READ, NO_COMPRESSION);
  ASSERT_EQ(c.size(), 4u);
  EXPECT_STREQ(c.getLinkName(), "s");
  EXPECT_EQ(c[0], 2);
  EXPECT_EQ(c[1], 0);
  EXPECT_EQ(c[2], 1);
  EXPECT_EQ(c[3], 2);
  c.close();
}

TEST_F(QInterop, we_write_link_q_reads) {
  const bfs::path db = dir_ / "db";
  auto r = run_q(q_,
                 "`:db/s/ set .Q.en[`:db] ([] a:`x`y`z; v:10 20 30);\n"
                 "exit 0\n",
                 dir_);
  ASSERT_EQ(r.exit_code, 0) << r.out;

  {
    KdbColumnFile<'l'> c(db.string(), kDate, "t", "lnk->s", Mode::WRITE, NO_COMPRESSION);
    c.append(2);
    c.append(0);
    c.append(1);
    c.append(2);
    c.close();
  }
  auto r2 = run_q(q_,
                  "lnk:get `:db/2024.01.01/t/lnk;\n"
                  "exit $[lnk ~ `s!2 0 1 2; 0; 1]\n",
                  dir_);
  EXPECT_EQ(r2.exit_code, 0) << "q did not read our link as `s!2 0 1 2\n" << r2.out;
}

// ===========================================================================
// AnymapWriter: we write nested columns in q's anymap format. Multi-block
// (companion + index each span >1 compressed 128KB window). q reads them back,
// and our AnymapReader round-trips.
// ===========================================================================

TEST_F(QInterop, we_write_anymap_multiblock_q_reads) {
  const size_t N = 50000;  // 50000 cells * ~14B = ~700KB companion -> multi-block
  for (bool zip : {false, true}) {
    bfs::remove_all(dir_ / "db");
    const bfs::path col = dir_ / "db" / "2024.01.01" / "t" / "li";
    bfs::create_directories(col.parent_path());
    const auto algo = zip ? ZSTD : NO_COMPRESSION;
    const std::string ctx = zip ? "[zstd] " : "[plain] ";
    {
      AnymapWriter w(col, algo);
      for (size_t i = 0; i < N; ++i) {
        int v[3] = {int(i), int(i + 1), int(i + 2)};
        w.append(6, v, 3);  // 6 = kdb int
      }
      w.close();
    }
    auto r = run_q(q_,
                   "li:get `:db/2024.01.01/t/li;\n"
                   "if[not count[li]=50000; exit 1];\n"
                   "if[not li[0] ~ 0 1 2i; exit 2];\n"
                   "if[not li[49999] ~ 49999 50000 50001i; exit 3];\n"
                   "if[not li[31415] ~ 31415 31416 31417i; exit 4];\n"
                   "exit 0\n",
                   dir_);
    EXPECT_EQ(r.exit_code, 0) << ctx << "q failed to read our anymap (1=count 2/3/4=cell)\n" << r.out;

    AnymapReader ar(col, Mode::READ, algo);
    ASSERT_EQ(ar.size(), N) << ctx;
    auto c = ar.cell<int>(N - 1);
    ASSERT_EQ(c.size(), 3u) << ctx;
    EXPECT_EQ(c[0], int(N - 1)) << ctx;
    EXPECT_EQ(c[2], int(N + 1)) << ctx;
  }
}

// Strings via AnymapWriter: cell lengths span the compact (<=17) and full (>17)
// encodings; multi-block; q reads each back.
TEST_F(QInterop, we_write_anymap_strings_q_reads) {
  const size_t N = 20000;  // lengths 1..40 avg ~20 chars -> ~400KB companion, multi-block
  for (bool zip : {false, true}) {
    bfs::remove_all(dir_ / "db");
    const bfs::path col = dir_ / "db" / "2024.01.01" / "t" / "s";
    bfs::create_directories(col.parent_path());
    const auto algo = zip ? ZSTD : NO_COMPRESSION;
    const std::string ctx = zip ? "[zstd] " : "[plain] ";
    {
      AnymapWriter w(col, algo);
      for (size_t i = 0; i < N; ++i) {
        std::string str((i % 40) + 1, 'x');  // 1..40 'x' -> spans compact + full
        w.append(10, str.data(), str.size());  // 10 = kdb char
      }
      w.close();
    }
    auto r = run_q(q_,
                   "s:get `:db/2024.01.01/t/s;\n"
                   "if[not count[s]=20000; exit 1];\n"
                   "if[not s[10]  ~ 11#\"x\"; exit 2];\n"   // compact (11 chars)
                   "if[not s[30]  ~ 31#\"x\"; exit 3];\n"   // full    (31 chars)
                   "if[not s[19999] ~ 40#\"x\"; exit 4];\n"
                   "exit 0\n",
                   dir_);
    EXPECT_EQ(r.exit_code, 0) << ctx << "q failed (1=count 2=compact 3=full 4=last)\n" << r.out;

    AnymapReader ar(col, Mode::READ, algo);
    ASSERT_EQ(ar.size(), N) << ctx;
    auto c = ar.cell<char>(30);
    EXPECT_EQ(std::string(c.data(), c.size()), std::string(31, 'x')) << ctx;
  }
}

// KdbColumnFile's list-WRITE now emits anymap (not the old per-type format).
// Verify a multi-block list column written through the public interface is q-readable.
TEST_F(QInterop, we_write_list_via_kdbcolumnfile_q_reads) {
  const bfs::path db = dir_ / "db";
  const size_t N = 30000;  // 30000 cells * ~14B = ~420KB companion -> multi-block
  {
    KdbColumnFile<'I'> c(db.string(), kDate, "t", "li", Mode::WRITE, ZSTD);
    for (size_t i = 0; i < N; ++i) {
      std::vector<int> v{int(i), int(i + 1), int(i + 2)};
      c.append(KdbColumnFile<'I'>::ReturnT(v.data(), 3));
    }
    c.close();
  }
  auto r = run_q(q_,
                 "li:get `:db/2024.01.01/t/li;\n"
                 "if[not count[li]=30000; exit 1];\n"
                 "if[not li[0] ~ 0 1 2i; exit 2];\n"
                 "if[not li[29999] ~ 29999 30000 30001i; exit 3];\n"
                 "exit 0\n",
                 dir_);
  EXPECT_EQ(r.exit_code, 0) << "q failed to read KdbColumnFile-written anymap list\n" << r.out;
}
