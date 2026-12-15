// pluss version: which release this is, and whether a newer one can be downloaded.
//
// The reading of the published release list is here so that it can be tested without a network: it takes the list's text
// and says what to tell the user. The download of the list, its once-a-day cache and the check of which download the
// `pluss` command points at are in main.cpp.
#pragma once

#include "cmake_file_api.h"

#include <array>
#include <cctype>
#include <regex>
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

// ---- pluss update: which archive, and whether it is newer ----------------------------------------------------------------

// The name of this machine in an archive's name: "Darwin-arm64", "Linux-x86_64", "Linux-aarch64". `gpu` adds the flavour
// ("mps" on an Apple Silicon Mac, "cuda" on x86_64 Linux) that the downloads of this machine come in; nothing is added for
// a machine that has none.
inline std::string system_name(bool gpu) {
#if defined(__APPLE__) && defined(__aarch64__)
  return gpu ? "Darwin-arm64-mps" : "Darwin-arm64";
#elif defined(__APPLE__)
  return "Darwin-x86_64";
#elif defined(__linux__) && defined(__aarch64__)
  return "Linux-aarch64";
#elif defined(__linux__)
  return gpu ? "Linux-x86_64-cuda" : "Linux-x86_64";
#elif defined(_WIN32)
  return "Windows-AMD64";
#else
  return "";
#endif
}

struct Archive {
  std::string file;      // plussii-cpp-0.0.7-Darwin-arm64.zip
  std::string checksum;  // lower-case hex
  std::string version;   // "0.0.7", or "transient"
};

// The line of a SHA256SUMS list that names this machine's archive.
inline std::optional<Archive> choose(std::string_view sums, const std::string& system) {
  if (system.empty()) return std::nullopt;
  const std::regex line("^([0-9a-fA-F]{64})\\s+\\*?plussii-cpp-([0-9][0-9.]*|transient)-" + system + "\\.zip\\s*$");
  std::string text(sums), current;
  std::size_t at = 0;
  while (at <= text.size()) {
    const auto end = text.find('\n', at);
    current = text.substr(at, end == std::string::npos ? std::string::npos : end - at);
    if (!current.empty() && current.back() == '\r') current.pop_back();
    std::smatch match;
    if (std::regex_match(current, match, line)) {
      std::string checksum = match[1].str();
      for (char& c : checksum) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
      return Archive{"plussii-cpp-" + match[2].str() + "-" + system + ".zip", checksum, match[2].str()};
    }
    if (end == std::string::npos) break;
    at = end + 1;
  }
  return std::nullopt;
}

// Whether `archive` is newer than this download. A Steady archive is newer by its version number. The Transient has no
// number: it is newer when the published commit differs from this download's, and when this download carries no commit
// (one made before it was stamped, or by hand) it cannot be told, so it is treated as older: the user asked to update.
inline bool newer(const Archive& archive, std::string_view channel, std::string_view version, std::string_view revision,
                  std::string_view published_revision) {
  if (channel == "steady") {
    const auto theirs = parse(archive.version), ours = parse(version);
    return theirs && (!ours || *theirs > *ours);
  }
  if (published_revision.size() < 12) return true;
  return revision.size() < 12 || revision.substr(0, 12) != published_revision.substr(0, 12);
}

// The published commit of the Transient, from release-manifest.json (empty when the list does not say).
inline std::string published_revision(std::string_view manifest) {
  const auto parsed = JsonReader(manifest).parse();
  const auto* transient = parsed ? parsed->get("transient") : nullptr;
  const auto* revision = transient ? transient->get("revision") : nullptr;
  return revision ? revision->scalar : std::string();
}

}  // namespace pluss_cli::version
