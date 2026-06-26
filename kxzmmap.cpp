#include "kxzmmap.h"
#include <iostream>
//#include <lz4hc.h>
//#include <snappy.h>

namespace bfs = boost::filesystem;
using kdb::Mode;
using kdb::SimpleReadableBuffer;
using kdb::SimpleWriteableBuffer;

namespace kdb {

CompressionAlgo KxZippedFileMemoryMapping::checkIfCompressed() {
  if (!kdb::isRead(getMode()) && newfile()) return compressionAlgo;
  kdb::SimpleReadableBuffer rbuf =
      MappingBase::read<kdb::SimpleReadableBuffer>(0, 8);
  const char* rptr = rbuf.ensure(8);
  bool compressed = (strncmp(rptr, "kxzipped", 8) == 0);
  if (compressed) {
    loadFooter();
  } else {
    compressionAlgo = NO_COMPRESSION;
  }
  if (kdb::isAppend(getMode())) {
    if (compressed) {
      size_t n = blocks.size();
      size_t offset = (n - 1) * dataWindow;
      size_t length = uncompressedSize - offset;
      if (length < dataWindow) {
        kdb::SimpleReadableBuffer buf = compressedRead(offset, length);
        const char* p = buf.ensure(length);
        memcpy(appendbuf.data(), p, length);
        appendWrittenSize -= blocks[n - 1].length;
        append_offset -= length;
        blocks.resize(n - 1);
      }
    } else {
      appendWrittenSize = getAppendPoint();
      append_offset = appendWrittenSize;
      highestAppendedOffset = appendWrittenSize;
    }
    if (appendWrittenSize > 0) {
      if (V_UNLIKELY(-1 == ::lseek(fd_, appendWrittenSize, SEEK_SET))) {
        throw MAKE_EXCEPT("failed to seek to end of output file ", path_, " - ",
                          strerror(errno), " (", errno, ")");
      }
    }
  }
  return compressionAlgo;
}

void KxZippedFileMemoryMapping::loadFooter() {
  size_t len = kdb::isAppend(getMode()) ? MappingBase::getAppendPoint()
                                        : MappingBase::getLength();
  kdb::SimpleReadableBuffer rbuf =
      MappingBase::read<kdb::SimpleReadableBuffer>(0, len);
  const char* p = rbuf.ensure(len);
  size_t footerSize = sizeof(uint64_t);
  uint64_t n = *(reinterpret_cast<const uint64_t*>(p + len - footerSize));
  blocks.resize(n);
  footerSize += n * sizeof(KxBlock);
  const KxBlock* b = reinterpret_cast<const KxBlock*>(p + len - footerSize);
  footerSize += sizeof(KxZippedFooter);
  const KxZippedFooter* f =
      reinterpret_cast<const KxZippedFooter*>(p + len - footerSize);
  compressionAlgo = static_cast<CompressionAlgo>(f->compressionMode);
  compressedSize = f->endOfCompressedData;
  uncompressedSize = f->uncompressedLength;
  append_offset = f->uncompressedLength;
  highestAppendedOffset = append_offset;
  appendWrittenSize = f->endOfCompressedData;
  highestWrittenOffset = kdb::isAppend(getMode()) ? 0 : len;
  dataWindow = f->dataWindow;
  size_t compOffset = 8;
  size_t compOffset2 = 8 + b[0].length;
  uint32_t m = b[0].mode;
  offsetMap.emplace(std::make_pair(
      0, KxUncompressedBuffer(0, 0, compOffset, compOffset2 - compOffset, m)));
  for (size_t i = 0; i < n; ++i) {
    blocks[i] = b[i];
    compOffset += b[i].length;
    if (i < n - 1) {
      compOffset2 += b[i + 1].length;
      m = b[i + 1].mode;
    }
    size_t uncompOffset = (i + 1) * dataWindow;
    offsetMap.emplace(std::make_pair(
        uncompOffset, KxUncompressedBuffer(i + 1, uncompOffset, compOffset,
                                           compOffset2 - compOffset, m)));
  }
  current = offsetMap.end();
}

void KxZippedFileMemoryMapping::appendFooter() {
  if (highestAppendedOffset > append_offset) {
    size_t i = 0;
    while (highestAppendedOffset - append_offset > CHUNK) {
      appendChunk(appendbuf.data() + i * CHUNK, CHUNK);
      ++i;
    }
    appendChunk(appendbuf.data() + i * CHUNK,
                highestAppendedOffset - append_offset);
  }

  if (compressionAlgo != NO_COMPRESSION) {
    size_t footerSize = sizeof(KxZippedFooter) +
                        blocks.size() * sizeof(KxBlock) + sizeof(uint64_t);

    kdb::SimpleWriteableBuffer wbuf = append(highestAppendedOffset, footerSize);
    char* out = wbuf.ensure(footerSize);

    KxZippedFooter* p = reinterpret_cast<KxZippedFooter*>(out);

    p->a = 3;
    p->compressionMode = compressionAlgo;
    p->compressionLevel = level;
    p->pad = 0;
    p->uncompressedLength = append_offset;
    p->endOfCompressedData = appendWrittenSize;
    p->dataWindow = CHUNK;

    KxBlock* b = reinterpret_cast<KxBlock*>(p + 1);

    for (size_t i = 0; i < blocks.size(); ++i) {
      b[i] = blocks[i];
    }

    uint64_t* n = reinterpret_cast<uint64_t*>(b + blocks.size());
    *n = blocks.size();

    auto save = compressionAlgo;

    compressionAlgo = NO_COMPRESSION;

    appendChunk(appendbuf.data(), highestAppendedOffset - append_offset);

    compressionAlgo = save;
  }
  MappingBase::truncateAndClose(appendWrittenSize);
}

KxZippedFileMemoryMapping::KxZippedFileMemoryMapping() : MappingBase() {}

KxZippedFileMemoryMapping::KxZippedFileMemoryMapping(
    const boost::filesystem::path& path,
    kdb::Mode mode,
    CompressionAlgo algo,
    size_t size)
    : MappingBase(path, mode, size), compressionAlgo(algo) {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-overflow"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Warray-bounds"
  appendbuf.resize(default_sz, 0);
#pragma GCC diagnostic pop
#pragma GCC diagnostic pop
  compressionAlgo = checkIfCompressed();
}

KxZippedFileMemoryMapping::~KxZippedFileMemoryMapping() {
  if (deflate_strm) {
    (void)deflateEnd(deflate_strm);
    delete deflate_strm;
    deflate_strm = nullptr;
  }
  if (inflate_strm) {
    (void)inflateEnd(inflate_strm);
    delete inflate_strm;
    inflate_strm = nullptr;
  }
  if (dctx) {
    ZSTD_freeDCtx(dctx);
    dctx = nullptr;
  }
  if (cctx) {
    ZSTD_freeCCtx(cctx);
    cctx = nullptr;
  }
}

KxZippedFileMemoryMapping::KxZippedFileMemoryMapping(
    KxZippedFileMemoryMapping&& other)
    : MappingBase(std::forward<MappingBase>(other)),
      compressedSize(other.compressedSize),
      uncompressedSize(other.uncompressedSize),
      highestWrittenOffset(other.highestWrittenOffset),
      dataWindow(other.dataWindow),
      blocks(std::move(other.blocks)),
      offsetMap(std::move(other.offsetMap)),
      current(std::move(other.current)),
      appendbuf(std::move(other.appendbuf)),
      append_offset(other.append_offset),
      appendWrittenSize(other.appendWrittenSize),
      highestAppendedOffset(other.highestAppendedOffset),
      compressionAlgo(other.compressionAlgo),
      deflate_strm(other.deflate_strm),
      inflate_strm(other.inflate_strm),
      dctx(other.dctx),
      cctx(other.cctx) {
  current = offsetMap.end();
  other.deflate_strm = other.inflate_strm = nullptr;
  other.dctx = nullptr;
  other.cctx = nullptr;
}

KxZippedFileMemoryMapping& KxZippedFileMemoryMapping::operator=(
    KxZippedFileMemoryMapping&& other) {
  MappingBase::operator=(std::forward<MappingBase>(other));

  std::swap(compressedSize, other.compressedSize);
  std::swap(uncompressedSize, other.uncompressedSize);
  std::swap(highestWrittenOffset, other.highestWrittenOffset);
  std::swap(dataWindow, other.dataWindow);
  std::swap(blocks, other.blocks);
  std::swap(offsetMap, other.offsetMap);
  std::swap(appendbuf, other.appendbuf);
  std::swap(append_offset, other.append_offset);
  std::swap(appendWrittenSize, other.appendWrittenSize);
  std::swap(highestAppendedOffset, other.highestAppendedOffset);
  std::swap(compressionAlgo, other.compressionAlgo);
  std::swap(deflate_strm, other.deflate_strm);
  std::swap(inflate_strm, other.inflate_strm);
  std::swap(dctx, other.dctx);
  std::swap(cctx, other.cctx);

  current = offsetMap.end();
  other.current = offsetMap.end();

  return *this;
}

void KxZippedFileMemoryMapping::close() { MappingBase::close(); }

void KxZippedFileMemoryMapping::truncateAndClose(size_t length) {
  if (highestAppendedOffset > 0) {
    appendFooter();
  } else {
    if (length == 0) {
      length = highestWrittenOffset;
    }
    MappingBase::truncateAndClose(length);
  }
}

kdb::SimpleWriteableBuffer KxZippedFileMemoryMapping::append(size_t offset,
                                                             size_t length) {
  if (length > (1 << 25)) {
    throw MAKE_EXCEPT("failed appending to file, chunk too big ", path_, " ",
                      offset, " ", length, " - ", strerror(errno), " (", errno,
                      ")");
  }
  if (kdb::isRead(getMode()) || length == 0 || highestWrittenOffset > 0)
    return kdb::SimpleWriteableBuffer(nullptr, 0);
  if (offset < append_offset || offset < highestAppendedOffset) {
    throw MAKE_EXCEPT("failed appending to file, low offset ", path_, " ",
                      offset, " ", append_offset, " - ", strerror(errno), " (",
                      errno, ")");
  }
  size_t i = 0;
  while ((offset - append_offset) > CHUNK) {
    appendChunk(appendbuf.data() + i * CHUNK, CHUNK);
    ++i;
  }
  if (i > 0 && highestAppendedOffset > append_offset) {
    ::memmove(appendbuf.data(), appendbuf.data() + i * CHUNK,
              highestAppendedOffset - append_offset);
  }
  size_t end_length = offset - append_offset + length;
  if (end_length > appendbuf.size()) {
    appendbuf.resize(end_length, 0);
  } else if (appendbuf.size() > default_sz && end_length < default_sz) {
    std::vector<char> tmp(default_sz, 0);
    memcpy(tmp.data(), appendbuf.data(), end_length - length);
    appendbuf.swap(tmp);
  }
  size_t sz = offset + length;
  if (highestAppendedOffset < sz) highestAppendedOffset = sz;
  return kdb::SimpleWriteableBuffer(appendbuf.data() + offset - append_offset,
                                    length);
}

void KxZippedFileMemoryMapping::appendChunk(char* buf, size_t sz) {
  char* pwrite;
  uint32_t len = 0;
  if (append_offset == 0) {
    if (V_UNLIKELY(-1 == ::lseek(fd_, 0, SEEK_SET))) {
      throw MAKE_EXCEPT("failed to rewind output file ", path_, " - ",
                        strerror(errno), " (", errno, ")");
    }
    if (compressionAlgo != NO_COMPRESSION) {
      ssize_t count = ::write(fd_, "kxzipped", 8);
      if (count != 8) {
        throw MAKE_EXCEPT("failed writing to file ", path_, " ", 8, " - ",
                          strerror(errno), " (", errno, ")");
      }
      appendWrittenSize = 8;
    }
  }
  if (compressionAlgo != NO_COMPRESSION) {
    size_t csz = compressionAlgo==ZSTD ? ZSTD_compressBound(sz) : sz + 256;
    Bytef* compressbuf = static_cast<Bytef*>(alloca(csz));
    compressBlock(compressionAlgo, reinterpret_cast<Bytef*>(buf), sz,
                  compressbuf, csz, &len);
    if (len < sz) {
      pwrite = reinterpret_cast<char*>(compressbuf);
      blocks.emplace_back(len, compressionAlgo);
    } else {
      pwrite = buf;
      len = sz;
      blocks.emplace_back(len, NO_COMPRESSION);
    }
  } else {
    pwrite = buf;
    len = sz;
  }
  ssize_t count = ::write(fd_, pwrite, len);
  if (count < 0 || static_cast<size_t>(count) != len) {
    throw MAKE_EXCEPT("failed writing to file ", path_, " ", len, " - ",
                      strerror(errno), " (", errno, ")");
  }
  append_offset += sz;
  appendWrittenSize += len;
}

kdb::SimpleReadableBuffer KxZippedFileMemoryMapping::compressedRead(
    size_t offset,
    size_t length) {
  if (current != offsetMap.end()) {
    const char* p = current->second.ensure(offset, length);
    if (p != nullptr) {
      return kdb::SimpleReadableBuffer(p, length);
    }
  }
  size_t start = offset;
  size_t end = start + length - 1;
  std::map<size_t, KxUncompressedBuffer>::iterator first =
      offsetMap.lower_bound(start);
  if (first != offsetMap.begin() && start < first->first) --first;
  std::map<size_t, KxUncompressedBuffer>::iterator last =
      offsetMap.upper_bound(end);
  if (first == offsetMap.end() || last == offsetMap.end() ||
      last == offsetMap.begin() || first->second.index >= offsetMap.size()) {
    current->second.buffer.resize(0);
    return kdb::SimpleReadableBuffer(nullptr, 0);
  }
  --last;
  if (first == last) {
    if (current != offsetMap.end() && first != current) {
      std::swap(current->second.buffer, first->second.buffer);
    }
    first->second.buffer.resize(dataWindow);
    uint32_t ilen = 0;
    kdb::SimpleReadableBuffer rbuf =
        MappingBase::read<kdb::SimpleReadableBuffer>(
            first->second.compressedOffset, first->second.compressedLength);
    const char* cptr = rbuf.ensure(first->second.compressedLength);
    char* ptr = const_cast<char*>(cptr);
    inflateBlock(static_cast<CompressionAlgo>(first->second.mode),
                 reinterpret_cast<Bytef*>(ptr), first->second.compressedLength,
                 reinterpret_cast<Bytef*>(first->second.buffer.data()),
                 dataWindow, &ilen);
    if (ilen < first->second.buffer.size()) {
      first->second.buffer.resize(ilen);
    }
    current = first;
    return kdb::SimpleReadableBuffer(first->second.ensure(offset, length),
                                     length);
  } else {
    ++last;
    if (current != offsetMap.end() && first != current) {
      std::swap(current->second.buffer, first->second.buffer);
    }
    size_t count = 0;
    for (auto it = first; it != last; ++it) ++count;
    first->second.buffer.resize(count * dataWindow);
    size_t totlen = 0;
    for (auto it = first; it != last; ++it) {
      uint32_t ilen = 0;
      kdb::SimpleReadableBuffer rbuf =
          MappingBase::read<kdb::SimpleReadableBuffer>(
              it->second.compressedOffset, it->second.compressedLength);
      const char* cptr = rbuf.ensure(it->second.compressedLength);
      char* ptr = const_cast<char*>(cptr);
      inflateBlock(
          static_cast<CompressionAlgo>(it->second.mode),
          reinterpret_cast<Bytef*>(ptr), it->second.compressedLength,
          reinterpret_cast<Bytef*>(first->second.buffer.data() + totlen),
          dataWindow, &ilen);
      totlen += ilen;
    }
    if (totlen < first->second.buffer.size()) {
      first->second.buffer.resize(totlen);
    }
    current = first;
    return kdb::SimpleReadableBuffer(first->second.ensure(offset, length),
                                     length);
  }
}

void KxZippedFileMemoryMapping::inflateBlock(CompressionAlgo algo,
                                             Bytef* src,
                                             uint32_t slen,
                                             Bytef* dest,
                                             uint32_t dlen,
                                             uint32_t* ilen) {
  if (dlen < slen) {
    *ilen = 0;
    return;
  }
  if (algo == NO_COMPRESSION) {
    memcpy(dest, src, slen);
    *ilen = slen;
    return;
  } else if (algo == ZLIB) {
    z_stream*& strm(inflate_strm);
    int ret = Z_STREAM_ERROR;
    if (!strm) {
      strm = new z_stream;
      strm->zalloc = Z_NULL;
      strm->zfree = Z_NULL;
      strm->opaque = Z_NULL;
      strm->avail_in = 0;
      strm->next_in = Z_NULL;
      ret = inflateInit2(strm, windowBits);
    } else {
      ret = inflateReset(strm);
    }
    if (ret != Z_OK) {
      *ilen = 0;
      return;
    }

    strm->avail_in = slen;
    strm->next_in = src;
    strm->avail_out = dlen;
    strm->next_out = dest;

    ret = inflate(strm, Z_NO_FLUSH); /* no bad return value */
    assert(ret != Z_STREAM_ERROR);    /* state not clobbered */

    *ilen = dlen - strm->avail_out;
    /*
  } else if (algo == SNAPPY) {
    size_t result;
    if (snappy::RawUncompress(reinterpret_cast<char*>(src), slen,
                              reinterpret_cast<char*>(dest)) &&
        snappy::GetUncompressedLength(reinterpret_cast<char*>(src), slen,
                                      &result)) {
      *ilen = result;
    } else {
      *ilen = 0;
    }
  } else if (algo == LZ4) {
    int result = LZ4_decompress_safe(reinterpret_cast<char*>(src),
                                     reinterpret_cast<char*>(dest), slen, dlen);
    if (result <= 0) {
      *ilen = 0;
    } else {
      *ilen = result;
    }
    */
  } else if (algo == ZSTD) {
    if (!dctx) {
      dctx = ZSTD_createDCtx();
    }
    size_t const result = ZSTD_decompressDCtx(dctx, dest, dlen, src, slen);
    if (ZSTD_isError(result)) {
      *ilen = 0;
    } else {
      *ilen = result;
    }
  }
}

void KxZippedFileMemoryMapping::compressBlock(CompressionAlgo algo,
                                              Bytef* src,
                                              uint32_t slen,
                                              Bytef* dest,
                                              uint32_t dlen,
                                              uint32_t* clen) {
  if (algo == ZLIB) {
    z_stream*& strm(deflate_strm);
    int ret = Z_STREAM_ERROR;
    if (!strm) {
      strm = new z_stream;
      strm->zalloc = Z_NULL;
      strm->zfree = Z_NULL;
      strm->opaque = Z_NULL;
      ret = deflateInit2(strm, level, Z_DEFLATED, windowBits, memlevel,
                         Z_DEFAULT_STRATEGY);
    } else {
      ret = deflateReset(strm);
    }
    if (ret != Z_OK) {
      *clen = slen;
      return;
    }

    strm->avail_in = slen;
    strm->next_in = src;
    strm->avail_out = dlen;
    strm->next_out = dest;

    ret = deflate(strm, Z_FINISH); /* no bad return value */
    assert(ret != Z_STREAM_ERROR);  /* state not clobbered */

    *clen = dlen - strm->avail_out;

    if (*clen >= slen) {
      *clen = slen;
    }
    /*
  } else if (algo == SNAPPY) {
    size_t result;
    snappy::RawCompress(reinterpret_cast<char*>(src), slen,
                        reinterpret_cast<char*>(dest), &result);
    *clen = result;
    if (*clen >= slen) {
      *clen = slen;
    }
  } else if (algo == LZ4) {
    *clen = LZ4_compress_HC(reinterpret_cast<char*>(src),
                            reinterpret_cast<char*>(dest), slen, dlen, 9);

    if (*clen <= 0 || *clen >= slen) {
      *clen = slen;
    }
    */
  } else if (algo == ZSTD) {
    if (!cctx) {
      cctx = ZSTD_createCCtx();
    }
    size_t const result = ZSTD_compressCCtx(cctx, dest, dlen, src, slen, zstd_level);
    if (ZSTD_isError(result) || *clen >= slen) {
      *clen = slen;
    } else {
      *clen = result;
    }
  }
}

void compressFile(const std::string& filename, CompressionAlgo algo) {
  bfs::path pathin = filename;

  if (!bfs::exists(pathin)) {
    std::cout << "can't process " << filename << std::endl;
    return;
  }

  KxZippedFileMemoryMapping mapin(pathin, Mode::READ, algo);

  bfs::path pathout = filename + ".compress";

  KxZippedFileMemoryMapping mapout(pathout, Mode::WRITE, algo);

  mapout.setCompressionAlgo(algo);

  size_t offset = 0;
  size_t length = 1 << 17;
  size_t total_length = mapin.getLength();

  while (offset < total_length) {
    if (length > (total_length - offset)) {
      length = total_length - offset;
    }
    SimpleReadableBuffer rbuf = mapin.read(offset, length);
    SimpleWriteableBuffer wbuf = mapout.append(offset, length);
    const char* pr = rbuf.ensure(length);
    char* pw = wbuf.ensure(length);
    memcpy(pw, pr, length);
    offset += length;
  }

  mapin.close();
  mapout.truncateAndClose(offset);

  bfs::remove(pathin);
  bfs::rename(pathout, pathin);
}

void KxZippedFileMemoryMapping::check(const boost::filesystem::path& path,
                                      kdb::Mode mode,
                                      std::stringstream* ss) {
  if (isWrite(mode)) return;

  MappingBase mapping = MappingBase(path, mode, 0);

  kdb::SimpleReadableBuffer rbuf =
      mapping.template read<kdb::SimpleReadableBuffer>(0, 8);
  const char* rptr = rbuf.ensure(8);
  bool compressed = (strncmp(rptr, "kxzipped", 8) == 0);
  if (compressed) {
    checkFooter(path, mapping, ss);
  }
}

void KxZippedFileMemoryMapping::checkFooter(const boost::filesystem::path& path,
                                            MappingBase& mapping,
                                            std::stringstream* ss) {
  size_t len = kdb::isAppend(mapping.getMode()) ? mapping.getAppendPoint()
                                                : mapping.getLength();
  kdb::SimpleReadableBuffer rbuf =
      mapping.template read<kdb::SimpleReadableBuffer>(0, len);
  const char* p = rbuf.ensure(len);
  size_t footerSize = sizeof(uint64_t);
  if (footerSize > len) {
    *ss << "error: corrupt file size in " << path << "\n";
    return;
  }
  uint64_t n = *(reinterpret_cast<const uint64_t*>(p + len - footerSize));
  if (n > len || n * sizeof(KxBlock) + footerSize > len) {
    *ss << "error: corrupt footer blocks in " << path << "\n";
    return;
  }
  std::vector<KxBlock> blocks;
  blocks.resize(n);
  footerSize += n * sizeof(KxBlock);
  const KxBlock* b = reinterpret_cast<const KxBlock*>(p + len - footerSize);
  footerSize += sizeof(KxZippedFooter);
  if (footerSize > len) {
    *ss << "error: corrupt footer in " << path << "\n";
    return;
  }
  const KxZippedFooter* f =
      reinterpret_cast<const KxZippedFooter*>(p + len - footerSize);
  if (f->a != 3 || f->pad != 0 || f->dataWindow != CHUNK) {
    *ss << "error: corrupt footer in " << path << "\n";
    return;
  }
  if (f->compressionMode != NO_COMPRESSION && f->compressionMode != ZLIB && f->compressionMode != ZSTD) { // &&
    //f->compressionMode != SNAPPY && f->compressionMode != LZ4) {
    *ss << "error: invalid compression mode in " << path << "\n";
    return;
  }
  auto compressedSize = f->endOfCompressedData;
  if (compressedSize != len - footerSize) {
    *ss << "error: corrupt footer in " << path << "\n";
    return;
  }
  size_t compOffset = 8;
  size_t compOffset2 = 8 + b[0].length;
  if (compOffset2 > len - footerSize) {
    *ss << "error: corrupt footer block 0 in " << path << "\n";
    return;
  }
  uint32_t m = b[0].mode;
  if (m != NO_COMPRESSION && m != ZLIB && m != ZSTD) { // && m != SNAPPY && m != LZ4) {
    *ss << "error: invalid compression mode block 0 in " << path << "\n";
    return;
  }
  std::map<size_t, KxUncompressedBuffer> offsetMap;
  offsetMap.emplace(std::make_pair(
      0, KxUncompressedBuffer(0, 0, compOffset, compOffset2 - compOffset, m)));
  for (size_t i = 0; i < n; ++i) {
    blocks[i] = b[i];
    compOffset += b[i].length;
    if (i < n - 1) {
      compOffset2 += b[i + 1].length;
      if (compOffset2 > len - footerSize) {
        *ss << "error: corrupt footer block " << (i + 1) << " in " << path
            << "\n";
        return;
      }
      m = b[i + 1].mode;
      if (m != NO_COMPRESSION && m != ZLIB && m != ZSTD) { // && m != SNAPPY && m != LZ4) {
        *ss << "error: invalid compression mode block " << (i + 1) << " in "
            << path << "\n";
        return;
      }
    }
    size_t uncompOffset = (i + 1) * f->dataWindow;
    offsetMap.emplace(std::make_pair(
        uncompOffset, KxUncompressedBuffer(i + 1, uncompOffset, compOffset,
                                           compOffset2 - compOffset, m)));
  }
}

}  // namespace kdb
