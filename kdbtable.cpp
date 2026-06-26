#include "kdbtable.h"
#include <set>
#include <smmintrin.h>

namespace kdb {

std::string exec(const char* cmd) {
  std::array<char, 128> buffer;
  std::string result;
  std::shared_ptr<FILE> pipe(popen(cmd, "r"), pclose);
  if (!pipe) throw std::runtime_error("popen() failed!");
  while (!feof(pipe.get())) {
    if (fgets(buffer.data(), 128, pipe.get()) != NULL) result += buffer.data();
  }
  return result;
}

std::vector<kdb::Date> getSplayDates(std::string pathstr) {
  std::vector<kdb::Date> results;
  bool uses_rsync = (pathstr.find("::") != std::string::npos);
  if (!uses_rsync) {
    boost::filesystem::path path(pathstr);
    if (exists(path)) {
      for (auto& p : boost::filesystem::directory_iterator(path)) {
        if (is_directory(p)) {
          std::string s = p.path().filename().string();
          if (s.length() == 10 && s[4] == '.' && s[7] == '.') {
            s.erase(7, 1);
            s.erase(4, 1);
            kdb::Date dt(s.c_str(), kdb::DateFormat::Short);
            if (dt.daysSinceEpoch() > 0) {
              results.push_back(dt);
            }
          }
        }
      }
      std::sort(results.begin(), results.end());
    }
  } else {
    if (pathstr[pathstr.length() - 1] != '/') {
      pathstr += '/';
    }
    std::istringstream split(exec(("rsync " + pathstr).c_str()));
    auto func = [&results](const std::string& s) {
      size_t l = s.length();
      if (l >= 10 && s[l - 6] == '.' && s[l - 3] == '.') {
        std::string ss = s.substr(l - 10);
        ss.erase(7, 1);
        ss.erase(4, 1);
        kdb::Date dt(s.c_str(), kdb::DateFormat::Short);
        if (dt.daysSinceEpoch() > 0) {
          results.push_back(dt);
        }
      }
    };
    for (std::string each; std::getline(split, each, '\n'); func(each)) {
    }
    std::sort(results.begin(), results.end());
  }
  return results;
}

inline uint32_t crc32(const char* bytes, const size_t len) {
  uint32_t hash = 0;
  size_t i = 0;
  size_t len8 = (len >> 3);
  for (i = 0; i < len8; i++) {
    hash = _mm_crc32_u64(hash, reinterpret_cast<const uint64_t*>(bytes)[i]);
  }
  i <<= 3;
  for (; i < len; ++i) {
    hash = _mm_crc32_u8(hash, bytes[i]);
  }
  return hash;
}

void syncfiles(const std::string& UNUSED(path),
               boost::filesystem::path* UNUSED(outpath),
               const kdb::Date& UNUSED(date),
               const kdb::Timestamp& UNUSED(tp),
               const std::string& UNUSED(tablename),
               const std::vector<std::string>& UNUSED(columnnames)) {
  throw MAKE_EXCEPT("no syncing files for a minute-based splay");
}

void syncfiles(const std::string& path,
               boost::filesystem::path* outpath,
               const kdb::Date& date,
               const std::string& tablename,
               const std::vector<std::string>& columnnames) {
  static std::set<uint32_t> syncs_happened;

  uint32_t checksum;
  std::string result, cmd;
  std::string rsync_flags = " -a --chmod=ugo=rwx";
  std::string enddir = outpath->filename().string();
  std::string parentdir = outpath->parent_path().filename().string();
  *outpath = "/var";
  *outpath /= "tmp";
  *outpath /= "kstore";
  if (!exists(*outpath)) {
    result = exec(("mkdir -m 777 " + outpath->string()).c_str());
  }
  *outpath /= parentdir;
  if (!exists(*outpath)) {
    result = exec(("mkdir -m 777 " + outpath->string()).c_str());
  }
  std::string sympath = (*outpath / "sym").string();
  *outpath /= enddir;
  if (!exists(*outpath)) {
    result = exec(("mkdir -m 777 " + outpath->string()).c_str());
  }

  std::string datestr = date.toString(kdb::DateFormat::Dot).c_str();

  bool oneadded = false;
  std::stringstream ss;
  ss << "rsync" << rsync_flags;
  for (size_t i = 0; i < columnnames.size(); ++i) {
    std::string name = columnnames[i];
    size_t pos = name.find("->");
    if (pos != std::string::npos) {
      name.erase(pos);
    }

    boost::filesystem::path testname = *outpath / datestr / tablename / name;
    if (exists(testname) == false) {
      ss << " " << path << "/" << datestr << "/" << tablename << "/" << name;
      oneadded = true;
    }
  }
  if (oneadded) {
    boost::filesystem::path datepath = *outpath / datestr;
    if (!exists(datepath)) {
      result = exec(("mkdir -m 777 " + datepath.string()).c_str());
    }
    datepath /= tablename;
    if (!exists(datepath)) {
      result = exec(("mkdir -m 777 " + datepath.string()).c_str());
    }
    ss << " " << datepath.string();

    cmd = ss.str();
    checksum = crc32(cmd.data(), cmd.size());

    if (syncs_happened.find(checksum) == syncs_happened.end()) {
      result = exec(cmd.c_str());
      if (!result.empty()) {
        std::cout << "rsync error: " << result << std::endl;
        ABORT();
      }
      syncs_happened.insert(checksum);
    }

    cmd = ("rsync --copy-links" + rsync_flags + " " + path + "/sym " + sympath);

    checksum = crc32(sympath.data(), sympath.size());
    if (syncs_happened.find(checksum) == syncs_happened.end()) {
      result = exec(cmd.c_str());

      if (!result.empty()) {
        std::cout << "rsync error: " << result << std::endl;
        ABORT();
      }
      syncs_happened.insert(checksum);
    }
    boost::filesystem::path symlinkpath = *outpath / "sym";
    if (!exists(symlinkpath)) {
      boost::system::error_code ec;
      create_symlink(sympath, symlinkpath, ec);
    }
  }
}
}  // namespace kdb
