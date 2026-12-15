#pragma once

// Internal. Finds a documentation page by name and reads it, for `pluss doc` and for the notebook kernel's hover text.
// It is not part of the library's public headers.
//
// A page is read from PLUSS_DOCS_DIR (a folder laid out like the documentation sources) when that is set, otherwise
// from the documentation bundled in the PlussII download (share/pluss/docs under `prefix`, or PLUSS_PREFIX), otherwise
// from a copy kept in the user's cache folder, and failing those it is downloaded from the website once with curl and
// kept.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace pluss::tils::doc_detail {

struct DocPage {
  std::string title;   // "Series::sum"
  std::string slug;    // "qit/api/series/sum"
  std::string source;  // "PlussQit/docs/sphinx/api/series/sum.md"
  std::string url;     // the page on the website
};

// The page called `name`, if there is one best match. "Series.sum" and "series::sum" are the same name.
[[nodiscard]] std::optional<DocPage> find(std::string_view name);

// The pages whose titles are closest to `name`, best first.
[[nodiscard]] std::vector<DocPage> search(std::string_view name, std::size_t limit = 8);

// Types whose names are spelled like `name`, closest first: the owners of pages ("Series" for "Seris").
[[nodiscard]] std::vector<std::string> types_like(std::string_view name, std::size_t limit = 3);

// The pages whose titles end "::member", of any owner, or of `owner` alone (through its accessors too):
// ("Series", "movmean") finds Series::StatAccessor::movmean.
[[nodiscard]] std::vector<DocPage> named(std::string_view owner, std::string_view member);

// The pages that are members of `name`: every page titled "name::..." , in title order.
[[nodiscard]] std::vector<DocPage> members(std::string_view name);

// The page's Markdown as written; nothing when it cannot be read, and `why` then says why.
[[nodiscard]] std::optional<std::string> markdown(const DocPage& page, std::string_view prefix, std::string* why = nullptr);

// The whole page as a terminal shows it: without the site's navigation and layout lines.
[[nodiscard]] std::string terminal_text(const std::string& markdown);

// One line of a page without its inline markup.
[[nodiscard]] std::string plain_line(std::string text);

// The first paragraph of prose at or after line `from`.
[[nodiscard]] std::string first_paragraph(const std::vector<std::string>& lines, std::size_t from);

// Where the page's file is on this machine (made if need be); empty when it cannot be had.
[[nodiscard]] std::string file_of(const DocPage& page, std::string_view prefix, std::string* why = nullptr);

// Opens the page's file in the editor, or with the system's opener.
bool open_file(const std::string& file);

// A few lines for an editor's hover: the page's first signature (or its title), the first paragraph of what it does and
// its address. Empty when no page is called `name` or the page cannot be read.
[[nodiscard]] std::string brief(std::string_view name, std::string_view prefix);

}  // namespace pluss::tils::doc_detail
