#pragma once
// A picture kept in a setting as a data address ("data:image/png;base64,..."): what it is, and how large it is drawn.
// Only PNG, GIF (animated ones too), JPEG and WebP are accepted, and only when the bytes really are such a picture.
#include <BI_tools/EditorPolicy.h>
#include <pluss/error.h>
#include <cstdint>
#include <stdexcept>
#include <optional>
#include <string>
#include <string_view>

namespace pluss::bi::editor::picture_file {

struct Image {
  std::string mime;
  std::int64_t width{0}, height{0};
};

inline std::string decode(std::string_view text) {
  std::string out;
  out.reserve(text.size() / 4 * 3);
  std::uint32_t bits = 0;
  int held = 0;
  for (const char c : text) {
    int value;
    if (c >= 'A' && c <= 'Z') value = c - 'A';
    else if (c >= 'a' && c <= 'z') value = c - 'a' + 26;
    else if (c >= '0' && c <= '9') value = c - '0' + 52;
    else if (c == '+') value = 62;
    else if (c == '/') value = 63;
    else if (c == '=') break;
    else throw pluss::Error("The picture is not valid base64 text");
    bits = (bits << 6) | static_cast<std::uint32_t>(value);
    held += 6;
    if (held >= 8) {
      held -= 8;
      out.push_back(static_cast<char>((bits >> held) & 0xff));
    }
  }
  return out;
}

namespace detail {
inline std::uint32_t big(const std::string& b, std::size_t at, int bytes) {
  std::uint32_t v = 0;
  for (int i = 0; i < bytes; ++i) v = (v << 8) | static_cast<unsigned char>(b.at(at + static_cast<std::size_t>(i)));
  return v;
}
inline std::uint32_t little(const std::string& b, std::size_t at, int bytes) {
  std::uint32_t v = 0;
  for (int i = bytes - 1; i >= 0; --i) v = (v << 8) | static_cast<unsigned char>(b.at(at + static_cast<std::size_t>(i)));
  return v;
}
}  // namespace detail

// The kind and size of the picture in `bytes`, read from its header; nothing when the bytes are not one of the four kinds.
inline std::optional<Image> sniff(const std::string& b) {
  using namespace detail;
  try {
    if (b.size() > 24 && b.compare(0, 8, "\x89PNG\r\n\x1a\n") == 0) return Image{"image/png", big(b, 16, 4), big(b, 20, 4)};
    if (b.size() > 10 && (b.compare(0, 6, "GIF87a") == 0 || b.compare(0, 6, "GIF89a") == 0))
      return Image{"image/gif", little(b, 6, 2), little(b, 8, 2)};
    if (b.size() > 4 && static_cast<unsigned char>(b[0]) == 0xFF && static_cast<unsigned char>(b[1]) == 0xD8) {
      std::size_t at = 2;
      while (at + 9 < b.size()) {
        if (static_cast<unsigned char>(b[at]) != 0xFF) return std::nullopt;
        const auto marker = static_cast<unsigned char>(b[at + 1]);
        if (marker == 0xFF) { ++at; continue; }
        if (marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC)
          return Image{"image/jpeg", big(b, at + 7, 2), big(b, at + 5, 2)};
        at += 2 + big(b, at + 2, 2);
      }
      return std::nullopt;
    }
    if (b.size() > 30 && b.compare(0, 4, "RIFF") == 0 && b.compare(8, 4, "WEBP") == 0) {
      if (b.compare(12, 4, "VP8 ") == 0) return Image{"image/webp", little(b, 26, 2) & 0x3fff, little(b, 28, 2) & 0x3fff};
      if (b.compare(12, 4, "VP8L") == 0) {
        const auto bits = little(b, 21, 4);
        return Image{"image/webp", (bits & 0x3fff) + 1, ((bits >> 14) & 0x3fff) + 1};
      }
      if (b.compare(12, 4, "VP8X") == 0) return Image{"image/webp", little(b, 24, 3) + 1, little(b, 27, 3) + 1};
    }
  } catch (const std::out_of_range&) {
  }
  return std::nullopt;
}

// Checks a data address and gives the picture's size. Throws pluss::Error when it is not a PNG, GIF, JPEG or WebP picture.
inline Image read(std::string_view address) {
  constexpr std::string_view start = "data:";
  constexpr std::string_view marker = ";base64,";
  const auto cut = address.find(marker);
  if (address.substr(0, start.size()) != start || cut == std::string_view::npos)
    throw pluss::Error("Choose a PNG, GIF, JPEG or WebP picture");
  const auto declared = address.substr(start.size(), cut - start.size());
  const auto found = sniff(decode(address.substr(cut + marker.size())));
  if (!found || found->mime != declared || found->width <= 0 || found->height <= 0)
    throw pluss::Error("Choose a PNG, GIF, JPEG or WebP picture");
  return *found;
}

}  // namespace pluss::bi::editor::picture_file
