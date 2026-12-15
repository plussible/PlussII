#include "doc.h"

#include "pluss/detail/inflate.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <array>
#include <map>
#include <mutex>
#include <regex>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace fs = std::filesystem;

namespace pluss::tils::doc_detail {
namespace {

struct Row {
  const char* title;
  const char* slug;
  const char* source;
};

// One row per page of the documentation, written by tools/gen_doc_index.py when the library is configured.
const Row kRows[] = {
#include "doc_index.inc"
    {"", "", ""},  // keeps the array non-empty when no documentation was found at configure time
};
constexpr std::size_t kRowCount = sizeof(kRows) / sizeof(kRows[0]) - 1;

constexpr const char* kSite = "https://plussible.org";

std::string lower(std::string_view text) {
  std::string out(text);
  std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return out;
}

// What a name is compared as: lower case, "." read as "::", spaces collapsed.
std::string normal(std::string_view text) {
  std::string out;
  bool space = true;
  for (const char raw : text) {
    const char c = raw == '.' ? ':' : raw;
    if (std::isspace(static_cast<unsigned char>(c)) != 0) {
      if (!space) out += ' ';
      space = true;
      continue;
    }
    space = false;
    out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  // "series.sum" became "series:sum": make every run of colons a pair.
  std::string fixed;
  for (std::size_t i = 0; i < out.size(); ++i) {
    if (out[i] == ':') {
      std::size_t run = 1;
      while (i + run < out.size() && out[i + run] == ':') ++run;
      fixed += "::";
      i += run - 1;
    } else {
      fixed += out[i];
    }
  }
  return fixed;
}

DocPage page_of(std::size_t i) {
  const Row& row = kRows[i];
  return DocPage{row.title, row.slug, row.source, std::string(kSite) + "/docs/" + row.slug};
}

struct Index {
  std::unordered_multimap<std::string, std::size_t> keys;  // normalised name -> row
  std::vector<std::string> titles;                         // normalised titles, by row

  Index() {
    titles.reserve(kRowCount);
    for (std::size_t i = 0; i < kRowCount; ++i) {
      const std::string title = normal(kRows[i].title);
      titles.push_back(title);
      keys.emplace(title, i);
      // "X API Reference" is the page of the type X.
      constexpr std::string_view suffix = " api reference";
      if (title.size() > suffix.size() && title.compare(title.size() - suffix.size(), suffix.size(), suffix) == 0) {
        const std::string bare = title.substr(0, title.size() - suffix.size());
        keys.emplace(bare, i);
        if (const auto at = bare.rfind("::"); at != std::string::npos) keys.emplace(bare.substr(at + 2), i);
      }
      // "pluss::bi::Studio" is also "bi::Studio" and, for a type, "Studio": every ending of two or
      // more names, and the last name alone when it is written as a type (upper case).
      std::size_t at = title.find("::");
      while (at != std::string::npos) {
        const std::string tail = title.substr(at + 2);
        if (tail.find("::") != std::string::npos) keys.emplace(tail, i);
        at = title.find("::", at + 2);
      }
      const auto last = kRows[i].title;
      const std::string_view whole(last);
      const auto cut = whole.rfind("::");
      if (cut != std::string_view::npos && cut + 2 < whole.size() && std::isupper(static_cast<unsigned char>(whole[cut + 2])) != 0) {
        keys.emplace(normal(whole.substr(cut + 2)), i);
      }
    }
  }
};

const Index& index() {
  static const Index instance;
  return instance;
}

// Where a letter sits on a QWERTY keyboard, in quarter keys; {-1, -1} for anything that is not a letter.
std::pair<int, int> key_of(char c) {
  static constexpr std::array<std::string_view, 3> rows{"qwertyuiop", "asdfghjkl", "zxcvbnm"};
  static constexpr std::array<int, 3> stagger{0, 1, 3};
  for (int row = 0; row < 3; ++row) {
    if (const auto at = rows[row].find(c); at != std::string_view::npos) return {static_cast<int>(at) * 4 + stagger[row], row};
  }
  return {-1, -1};
}

// What the typing mistakes cost, in tenths of an ordinary one: the likelier the slip, the cheaper. Two letters swapped,
// a letter typed twice or once too few in a double, a neighbouring key, one vowel for another.
std::size_t substitution(char a, char b) {
  if (a == b) return 0;
  const auto x = key_of(a), y = key_of(b);
  if (x.first >= 0 && y.first >= 0 && std::abs(x.first - y.first) <= 4 && std::abs(x.second - y.second) <= 1) return 7;
  constexpr std::string_view vowels = "aeiou";
  return vowels.find(a) != std::string_view::npos && vowels.find(b) != std::string_view::npos ? 8 : 10;
}

// The number of single mistakes between two names (a swap of neighbouring letters is one), and what they cost.
struct Difference {
  std::size_t edits = 0, cost = 0;
};

Difference difference(std::string_view a, std::string_view b) {
  const std::size_t n = a.size(), m = b.size();
  std::vector<std::vector<Difference>> at(n + 1, std::vector<Difference>(m + 1));
  for (std::size_t i = 1; i <= n; ++i) at[i][0] = {i, i * 10};
  for (std::size_t j = 1; j <= m; ++j) at[0][j] = {j, j * 10};
  const auto better = [](Difference x, Difference y) { return x.edits != y.edits ? x.edits < y.edits : x.cost < y.cost; };
  const auto after = [](Difference from, std::size_t cost) { return Difference{from.edits + (cost != 0 ? 1 : 0), from.cost + cost}; };
  for (std::size_t i = 1; i <= n; ++i) {
    for (std::size_t j = 1; j <= m; ++j) {
      const bool doubled_a = i > 1 && a[i - 1] == a[i - 2], doubled_b = j > 1 && b[j - 1] == b[j - 2];
      Difference best = after(at[i - 1][j - 1], substitution(a[i - 1], b[j - 1]));
      best = std::min(best, after(at[i - 1][j], doubled_a ? 6 : 10), better);
      best = std::min(best, after(at[i][j - 1], doubled_b ? 6 : 10), better);
      if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1] && a[i - 1] != a[i - 2])
        best = std::min(best, after(at[i - 2][j - 2], 6), better);
      at[i][j] = best;
    }
  }
  return at[n][m];
}

// How many pages end in each name and how many each owner has: the more there are, the likelier it is the one meant.
struct Common {
  std::unordered_map<std::string_view, std::size_t> names, owners;
  Common() {
    for (const std::string& title : index().titles) {
      const auto at = title.rfind("::");
      if (at == std::string::npos) continue;
      ++names[std::string_view(title).substr(at + 2)];
      ++owners[std::string_view(title).substr(0, at)];
    }
  }
};

const Common& common() {
  static const Common instance;
  return instance;
}

fs::path cache_folder() {
  if (const char* base = std::getenv("PLUSS_CACHE_DIR"); base != nullptr && *base != '\0') return fs::path(base) / "docs";
#if defined(_WIN32)
  if (const char* base = std::getenv("LOCALAPPDATA")) return fs::path(base) / "pluss" / "cache" / "docs";
#elif defined(__APPLE__)
  if (const char* home = std::getenv("HOME")) return fs::path(home) / "Library" / "Caches" / "pluss" / "docs";
#else
  if (const char* base = std::getenv("XDG_CACHE_HOME"); base != nullptr && *base != '\0') return fs::path(base) / "pluss" / "docs";
  if (const char* home = std::getenv("HOME")) return fs::path(home) / ".cache" / "pluss" / "docs";
#endif
  return fs::temp_directory_path() / "pluss" / "docs";
}

// Source paths come from the generated index, so they are plain; this keeps them out of a shell
// command should that ever change.
bool plain_path(std::string_view text) {
  return !text.empty() && std::all_of(text.begin(), text.end(), [](unsigned char c) {
    return std::isalnum(c) != 0 || c == '_' || c == '-' || c == '.' || c == '/';
  });
}

// The documentation bundled in the download: one file, written by tools/bundle_docs.py.
struct Packed {
  std::uint64_t offset{0};
  std::uint32_t packed{0};
  std::uint32_t size{0};
};

struct Pack {
  fs::path file;
  std::unordered_map<std::string, Packed> pages;
};

std::string prefix_of(std::string_view prefix) {
  if (!prefix.empty()) return std::string(prefix);
  if (const char* env = std::getenv("PLUSS_PREFIX")) return env;
  return {};
}

const Pack* pack_in(std::string_view prefix_text) {
  static std::mutex lock;
  static std::map<std::string, Pack> loaded;
  const std::string prefix = prefix_of(prefix_text);
  if (prefix.empty()) return nullptr;
  const std::lock_guard<std::mutex> guard(lock);
  const auto found = loaded.find(prefix);
  if (found != loaded.end()) return found->second.file.empty() ? nullptr : &found->second;
  Pack pack;
  const fs::path file = fs::path(prefix) / "share" / "pluss" / "docs" / "docs.pack";
  std::ifstream in(file, std::ios::binary);
  char magic[8];
  std::uint32_t count = 0;
  if (in && in.read(magic, 8) && std::string_view(magic, 8) == "PLDOCPK1" && in.read(reinterpret_cast<char*>(&count), 4)) {
    pack.file = file;
    for (std::uint32_t i = 0; i < count; ++i) {
      std::uint16_t length = 0;
      in.read(reinterpret_cast<char*>(&length), 2);
      std::string path(length, '\0');
      in.read(path.data(), length);
      Packed entry;
      in.read(reinterpret_cast<char*>(&entry.offset), 8);
      in.read(reinterpret_cast<char*>(&entry.packed), 4);
      in.read(reinterpret_cast<char*>(&entry.size), 4);
      if (!in) {
        pack.file.clear();
        break;
      }
      pack.pages.emplace(std::move(path), entry);
    }
  }
  const auto stored = loaded.emplace(prefix, std::move(pack)).first;
  return stored->second.file.empty() ? nullptr : &stored->second;
}

// A page from the bundle, or nothing.
std::optional<std::string> bundled(const DocPage& page, std::string_view prefix) {
  const Pack* pack = pack_in(prefix);
  if (pack == nullptr) return std::nullopt;
  const auto entry = pack->pages.find(page.source);
  if (entry == pack->pages.end()) return std::nullopt;
  std::ifstream in(pack->file, std::ios::binary);
  in.seekg(static_cast<std::streamoff>(entry->second.offset));
  std::string packed(entry->second.packed, '\0');
  if (!in.read(packed.data(), static_cast<std::streamsize>(packed.size()))) return std::nullopt;
  try {
    return pluss::detail::Inflater(packed, entry->second.size).run();
  } catch (const std::exception&) {
    return std::nullopt;
  }
}

std::optional<std::string> read_text(const fs::path& file) {
  std::error_code ignored;
  if (!fs::is_regular_file(file, ignored)) return std::nullopt;
  std::ifstream in(file, std::ios::binary);
  return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// A page downloaded from the website into the cache; the cached file, or nothing.
fs::path download(const DocPage& page, std::string* why) {
  std::error_code ignored;
  const fs::path cached = cache_folder() / page.source;
  if (!plain_path(page.source)) {
    if (why != nullptr) *why = "the page's path is not usable";
    return {};
  }
  fs::create_directories(cached.parent_path(), ignored);
  const fs::path part = cached.string() + ".part";
  const std::string url = std::string(kSite) + "/docs-content/" + page.source;
#if defined(_WIN32)
  const std::string command = "curl -fsSL --max-time 20 -o \"" + part.string() + "\" \"" + url + "\" >nul 2>nul";
#else
  const std::string command = "curl -fsSL --max-time 20 -o '" + part.string() + "' '" + url + "' >/dev/null 2>&1";
#endif
  if (std::system(command.c_str()) != 0 || !fs::is_regular_file(part, ignored)) {
    fs::remove(part, ignored);
    if (why != nullptr) *why = "it is not in PLUSS_DOCS_DIR, the download's bundled documentation or the cache, and downloading " + url + " failed (is curl installed and the network up?)";
    return {};
  }
  fs::rename(part, cached, ignored);
  return cached;
}

// The page's text from wherever it is found first: PLUSS_DOCS_DIR, the bundle, the cache, the website.
std::optional<std::string> page_text(const DocPage& page, std::string_view prefix, std::string* why) {
  if (const char* folder = std::getenv("PLUSS_DOCS_DIR"); folder != nullptr && *folder != '\0') {
    if (auto text = read_text(fs::path(folder) / page.source)) return text;
  }
  if (auto text = bundled(page, prefix)) return text;
  if (auto text = read_text(cache_folder() / page.source)) return text;
  const fs::path file = download(page, why);
  if (file.empty()) return std::nullopt;
  return read_text(file);
}

// A file holding the page, for an editor to open: a source folder's file, the cache's copy, one
// written from the bundle into the cache, or a download.
fs::path page_file(const DocPage& page, std::string_view prefix, std::string* why) {
  std::error_code ignored;
  if (const char* folder = std::getenv("PLUSS_DOCS_DIR"); folder != nullptr && *folder != '\0') {
    const fs::path local = fs::path(folder) / page.source;
    if (fs::is_regular_file(local, ignored)) return local;
  }
  const fs::path cached = cache_folder() / page.source;
  if (auto text = bundled(page, prefix)) {  // the download's own page, over one kept from an earlier download
    fs::create_directories(cached.parent_path(), ignored);
    std::ofstream(cached, std::ios::binary | std::ios::trunc) << *text;
    return cached;
  }
  if (fs::is_regular_file(cached, ignored)) return cached;
  return download(page, why);
}

}  // namespace

// The page as a terminal shows it best: the site's navigation and raw HTML blocks removed, runs of
// blank lines collapsed.
std::string terminal_text(const std::string& markdown) {
  std::istringstream in(markdown);
  std::ostringstream out;
  std::string line;
  bool skipping_raw = false;
  bool in_code = false;
  int blanks = 0;
  bool first_content = true;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.rfind("```{raw}", 0) == 0) {
      skipping_raw = true;
      continue;
    }
    if (skipping_raw) {
      if (line.rfind("```", 0) == 0) skipping_raw = false;
      continue;
    }
    if (line.rfind("```", 0) == 0) in_code = !in_code;
    if (!in_code) {
      const auto first = line.find_first_not_of(" \t");
      if (first != std::string::npos && line[first] == '<' && line.back() == '>') continue;  // an HTML line of the site's layout
    }
    if (line.rfind("<!--", 0) == 0 || line.rfind("<meta", 0) == 0) continue;
    if (line.rfind("[Back to", 0) == 0 || line.rfind("[Back ", 0) == 0) continue;
    if (line.empty()) {
      if (first_content || ++blanks > 1) continue;
    } else {
      blanks = 0;
      first_content = false;
    }
    out << line << '\n';
  }
  return out.str();
}

