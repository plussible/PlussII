#include "loader/Decompress.h"

#include <zlib.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

#include "CodeM/core/Errors.h"

namespace pluss::loader {
namespace {

// The two signature bytes of a gzip member.
constexpr unsigned char gzip_first = 0x1f;
constexpr unsigned char gzip_second = 0x8b;
// zlib reads a gzip header when its window bits are raised by this amount.
constexpr int gzip_window = 16;
// Output is produced in blocks of this size.
constexpr std::size_t block_size = std::size_t{1} << 20;

}  // namespace

bool is_gzip(std::string_view bytes) noexcept {
  return bytes.size() >= 2 && static_cast<unsigned char>(bytes[0]) == gzip_first && static_cast<unsigned char>(bytes[1]) == gzip_second;
}

std::string gunzip(std::string_view bytes, std::size_t limit) {
  if (!is_gzip(bytes)) throw pluss::Error("The data is not a gzip file");
  z_stream stream{};
  if (inflateInit2(&stream, MAX_WBITS + gzip_window) != Z_OK) throw pluss::Error("Cannot start reading the compressed file");
  std::string out;
  // The last four bytes of a member tell its decompressed size modulo 2^32: a good first guess for one large member.
  if (bytes.size() >= 4) {
    std::uint32_t size = 0;
    std::memcpy(&size, bytes.data() + bytes.size() - 4, 4);
    out.reserve(std::min<std::size_t>(size, limit));
  }
  std::vector<char> block(block_size);
  std::size_t at = 0;
  int status = Z_OK;
  // A gzip file may hold several members one after another; each is read in turn until the input ends.
  while (at < bytes.size() && status != Z_DATA_ERROR && status != Z_MEM_ERROR) {
    stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(bytes.data() + at));
    stream.avail_in = static_cast<uInt>(std::min<std::size_t>(bytes.size() - at, UINT32_MAX));
    do {
      stream.next_out = reinterpret_cast<Bytef*>(block.data());
      stream.avail_out = static_cast<uInt>(block.size());
      status = inflate(&stream, Z_NO_FLUSH);
      if (status == Z_DATA_ERROR || status == Z_MEM_ERROR || status == Z_NEED_DICT) break;
      out.append(block.data(), block.size() - stream.avail_out);
      if (out.size() > limit) { inflateEnd(&stream); throw pluss::Error("The file is larger than the limit once it is decompressed"); }
    } while (stream.avail_out == 0 && status != Z_STREAM_END);
    at = bytes.size() - stream.avail_in;
    if (status == Z_STREAM_END && at < bytes.size()) {
      if (!is_gzip(bytes.substr(at))) break;   // trailing bytes that are not another member are ignored
      inflateReset(&stream);
      status = Z_OK;
    } else if (status != Z_STREAM_END) {
      break;
    }
  }
  inflateEnd(&stream);
  if (status != Z_STREAM_END) throw pluss::Error("The compressed file is damaged or cut short");
  return out;
}

}  // namespace pluss::loader
