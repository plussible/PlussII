// GIF, all frames, both ways. When read, every frame comes out as the full picture a viewer would show at that moment.

#include "codecs.h"
#include "lzw.h"

#include "../core/image.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <unordered_map>
#include <vector>

namespace pluss::ai::vision::detail {
namespace {

using ::pluss::Series;
using ::pluss::ScalarType;

// The file as a stream of bytes. Reading past the end raises.
struct Reader {
  const std::uint8_t* data;
  std::size_t size;
  std::size_t at = 0;

  const std::uint8_t* take(std::size_t count) {
    PLUSS_CHECK(count <= size - at, "vision::decode: the GIF file is truncated");
    at += count;
    return data + at - count;
  }
  int byte() { return *take(1); }
  int word() {
    const std::uint8_t* two = take(2);
    return two[0] | (two[1] << 8);
  }
  // The data of a block is cut into pieces, each led by its length, ending with an empty one.
  void pieces(std::vector<std::uint8_t>* into) {
    for (int length = byte(); length != 0; length = byte()) {
      const std::uint8_t* piece = take(static_cast<std::size_t>(length));
      if (into) into->insert(into->end(), piece, piece + length);
    }
  }
};

using Palette = std::array<std::uint8_t, 256 * 3>;

Palette read_palette(Reader& file, int flags) {
  Palette palette{};
  const std::size_t bytes = std::size_t{3} << ((flags & 7) + 1);
  std::memcpy(palette.data(), file.take(bytes), bytes);
  return palette;
}

// What a frame asks to happen to its own area before the next one is drawn.
enum class Disposal { Keep, Clear, Restore };

struct Control {
  int transparent = -1;
  Disposal disposal = Disposal::Keep;
};

struct Canvas {
  std::int64_t width;
  std::int64_t height;
  std::array<std::uint8_t, 3> background;
  std::vector<std::uint8_t> planes;  // red, green, blue, alpha