// Inline markup out of one line of a page: `code`, **bold**, [text](address) and {role}`text` become their text.
std::string plain_line(std::string text) {
  static const std::regex role(R"(\{[a-z]+\}`([^`]*)`)");
  static const std::regex link(R"(\[([^\]]*)\]\([^)]*\))");
  static const std::regex emphasis(R"(\*\*([^*]*)\*\*)");
  text = std::regex_replace(text, role, "$1");
  text = std::regex_replace(text, link, "$1");
  text = std::regex_replace(text, emphasis, "$1");
  text.erase(std::remove(text.begin(), text.end(), '`'), text.end());
  return text;
}

// The first paragraph of prose at or after line `from`: lines up to a blank one, past headings, code, tables and the
// site's own lines.
std::string first_paragraph(const std::vector<std::string>& lines, std::size_t from) {
  std::string paragraph;
  bool in_code = false;
  for (std::size_t i = from; i < lines.size(); ++i) {
    const std::string& line = lines[i];
    if (line.rfind("```", 0) == 0) {
      in_code = !in_code;
      if (!paragraph.empty()) break;
      continue;
    }
    if (in_code) continue;
    const bool prose = !line.empty() && line[0] != '#' && line[0] != '|' && line[0] != '<' && line.rfind("[Back", 0) != 0;
    if (!prose) {
      if (!paragraph.empty()) break;
      continue;
    }
    paragraph += (paragraph.empty() ? "" : " ") + plain_line(line);
  }
  return paragraph;
}

