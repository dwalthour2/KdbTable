#include "kxzmmap.h"
#include <iostream>
#include <vector>

using kdb::CompressionAlgo;
using kdb::compressFile;

int main(int argc, char* argv[]) {
  if (argc < 1) return 0;

  CompressionAlgo algo = kdb::ZSTD;

  if (strcmp(argv[0], "kdbuncompress") == 0) {
    algo = kdb::NO_COMPRESSION;
  }

  std::vector<std::string> filenames;

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--uncompress") {
      algo = kdb::NO_COMPRESSION;
    } else if (arg == "--zlib") {
      algo = kdb::ZLIB;
      /*
    } else if (arg == "--snappy") {
      algo = kdb::SNAPPY;
    } else if (arg == "--lz4") {
      algo = kdb::LZ4;
      */
    } else if (arg == "--zstd") {
      algo = kdb::ZSTD;
    } else {
      filenames.push_back(arg);
    }
  }

  for (size_t i = 0; i < filenames.size(); ++i) {
    compressFile(filenames[i], algo);
  }

  return 0;
}
