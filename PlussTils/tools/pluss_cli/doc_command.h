// pluss doc name: a method's or type's documentation in the terminal, from the pages bundled in the download.
#pragma once

#include "../../src/doc/doc.h"
#include "ask_search.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace pluss_cli::doc {

namespace pages = pluss::tils::doc_detail;
using pages::DocPage;

inline constexpr std::size_t kWidth = 100;  // columns that prose and lists are fitted to

inline std::vector<std::string> lines_of(const std::string& text) {
  std::vector<std::string> out;
  std::istringstream in(text);
  for (std::string line; std::getline(in, line);) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    out.push_back(line);
  }
  return out;
}

inline void wrap(const std::string& paragraph, std::ostream& out) {
  std::istringstream in(paragraph);
  std::size_t used = 0;
  for (std::string word; in >> word;) {
    if (used != 0 && used + 1 + word.size() > kWidth) { out << '\n'; used = 0; }
    if (used != 0) { out << ' '; ++used; }
    out << word;
    used += word.size();
  }
  if (used != 0) out << '\n';
}

// The line of the heading "## name", or the number of lines when the page has none.
inline std::size_t section(const std::vector<std::string>& lines, std::string_view name) {
  const std::string heading = "## " + std::string(name);
  return static_cast<std::size_t>(std::find(lines.begin(), lines.end(), heading) - lines.begin());
}

// What the page says it does: the first paragraph of "What It Does", else of the page.
inline std::string summary(const std::vector<std::string>& lines) {
  std::size_t from = section(lines, "What It Does");
  if (from == lines.size()) {
    const auto title = std::find_if(lines.begin(), lines.end(), [](const std::string& line) { return line.starts_with("# "); });
    from = title == lines.end() ? 0 : static_cast<std::size_t>(title - lines.begin());
  }
  return pages::first_paragraph(lines, from + 1);
}

// Signatures, what it does and the first example. False when the page is not laid out as a method's page.
inline bool brief(const std::vector<std::string>& lines, std::ostream& out) {
  std::size_t at = section(lines, "Signature");
  if (at == lines.size()) at = section(lines, "Signatures");
  if (at == lines.size()) at = section(lines, "Call Forms");
  if (at == lines.size()) return false;
  bool code = false;
  for (std::size_t i = at + 1; i < lines.size() && !lines[i].starts_with("## "); ++i) {
    if (lines[i].starts_with("```")) { code = !code; continue; }
    if (code && !lines[i].empty()) out << "  " << lines[i] << '\n';
  }
  if (const std::string does = summary(lines); !does.empty()) {
    out << '\n';
    wrap(does, out);
  }
  // Pages begin an example with a heading ("### Example 1", "## Example 1: ...") or a paragraph ("Example 1."). The
  // first is shown: from there to the next example or the next section.
  const auto example_number = [](std::string_view line) {
    while (line.starts_with("#") || line.starts_with(" ")) line.remove_prefix(1);
    if (!line.starts_with("Example ")) return 0;
    int number = 0;
    for (std::size_t i = 8; i < line.size() && std::isdigit(static_cast<unsigned char>(line[i])) != 0; ++i) number = number * 10 + (line[i] - '0');
    return number;
  };
  std::size_t first = at + 1;
  while (first < lines.size() && example_number(lines[first]) != 1) ++first;
  if (first == lines.size()) {  // an example with a heading of its own and no number
    first = at + 1;
    while (first < lines.size() && !lines[first].starts_with("## Example:") && !lines[first].starts_with("### Example:")) ++first;
  }
  bool bare = false;  // a section of examples that are only code blocks: the first block and its output
  if (first == lines.size()) {
    first = section(lines, "Examples");
    if (first == lines.size()) return true;
    ++first;
    bare = true;
  }
  int blocks = 0;
  out << '\n';
  code = false;
  bool blank = true;
  std::string paragraph;
  const auto flush = [&] {
    if (!paragraph.empty()) wrap(pages::plain_line(paragraph), out);
    paragraph.clear();
  };
  for (std::size_t i = first; i < lines.size(); ++i) {
    std::string line = lines[i];
    if (!code && i != first && (line.starts_with("## ") || example_number(line) > 1)) break;
    if (line.starts_with("```")) {
      flush();
      if (bare && !code && blocks != 0 && !line.starts_with("```text")) break;
      code = !code;
      if (!code && ++blocks == 2 && bare) break;
      if (code && bare && blocks == 1) out << "\nOutput\n\n";
      continue;
    }
    if (code) { out << "    " << line << '\n'; blank = false; continue; }
    if (line.starts_with("#")) line.erase(0, line.find_first_not_of("# "));
    if (line.empty()) {
      flush();
      if (!blank) out << '\n';
      blank = true;
      continue;
    }
    blank = false;
    if (line == "Output" || example_number(line) != 0) flush();
    paragraph += (paragraph.empty() ? "" : " ") + line;
    if (line == "Output") flush();
  }
  flush();
  return true;
}