std::optional<DocPage> find(std::string_view name) {
  const std::string wanted = normal(name);
  if (wanted.empty()) return std::nullopt;
  const auto range = index().keys.equal_range(wanted);
  std::vector<std::size_t> hits;
  for (auto it = range.first; it != range.second; ++it) hits.push_back(it->second);
  if (hits.empty()) return std::nullopt;
  std::sort(hits.begin(), hits.end());
  hits.erase(std::unique(hits.begin(), hits.end()), hits.end());
  // The page whose whole title is the name, then the shortest address (the type's own page).
  std::size_t best = hits.front();
  for (const std::size_t i : hits) {
    const bool exact_i = index().titles[i] == wanted;
    const bool exact_best = index().titles[best] == wanted;
    if (exact_i != exact_best ? exact_i : std::string_view(kRows[i].slug).size() < std::string_view(kRows[best].slug).size()) best = i;
  }
  return page_of(best);
}

std::vector<DocPage> search(std::string_view name, std::size_t limit) {
  const std::string wanted = normal(name);
  std::vector<std::pair<std::size_t, std::size_t>> scored;  // (score, row): lower is closer
  for (std::size_t i = 0; i < kRowCount; ++i) {
    const std::string& title = index().titles[i];
    std::size_t score;
    if (title == wanted) score = 0;
    else if (title.find(wanted) != std::string::npos) score = 1 + (title.size() - wanted.size());
    else {
      const auto at = title.rfind("::");
      const std::string tail = at == std::string::npos ? title : title.substr(at + 2);
      const std::string head = at == std::string::npos ? std::string() : title.substr(0, at);
      const auto wat = wanted.rfind("::");
      const std::string wanted_tail = wat == std::string::npos ? wanted : wanted.substr(wat + 2);
      const std::string wanted_head = wat == std::string::npos ? std::string() : wanted.substr(0, wat);
      // "Series::sun" means a page of Series: the part before the last "::" must match the page's own.
      if (!wanted_head.empty() && !(head == wanted_head || (head.size() > wanted_head.size() && head.compare(head.size() - wanted_head.size(), wanted_head.size(), wanted_head) == 0 &&
                                                                  head[head.size() - wanted_head.size() - 1] == ':'))) {
        continue;
      }
      const Difference far = difference(wanted_tail, tail);
      if (far.edits > std::max<std::size_t>(2, wanted_tail.size() / 3)) continue;
      // The likeliest typing mistake first; between equals, the name more types have, then the type with more pages.
      const auto count = [](const auto& table, std::string_view key) {
        const auto found = table.find(key);
        return std::min<std::size_t>(found == table.end() ? 0 : found->second, 99999);
      };
      score = (far.cost + 1) * 10'000'000'000ULL + (99999 - count(common().names, tail)) * 100'000 + (99999 - count(common().owners, head));
    }
    scored.emplace_back(score, i);
  }
  std::sort(scored.begin(), scored.end());
  std::vector<DocPage> out;
  for (std::size_t k = 0; k < scored.size() && out.size() < limit; ++k) out.push_back(page_of(scored[k].second));
  return out;
}

