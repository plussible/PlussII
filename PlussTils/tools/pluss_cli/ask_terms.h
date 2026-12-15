// Turns documentation text and questions into comparable terms for pluss ask: names split into their words, endings
// removed, and the other words people use for an operation. Both sides go through the same functions.
#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace pluss_cli::ask {

// A light stemmer. It only has to give a word and its variants the same stem, not an English word.
inline std::string stem(std::string word) {
  const auto ends = [&](std::string_view tail) { return word.size() > tail.size() && std::string_view(word).ends_with(tail); };
  const auto cut = [&](std::size_t count) { word.resize(word.size() - count); };
  const auto undouble = [&] {
    const std::size_t n = word.size();
    if (n > 3 && word[n - 1] == word[n - 2] && std::string_view("bdgmnprt").find(word[n - 1]) != std::string_view::npos) cut(1);
  };
  if (word.size() >= 5 && ends("ies")) { cut(3); word += 'y'; }
  else if (word.size() >= 5 && (ends("ches") || ends("shes") || ends("sses") || ends("xes"))) cut(2);
  else if (word.size() >= 4 && ends("s") && !ends("ss") && !ends("us") && !ends("is")) cut(1);
  if (word.size() >= 6 && ends("ing")) { cut(3); undouble(); }
  else if (word.size() >= 5 && ends("ed") && !ends("eed")) { cut(2); undouble(); }
  if (word.size() >= 6 && ends("er")) { cut(2); undouble(); }
  if (word.size() >= 4 && ends("e")) cut(1);
  return word;
}

// Words that say nothing about which page is meant.
inline bool filler(std::string_view word) {
  static const std::unordered_set<std::string_view> words = {
      "a",    "all",  "an",   "and",   "are",   "as",    "at",     "be",    "between", "by",    "can",     "do",
      "does", "each", "every", "few", "for",  "from", "get",   "give",  "has",   "have",   "how",   "i",       "in",    "into",    "is",
      "it",   "its",  "me",   "my",    "need",  "of",    "on",     "one",   "or",      "over",  "please",  "pluss",
      "plussii", "so", "some", "that", "the",   "their", "them",   "then",  "there",   "these", "this",    "to",
      "use",  "using", "want", "way",  "we",    "what",  "when",   "where", "whether", "which", "whose",   "with",
      "work", "you",  "your"};
  return words.count(word) != 0;
}

// The parts of one identifier: "fill_gaps" -> fill, gaps; "DirectStepModel" -> direct, step, model; and the common
// joined prefixes of array method names: "movmean" -> mov, mean; "isinf" -> is, inf. `known` says whether what follows
// a prefix is a word of its own, so that "cumin" or "argon" stays whole.
template <class Known>
std::vector<std::string> identifier_parts(std::string_view identifier, const Known& known) {
  std::vector<std::string> parts;
  std::string part;
  const auto flush = [&] {
    if (!part.empty()) parts.push_back(std::move(part));
    part.clear();
  };
  for (std::size_t i = 0; i < identifier.size(); ++i) {
    const unsigned char ch = identifier[i];
    if (!std::isalnum(ch)) { flush(); continue; }
    if (std::isupper(ch) && !part.empty() &&
        (std::islower(static_cast<unsigned char>(identifier[i - 1])) ||
         (i + 1 < identifier.size() && std::islower(static_cast<unsigned char>(identifier[i + 1]))))) flush();
    part += static_cast<char>(std::tolower(ch));
  }
  flush();
  std::vector<std::string> out;
  for (auto& word : parts) {
    static constexpr std::string_view prefixes[] = {"drop", "fill", "from", "load", "save", "mov", "cum", "nan", "arg", "is"};
    // An ending is not a second word: "moving" and "loaded" stay whole.
    static const std::unordered_set<std::string_view> endings = {"able", "ed", "ent", "er", "ers", "ing", "ings", "ion", "ions", "ment"};
    bool split = false;
    for (const auto prefix : prefixes) {
      if (word.size() < prefix.size() + 2 || !std::string_view(word).starts_with(prefix)) continue;
      const std::string rest = word.substr(prefix.size());
      if (endings.count(rest) != 0 || !known(rest)) continue;
      out.emplace_back(prefix);
      out.push_back(rest);
      split = true;
      break;
    }
    if (!split && word.size() >= 7 && word.ends_with("plot") && known(word.substr(0, word.size() - 4))) {
      out.push_back(word.substr(0, word.size() - 4));  // histplot, boxplot, scatterplot
      out.emplace_back("plot");
      split = true;
    }
    if (!split) {
      const std::size_t digit = word.find_first_of("0123456789");  // garch11 -> garch
      if (digit != std::string::npos && digit >= 3 && word.find_first_not_of("0123456789", digit) == std::string::npos &&
          known(word.substr(0, digit))) word.resize(digit);
    }
    if (!split) out.push_back(std::move(word));
  }
  return out;
}

