#pragma once

// The LZW compression of GIF and TIFF. Decompression serves both (they differ in the order of the bits and in when a
// code grows); compression is GIF's form, which TIFF files written here do not use.

#include <array>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace pluss::ai::insight::detail {

struct LzwStyle {
  bool high_bit_first;  // TIFF packs codes from the high bit, GIF from the low bit
  int early;            // TIFF widens its codes one entry before the table needs it
};

inline constexpr int kLzwWidestCode = 12;
inline constexpr int kLzwEntries = 1 << kLzwWidestCode;

// Decompresses into at most `room` bytes and returns how many were written, or -1 when the codes make no sense.
inline std::ptrdiff_t lzw_decode(const std::uint8_t* from, std::size_t size, int literal_bits, LzwStyle style,
                                 std::uint8_t* to, std::size_t room) {
  const int clear = 1 << literal_bits;
  const int end = clear + 1;
  std::array<std::uint16_t, kLzwEntries> before{};  // the entry a string extends
  std::array<std::uint8_t, kLzwEntries> last{};     // its final byte
  std::array<std::uint8_t, kLzwEntries> first{};    // its first byte
  std::array<std::uint16_t, kLzwEntries> length{};
  for (int i = 0; i < clear; ++i) {
    last[i] = first[i] = static_cast<std::uint8_t>(i);
    length[i] = 1;
  }

  std::uint32_t held = 0;
  int bits = 0;
  std::size_t at = 0;
  std::size_t written = 0;
  int width = literal_bits + 1;
  int next = clear + 2;
  int previous = -1;
  while (written < room) {
    while (bits < width && at < size) {
      if (style.high_bit_first) {
        held = (held << 8) | from[at++];
      } else {
        held |= static_cast<std::uint32_t>(from[at++]) << bits;
      }
      bits += 8;
    }
    if (bits < width) break;
    const int code = static_cast<int>((style.high_bit_first ? held >> (bits - width) : held) & ((1u << width) - 1));
    if (!style.high_bit_first) held >>= width;
    bits -= width;

    if (code == clear) {
      width = literal_bits + 1;
      next = clear + 2;
      previous = -1;
      continue;
    }
    if (code == end) break;
    if (code > next || (previous < 0 && code >= clear) || (code == next && next >= kLzwEntries)) return -1;
    if (previous >= 0 && next < kLzwEntries) {
      before[next] = static_cast<std::uint16_t>(previous);
      first[next] = first[previous];
      last[next] = code == next ? first[previous] : first[code];
      length[next] = static_cast<std::uint16_t>(length[previous] + 1);
      ++next;
      if (next + style.early == (1 << width) && width < kLzwWidestCode) ++width;
    }
    // A string is read from its end; whatever does not fit is dropped.
    int entry = code;
    for (std::size_t k = length[code]; k-- > 0;) {
      if (written + k < room) to[written + k] = last[entry];
      entry = before[entry];
    }
    written += length[code] < room - written ? length[code] : room - written;
    previous = code;
  }
  return static_cast<std::ptrdiff_t>(written);
}

// Compresses bytes below 2^literal_bits into GIF's code stream.
inline std::vector<std::uint8_t> lzw_encode(const std::uint8_t* from, std::size_t size, int literal_bits) {
  const int clear = 1 << literal_bits;
  std::vector<std::uint8_t> out;
  std::uint32_t held = 0;
  int bits = 0;
  int width = literal_bits + 1;
  int next = clear + 2;
  std::unordered_map<std::uint32_t, int> table;  // (code of a string, next byte) -> code of the longer string
  const auto put = [&](int code) {
    held |= static_cast<std::uint32_t>(code) << bits;
    for (bits += width; bits >= 8; bits -= 8, held >>= 8) out.push_back(static_cast<std::uint8_t>(held));
  };
  put(clear);
  if (size > 0) {
    int current = from[0];
    for (std::size_t i = 1; i < size; ++i) {
      const std::uint32_t key = (static_cast<std::uint32_t>(current) << 8) | from[i];
      const auto found = table.find(key);
      if (found != table.end()) {
        current = found->second;
        continue;
      }
      put(current);
      if (next == (1 << width) && width < kLzwWidestCode) ++width;  // the reader's table is one entry behind
      if (next < kLzwEntries) {
        table.emplace(key, next++);
      } else {
        put(clear);
        table.clear();
        width = literal_bits + 1;
        next = clear + 2;
      }
      current = from[i];
    }
    put(current);
    if (next == (1 << width) && width < kLzwWidestCode) ++width;
  }
  put(clear + 1);
  if (bits > 0) out.push_back(static_cast<std::uint8_t>(held));
  return out;
}

}  // namespace pluss::ai::insight::detail
