// pluss version: which release this is, and whether a newer one can be downloaded.
//
// The reading of the published release list is here so that it can be tested without a network: it takes the list's text
// and says what to tell the user. The download of the list, its once-a-day cache and the check of which download the
// `pluss` command points at are in main.cpp.
#pragma once

#include "cmake_file_api.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>

namespace pluss_cli::version {

// "0.0.7" as {0, 0, 7}; nothing for text that is not three whole numbers.
inline std::optional<std::array<int, 3>> parse(std::string_view text) {
  std::array<int, 3> parts{};
  std::size_t part = 0, digits = 0;
  for (const char c : text) {
    if (c == '.') {
      if (digits == 0 || ++part > 2) return std::nullopt;
      digits = 0;
    } else if (c >= '0' && c <= '9') {
      if (++digits > 6) return std::nullopt;
      parts[part] = parts[part] * 10 + (c - '0');
    } else {
      return std::nullopt;
    }
  }
  if (part != 2 || digits == 0) return std::nullopt;
  return parts;
}

// What the published list says about this download, as lines for the user (empty when this download is the newest).
//   steady:     a higher version number than ours is published
//   transient:  the published Transient was built from another revision than ours (the revision is empty in a build that
//               was not stamped, and then nothing is said)
//   other channels (a build from source) are never compared
inline std::string notice(std::string_view manifest, std::string_view channel, std::string_view version, std::string_view revision) {
  const auto parsed = JsonReader(manifest).parse();
  if (!parsed || parsed->kind != Json::Kind::Object) return {};
  const std::string page = "https://plussible.org/download";
  if (channel == "steady") {
    const auto* published = parsed->get("version");
    const auto theirs = published ? parse(published->scalar) : std::nullopt;
    const auto ours = parse(version);
    if (theirs && ours && *theirs > *ours) {
      return "A newer PlussII is available: " + published->scalar + " (this is " + std::string(version) + ").\nDownload it at " + page + ", then run its bin/pluss setup.\n";
    }
  } else if (channel == "transient" && !revision.empty()) {
    const auto* transient = parsed->get("transient");
    const auto* published = transient ? transient->get("revision") : nullptr;
    if (published && published->scalar.size() >= 12 && revision.size() >= 12 && published->scalar.substr(0, 12) != revision.substr(0, 12)) {
      const auto* date = transient->get("published");
      return "A newer Transient build is available" + (date ? " (published " + date->scalar + ")" : std::string()) + ".\nDownload it at " + page + ", then run its bin/pluss setup.\n";
    }
  }
  return {};
}

}  // namespace pluss_cli::version
