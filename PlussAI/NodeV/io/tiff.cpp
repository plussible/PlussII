// Baseline TIFF: the first page, in strips or tiles, uncompressed or compressed with LZW, Deflate or PackBits.

#include "codecs.h"
#include "layout.h"
#include "lzw.h"

#include "../core/image.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include <zlib.h>

namespace pluss::ai::insight::detail {
namespace {

using ::pluss::Series;
using ::pluss::ScalarType;

namespace tag {
constexpr int kWidth = 256, kHeight = 257, kBits = 258, kCompression = 259, kPhotometric = 262, kStripOffsets = 273,
              kSamples = 277, kRowsPerStrip = 278, kStripBytes = 279, kPlanar = 284, kPredictor = 317, kColors = 320,
              kTileWidth = 322, kTileHeight = 323, kTileOffsets = 324, kTileBytes = 325, kExtraSamples = 338,
              kSampleFormat = 339;
}
namespace type {
constexpr int kByte = 1, kShort = 3, kLong = 4;
}
namespace compression {
constexpr int kNone = 1, kLzw = 5, kDeflate = 8, kPackBits = 32773, kOldDeflate = 32946;
}

// The first directory of a file: each tag with its numbers.
struct Directory {
  const std::uint8_t* data;
  std::size_t size;
  bool big;
  std::map<int, std::vector<std::int64_t>> entries;

  std::uint32_t number(std::size_t at, int bytes) const {
    PLUSS_CHECK(at <= size && static_cast<std::size_t>(bytes) <= size - at, "insight::decode: the TIFF file is truncated");
    std::uint32_t value = 0;
    for (int i = 0; i < bytes; ++i) value |= static_cast<std::uint32_t>(data[at + (big ? bytes - 1 - i : i)]) << (8 * i);
    return value;
  }

  void read() {
    const std::size_t start = number(4, 4);
    const std::uint32_t count = number(start, 2);
    for (std::uint32_t i = 0; i < count; ++i) {
      const std::size_t at = start + 2 + 12 * std::size_t{i};
      const int kind = static_cast<int>(number(at + 2, 2));
      const std::size_t each = kind == type::kByte ? 1 : kind == type::kShort ? 2 : kind == type::kLong ? 4 : 0;
      if (each == 0) continue;  // text, fractions and such, which decoding does not need
      const std::size_t values = number(at + 4, 4);
      PLUSS_CHECK(values <= size / each, "insight::decode: the TIFF file is damaged");
      // Up to four bytes are held in the entry itself, more are somewhere else in the file.
      const std::size_t from = values * each <= 4 ? at + 8 : number(at + 8, 4);
      std::vector<std::int64_t>& list = entries[static_cast<int>(number(at, 2))];
      list.resize(values);
      for (std::size_t k = 0; k < values; ++k) list[k] = number(from + k * each, static_cast<int>(each));
    }
  }

