#pragma once
#include "mmap.h"
#include <map>
#include <zlib.h>
#include <limits>
#include <zstd.h>

namespace kdb {

  enum CompressionAlgo { NO_COMPRESSION = 0, ZLIB = 2, ZSTD = 5 }; //, SNAPPY = 3, LZ4 = 4 };

using MappingBase = kdb::FileMemoryMapping;

class KxZippedFileMemoryMapping : public MappingBase {
  constexpr static int windowBits = 15;
  constexpr static int level = 6;
  constexpr static int zstd_level = 9;
  constexpr static int memlevel = 8;
  constexpr static size_t compressAll = std::numeric_limits<size_t>::max();
  constexpr static size_t CHUNK = 1 << 17;

  struct KxBlock {
    uint32_t length;
    uint32_t mode;

    KxBlock() : length(0), mode(0) {}
    KxBlock(uint32_t l, uint32_t m) : length(l), mode(m) {}
  };

  struct KxZippedFooter {
    uint32_t a;
    uint8_t compressionMode;
    uint8_t compressionLevel;
    uint16_t pad;
    uint64_t uncompressedLength;
    uint64_t endOfCompressedData;
    uint64_t dataWindow;
  };

  struct KxUncompressedBuffer {
    size_t index;
    size_t uncompressedOffset;
    size_t compressedOffset;
    size_t compressedLength;
    uint32_t mode;
    std::vector<char> buffer;

    KxUncompressedBuffer(size_t i, size_t u, size_t o, size_t l, uint32_t m)
        : index(i),
          uncompressedOffset(u),
          compressedOffset(o),
          compressedLength(l),
          mode(m),
          buffer() {}

    const char* ensure(size_t offset, size_t length) {
      if (offset < uncompressedOffset ||
          offset + length > uncompressedOffset + buffer.size()) {
        return nullptr;
      }
      return &buffer[offset - uncompressedOffset];
    }
  };

  CompressionAlgo checkIfCompressed();

  void loadFooter();

  void appendFooter();

  void appendChunk(char* buf, size_t sz);

  void inflateBlock(CompressionAlgo algo,
                    Bytef* src,
                    uint32_t slen,
                    Bytef* dest,
                    uint32_t dlen,
                    uint32_t* ilen);

  void compressBlock(CompressionAlgo algo,
                     Bytef* src,
                     uint32_t slen,
                     Bytef* dest,
                     uint32_t dlen,
                     uint32_t* clen);

  kdb::SimpleReadableBuffer compressedRead(size_t offset, size_t length);

  size_t bytesToCompress() const {
    return highestWrittenOffset - compressedSize;
  }

 public:
  KxZippedFileMemoryMapping();
  explicit KxZippedFileMemoryMapping(const boost::filesystem::path& path,
                                     kdb::Mode mode,
                                     CompressionAlgo algo,
                                     size_t size = (1 << 12));

  ~KxZippedFileMemoryMapping();

  KxZippedFileMemoryMapping(KxZippedFileMemoryMapping&& other);

  KxZippedFileMemoryMapping& operator=(KxZippedFileMemoryMapping&& other);

  void close();
  void truncateAndClose(size_t length = 0);

  kdb::SimpleWriteableBuffer write(size_t offset = 0, size_t length = 0) {
    if (kdb::isRead(getMode()) || highestAppendedOffset > 0)
      return kdb::SimpleWriteableBuffer(nullptr, 0);
    offset -= uncompressedSize - compressedSize;
    size_t sz = offset + length;
    if (highestWrittenOffset < sz) highestWrittenOffset = sz;
    return MappingBase::write<kdb::SimpleWriteableBuffer>(offset, length);
  }
  kdb::SimpleReadableBuffer read(size_t offset = 0, size_t length = 0) {
    if (compressionAlgo != NO_COMPRESSION) {
      return compressedRead(offset, length);
    }
    offset -= uncompressedSize - compressedSize;
    return MappingBase::read<kdb::SimpleReadableBuffer>(offset, length);
  }

  kdb::SimpleWriteableBuffer append(size_t offset, size_t length);

  size_t getLength() const {
    if (highestAppendedOffset > 0) {
      return highestAppendedOffset;
    } else if (compressionAlgo != NO_COMPRESSION) {
      return uncompressedSize;
    }
    return MappingBase::getLength();
  }

  void setCompressionAlgo(CompressionAlgo algo) { compressionAlgo = algo; }

  static void check(const boost::filesystem::path& path,
                    kdb::Mode mode,
                    std::stringstream* ss);

 private:
  static void checkFooter(const boost::filesystem::path& path,
                          MappingBase& mapping,
                          std::stringstream* ss);

 private:
  size_t compressedSize = 0;
  size_t uncompressedSize = 0;
  size_t highestWrittenOffset = 0;
  size_t dataWindow = 0;
  std::vector<KxBlock> blocks;
  std::map<size_t, KxUncompressedBuffer> offsetMap;
  std::map<size_t, KxUncompressedBuffer>::iterator current;
  std::vector<char> appendbuf;
  size_t append_offset = 0;
  size_t appendWrittenSize = 0;
  size_t highestAppendedOffset = 0;
  CompressionAlgo compressionAlgo = ZSTD;
  z_stream *deflate_strm = nullptr;
  z_stream *inflate_strm = nullptr;
  ZSTD_DCtx* dctx = nullptr;
  ZSTD_CCtx* cctx = nullptr;

  static const size_t default_sz = CHUNK + 4096;
};

void compressFile(const std::string& filename, CompressionAlgo algo);

}  // namespace kdb