std::vector<std::string> types_like(std::string_view name, std::size_t limit) {
  const std::string wanted = normal(name);
  std::vector<std::pair<std::size_t, std::string>> scored;  // (typing cost, the owner as its pages write it)
  std::unordered_set<std::string> seen;
  for (std::size_t i = 0; i < kRowCount; ++i) {
    const std::string& title = index().titles[i];
    const auto at = title.find("::");
    if (at == std::string::npos || !seen.insert(title.substr(0, at)).second) continue;
    const Difference far = difference(wanted, std::string_view(title).substr(0, at));
    const std::string written = page_of(i).title;
    if (far.edits <= 2) scored.emplace_back(far.cost, written.substr(0, written.find("::")));
  }
  std::sort(scored.begin(), scored.end());
  std::vector<std::string> out;
  for (std::size_t k = 0; k < scored.size() && out.size() < limit; ++k) out.push_back(scored[k].second);
  return out;
}

std::vector<DocPage> named(std::string_view owner, std::string_view member) {
  const std::string head = owner.empty() ? std::string() : normal(owner) + "::";
  const std::string tail = "::" + normal(member);
  std::vector<DocPage> out;
  for (std::size_t i = 0; i < kRowCount; ++i) {
    const std::string& title = index().titles[i];
    if (title.ends_with(tail) && title.starts_with(head)) out.push_back(page_of(i));
  }
  return out;
}