// One line a member: its name and the first sentence of what it does.
inline void list(const std::vector<DocPage>& members, std::string_view prefix, std::ostream& out) {
  std::vector<std::string> names;
  std::size_t column = 0;
  for (const auto& page : members) {
    const auto at = page.title.find("::");
    names.push_back(page.title.substr(at + 2));
    column = std::max(column, std::min<std::size_t>(names.back().size(), 32));
  }
  for (std::size_t i = 0; i < members.size(); ++i) {
    std::string says;
    if (const auto text = pages::markdown(members[i], prefix)) says = summary(lines_of(*text));
    if (const auto stop = says.find(". "); stop != std::string::npos) says.resize(stop + 1);
    std::string line = "  " + names[i] + std::string(names[i].size() < column ? column - names[i].size() : 0, ' ') + "  " + says;
    if (line.size() > kWidth) {
      std::size_t cut = kWidth - 3;
      while (cut > 0 && (static_cast<unsigned char>(line[cut]) & 0xC0) == 0x80) --cut;  // not inside a character
      line.resize(cut);
      line += "...";
    }
    out << line << '\n';
  }
}

inline int show(const DocPage& page, std::string_view prefix, bool full, std::ostream& out) {
  std::string why;
  const auto text = pages::markdown(page, prefix, &why);
  out << page.title << "  -  " << page.url << "\n\n";
  if (!text) {
    std::cerr << "pluss doc: the page could not be read: " << why << ".\n";
    return 1;
  }
  if (!full && brief(lines_of(*text), out)) {
    out << "\nThe whole page: pluss doc \"" << page.title << "\" --full\n";
    return 0;
  }
  out << pages::terminal_text(*text);
  return 0;
}

// What to say when no page has the name: "did you mean" for a misspelling, the other types that have the method, the
// pages the words point to
// (the ranking pluss ask uses), and the pluss ask command to search further.
inline void suggest(const std::string& name, std::string_view prefix, std::ostream& out) {
  out << "pluss doc: no page is called '" << name << "'.\n";
  std::vector<std::string> shown;
  const auto group = [&](std::string_view heading, const std::vector<std::string>& titles, std::size_t limit) {
    std::size_t count = 0;
    for (const auto& title : titles) {
      if (count == limit) break;
      if (std::find(shown.begin(), shown.end(), title) != shown.end()) continue;
      if (count++ == 0) out << '\n' << heading << '\n';
      out << "  " << title << '\n';
      shown.push_back(title);
    }
  };
  const auto split = name.rfind("::");
  const std::string member = split == std::string::npos ? name : name.substr(split + 2);
  // A name alone that is near a type's name is most likely that type.
  std::vector<std::string> titles = split == std::string::npos ? pages::types_like(name) : std::vector<std::string>{};
  for (const auto& page : pages::search(name, 5)) titles.push_back(page.title);
  group("Did you mean:", titles, 5);
  bool misspelled = !shown.empty();
  if (split != std::string::npos) {
    titles.clear();
    for (const auto& page : pages::named("", member)) titles.push_back(page.title);
    group(member + " is a method of:", titles, 5);
    if (titles.empty() && !misspelled) {  // the method misspelled, on a type that does not have it
      // Only a name of about the same length is a misspelling: "average" inside "average_precision" is not.
      for (const auto& page : pages::search(member, 24)) {
        const auto at = page.title.rfind("::");
        if (at == std::string::npos) continue;
        const std::size_t length = page.title.size() - at - 2;
        if (length + 2 >= member.size() && member.size() + 2 >= length) titles.push_back(page.title);
      }
      group("Did you mean, on another type:", titles, 3);
      misspelled = !titles.empty();
    }
  }
  std::string words = name;
  for (std::size_t at = words.find("::"); at != std::string::npos; at = words.find("::")) words.replace(at, 2, " ");
  std::replace(words.begin(), words.end(), '_', ' ');
  pluss_cli::ask::SearchIndex index;
  if (!misspelled && index.load(std::filesystem::path(prefix) / "share/pluss/docs/ask-index.bin")) {  // a typo has no meaning
    titles.clear();
    for (const auto* page : index.rank(words, 4)) titles.push_back(page->title);
    group("Related:", titles, 3);
  }
  words.erase(std::remove(words.begin(), words.end(), '"'), words.end());
  out << "\nRead one with: pluss doc <name>\nOr search by what it does: pluss ask \"" << words << "\"\n";
}

