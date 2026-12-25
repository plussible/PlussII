#pragma once

#include <cctype>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "pluss/pl/world.h"

// Countries and their outlines, for maps. A country is found by any common spelling of its name or by its two- or
// three-letter code, whatever the case or the punctuation.
namespace pluss::pl::geo {

// The edges of a map, in degrees: the world without Antarctica.
inline constexpr double west = -180.0;
inline constexpr double east = 180.0;
inline constexpr double south = -58.0;
inline constexpr double north = 84.0;
// How a map is drawn: the marker size of its largest bubble, the outline widths, and the colours of the countries without and with data.
inline constexpr double bubble_area = 900.0;
inline constexpr float world_width = 0.6F;
inline constexpr float data_width = 0.8F;
inline constexpr unsigned world_rgb[3] = {170, 178, 189};
inline constexpr unsigned data_rgb[3] = {88, 130, 196};

// Lowercase letters and digits only, the form the names are stored in.
[[nodiscard]] inline std::string normal(std::string_view text) {
  std::string out;
  for (const char c : text)
    if (std::isalnum(static_cast<unsigned char>(c))) out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
  return out;
}

// The index of the country a name stands for, or nothing.
[[nodiscard]] inline std::optional<std::size_t> find(std::string_view name) {
  const auto wanted = "|" + normal(name) + "|";
  if (wanted.size() <= 2) return std::nullopt;
  for (std::size_t i = 0; i < world::country_count; ++i)
    if (world::countries[i].names.find(wanted) != std::string_view::npos) return i;
  return std::nullopt;
}

// One outline: longitudes and latitudes in degrees.
struct Ring {
  std::vector<double> lon, lat;
};

[[nodiscard]] inline std::vector<Ring> outline(std::size_t country) {
  std::vector<Ring> out;
  const auto& entry = world::countries[country];
  for (std::uint32_t r = entry.first_ring; r < entry.first_ring + entry.rings; ++r) {
    Ring ring;
    for (auto at = world::ring_starts[r]; at < world::ring_starts[r + 1]; ++at) {
      ring.lon.push_back(world::points[2 * at] / world::point_scale);
      ring.lat.push_back(world::points[2 * at + 1] / world::point_scale);
    }
    out.push_back(std::move(ring));
  }
  return out;
}

}  // namespace pluss::pl::geo