std::vector<DocPage> members(std::string_view name) {
  const std::string head = normal(name) + "::";
  std::vector<std::size_t> rows;
  for (std::size_t i = 0; i < kRowCount; ++i) {
    if (index().titles[i].starts_with(head)) rows.push_back(i);
  }
  std::sort(rows.begin(), rows.end(), [](std::size_t a, std::size_t b) { return index().titles[a] < index().titles[b]; });
  std::vector<DocPage> out;
  for (const std::size_t i : rows) out.push_back(page_of(i));
  return out;
}

std::optional<std::string> markdown(const DocPage& page, std::string_view prefix, std::string* why) {
  return page_text(page, prefix, why);
}

std::string file_of(const DocPage& page, std::string_view prefix, std::string* why) {
  const fs::path file = page_file(page, prefix, why);
  return file.empty() ? std::string() : fs::absolute(file).string();
}

bool open_file(const std::string& file) {
  if (file.empty() || file.find('\'') != std::string::npos || file.find('"') != std::string::npos) return false;  // cannot be quoted safely
  const char* terminal = std::getenv("TERM_PROGRAM");
  const bool code = terminal != nullptr && std::string_view(terminal) == "vscode";
#if defined(_WIN32)
  const std::string command = code ? "code -r \"" + file + "\"" : "start \"\" \"" + file + "\"";
#elif defined(__APPLE__)
  const std::string command = code ? "code -r '" + file + "' >/dev/null 2>&1 || open '" + file + "'" : "open '" + file + "'";
#else
  const std::string command = code ? "code -r '" + file + "' >/dev/null 2>&1 || xdg-open '" + file + "' >/dev/null 2>&1" : "xdg-open '" + file + "' >/dev/null 2>&1";
#endif
  return std::system(command.c_str()) == 0;
}