  void clear(std::int64_t left, std::int64_t top, std::int64_t right, std::int64_t bottom) {
    for (std::int64_t c = 0; c < 4; ++c) {
      for (std::int64_t y = top; y < bottom; ++y) {
        std::uint8_t* row = planes.data() + (c * height + y) * width;
        std::fill(row + left, row + right, c < 3 ? background[c] : std::uint8_t{0});
      }
    }
  }
};

// Interlaced frames store their rows in four passes.
std::vector<std::int64_t> row_order(std::int64_t rows, bool interlaced) {
  std::vector<std::int64_t> order;
  order.reserve(static_cast<std::size_t>(rows));
  constexpr std::int64_t kStart[] = {0, 4, 2, 1};
  constexpr std::int64_t kStep[] = {8, 8, 4, 2};
  for (int pass = 0; pass < (interlaced ? 4 : 1); ++pass) {
    for (std::int64_t y = interlaced ? kStart[pass] : 0; y < rows; y += interlaced ? kStep[pass] : 1) order.push_back(y);
  }
  return order;
}

// ---- writing ----

using Colour = std::uint32_t;  // red << 16 | green << 8 | blue

int part(Colour c, int channel) { return static_cast<int>((c >> (16 - 8 * channel)) & 0xFF); }

struct Counted {
  Colour colour;
  std::int64_t count;
};

// Median cut: the box of colours with the widest spread is split at its middle pixel until there are `most` boxes; each
// box then stands for the average of its pixels.
std::vector<Colour> choose_palette(std::vector<Counted> colours, std::size_t most) {
  struct Box {
    std::size_t begin, end;
    int channel, spread;
  };
  const auto measure = [&](std::size_t begin, std::size_t end) {
    Box box{begin, end, 0, -1};
    for (int channel = 0; channel < 3; ++channel) {
      int low = 255, high = 0;
      for (std::size_t i = begin; i < end; ++i) {
        low = std::min(low, part(colours[i].colour, channel));
        high = std::max(high, part(colours[i].colour, channel));
      }
      if (high - low > box.spread) box = {begin, end, channel, high - low};
    }
    return box;
  };
  std::vector<Box> boxes{measure(0, colours.size())};
  while (boxes.size() < most) {
    const auto widest = std::max_element(boxes.begin(), boxes.end(), [](const Box& a, const Box& b) {
      return (a.end - a.begin > 1 ? a.spread : -1) < (b.end - b.begin > 1 ? b.spread : -1);
    });
    const Box box = *widest;
    if (box.end - box.begin < 2) break;  // every box is a single colour
    std::sort(colours.begin() + box.begin, colours.begin() + box.end, [&](const Counted& a, const Counted& b) {
      return part(a.colour, box.channel) < part(b.colour, box.channel);
    });
    std::int64_t total = 0;
    for (std::size_t i = box.begin; i < box.end; ++i) total += colours[i].count;
    std::size_t middle = box.begin;
    for (std::int64_t seen = 0; middle < box.end - 1 && seen + colours[middle].count <= total / 2; ++middle) {
      seen += colours[middle].count;
    }
    middle = std::max(middle, box.begin + 1);
    *widest = measure(box.begin, middle);
    boxes.push_back(measure(middle, box.end));
  }
  std::vector<Colour> palette;
  for (const Box& box : boxes) {
    std::int64_t sum[3] = {0, 0, 0};
    std::int64_t total = 0;
    for (std::size_t i = box.begin; i < box.end; ++i) {
      for (int c = 0; c < 3; ++c) sum[c] += colours[i].count * part(colours[i].colour, c);
      total += colours[i].count;
    }
    Colour average = 0;
    for (int c = 0; c < 3; ++c) average = (average << 8) | static_cast<Colour>((sum[c] + total / 2) / total);
    palette.push_back(average);
  }
  return palette;
}

void put_word(std::vector<std::uint8_t>& out, std::int64_t value) {
  out.push_back(static_cast<std::uint8_t>(value));
  out.push_back(static_cast<std::uint8_t>(value >> 8));
}

}  // namespace

Series write_gif(const Series& image, int delay) {
  const std::int64_t frames = image.size(0);
  const std::int64_t channels = image.size(1);
  const std::int64_t height = image.size(2);
  const std::int64_t width = image.size(3);
  PLUSS_CHECK(width > 0 && height > 0 && width <= 0xFFFF && height <= 0xFFFF,
              "vision::encode_gif: a GIF is 1 to 65535 pixels a side");
  const std::int64_t area = width * height;
  const std::uint8_t* values = reinterpret_cast<const std::uint8_t*>(image.raw_data());
  const auto colour_at = [&](std::int64_t frame, std::int64_t pixel) {
    const std::uint8_t* planes = values + frame * channels * area + pixel;
    const std::int64_t step = channels == 3 ? area : 0;
    return (static_cast<Colour>(planes[0]) << 16) | (static_cast<Colour>(planes[step]) << 8) | planes[2 * step];
  };

  std::unordered_map<Colour, std::int64_t> counts;
  for (std::int64_t f = 0; f < frames; ++f) {
    for (std::int64_t p = 0; p < area; ++p) ++counts[colour_at(f, p)];
  }
  std::vector<Counted> colours;
  colours.reserve(counts.size());
  for (const auto& [colour, count] : counts) colours.push_back({colour, count});
  std::sort(colours.begin(), colours.end(), [](const Counted& a, const Counted& b) { return a.colour < b.colour; });
  std::vector<Colour> palette;
  if (colours.size() <= 256) {
    for (const Counted& c : colours) palette.push_back(c.colour);
  } else {
    palette = choose_palette(colours, 256);
  }

  std::unordered_map<Colour, std::uint8_t> index;
  for (const Counted& c : colours) {
    std::size_t best = 0;
    int closest = 0x7FFFFFFF;
    for (std::size_t i = 0; i < palette.size() && closest > 0; ++i) {
      int distance = 0;
      for (int k = 0; k < 3; ++k) {
        const int gap = part(c.colour, k) - part(palette[i], k);
        distance += gap * gap;
      }
      if (distance < closest) {
        closest = distance;
        best = i;
      }
    }
    index[c.colour] = static_cast<std::uint8_t>(best);
  }

  int bits = 1;  // the table holds 2^bits colours
  while ((std::size_t{1} << bits) < palette.size()) ++bits;
  std::vector<std::uint8_t> out{'G', 'I', 'F', '8', '9', 'a'};
  put_word(out, width);
  put_word(out, height);
  out.push_back(static_cast<std::uint8_t>(0xF0 | (bits - 1)));
  out.push_back(0);  // background colour
  out.push_back(0);  // square pixels
  palette.resize(std::size_t{1} << bits, 0);
  for (const Colour colour : palette) {
    for (int c = 0; c < 3; ++c) out.push_back(static_cast<std::uint8_t>(part(colour, c)));
  }
  if (frames > 1) {  // the extension that asks viewers to repeat for ever
    const char loop[] = "\x21\xFF\x0BNETSCAPE2.0\x03\x01\x00\x00";
    out.insert(out.end(), loop, loop + sizeof(loop));  // the final zero closes the block
  }
  const int literal_bits = std::max(bits, 2);
  const int ticks = std::min((delay + 5) / 10, 0xFFFF);  // GIF counts in hundredths of a second
  std::vector<std::uint8_t> indices(static_cast<std::size_t>(area));
  for (std::int64_t f = 0; f < frames; ++f) {
    out.insert(out.end(), {0x21, 0xF9, 4, 0x04});  // leave the frame in place
    put_word(out, ticks);
    out.insert(out.end(), {0, 0, 0x2C});
    put_word(out, 0);
    put_word(out, 0);
    put_word(out, width);
    put_word(out, height);
    out.push_back(0);
    out.push_back(static_cast<std::uint8_t>(literal_bits));
    for (std::int64_t p = 0; p < area; ++p) indices[p] = index[colour_at(f, p)];
    const std::vector<std::uint8_t> packed = lzw_encode(indices.data(), indices.size(), literal_bits);
    for (std::size_t at = 0; at < packed.size(); at += 255) {
      const std::size_t length = std::min<std::size_t>(255, packed.size() - at);
      out.push_back(static_cast<std::uint8_t>(length));
      out.insert(out.end(), packed.begin() + at, packed.begin() + at + length);
    }
    out.push_back(0);
  }
  out.push_back(0x3B);
  return file_bytes(out.data(), out.size());
}

Series decode_gif(const std::uint8_t* data, std::size_t size, ImageReadMode mode) {
  Reader file{data, size};
  file.take(6);  // the signature, checked by the caller
  const int screen_width = file.word();
  const int screen_height = file.word();
  const int screen_flags = file.byte();
  const int background = file.byte();
  file.byte();  // pixel aspect ratio
  const bool shared = (screen_flags & 0x80) != 0;
  const Palette global = shared ? read_palette(file, screen_flags) : Palette{};

  Canvas canvas{0, 0, {}, {}};
  if (shared) std::copy_n(global.begin() + 3 * background, 3, canvas.background.begin());
  std::vector<std::uint8_t> frames;
  std::int64_t count = 0;
  Control control;

  // A file that stops without its end mark still gives the frames it holds.
  while (file.at < file.size) {
    const int block = file.byte();
    if (block == 0x3B) break;
    if (block == 0x21) {
      if (file.byte() == 0xF9) {
        std::vector<std::uint8_t> body;
        file.pieces(&body);
        PLUSS_CHECK(body.size() >= 4, "vision::decode: the GIF file has a damaged control block");
        const int method = (body[0] >> 2) & 7;
        control.disposal = method == 2 ? Disposal::Clear : method == 3 ? Disposal::Restore : Disposal::Keep;
        control.transparent = (body[0] & 1) != 0 ? body[3] : -1;
      } else {
        file.pieces(nullptr);
      }
      continue;
    }
    PLUSS_CHECK(block == 0x2C, "vision::decode: the GIF file has an unknown block");

    const std::int64_t left = file.word();
    const std::int64_t top = file.word();
    const std::int64_t width = file.word();
    const std::int64_t height = file.word();
    const int flags = file.byte();
    const bool local = (flags & 0x80) != 0;
    PLUSS_CHECK(local || shared, "vision::decode: the GIF file has a frame without colours");
    const Palette palette = local ? read_palette(file, flags) : global;
    const int literal_bits = file.byte();
    PLUSS_CHECK(literal_bits >= 2 && literal_bits <= 8, "vision::decode: the GIF file has an impossible code size");
    std::vector<std::uint8_t> packed;
    file.pieces(&packed);
    PLUSS_CHECK(width > 0 && height > 0, "vision::decode: the GIF file has an empty frame");

    if (count == 0) {
      canvas.width = std::max<std::int64_t>(screen_width, left + width);
      canvas.height = std::max<std::int64_t>(screen_height, top + height);
    }
    const std::int64_t frame_bytes = 4 * canvas.width * canvas.height;
    PLUSS_CHECK(width * height <= kMostPixelBytes && (count + 1) <= kMostPixelBytes / frame_bytes,
                "vision::decode: the GIF file is too large to decode");
    if (count == 0) {
      canvas.planes.resize(static_cast<std::size_t>(frame_bytes));
      canvas.clear(0, 0, canvas.width, canvas.height);
    }

    std::vector<std::uint8_t> indices(static_cast<std::size_t>(width * height));
    const std::ptrdiff_t got = lzw_decode(packed.data(), packed.size(), literal_bits, {false, 0}, indices.data(),
                                          indices.size());
    PLUSS_CHECK(got == static_cast<std::ptrdiff_t>(indices.size()), "vision::decode: the GIF file has damaged pixels");

    const std::vector<std::uint8_t> under =
        control.disposal == Disposal::Restore ? canvas.planes : std::vector<std::uint8_t>();
    const std::vector<std::int64_t> order = row_order(height, (flags & 0x40) != 0);
    const std::int64_t right = std::min(canvas.width, left + width);
    const std::int64_t bottom = std::min(canvas.height, top + height);
    const std::int64_t area = canvas.width * canvas.height;
    for (std::int64_t stored = 0; stored < height; ++stored) {
      const std::int64_t y = top + order[stored];
      if (y >= bottom) continue;
      for (std::int64_t x = left; x < right; ++x) {
        const int index = indices[stored * width + (x - left)];
        if (index == control.transparent) continue;
        const std::int64_t pixel = y * canvas.width + x;
        for (std::int64_t c = 0; c < 3; ++c) canvas.planes[c * area + pixel] = palette[3 * index + c];
        canvas.planes[3 * area + pixel] = 255;
      }
    }
    frames.insert(frames.end(), canvas.planes.begin(), canvas.planes.end());
    ++count;

    if (control.disposal == Disposal::Clear) {
      canvas.clear(std::min(left, canvas.width), std::min(top, canvas.height), std::max(right, std::min(left, canvas.width)),
                   std::max(bottom, std::min(top, canvas.height)));
    }
    if (control.disposal == Disposal::Restore) canvas.planes = under;
    control = Control{};
  }
  PLUSS_CHECK(count > 0, "vision::decode: the GIF file holds no picture");

  Series all = blank({count, 4, canvas.height, canvas.width}, ScalarType::UInt8);
  std::memcpy(all.raw_data(), frames.data(), frames.size());
  if (count == 1) all = all.squeeze(0);
  const std::int64_t axis = all.dim() - 3;
  // Colour only unless alpha is asked for, as torchvision reads GIFs.
  const bool alpha = mode == ImageReadMode::Rgba || mode == ImageReadMode::GrayAlpha;
  return as_mode(all.slice(axis, 0, 3), alpha ? all.slice(axis, 3, 4) : Series(), mode);
}

}  // namespace pluss::ai::vision::detail