inline int command(std::string_view prefix, const std::vector<std::string>& args) {
  bool full = false, link = false, open = false;
  std::string name;
  for (const auto& arg : args) {
    if (arg == "--full") full = true;
    else if (arg == "--link") link = true;
    else if (arg == "--open") open = true;
    else if (arg.starts_with("-")) {
      std::cerr << "pluss doc: unknown option '" << arg << "' (see: pluss help doc)\n";
      return 2;
    } else {
      name += (name.empty() ? "" : " ") + arg;
    }
  }
  if (name.empty()) {
    std::cerr << "usage: pluss doc <name> [--full] [--link | --open]   (see: pluss help doc)\n";
    return 2;
  }
  // "Series.sum", "Series::sum" and "series::sum()" are the same name.
  auto page = pages::find(name);
  if (!page) {
    if (name.ends_with("()")) name.resize(name.size() - 2);
    for (std::size_t at = name.find('.'); at != std::string::npos; at = name.find('.', at + 2)) name.replace(at, 1, "::");
    page = pages::find(name);
  }
  const auto split = name.rfind("::");
  std::vector<DocPage> several;
  if (!page) {
    several = split == std::string::npos ? pages::named("", name) : pages::named(name.substr(0, split), name.substr(split + 2));
    if (several.size() == 1) page = several.front();
  }

  // A type is shown as what it is and what it has.
  if (const auto held = pages::members(name); !held.empty() && !full && !link && !open) {
    std::cout << name << (page ? "  -  " + page->url : std::string()) << "\n\n";
    if (page) {
      if (const auto text = pages::markdown(*page, prefix)) {
        if (const std::string does = summary(lines_of(*text)); !does.empty()) { wrap(does, std::cout); std::cout << '\n'; }
      }
    }
    list(held, prefix, std::cout);
    std::cout << "\nOne of them: pluss doc " << held.front().title << '\n';
    return 0;
  }

  if (!page) {
    if (several.size() > 1) {
      std::cout << "Several pages are called '" << name << "':\n";
      for (const auto& each : several) std::cout << "  " << each.title << '\n';
      std::cout << "\nName one, for example: pluss doc " << several.front().title << '\n';
      return 1;
    }
    suggest(name, prefix, std::cerr);
    return 1;
  }

  if (link || open) {
    std::string why;
    const std::string file = pages::file_of(*page, prefix, &why);
    std::cout << page->title << '\n';
    if (file.empty()) std::cout << "  file: (not available: " << why << ")\n";
    else std::cout << "  file: " << file << ":1\n";  // most editors' terminals make this a link
    std::cout << "  web:  " << page->url << '\n';
    if (open && !pages::open_file(file)) {
      std::cerr << "pluss doc: the file could not be opened\n";
      return 1;
    }
    return 0;
  }
  return show(*page, prefix, full, std::cout);
}

}  // namespace pluss_cli::doc