std::string brief(std::string_view name, std::string_view prefix) {
  const auto page = find(name);
  if (!page) return {};
  const auto raw = page_text(*page, prefix, nullptr);
  if (!raw) return {};
  std::vector<std::string> lines;
  std::istringstream in(*raw);
  for (std::string line; std::getline(in, line);) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    lines.push_back(line);
  }
  std::string signature;
  std::size_t does = lines.size();
  for (std::size_t i = 0; i < lines.size(); ++i) {
    if (lines[i] == "## Signature" && signature.empty()) {
      for (std::size_t j = i + 1; j < lines.size() && lines[j].rfind("## ", 0) != 0; ++j) {
        if (lines[j].empty() || lines[j].rfind("```", 0) == 0) continue;
        // A long signature is written over several lines: read on until its brackets close.
        signature = lines[j];
        for (std::size_t k = j + 1; k < lines.size() && std::count(signature.begin(), signature.end(), '(') > std::count(signature.begin(), signature.end(), ')'); ++k) {
          const auto start = lines[k].find_first_not_of(" \t");
          if (start != std::string::npos) signature += (signature.back() == '(' ? "" : " ") + lines[k].substr(start);
        }
        break;
      }
    } else if (lines[i] == "## What It Does") {
      does = i + 1;
    }
  }
  std::string summary = does < lines.size() ? first_paragraph(lines, does) : std::string();
  if (summary.empty()) {
    const auto title = std::find_if(lines.begin(), lines.end(), [](const std::string& line) { return line.rfind("# ", 0) == 0; });
    summary = first_paragraph(lines, title == lines.end() ? 0 : static_cast<std::size_t>(title - lines.begin()) + 1);
  }
  return (signature.empty() ? page->title : signature) + (summary.empty() ? "" : "\n\n" + summary) + "\n\n" + page->url;
}

}  // namespace pluss::tils::doc_detail

#if defined(_WIN32)
#define PLUSS_TILS_C_EXPORT __declspec(dllexport)
#else
#define PLUSS_TILS_C_EXPORT __attribute__((visibility("default")))
#endif

// For the notebook kernel, which reads the hover text from the shared library without going through the user's session.
// The string is the caller's to release with pluss_tils_free.
extern "C" PLUSS_TILS_C_EXPORT char* pluss_tils_doc_brief(const char* name, const char* prefix) {
  const std::string text = pluss::tils::doc_detail::brief(name != nullptr ? name : "", prefix != nullptr ? prefix : "");
  char* out = static_cast<char*>(std::malloc(text.size() + 1));
  if (out != nullptr) std::memcpy(out, text.c_str(), text.size() + 1);
  return out;
}

extern "C" PLUSS_TILS_C_EXPORT void pluss_tils_free(char* text) { std::free(text); }