// Other words for the same idea, one group a line: a question's word also looks for the rest of its groups. These are
// the general words of arrays, tables and plots; a page's own words are always preferred to them.
inline const std::unordered_map<std::string, std::vector<std::string>>& synonyms() {
  static const std::unordered_map<std::string, std::vector<std::string>> table = [] {
    const std::vector<std::vector<std::string_view>> groups = {
        {"mean", "average"},
        {"mov", "moving", "rolling", "sliding", "window"},
        {"cum", "cumulative", "running"},
        {"sum", "total"},
        {"max", "maximum", "largest", "biggest", "highest", "greatest"},
        {"min", "minimum", "smallest", "lowest"},
        {"top", "topk", "largest", "biggest"},
        {"arg", "position", "index", "location"},
        {"unique", "distinct"},
        {"drop", "remove", "delete", "discard", "exclude"},
        {"null", "missing", "blank"},
        {"nan", "missing"},
        {"fill", "replace", "impute"},
        {"clamp", "clip", "limit", "bound"},
        {"quantile", "percentile"},
        {"std", "deviation"},
        {"var", "variance"},
        {"diff", "difference"},
        {"sort", "order", "arrange"},
        {"merge", "join", "combine"},
        {"load", "read", "import"},
        {"save", "write", "export", "store"},
        {"reshape", "shape"},
        {"transpose", "swap"},
        {"inf", "infinite", "infinity"},
        {"describe", "summary", "statistics"},
        {"prod", "product", "multiply"},
        {"group", "grouped"},
        {"plot", "draw", "chart", "graph"},
        {"lag", "shift", "delay"},
        {"count", "number"},
        {"create", "make", "construct", "build"},
        {"log", "logarithm"},
        {"exp", "exponential"},
        {"abs", "absolute"},
        {"sqrt", "root"},
        {"concat", "concatenate", "append"},
        {"configure", "options", "settings"},
        {"summarize", "summary"},
        {"parallel", "concurrent", "threads"},
        // PlussII calls a table's rows cases and its columns features.
        {"row", "case"},
        {"column", "feature"},
        // Names are often the short form of a programmer's word.
        {"bool", "boolean"},
        {"int", "integer"},
        {"str", "string"},
        {"dir", "directory", "folder"},
        {"param", "parameter", "params"},
        {"env", "environment"},
        {"config", "configuration"},
        {"info", "information"},
        {"init", "initialize"},
        {"len", "length"},
        {"avg", "average"},
        {"sim", "simulate", "simulation"},
        {"gen", "generate"},
        {"pick", "select", "choose"},
        {"consecutive", "adjacent", "successive", "neighbour"},
        {"dim", "dimension", "axis", "axes"},
        {"head", "first"},
        {"tail", "last"},
        {"hist", "histogram"},
        {"auto", "automatic", "automatically"},
        {"corr", "correlation"},
        {"cat", "concat", "concatenate", "join"},
        {"gt", "greater"},
        {"lt", "less"},
    };
    std::unordered_map<std::string, std::vector<std::string>> out;
    for (const auto& group : groups) {
      for (const auto word : group) {
        const std::string key = stem(std::string(word));
        auto& others = out[key];
        for (const auto other : group) {
          const std::string value = stem(std::string(other));
          if (value != key && std::find(others.begin(), others.end(), value) == others.end()) others.push_back(value);
        }
      }
    }
    return out;
  }();
  return table;
}

// Everyday phrases that name one operation, which no single word of them says.
struct Idiom { std::string_view said, means; };
inline constexpr Idiom kIdioms[] = {
    {"add up", "sum"},           {"round down", "floor"},       {"round up", "ceil"},
    {"evenly spaced", "linspace"}, {"identity matrix", "eye"},  {"random normal", "randn"},
    {"on top of", "stack"},      {"rows and columns", "shape"}, {"another dtype", "to"},
    {"remainder", "fmod"},       {"to a power", "pow"},         {"count missing", "count_kinds"},
    {"count null", "count_kinds"}, {"change dtype", "to"},     {"convert dtype", "to"},
};

// Whether a question says an idiom: its words in order, each no more than two words after the one before, so that
// "round a Series down" says "round down".
inline bool says(const std::vector<std::string>& spoken, std::string_view idiom) {
  std::vector<std::string_view> parts;
  for (std::size_t from = 0; from < idiom.size();) {
    const std::size_t to = std::min(idiom.find(' ', from), idiom.size());
    parts.push_back(idiom.substr(from, to - from));
    from = to + 1;
  }
  for (std::size_t start = 0; start < spoken.size(); ++start) {
    if (spoken[start] != parts.front()) continue;
    std::size_t at = start, part = 1;
    for (std::size_t next = start + 1; part < parts.size() && next < spoken.size() && next <= at + 3; ++next) {
      if (spoken[next] == parts[part]) { at = next; ++part; }
    }
    if (part == parts.size()) return true;
  }
  return false;
}

// The number of single-letter changes, additions, removals or swaps of neighbours between two words, stopping past `limit`.
inline int edit_distance(std::string_view a, std::string_view b, int limit) {
  if (a.size() > b.size() + limit || b.size() > a.size() + limit) return limit + 1;
  std::vector<int> two(b.size() + 1), previous(b.size() + 1), current(b.size() + 1);
  for (std::size_t j = 0; j <= b.size(); ++j) previous[j] = static_cast<int>(j);
  for (std::size_t i = 1; i <= a.size(); ++i) {
    current[0] = static_cast<int>(i);
    for (std::size_t j = 1; j <= b.size(); ++j) {
      current[j] = std::min({current[j - 1] + 1, previous[j] + 1, previous[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1)});
      if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1]) current[j] = std::min(current[j], two[j - 2] + 1);
    }
    two.swap(previous);
    previous.swap(current);
  }
  return previous.back();
}

}  // namespace pluss_cli::ask
