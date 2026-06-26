#pragma once

// Reader for kx's "anymap" nested-column on-disk format (q type 119, header
// 0xfd 0x20), the format KDB-X 5.0 writes for every nested/variable-length
// column. A nested column is two page-aligned files:
//
//   <col>   index    : payload at 0x1000 = N 8-byte little-endian entries, each
//                      the cumulative BYTE offset of a cell in the companion
//                      payload (the first entry carries a 0x01 flag in its top
//                      byte). N = (filelen - 4096) / 8.
//   <col>#  companion: payload at 0x1000 = N serialized kdb vectors, each:
//                        compact: [type+127][count:u8][data]
//                        full   : fb 00 [type] 00 01 00 00 00 [count:u32][data]
//
// Compression (kxzipped) wraps each file transparently; the anymap structure
// lives inside the decompressed bytes, so we read through KxZippedFileMemoryMapping.

#include "kxzmmap.h"
#include "stringpiece.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace kdb {

// Shared anymap layout constants + cell serialization (one source of truth for
// both AnymapWriter and KdbColumnFile's list-write path).
namespace anymap {

constexpr size_t kPayload = 4096;        // page-aligned payload offset
constexpr uint64_t kOffsetMask = (uint64_t(1) << 56) - 1;
constexpr uint8_t kFullMarker = 0xfb;
constexpr uint8_t kCompactBias = 127;    // compact marker = kdb_type + 127
constexpr size_t kCompactMax = 17;       // q uses the compact form at/below this
constexpr uint8_t kIndexDesc1 = 0x01, kIndexDesc2 = 0x4d;  // index    descriptor fd 01 4d
constexpr uint8_t kCompDesc1 = 0x00, kCompDesc2 = 0x04;    // companion descriptor fd 00 04

// Serialized size of a cell holding `count` elements of `elemSize` bytes.
inline size_t cellBytes(size_t count, size_t elemSize) {
  return (count <= kCompactMax ? 2 : 16) + count * elemSize;
}

// Serialize one cell (vector of `count` ElemT, kdb type `kdbType`) into dst,
// which must have cellBytes() room. Returns bytes written.
inline size_t serializeCell(uint8_t* dst, uint8_t kdbType, const void* data,
                            size_t count, size_t elemSize) {
  const size_t dataBytes = count * elemSize;
  if (count <= kCompactMax) {
    dst[0] = static_cast<uint8_t>(kdbType + kCompactBias);
    dst[1] = static_cast<uint8_t>(count);
    memcpy(dst + 2, data, dataBytes);
    return 2 + dataBytes;
  }
  memset(dst, 0, 16);
  dst[0] = kFullMarker;
  dst[2] = kdbType;
  dst[4] = 1;
  const uint32_t c = static_cast<uint32_t>(count);
  memcpy(dst + 8, &c, sizeof(c));
  memcpy(dst + 16, data, dataBytes);
  return 16 + dataBytes;
}

// Fill a kPayload-byte page header: fd 20 @0, descriptor fd <d1> <d2> @0x0ff0.
inline void writePageHeader(char* p, uint8_t d1, uint8_t d2) {
  memset(p, 0, kPayload);
  p[0] = static_cast<char>(0xfd);
  p[1] = static_cast<char>(0x20);
  p[0x0ff0] = static_cast<char>(0xfd);
  p[0x0ff1] = static_cast<char>(d1);
  p[0x0ff2] = static_cast<char>(d2);
}

// Index entry for a cell at companion byte-offset `off`; top byte flags the form.
inline uint64_t indexEntry(uint64_t off, bool compact) {
  return off | (compact ? (uint64_t(1) << 56) : uint64_t(0));
}

}  // namespace anymap

class AnymapReader {
  static constexpr size_t kPayload = 4096;          // page-aligned payload offset
  static constexpr uint64_t kOffsetMask = (uint64_t(1) << 56) - 1;
  static constexpr uint8_t kFullMarker = 0xfb;
  static constexpr uint8_t kCompactBias = 127;      // compact marker = kdb_type + 127

 public:
  AnymapReader(const boost::filesystem::path& indexPath,
               kdb::Mode mode,
               CompressionAlgo compress)
      : indexMap_(indexPath, mode, compress),
        compMap_(companionOf(indexPath), mode, compress) {
    const size_t ilen = indexMap_.getLength();
    size_ = ilen > kPayload ? (ilen - kPayload) / sizeof(uint64_t) : 0;
    compPayload_ = compMap_.getLength() > kPayload ? compMap_.getLength() - kPayload : 0;
  }

  size_t size() const { return size_; }

  // The kdb element type code stored in cell i (e.g. 6=int, 7=long, 10=char).
  uint8_t cellType(size_t i) {
    kdb::SimpleReadableBuffer b = compMap_.read(kPayload + cellOffset(i), 3);
    const uint8_t* p = reinterpret_cast<const uint8_t*>(b.ensure(3));
    return p[0] == kFullMarker ? p[2] : static_cast<uint8_t>(p[0] - kCompactBias);
  }