  std::int64_t one(int which, std::int64_t otherwise) const {
    const auto found = entries.find(which);
    return found == entries.end() || found->second.empty() ? otherwise : found->second.front();
  }
  const std::vector<std::int64_t>& list(int which) const {
    const auto found = entries.find(which);
    PLUSS_CHECK(found != entries.end(), "insight::decode: the TIFF file lacks tag " + std::to_string(which));
    return found->second;
  }
};

void unpack_bits(const std::uint8_t* from, std::size_t size, std::uint8_t* to, std::size_t room) {
  std::size_t at = 0;
  std::size_t written = 0;
  while (at < size && written < room) {
    const int head = static_cast<std::int8_t>(from[at++]);
    if (head == -128) continue;
    const std::size_t run = static_cast<std::size_t>(head >= 0 ? head + 1 : 1 - head);
    const std::size_t kept = std::min(run, room - written);
    if (head >= 0) {
      PLUSS_CHECK(run <= size - at, "insight::decode: the TIFF file has damaged PackBits data");
      std::memcpy(to + written, from + at, kept);
      at += run;
    } else {
      PLUSS_CHECK(at < size, "insight::decode: the TIFF file has damaged PackBits data");
      std::memset(to + written, from[at++], kept);
    }
    written += kept;
  }
  PLUSS_CHECK(written == room, "insight::decode: the TIFF file has too little PackBits data");
}

// Fills `to` with exactly `room` bytes from one strip or tile.
void expand(int method, const std::uint8_t* from, std::size_t size, std::uint8_t* to, std::size_t room) {
  if (method == compression::kNone) {
    PLUSS_CHECK(size >= room, "insight::decode: the TIFF file has too little data");
    std::memcpy(to, from, room);
  } else if (method == compression::kLzw) {
    PLUSS_CHECK(lzw_decode(from, size, 8, {true, 1}, to, room) == static_cast<std::ptrdiff_t>(room),
                "insight::decode: the TIFF file has damaged LZW data");
  } else if (method == compression::kPackBits) {
    unpack_bits(from, size, to, room);
  } else {
    uLongf length = static_cast<uLongf>(room);
    const int status = uncompress(to, &length, from, static_cast<uLong>(size));
    PLUSS_CHECK((status == Z_OK || status == Z_BUF_ERROR) && length == room,
                "insight::decode: the TIFF file has damaged Deflate data");
  }
}

// The horizontal predictor stores each sample as its difference from the one to its left.
template <class T>
void add_up(std::uint8_t* row, std::int64_t values, std::int64_t step) {
  T* at = reinterpret_cast<T*>(row);
  for (std::int64_t i = step; i < values; ++i) at[i] = static_cast<T>(at[i] + at[i - step]);
}

// Channels [first, first + count) of the decoded samples, as an image.
template <class T>
Series channels_of(const std::vector<std::uint8_t>& samples, ScalarType dtype, std::int64_t spp, std::int64_t first,
                   std::int64_t count, std::int64_t height, std::int64_t width) {
  Series image = blank({count, height, width}, dtype);
  const T* from = reinterpret_cast<const T*>(samples.data());
  T* to = reinterpret_cast<T*>(image.raw_data());
  for (std::int64_t c = 0; c < count; ++c) {
    for (std::int64_t i = 0; i < height * width; ++i) to[c * height * width + i] = from[i * spp + first + c];
  }
  return image;
}

void put32(std::vector<std::uint8_t>& out, std::uint32_t value) {
  for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
}
void put16(std::vector<std::uint8_t>& out, std::uint32_t value) {
  out.push_back(static_cast<std::uint8_t>(value));
  out.push_back(static_cast<std::uint8_t>(value >> 8));
}

}  // namespace

Series decode_tiff(const std::uint8_t* data, std::size_t size, ImageReadMode mode) {
  Directory page{data, size, data[0] == 'M', {}};
  page.read();

  const std::int64_t width = page.one(tag::kWidth, 0);
  const std::int64_t height = page.one(tag::kHeight, 0);
  const std::int64_t spp = page.one(tag::kSamples, 1);
  const std::int64_t bits = page.one(tag::kBits, 1);
  const std::int64_t format = page.one(tag::kSampleFormat, 1);
  const int method = static_cast<int>(page.one(tag::kCompression, compression::kNone));
  const std::int64_t photometric = page.one(tag::kPhotometric, 1);
  const std::int64_t predictor = page.one(tag::kPredictor, 1);
  const bool apart = page.one(tag::kPlanar, 1) == 2;

  const bool integers = format == 1 && (bits == 8 || bits == 16);
  const bool floats = format == 3 && bits == 32;
  PLUSS_CHECK(integers || floats, "insight::decode: TIFF samples of " + std::to_string(bits) +
                                      " bits in format " + std::to_string(format) +
                                      " are not supported; 8 and 16-bit unsigned and 32-bit float are");
  PLUSS_CHECK(method == compression::kNone || method == compression::kLzw || method == compression::kDeflate ||
                  method == compression::kPackBits || method == compression::kOldDeflate,
              "insight::decode: TIFF compression " + std::to_string(method) +
                  " is not supported; none, LZW, Deflate and PackBits are");
  PLUSS_CHECK(predictor == 1 || (predictor == 2 && integers),
              "insight::decode: TIFF predictor " + std::to_string(predictor) + " is not supported for these samples");
  PLUSS_CHECK(photometric >= 0 && photometric <= 3, "insight::decode: only grey, RGB and palette TIFF files are read");
  const std::int64_t bytes = bits / 8;
  PLUSS_CHECK(width > 0 && height > 0 && spp > 0 && spp <= kMostPixelBytes / bytes &&
                  width <= kMostPixelBytes / (spp * bytes) && height <= kMostPixelBytes / (width * spp * bytes),
              "insight::decode: the TIFF file is empty or too large to decode");

  // The file is cut into strips (as wide as the picture) or tiles; planes stored apart have their own set each.
  const bool tiled = page.entries.count(tag::kTileWidth) != 0;
  const std::int64_t piece_width = tiled ? page.one(tag::kTileWidth, 0) : width;
  const std::int64_t piece_height =
      tiled ? page.one(tag::kTileHeight, 0) : std::min(height, page.one(tag::kRowsPerStrip, height));
  PLUSS_CHECK(piece_width > 0 && piece_height > 0 && piece_width <= kMostPixelBytes / (spp * bytes) &&
                  piece_height <= kMostPixelBytes / (piece_width * spp * bytes),
              "insight::decode: the TIFF file has impossible strips or tiles");
  const std::int64_t across = (width + piece_width - 1) / piece_width;
  const std::int64_t down = (height + piece_height - 1) / piece_height;
  const std::int64_t planes = apart ? spp : 1;
  const std::int64_t together = apart ? 1 : spp;  // samples of one pixel stored side by side
  const auto& offsets = page.list(tiled ? tag::kTileOffsets : tag::kStripOffsets);
  const auto& lengths = page.list(tiled ? tag::kTileBytes : tag::kStripBytes);
  PLUSS_CHECK(static_cast<std::int64_t>(offsets.size()) >= planes * across * down && lengths.size() >= offsets.size(),
              "insight::decode: the TIFF file is missing strips or tiles");

  std::vector<std::uint8_t> samples(static_cast<std::size_t>(width * height * spp * bytes));
  std::vector<std::uint8_t> piece;
  for (std::int64_t n = 0; n < planes * across * down; ++n) {
    const std::int64_t plane = n / (across * down);
    const std::int64_t top = (n % (across * down)) / across * piece_height;
    const std::int64_t left = (n % across) * piece_width;
    const std::int64_t rows = tiled ? piece_height : std::min(piece_height, height - top);
    const std::int64_t row_bytes = piece_width * together * bytes;
    piece.resize(static_cast<std::size_t>(rows * row_bytes));
    PLUSS_CHECK(offsets[n] <= static_cast<std::int64_t>(size) &&
                    lengths[n] <= static_cast<std::int64_t>(size) - offsets[n],
                "insight::decode: the TIFF file is truncated");
    expand(method, data + offsets[n], static_cast<std::size_t>(lengths[n]), piece.data(), piece.size());

    for (std::int64_t y = 0; y < rows; ++y) {
      std::uint8_t* row = piece.data() + y * row_bytes;
      if (page.big) {  // to this machine's low-byte-first order
        for (std::int64_t i = 0; bytes > 1 && i < row_bytes; i += bytes) std::reverse(row + i, row + i + bytes);
      }
      if (predictor == 2 && bytes == 1) add_up<std::uint8_t>(row, piece_width * together, together);
      if (predictor == 2 && bytes == 2) add_up<std::uint16_t>(row, piece_width * together, together);
      if (top + y >= height) continue;
      // Tiles at the edge reach past the picture.
      const std::int64_t kept = std::min(piece_width, width - left);
      std::uint8_t* to = samples.data() + ((top + y) * width + left) * spp * bytes + plane * bytes;
      if (!apart) {
        std::memcpy(to, row, static_cast<std::size_t>(kept * spp * bytes));
      } else {
        for (std::int64_t x = 0; x < kept; ++x) std::memcpy(to + x * spp * bytes, row + x * bytes, bytes);
      }
    }
  }

  if (photometric == 3) {
    PLUSS_CHECK(bits == 8 && spp == 1, "insight::decode: only 8-bit palette TIFF files are read");
    const auto& colors = page.list(tag::kColors);  // all reds, then all greens, then all blues, 16 bits each
    PLUSS_CHECK(colors.size() >= 3 * 256, "insight::decode: the TIFF palette is incomplete");
    Series image = blank({3, height, width}, ScalarType::UInt8);
    std::uint8_t* to = reinterpret_cast<std::uint8_t*>(image.raw_data());
    for (std::int64_t c = 0; c < 3; ++c) {
      for (std::int64_t i = 0; i < height * width; ++i) {
        to[c * height * width + i] = static_cast<std::uint8_t>(colors[c * 256 + samples[i]] >> 8);
      }
    }
    return as_mode(image, Series(), mode);
  }

  if (photometric == 0) {  // zero means white
    PLUSS_CHECK(integers && spp == 1, "insight::decode: only plain white-is-zero TIFF files are read");
    for (std::uint8_t& value : samples) value = static_cast<std::uint8_t>(~value);
  }

  const ScalarType dtype = floats ? ScalarType::Float32 : bits == 16 ? ScalarType::UInt16 : ScalarType::UInt8;
  const auto part = [&](std::int64_t first, std::int64_t count) {
    if (floats) return channels_of<float>(samples, dtype, spp, first, count, height, width);
    if (bits == 16) return channels_of<std::uint16_t>(samples, dtype, spp, first, count, height, width);
    return channels_of<std::uint8_t>(samples, dtype, spp, first, count, height, width);
  };
  const std::int64_t colors = photometric == 2 ? 3 : 1;
  PLUSS_CHECK(spp >= colors, "insight::decode: the TIFF file has too few samples for its colours");
  const bool has_alpha = spp == colors + 1 && page.one(tag::kExtraSamples, 0) != 0;
  // Files with other extra bands (satellite and microscope pictures) keep them all when nothing else is asked for.
  if (spp > colors && !has_alpha && mode == ImageReadMode::Unchanged) return part(0, spp);
  return as_mode(part(0, colors), has_alpha ? part(colors, 1) : Series(), mode);
}

Series write_tiff(const Series& image, int level) {
  const std::int64_t channels = image.size(0);
  const std::int64_t height = image.size(1);
  const std::int64_t width = image.size(2);
  const ScalarType type = image.scalar_type();
  const std::int64_t item = type == ScalarType::UInt8 ? 1 : type == ScalarType::UInt16 ? 2 : 4;
  const std::int64_t format = type == ScalarType::Float32 ? 3 : 1;  // TIFF's SampleFormat: unsigned integer or float
  PLUSS_CHECK(height * width * channels * item <= kMostPixelBytes, "insight::encode_tiff: the image is too large");

  std::vector<std::uint8_t> pixels(static_cast<std::size_t>(height * width * channels * item));
  for (std::int64_t y = 0; y < height; ++y) {
    std::uint8_t* row = pixels.data() + y * width * channels * item;
    if (item == 1) {
      merge_row(reinterpret_cast<const std::uint8_t*>(image.raw_data()), row, y, channels, height, width);
    } else if (item == 2) {
      merge_row(reinterpret_cast<const std::uint16_t*>(image.raw_data()), reinterpret_cast<std::uint16_t*>(row), y,
                channels, height, width);
    } else {
      merge_row(reinterpret_cast<const float*>(image.raw_data()), reinterpret_cast<float*>(row), y, channels, height,
                width);
    }
  }
  if (level > 0) {
    uLongf length = compressBound(static_cast<uLong>(pixels.size()));
    std::vector<std::uint8_t> packed(length);
    PLUSS_CHECK(compress2(packed.data(), &length, pixels.data(), static_cast<uLong>(pixels.size()), level) == Z_OK,
                "insight::encode_tiff: the image could not be compressed");
    packed.resize(length);
    pixels.swap(packed);
  }

  // Header, pixels, the per-channel bit depths and sample formats of a colour picture, then the directory.
  std::vector<std::uint8_t> out{'I', 'I', 42, 0};
  const std::size_t stored = pixels.size() + (pixels.size() % 2);
  const std::uint32_t depths_at = static_cast<std::uint32_t>(8 + stored);
  const std::uint32_t formats_at = depths_at + (channels == 3 ? 6 : 0);
  const std::uint32_t directory_at = formats_at + (channels == 3 ? 6 : 0);
  put32(out, directory_at);
  out.insert(out.end(), pixels.begin(), pixels.end());
  out.resize(8 + stored);
  if (channels == 3) {
    for (int c = 0; c < 3; ++c) put16(out, static_cast<std::uint32_t>(8 * item));
    for (int c = 0; c < 3; ++c) put16(out, static_cast<std::uint32_t>(format));
  }
  const auto entry = [&](int which, int kind, std::int64_t count, std::int64_t value) {
    put16(out, which);
    put16(out, kind);
    put32(out, static_cast<std::uint32_t>(count));
    put32(out, static_cast<std::uint32_t>(value));
  };
  put16(out, 10);
  entry(tag::kWidth, type::kLong, 1, width);
  entry(tag::kHeight, type::kLong, 1, height);
  entry(tag::kBits, type::kShort, channels, channels == 3 ? depths_at : 8 * item);
  entry(tag::kCompression, type::kShort, 1, level > 0 ? compression::kDeflate : compression::kNone);
  entry(tag::kPhotometric, type::kShort, 1, channels == 3 ? 2 : 1);
  entry(tag::kStripOffsets, type::kLong, 1, 8);
  entry(tag::kSamples, type::kShort, 1, channels);
  entry(tag::kRowsPerStrip, type::kLong, 1, height);
  entry(tag::kStripBytes, type::kLong, 1, static_cast<std::int64_t>(pixels.size()));
  entry(tag::kSampleFormat, type::kShort, channels, channels == 3 ? formats_at : format);
  put32(out, 0);  // no further page
  return file_bytes(out.data(), out.size());
}

}  // namespace pluss::ai::insight::detail