  // Read cell i as a vector of element type ElemT. The returned view is valid
  // until the next read on the same companion mapping (same contract as the
  // rest of the library's readable buffers). Reads the cell's exact byte extent
  // (offset[i+1] - offset[i], or to payload-end for the last cell) so a small
  // last cell never overruns the file.
  template <typename ElemT>
  BasicStringPiece<const ElemT> cell(size_t i) {
    const uint64_t off = cellOffset(i);
    const uint64_t end = (i + 1 < size_) ? cellOffset(i + 1) : compPayload_;
    const size_t extent = end - off;
    kdb::SimpleReadableBuffer b = compMap_.read(kPayload + off, extent);
    const uint8_t* p = reinterpret_cast<const uint8_t*>(b.ensure(extent));
    size_t count, dataRel;
    if (p[0] == kFullMarker) {
      // fb 00 <type> 00 | 01000000 | <count:u32 @8> | <4 bytes @12> | data @16
      count = *reinterpret_cast<const uint32_t*>(p + 8);
      dataRel = 16;
    } else {
      count = p[1];
      dataRel = 2;
    }
    return BasicStringPiece<const ElemT>(
        reinterpret_cast<const ElemT*>(p + dataRel), count);
  }

  void close() {
    indexMap_.close();
    compMap_.close();
  }

 private:
  static boost::filesystem::path companionOf(const boost::filesystem::path& p) {
    return p.parent_path() / (p.filename().string() + "#");
  }

  uint64_t cellOffset(size_t i) {
    kdb::SimpleReadableBuffer b = indexMap_.read(kPayload + i * sizeof(uint64_t), sizeof(uint64_t));
    return *reinterpret_cast<const uint64_t*>(b.ensure(sizeof(uint64_t))) & kOffsetMask;
  }

  KxZippedFileMemoryMapping indexMap_;
  KxZippedFileMemoryMapping compMap_;
  size_t size_ = 0;
  size_t compPayload_ = 0;
};

// Writes kx anymap nested columns (the format KDB-X 5.0 reads). Symmetric to
// AnymapReader: writes the page-aligned index <col> + companion <col># with
// their fd-headers/descriptors, then per cell appends an 8-byte byte-offset to
// the index and a serialized vector to the companion (compact for small cells,
// full form otherwise — q reads either).
class AnymapWriter {
 public:
  AnymapWriter(const boost::filesystem::path& indexPath, CompressionAlgo compress)
      : indexMap_(indexPath, kdb::Mode::WRITE, compress),
        compMap_(companionOf(indexPath), kdb::Mode::WRITE, compress),
        compress_(compress) {
    writeHeader(indexMap_, anymap::kIndexDesc1, anymap::kIndexDesc2);
    writeHeader(compMap_, anymap::kCompDesc1, anymap::kCompDesc2);
  }

  // Append cell i = a vector of `count` ElemT, whose kdb element type is `kdbType`
  // (e.g. 6=int, 7=long, 10=char). Cells must be appended in order.
  template <typename ElemT>
  void append(uint8_t kdbType, const ElemT* data, size_t count) {
    const bool compact = count <= anymap::kCompactMax;
    const uint64_t entry = anymap::indexEntry(compOffset_, compact);
    appendBytes(indexMap_, anymap::kPayload + cellCount_ * sizeof(uint64_t), &entry, sizeof(entry));

    const size_t bytes = anymap::cellBytes(count, sizeof(ElemT));
    cellBuf_.resize(bytes);
    anymap::serializeCell(cellBuf_.data(), kdbType, data, count, sizeof(ElemT));
    appendBytes(compMap_, anymap::kPayload + compOffset_, cellBuf_.data(), bytes);
    compOffset_ += bytes;
    ++cellCount_;
  }

  void close() {
    if (compress_ != NO_COMPRESSION) {
      indexMap_.truncateAndClose();
      compMap_.truncateAndClose();
    } else {
      indexMap_.truncateAndClose(anymap::kPayload + cellCount_ * sizeof(uint64_t));
      compMap_.truncateAndClose(anymap::kPayload + compOffset_);
    }
  }

 private:
  static boost::filesystem::path companionOf(const boost::filesystem::path& p) {
    return p.parent_path() / (p.filename().string() + "#");
  }

  void writeHeader(KxZippedFileMemoryMapping& m, uint8_t d1, uint8_t d2) {
    kdb::SimpleWriteableBuffer buf = m.append(0, anymap::kPayload);
    anymap::writePageHeader(buf.ensure(anymap::kPayload), d1, d2);
  }

  void appendBytes(KxZippedFileMemoryMapping& m, size_t offset, const void* src, size_t len) {
    kdb::SimpleWriteableBuffer buf = m.append(offset, len);
    memcpy(buf.ensure(len), src, len);
  }

  KxZippedFileMemoryMapping indexMap_;
  KxZippedFileMemoryMapping compMap_;
  CompressionAlgo compress_;
  size_t cellCount_ = 0;
  size_t compOffset_ = 0;
  std::vector<uint8_t> cellBuf_;  // reused per append to build a cell contiguously
};

}  // namespace kdb
