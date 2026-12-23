#pragma once

#include "cmake_file_api.h"
#include "ask_clean.h"
#include "ask_search.h"

#include <iostream>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace pluss_cli::ask {

inline std::string file_text(const fs::path& file) {
  std::ifstream in(file, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
inline std::optional<Json> json_file(const fs::path& file) { return JsonReader(file_text(file)).parse(); }
inline std::string value(const Json& object, std::string_view key) {
  const Json* field = object.get(key);
  return field ? field->text() : std::string{};
}
inline bool documented(const SearchIndex& index, const Json& rule) {
  const Page* page = index.page(value(rule, "slug"));
  return page && !value(rule, "signature").empty() &&
         page->signatures.find(value(rule, "signature")) != std::string::npos;
}
inline std::string cpp_quote(std::string_view text) {
  std::string out = "\"";
  for (unsigned char c : text) {
    if (c == '\\' || c == '"') { out += '\\'; out += static_cast<char>(c); }
    else if (c == '\n') out += "\\n";
    else out += static_cast<char>(c);
  }
  return out + '"';
}

struct Program { std::string code; std::vector<std::string> sources; };

inline bool accepts(const std::string& actual, const std::string& expected) {
  return actual == expected || (expected == "SeriesAny" && (actual == "Series1D" || actual == "SeriesScalar"));
}

// The words of a request, read before it is matched: question frames dropped from its start and other words for the same
// thing, as listed in ask_vocabulary.json. A request is left as it is when the file is missing.
inline std::string normalize_request(const fs::path& prefix, std::string question) {
  const auto vocabulary = json_file(prefix / "share/pluss/docs/ask_vocabulary.json");
  if (!vocabulary || !vocabulary->get("version") || vocabulary->get("version")->scalar != "1") return question;
  while (!question.empty() && (question.back() == ' ' || question.back() == '.' || question.back() == '?' || question.back() == '!')) question.pop_back();
  try {
    if (const Json* frames = vocabulary->get("frames"))
      for (const Json& frame : frames->array) {
        const std::regex pattern(frame.text(), std::regex::icase);
        std::smatch hit;
        if (std::regex_search(question, hit, pattern) && hit.position() == 0 && hit.length() > 0) question.erase(0, hit.length());
      }
    if (const Json* synonyms = vocabulary->get("synonyms"))
      for (const Json& pair : synonyms->array) {
        if (pair.array.size() != 2) continue;
        question = std::regex_replace(question, std::regex(pair.array[0].text(), std::regex::icase), pair.array[1].text());
      }
  } catch (const std::regex_error&) { return question; }
  return question;
}

// A formula written in x (or y) as C++ over Series: numbers, the variable, + - * / ^, parentheses and a few functions. Anything
// else is refused, so only text that is plainly a formula reaches the generated program.
class FormulaText {
 public:
  FormulaText(std::string text, std::string variable) : text_(std::move(text)), variable_(std::move(variable)) {}
  std::optional<std::string> code() {
    auto value = expression();
    skip();
    if (!value || at_ != text_.size() || !ok_) return std::nullopt;
    return value;
  }

 private:
  void skip() { while (at_ < text_.size() && text_[at_] == ' ') ++at_; }
  bool take(char c) { skip(); if (at_ < text_.size() && text_[at_] == c) { ++at_; return true; } return false; }
  std::optional<std::string> expression() {
    auto left = term();
    while (left && ok_) {
      skip();
      if (take('+')) { auto right = term(); if (!right) return std::nullopt; left = "(" + *left + " + " + *right + ")"; }
      else if (take('-')) { auto right = term(); if (!right) return std::nullopt; left = "(" + *left + " - " + *right + ")"; }
      else break;
    }
    return left;
  }
  bool starts_atom() {
    skip();
    return at_ < text_.size() && (std::isdigit(static_cast<unsigned char>(text_[at_])) || text_[at_] == '.' || text_[at_] == '(' ||
                                  std::isalpha(static_cast<unsigned char>(text_[at_])));
  }
  std::optional<std::string> term() {
    auto left = unary();
    while (left && ok_) {
      skip();
      if (take('*')) { auto right = unary(); if (!right) return std::nullopt; left = "(" + *left + " * " + *right + ")"; }
      else if (take('/')) { auto right = unary(); if (!right) return std::nullopt; left = "(" + *left + " / " + *right + ")"; }
      else if (starts_atom()) { auto right = unary(); if (!right) return std::nullopt; left = "(" + *left + " * " + *right + ")"; }  // 2x
      else break;
    }
    return left;
  }
  std::optional<std::string> unary() {
    if (take('-')) { auto inner = unary(); if (!inner) return std::nullopt; return "(lit(0.0) - " + *inner + ")"; }
    return power();
  }
  std::optional<std::string> power() {
    auto base = atom();
    if (!base) return std::nullopt;
    if (take('^')) { auto exponent = unary(); if (!exponent) return std::nullopt; return base->substr(0, 0) + "(" + *base + ").pow(" + *exponent + ")"; }
    return base;
  }
  std::optional<std::string> atom() {
    skip();
    if (++depth_ > 24) { ok_ = false; return std::nullopt; }
    struct Leave { int& d; ~Leave() { --d; } } leave{depth_};
    if (at_ >= text_.size()) return std::nullopt;
    if (take('(')) { auto inner = expression(); if (!inner || !take(')')) return std::nullopt; return inner; }
    if (std::isdigit(static_cast<unsigned char>(text_[at_])) || text_[at_] == '.') {
      const std::size_t first = at_;
      while (at_ < text_.size() && (std::isdigit(static_cast<unsigned char>(text_[at_])) || text_[at_] == '.')) ++at_;
      std::string number = text_.substr(first, at_ - first);
      if (std::count(number.begin(), number.end(), '.') > 1 || number == ".") return std::nullopt;
      if (number.find('.') == std::string::npos) number += ".0";
      return "lit(" + number + ")";
    }
    if (!std::isalpha(static_cast<unsigned char>(text_[at_]))) return std::nullopt;
    const std::size_t first = at_;
    while (at_ < text_.size() && std::isalpha(static_cast<unsigned char>(text_[at_]))) ++at_;
    const std::string word = text_.substr(first, at_ - first);
    if (word == variable_) return word;
    if (word == "pi") return std::string("lit(3.14159265358979323846)");
    static const std::set<std::string> functions = {"sin", "cos", "tan", "exp", "log", "sqrt", "abs", "tanh"};
    if (!functions.count(word) || !take('(')) return std::nullopt;
    auto inner = expression();
    if (!inner || !take(')')) return std::nullopt;
    return "(" + *inner + ")." + word + "()";
  }
  std::string text_, variable_;
  std::size_t at_ = 0;
  int depth_ = 0;
  bool ok_ = true;
};

// Linear equations such as "3x + 2y = 7 and x - y = 1": the coefficient rows and the right-hand sides, with the unknowns in
// alphabetical order. As many equations as unknowns, at most six.
inline std::optional<std::pair<std::string, std::string>> linear_system(const std::string& text) {
  std::vector<std::string> equations;
  {
    std::string current;
    for (std::size_t i = 0; i <= text.size(); ++i) {
      const bool end = i == text.size();
      const bool split = !end && (text[i] == ',' || text[i] == ';');
      const bool word = !end && text.compare(i, 5, " and ") == 0;
      if (end || split || word) { if (!current.empty()) equations.push_back(current); current.clear(); if (word) i += 4; }
      else current += text[i];
    }
  }
  if (equations.empty() || equations.size() > 6) return std::nullopt;
  std::set<char> unknowns;
  struct Side { std::map<char, double> coefficient; double constant = 0.0; };
  std::vector<std::pair<Side, Side>> parsed;
  const auto side = [&](const std::string& part) -> std::optional<Side> {
    Side out;
    std::string t;
    for (char c : part) if (c != ' ') t += c;
    std::size_t at = 0;
    if (t.empty()) return std::nullopt;
    while (at < t.size()) {
      double sign = 1.0;
      if (t[at] == '+' || t[at] == '-') { sign = t[at] == '-' ? -1.0 : 1.0; ++at; }
      const std::size_t first = at;
      while (at < t.size() && (std::isdigit(static_cast<unsigned char>(t[at])) || t[at] == '.')) ++at;
      const bool has_number = at > first;
      double amount = 1.0;
      if (has_number) { char* stop = nullptr; const std::string digits = t.substr(first, at - first); amount = std::strtod(digits.c_str(), &stop); if (*stop) return std::nullopt; }
      if (at < t.size() && t[at] == '*') ++at;
      if (at < t.size() && std::isalpha(static_cast<unsigned char>(t[at]))) {
        out.coefficient[t[at]] += sign * amount; unknowns.insert(t[at]); ++at;
      } else if (has_number) out.constant += sign * amount;
      else return std::nullopt;
    }
    return out;
  };
  for (const auto& equation : equations) {
    const auto equals = equation.find('=');
    if (equals == std::string::npos || equation.find('=', equals + 1) != std::string::npos) return std::nullopt;
    const auto left = side(equation.substr(0, equals)), right = side(equation.substr(equals + 1));
    if (!left || !right) return std::nullopt;
    parsed.emplace_back(*left, *right);
  }
  if (unknowns.size() != equations.size()) return std::nullopt;
  std::string rows, rhs;
  const auto show = [](double v) { std::ostringstream o; o << v; std::string t = o.str(); if (t.find_first_of(".eE") == std::string::npos) t += ".0"; return t; };
  for (std::size_t r = 0; r < parsed.size(); ++r) {
    std::string row;
    for (char name : unknowns) {
      const double left = parsed[r].first.coefficient.count(name) ? parsed[r].first.coefficient.at(name) : 0.0;
      const double right = parsed[r].second.coefficient.count(name) ? parsed[r].second.coefficient.at(name) : 0.0;
      row += (row.empty() ? "" : ", ") + show(left - right);
    }
    rows += (rows.empty() ? "" : ", ") + std::string("{") + row + "}";
    rhs += (rhs.empty() ? "" : ", ") + show(parsed[r].second.constant - parsed[r].first.constant);
  }
  return std::make_pair(rows, rhs);
}

// The slot grammar: a request is the data it names (lists, numbers) plus words, and a rule lists the words that make up its
// operation. A rule matches when every word of the request is accounted for by the rule's phrases, by its choices (such as
// ascending or descending), or by the small set of words that only frame a request. The order of the words does not matter,
// and one word the rule does not know declines the request, so a rule never answers a question it has not fully read.
struct BagHit { std::vector<std::string> numbers, files, columns, formulas, numbers_first; bool equation = false; std::map<std::string, std::string> chosen; };

inline std::optional<BagHit> bag_match(const Json& bag, const std::string& text, std::size_t lists, std::size_t matrices, bool points) {
  static const std::string num = R"([+-]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[eE][+-]?[0-9]+)?)";
  static const std::regex number("^" + num + "$");
  const auto wanted = [&](const char* field) -> std::size_t { const Json* f = bag.get(field); return f ? static_cast<std::size_t>(std::strtoul(f->scalar.c_str(), nullptr, 10)) : 0; };
  if (wanted("lists") != lists || wanted("matrices") != matrices || (wanted("points") != 0) != points) return std::nullopt;
  const bool integers = bag.get("integers") && bag.get("integers")->scalar == "true";
  // numbers named by a keyword ("spot 50", "volatility 20%") are taken out wherever they stand, so their order does not matter
  std::string work = text;
  BagHit named_hit;
  if (const Json* named = bag.get("named"))
    for (const Json& key : named->array) {
      const std::regex find("(^|[^a-zA-Z0-9_])" + key.text() + R"((?:\s+(?:of|is|at|equals|equal to))?\s*[:=]?\s*()" + num + R"()(\s*%)?)", std::regex::icase);
      std::smatch hit;
      if (!std::regex_search(work, hit, find)) return std::nullopt;
      std::string got = hit[2].str();
      if (hit[3].matched) { std::ostringstream fraction; fraction << std::setprecision(15) << std::strtod(got.c_str(), nullptr) / 100.0; got = fraction.str(); }
      if (got.find_first_of(".eE") == std::string::npos) got += ".0";
      named_hit.chosen[key.text()] = got;
      work.replace(hit.position() + hit[1].length(), hit.length() - hit[1].length(), " ");
    }
  // a differential equation "dy/dt = f(y)" with its starting value "y(0) = a" and the end time: the three are taken out, the rest are words
  if (bag.get("ode") && bag.get("ode")->scalar == "true") {
    static const std::regex rate(R"((?:d\s*y\s*/\s*d\s*t|y')\s*=\s*([^,;]*?)(?=\s*(?:,|;|\bwith\b|\band\b|\bstarting\b|\bwhere\b|\bsubject\b|\binitial\b|\bgiven\b|\by\s*\(\s*0\s*\)|$)))", std::regex::icase);
    std::smatch hit;
    if (!std::regex_search(work, hit, rate)) return std::nullopt;
    const auto code = FormulaText(hit[1].str(), "y").code();
    if (!code) return std::nullopt;
    named_hit.formulas.push_back(*code);
    work.replace(hit.position(), hit.length(), " ");
    static const std::regex start(R"(\by\s*\(\s*0\s*\)\s*=\s*()" + num + R"())", std::regex::icase);
    if (!std::regex_search(work, hit, start)) return std::nullopt;
    std::string first = hit[1].str();
    if (first.find_first_of(".eE") == std::string::npos) first += ".0";
    work.replace(hit.position(), hit.length(), " ");
    static const std::regex finish(R"((?:(?:up\s+to|until|to|through|for|at|after)\s+(?:t\s*=?\s*)?|\bt\s*=\s*|\b(?:end(?:ing)?|final|stop(?:ping)?)\s+time\s*(?:=|is|of|at)?\s*)()" + num + R"())", std::regex::icase);
    std::smatch last;
    bool found = false;
    for (auto it = std::sregex_iterator(work.begin(), work.end(), finish); it != std::sregex_iterator(); ++it) { last = *it; found = true; }
    if (!found) return std::nullopt;
    std::string end = last[1].str();
    if (end.find_first_of(".eE") == std::string::npos) end += ".0";
    work.replace(last.position(), last.length(), " ");
    work = std::regex_replace(work, std::regex(R"(\bt\b)"), " ");
    named_hit.numbers_first = {first, end};
  }
  // a formula such as "x^2 - 9" or "x^2 = 16" is a run of words made only of the variable, numbers, operators and the known functions
  const std::size_t formula_runs = bag.get("formula") ? static_cast<std::size_t>(std::strtoul(bag.get("formula")->scalar.c_str(), nullptr, 10)) : 0;
  if (formula_runs) {
    const std::string variable = value(bag, "variable").empty() ? "x" : value(bag, "variable");
    struct Word { std::size_t begin, end; std::string text; bool formula; bool brk; };
    std::vector<Word> words;
    for (std::size_t i = 0; i < work.size();) {
      while (i < work.size() && std::isspace(static_cast<unsigned char>(work[i]))) ++i;
      std::size_t j = i;
      while (j < work.size() && !std::isspace(static_cast<unsigned char>(work[j]))) ++j;
      if (j > i) {
        std::string text = work.substr(i, j - i);
        std::size_t end = j;
        while (!text.empty() && (text.back() == ',' || text.back() == ';' || text.back() == ':' || text.back() == '?' || text.back() == '!')) { text.pop_back(); --end; }
        words.push_back({i, end, text, false, end != j});
      }
      i = j;
    }
    for (auto& word : words) {
      std::string rest = word.text;
      if (rest.empty() || rest[0] == '#') continue;
      static const std::regex functions(R"((?:sin|cos|tan|exp|log|sqrt|abs|tanh)\()");
      rest = std::regex_replace(rest, functions, "(");
      for (std::size_t at; (at = rest.find("pi")) != std::string::npos;) rest.erase(at, 2);
      std::string cleaned;
      for (char c : rest) if (c != variable[0]) cleaned += c;
      word.formula = !cleaned.empty() || rest.size() < word.text.size() || word.text == variable;
      for (char c : cleaned) if (std::string("0123456789.+-*/^()=").find(c) == std::string::npos) word.formula = false;
      if (word.text == "-" || word.text == "+") word.formula = true;
    }
    struct Run { std::size_t first, last; bool real; };
    std::vector<Run> runs;
    for (std::size_t i = 0; i < words.size();) {
      if (!words[i].formula) { ++i; continue; }
      std::size_t j = i;
      while (j + 1 < words.size() && words[j + 1].formula && !words[j].brk) ++j;
      std::string joined;
      for (std::size_t k = i; k <= j; ++k) joined += words[k].text + (k < j ? " " : "");
      const bool real = joined.find(variable) != std::string::npos || joined.find('^') != std::string::npos || joined.find('(') != std::string::npos;
      if (real) runs.push_back({i, j, true});
      i = j + 1;
    }
    std::vector<Run> kept;
    for (const auto& run : runs) {
      std::string joined;
      for (std::size_t k = run.first; k <= run.last; ++k) joined += words[k].text + (k < run.last ? " " : "");
      if (joined != variable) kept.push_back(run);  // "for x": the bare variable names the unknown and is not a formula
    }
    if (kept.size() != formula_runs) return std::nullopt;
    std::string rebuilt;
    std::size_t at = 0;
    std::vector<std::pair<std::size_t, std::size_t>> spans;
    for (const auto& run : runs) spans.emplace_back(words[run.first].begin, words[run.last].end);
    std::size_t kept_at = 0;
    for (std::size_t r = 0; r < runs.size(); ++r) {
      rebuilt += work.substr(at, spans[r].first - at);
      at = spans[r].second;
      const bool is_kept = kept_at < kept.size() && kept[kept_at].first == runs[r].first;
      if (!is_kept) { rebuilt += " "; continue; }
      ++kept_at;
      std::string got = work.substr(spans[r].first, spans[r].second - spans[r].first);
      const auto equals = got.find('=');
      if (equals != std::string::npos) {
        if (got.find('=', equals + 1) != std::string::npos) return std::nullopt;
        got = "(" + got.substr(0, equals) + ") - (" + got.substr(equals + 1) + ")";
        named_hit.equation = true;
      }
      const auto code = FormulaText(got, variable).code();
      if (!code) return std::nullopt;
      named_hit.formulas.push_back(*code);
      rebuilt += " #e ";
    }
    work = rebuilt + work.substr(at);
  }
  if (bag.get("equation") && bag.get("equation")->scalar == "true" && !named_hit.equation) return std::nullopt;
  // tokens: words, the placeholders #l #m #p, numbers
  std::vector<std::string> tokens, original;
  {
    std::string word;
    const auto flush = [&] {
      while (!word.empty() && (word.back() == '.' || word.back() == '-' || word.back() == '+' || word.back() == '\'')) word.pop_back();
      std::string low;
      for (unsigned char ch : word) low += static_cast<char>(std::tolower(ch));
      if (!word.empty() && word != "-" && word != "+" && low != "the" && low != "a" && low != "an") { tokens.push_back(low); original.push_back(word); }
      word.clear();
    };
    for (std::size_t i = 0; i < work.size(); ++i) {
      const unsigned char c = static_cast<unsigned char>(work[i]);
      if (c == '#' && i + 1 < work.size()) { flush(); tokens.push_back(work.substr(i, 2)); ++i; }
      else if (std::isalnum(c) || c == '_' || c == '.' || c == '/' || c == '\'' || ((c == '-' || c == '+') && (word.empty() || !std::isalpha(static_cast<unsigned char>(word.back()))))) word += static_cast<char>(c);
      else flush();
    }
    flush();
  }
  static const std::set<std::string> framing = {"the", "a", "an", "of", "in", "on", "to", "for", "from", "is", "are", "was", "were", "be", "what", "what's", "whats", "which", "that", "this", "these", "those", "it", "its", "me", "my", "please", "can", "could", "would", "you", "i", "give", "show", "tell", "compute", "calculate", "find", "get", "print", "return", "write", "make", "create", "program", "code", "script", "do", "does", "and", "then", "with", "using", "by", "as", "list", "array", "vector", "series", "values", "value", "numbers", "number", "elements", "element", "entries", "entry", "items", "item", "each", "every", "all", "data", "given"};
  std::vector<bool> covered(tokens.size(), false);
  std::vector<std::string> numbers;
  for (std::size_t i = 0; i < tokens.size(); ++i) {
    if (tokens[i][0] == '#' || std::regex_match(tokens[i], number)) covered[i] = true;
    if (tokens[i][0] != '#' && std::regex_match(tokens[i], number)) {
      std::string got = tokens[i];
      if (integers) { if (got.find_first_of(".eE") != std::string::npos || got[0] == '-' || got[0] == '+') return std::nullopt; }
      else if (got.find('.') == std::string::npos && got.find_first_of("eE") == std::string::npos) got += ".0";
      numbers.push_back(got);
    }
  }
  if (numbers.size() != wanted("numbers")) return std::nullopt;
  std::vector<std::string> files;
  for (std::size_t i = 0; i < tokens.size(); ++i)
    if (tokens[i].size() > 4 && tokens[i].compare(tokens[i].size() - 4, 4, ".csv") == 0) { files.push_back(original[i]); covered[i] = true; }
  if (files.size() != wanted("files")) return std::nullopt;
  const auto phrase_at = [&](const std::string& phrase, std::size_t start) {
    std::stringstream words(phrase);
    std::string w;
    std::size_t at = start;
    while (words >> w) { if (w == "the" || w == "a" || w == "an") continue; if (at >= tokens.size() || tokens[at] != w) return std::size_t{0}; ++at; }
    return at - start;
  };
  const auto find_phrase = [&](const std::string& phrase) {  // marks every place the phrase stands and says whether it stands anywhere
    bool any = false;
    for (std::size_t i = 0; i < tokens.size(); ++i)
      if (const auto n = phrase_at(phrase, i)) { any = true; for (std::size_t k = 0; k < n; ++k) covered[i + k] = true; }
    return any;
  };
  if (const Json* required = bag.get("required"))
    for (const Json& group : required->array) {
      bool met = false;
      for (const Json& phrase : group.array) met |= find_phrase(phrase.text());
      if (!met) return std::nullopt;
    }
  BagHit hit = named_hit;
  hit.numbers = named_hit.numbers_first;
  hit.numbers.insert(hit.numbers.end(), numbers.begin(), numbers.end());
  if (const Json* choices = bag.get("choices"))
    for (const auto& [name, spec] : choices->object) {
      std::string picked;
      if (const Json* values = spec.get("values"))
        for (const auto& [code, phrases] : values->object) {
          bool here = false;
          for (const Json& phrase : phrases.array) here |= find_phrase(phrase.text());
          if (here) { if (!picked.empty() && picked != code) return std::nullopt; picked = code; }
        }
      if (picked.empty()) picked = value(spec, "default");
      if (picked.empty()) return std::nullopt;
      hit.chosen[name] = picked;
    }
  if (const Json* accepted = bag.get("accepted"))
    for (const Json& phrase : accepted->array) find_phrase(phrase.text());
  hit.files = files;
  std::vector<std::size_t> key_at;  // the word after "per", "by", "for each": the column the rows are grouped by
  if (const Json* markers = bag.get("key_after"))
    for (const Json& marker : markers->array) {
      std::stringstream words(marker.text());
      std::string w;
      std::vector<std::string> parts;
      while (words >> w) parts.push_back(w);
      for (std::size_t i = 0; i + parts.size() < tokens.size(); ++i) {
        bool here = true;
        for (std::size_t k = 0; k < parts.size() && here; ++k) here = tokens[i + k] == parts[k];
        if (!here) continue;
        for (std::size_t k = 0; k < parts.size(); ++k) covered[i + k] = true;
        key_at.push_back(i + parts.size());
      }
    }
  std::vector<std::string> leftover;
  std::string key;
  for (std::size_t i = 0; i < tokens.size(); ++i) {
    if (covered[i] && std::find(key_at.begin(), key_at.end(), i) == key_at.end()) continue;
    if (!framing.count(tokens[i]) || std::find(key_at.begin(), key_at.end(), i) != key_at.end()) {
      if (tokens[i][0] == '#') continue;
      if (std::find(key_at.begin(), key_at.end(), i) != key_at.end()) { if (!key.empty()) return std::nullopt; key = original[i]; }
      else leftover.push_back(original[i]);
    }
  }
  if (bag.get("key_required") && bag.get("key_required")->scalar == "true" && key.empty()) return std::nullopt;
  if (!key.empty()) leftover.push_back(key);
  if (leftover.size() != wanted("columns")) return std::nullopt;
  for (const auto& name : leftover) if (!std::isalpha(static_cast<unsigned char>(name[0])) && name[0] != '_') return std::nullopt;
  hit.columns = leftover;
  return hit;
}

// Whole-sentence Series requests (sort, differences, dot product, solve a linear system, ...): series_patterns.json holds, for
// each, the words it is recognised by and the lines it writes. A request that does not match one of them completely is left to
// the chain composer.
inline std::optional<Program> compose_series_pattern(const fs::path& prefix, const SearchIndex& index, std::string question) {
  const auto patterns = json_file(prefix / "share/pluss/docs/series_patterns.json");
  if (!patterns || !patterns->get("version") || patterns->get("version")->scalar != "1") return std::nullopt;
  const Json* rules = patterns->get("patterns");
  if (!rules || rules->kind != Json::Kind::Array) return std::nullopt;
  static const std::string num = R"([+-]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[eE][+-]?[0-9]+)?)";
  static const std::regex number("^" + num + "$");
  const auto numbers_of = [&](const std::string& raw) -> std::optional<std::vector<std::string>> {
    std::vector<std::string> numbers;
    std::stringstream input(raw);
    std::string part;
    while (std::getline(input, part, ',')) {
      const auto first = part.find_first_not_of(" \t"), last = part.find_last_not_of(" \t");
      if (first == std::string::npos) return std::nullopt;
      part = part.substr(first, last - first + 1);
      if (!std::regex_match(part, number) || numbers.size() == 128) return std::nullopt;
      if (part.find('.') == std::string::npos && part.find_first_of("eE") == std::string::npos) part += ".0";
      numbers.push_back(part);
    }
    if (numbers.empty()) return std::nullopt;
    return numbers;
  };
  const auto joined = [](const std::vector<std::string>& values) {
    std::string out;
    for (std::size_t i = 0; i < values.size(); ++i) out += (i ? ", " : "") + values[i];
    return out;
  };
  // a matrix [[..], [..]] and a run of points (x, y), (x, y) are set apart first; what is left is plain lists
  std::vector<std::string> matrices;
  {
    static const std::regex whole(R"(\[\s*\[[^\[\]]*\](?:\s*,\s*\[[^\[\]]*\])*\s*\])");
    std::smatch hit;
    while (std::regex_search(question, hit, whole)) {
      static const std::regex row(R"(\[([^\[\]]*)\])");
      const std::string text = hit.str().substr(1, hit.str().size() - 2);
      std::string rows;
      std::size_t width = 0;
      for (auto it = std::sregex_iterator(text.begin(), text.end(), row); it != std::sregex_iterator(); ++it) {
        const auto values = numbers_of((*it)[1].str());
        if (!values || (width && values->size() != width) || matrices.size() == 4) return std::nullopt;
        width = values->size();
        rows += (rows.empty() ? "" : ", ") + std::string("{") + joined(*values) + "}";
      }
      matrices.push_back(rows);
      question.replace(hit.position(), hit.length(), "#m");
    }
  }
  std::string xs, ys;
  {
    static const std::regex pair(R"(\(\s*()" + num + R"()\s*,\s*()" + num + R"()\s*\))");
    static const std::regex run(R"((?:\(\s*)" + num + R"(\s*,\s*)" + num + R"(\s*\)\s*(?:,|and)?\s*){2,})");
    std::smatch hit;
    if (std::regex_search(question, hit, run)) {
      const std::string text = hit.str();
      std::vector<std::string> first, second;
      for (auto it = std::sregex_iterator(text.begin(), text.end(), pair); it != std::sregex_iterator(); ++it) {
        const auto x = numbers_of((*it)[1].str()), y = numbers_of((*it)[2].str());
        if (!x || !y) return std::nullopt;
        first.push_back((*x)[0]); second.push_back((*y)[0]);
      }
      xs = joined(first); ys = joined(second);
      question.replace(hit.position(), hit.length(), "#p");
    }
  }
  std::vector<std::vector<std::string>> lists;
  for (std::size_t open; (open = question.find('[')) != std::string::npos;) {
    const auto close = question.find(']', open);
    if (close == std::string::npos || lists.size() == 2) return std::nullopt;
    const auto numbers = numbers_of(question.substr(open + 1, close - open - 1));
    if (!numbers) return std::nullopt;
    lists.push_back(*numbers);
    question.replace(open, close - open + 1, "#l");
  }
  std::string text = lower(question);
  while (!text.empty() && (text.back() == '.' || text.back() == '?' || text.back() == '!' || text.back() == ' ')) text.pop_back();
  while (!text.empty() && text.front() == ' ') text.erase(text.begin());
  const auto swap_in = [](std::string& where, const std::string& token, const std::string& with) {
    for (std::size_t at = 0; (at = where.find(token, at)) != std::string::npos; at += with.size()) where.replace(at, token.size(), with);
  };
  static const std::string lead =
      R"((?:(?:please |can you |could you )?(?:(?:write|make|create) (?:me )?(?:a )?(?:program|code|script)(?: that| to)? )?)"
      R"((?:(?:compute|calculate|find|show|print|give|get|return|do)(?:s|es)?(?: me)? )?(?:the )?)?)";
  for (const Json& rule : rules->array) {
    const Json* bag = rule.get("bag");
    std::vector<std::string> numbers, formulas;
    std::string right_hand;
    std::map<std::string, std::string> chosen;
    bool good = true;
    if (bag) {
      const auto hit = bag_match(*bag, text, lists.size(), matrices.size(), !xs.empty());
      if (!hit) continue;
      numbers = hit->numbers;
      chosen = hit->chosen;
      formulas = hit->formulas;
    } else {
      const std::string match = value(rule, "match");
      std::vector<char> kinds;
      std::string expression;
      for (std::size_t i = 0; i < match.size(); ++i) {
        if (match[i] == '#' && i + 1 < match.size() && std::string("nies").find(match[i + 1]) != std::string::npos) {
          const char kind = match[++i];
          kinds.push_back(kind);
          expression += kind == 'n' ? "(" + num + ")" : kind == 'i' ? R"(([0-9]+))" : kind == 's' ? R"((.+))" : R"(([a-z0-9_+\-*/^(). ]+?))";
        } else expression += match[i];
      }
      std::smatch found;
      try {
        if (!std::regex_match(text, found, std::regex(lead + "(?:" + expression + ")(?: please)?"))) continue;
      } catch (const std::regex_error&) { continue; }
      const auto count = [&](const char* word) { std::size_t n = 0; for (std::size_t at = 0; (at = match.find(word, at)) != std::string::npos; at += 2) ++n; return n; };
      if (!rule.get("lists") || rule.get("lists")->scalar != std::to_string(lists.size()) || matrices.size() != count("#m") || (!xs.empty()) != (count("#p") != 0)) continue;
      const std::string variable = value(rule, "variable").empty() ? "x" : value(rule, "variable");
      for (std::size_t k = 0; k < kinds.size() && good; ++k) {
        if (!found[k + 1].matched) continue;  // the other side of an alternative
        std::string got = found[k + 1].str();
        if (kinds[k] == 's') {
          const auto system = linear_system(got);
          if (!system) good = false; else { matrices.push_back(system->first); right_hand = system->second; }
        } else if (kinds[k] == 'e') {
          while (!got.empty() && got.back() == ' ') got.pop_back();
          const auto code = FormulaText(got, variable).code();
          if (!code) good = false; else formulas.push_back(*code);
        } else {
          if (kinds[k] == 'n' && got.find('.') == std::string::npos && got.find_first_of("eE") == std::string::npos) got += ".0";
          numbers.push_back(got);
        }
      }

    }
    if (!good) continue;
    const Json* uses = rule.get("uses");
    const Json* lines = rule.get("lines");
    if (!uses || !lines || uses->kind != Json::Kind::Array || lines->kind != Json::Kind::Array) return std::nullopt;
    std::vector<std::string> sources;
    for (const Json& use : uses->array) {
      if (!documented(index, use)) return std::nullopt;
      if (std::find(sources.begin(), sources.end(), value(use, "slug")) == sources.end()) sources.push_back(value(use, "slug"));
    }
    const std::vector<std::string> names = lists.size() == 1 ? std::vector<std::string>{"input"} : std::vector<std::string>{"first", "second"};
    std::ostringstream code;
    if (const Json* header = rule.get("header")) {
      for (const Json& line : header->array) code << line.text() << "\n";
      code << "\nint main() {\n";
    } else code << "#include <pluss/pluss.h>\n#include <iostream>\n\nint main() {\n";
    for (std::size_t i = 0; i < lists.size(); ++i) code << "  const auto " << names[i] << " = pluss::make_series({" << joined(lists[i]) << "});\n";
    for (const Json& line : lines->array) {
      std::string text_line = line.text();
      for (std::size_t i = 0; i < names.size(); ++i) swap_in(text_line, "{list" + std::to_string(i + 1) + "}", names[i]);
      for (std::size_t i = 0; i < numbers.size(); ++i) swap_in(text_line, "{n" + std::to_string(i + 1) + "}", numbers[i]);
      for (std::size_t i = 0; i < formulas.size(); ++i) swap_in(text_line, "{e" + std::to_string(i + 1) + "}", formulas[i]);
      for (std::size_t i = 0; i < matrices.size(); ++i) swap_in(text_line, "{m" + std::to_string(i + 1) + "}", matrices[i]);
      for (const auto& [name, code_text] : chosen) swap_in(text_line, "{" + name + "}", code_text);
      swap_in(text_line, "{px}", xs); swap_in(text_line, "{py}", ys); swap_in(text_line, "{b1}", right_hand);
      code << "  " << text_line << "\n";
    }
    code << "}";
    return Program{code.str(), sources};
  }
  return std::nullopt;
}

inline std::optional<Program> compose_series_core(const fs::path& prefix, const SearchIndex& index, std::string question) {
  question = normalize_request(prefix, question);
  if (auto program = compose_series_pattern(prefix, index, question)) return program;
  const auto knowledge = json_file(prefix / "share/pluss/docs/series_knowledge.json");
  const auto cases = json_file(prefix / "share/pluss/docs/series_cases.json");
  if (!knowledge || !cases || value(*knowledge, "version") != "" ||
      !knowledge->get("version") || knowledge->get("version")->scalar != "1") return std::nullopt;
  const Json* operations = knowledge->get("operations");
  if (!operations || operations->kind != Json::Kind::Array) return std::nullopt;
  const auto open = question.find('['), close = question.find(']', open == std::string::npos ? 0 : open + 1);
  if (open == std::string::npos || close == std::string::npos ||
      question.find('[', open + 1) != std::string::npos || question.find(']', close + 1) != std::string::npos) return std::nullopt;
  const std::string raw = question.substr(open + 1, close - open - 1);
  static const std::regex number(R"(^[+-]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[eE][+-]?[0-9]+)?$)");
  std::vector<std::string> numbers;
  std::stringstream input(raw);
  std::string part;
  while (std::getline(input, part, ',')) {
    const auto first = part.find_first_not_of(" \t"), last = part.find_last_not_of(" \t");
    if (first == std::string::npos) return std::nullopt;
    part = part.substr(first, last - first + 1);
    if (!std::regex_match(part, number) || numbers.size() == 128) return std::nullopt;
    if (part.find('.') == std::string::npos && part.find_first_of("eE") == std::string::npos) part += ".0";
    numbers.push_back(part);
  }
  if (numbers.empty()) return std::nullopt;
  question.replace(open, close - open + 1, " ");
  const std::string remaining = lower(question);
  struct Hit { std::size_t start, end; const Json* rule; };
  std::vector<Hit> candidates, hits;
  for (const Json& rule : operations->array) {
    const Json* aliases = rule.get("aliases");
    if (!aliases || aliases->kind != Json::Kind::Array) return std::nullopt;
    for (const Json& alias_json : aliases->array) {
      const std::string alias = lower(alias_json.text());
      if (alias.empty()) continue;
      std::vector<std::string> variants{alias};
      if (alias.size() > 3 && alias.find(' ') == std::string::npos && alias.back() != 's') variants.push_back(alias + 's');
      for (const auto& variant : variants) {
        std::size_t at = 0;
        while ((at = remaining.find(variant, at)) != std::string::npos) {
          const auto end = at + variant.size();
          const auto edge = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; };
          if ((at == 0 || !edge(remaining[at - 1])) && (end == remaining.size() || !edge(remaining[end])))
            candidates.push_back({at, end, &rule});
          at = end;
        }
      }
    }
  }
  std::sort(candidates.begin(), candidates.end(), [](const Hit& a, const Hit& b) {
    if (a.end - a.start != b.end - b.start) return a.end - a.start > b.end - b.start;
    return a.start < b.start;
  });
  std::string residual = remaining;
  for (const auto& candidate : candidates) {
    bool overlap = false;
    for (const auto& chosen : hits) if (candidate.start < chosen.end && candidate.end > chosen.start) { overlap = true; break; }
    if (overlap) continue;
    hits.push_back(candidate);
    std::fill(residual.begin() + candidate.start, residual.begin() + candidate.end, ' ');
  }
  if (hits.empty() || hits.size() > 8) return std::nullopt;
  static const std::unordered_set<std::string> allowed = {
      "what", "is", "are", "that", "how", "many", "would", "be", "do", "does", "series", "values", "numbers", "number", "list", "vector", "array", "create", "make", "build", "write", "show", "print", "compute", "calculate", "find", "get", "give", "take", "apply", "program", "code", "cpp", "cxx", "from", "of", "the", "these", "them", "each", "every", "then", "after", "and", "also", "its", "their", "result", "results", "for", "me", "please", "using", "use", "in", "with", "a", "an", "to", "on"};
  for (const auto& word : query_words(residual)) if (!allowed.count(word)) return std::nullopt;
  std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.start < b.start; });
  for (const auto& hit : hits) if (!documented(index, *hit.rule)) return std::nullopt;
  auto next_type = [](const std::string& actual, const Json& rule) -> std::string {
    const Json* in = rule.get("inputs");
    if (!in || in->array.size() != 1 || !accepts(actual, in->array[0].text())) return {};
    const std::string output = value(rule, "output");
    return output == "$0" ? actual : output;
  };
  bool goal_first = false;
  if (hits.size() > 1) {
    const auto between = remaining.substr(hits[0].start, hits[1].start - hits[0].start);
    goal_first = between.find("of") != std::string::npos && between.find("then") == std::string::npos && between.find("and") == std::string::npos;
  }
  std::vector<const Json*> ordered;
  std::string result_type = "Series1D";
  if (goal_first) {
    // Bounded type-directed permutation. Only a workflow family witnessed by
    // two checked examples may generalize beyond those exact examples.
    std::vector<std::size_t> order(hits.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    bool found = false;
    do {
      if (order.back() != 0) continue;
      std::string type = "Series1D";
      bool valid = true;
      for (auto i : order) { type = next_type(type, *hits[i].rule); if (type.empty()) { valid = false; break; } }
      if (!valid) continue;
      const Json* examples = cases->get("examples");
      std::set<std::vector<std::string>> witnessed;
      if (examples) for (const Json& example : examples->array) {
        const Json* steps = example.get("steps");
        if (!steps || steps->array.size() != order.size()) continue;
        std::vector<std::string> profile, names;
        for (const Json& step : steps->array) {
          const std::string name = step.text(); names.push_back(name);
          for (const Json& rule : operations->array) if (value(rule, "rule") == name) { profile.push_back(value(rule, "kind")); break; }
        }
        std::vector<std::string> requested_profile;
        for (auto i : order) requested_profile.push_back(value(*hits[i].rule, "kind"));
        if (profile == requested_profile) witnessed.insert(names);
      }
      if (witnessed.size() < 2) continue;
      for (auto i : order) ordered.push_back(hits[i].rule);
      result_type = type; found = true; break;
    } while (std::next_permutation(order.begin(), order.end()));
    if (!found) return std::nullopt;
  } else {
    for (const auto& hit : hits) ordered.push_back(hit.rule);
    // Independent reductions share the transformed receiver. A reduction
    // followed by a transform needs explicit "then" and a scalar-compatible method.
    std::size_t first_reduction = ordered.size();
    for (std::size_t i = 0; i < ordered.size(); ++i) if (value(*ordered[i], "kind") == "reduction") { first_reduction = i; break; }
    if (first_reduction < ordered.size()) {
      for (std::size_t i = first_reduction + 1; i < ordered.size(); ++i) {
        if (value(*ordered[i], "kind") == "transform") {
          if (first_reduction != 0 || remaining.find("then", hits[i - 1].end) == std::string::npos) return std::nullopt;
          std::string type = "Series1D";
          for (const auto* rule : ordered) { type = next_type(type, *rule); if (type.empty()) return std::nullopt; }
          result_type = type;
          break;
        }
      }
    }
  }
  std::vector<std::string> sources;
  for (const auto* rule : ordered) {
    const auto slug = value(*rule, "slug");
    if (std::find(sources.begin(), sources.end(), slug) == sources.end()) sources.push_back(slug);
  }
  std::ostringstream code;
  code << "#include <pluss/codem/series_factory.h>\n#include <iostream>\n\nint main() {\n  const auto input = pluss::make_series({";
  for (std::size_t i = 0; i < numbers.size(); ++i) { if (i) code << ", "; code << numbers[i]; }
  code << "});\n";
  std::string chain = "input";
  auto append = [&](const Json& rule) { chain += "." + value(rule, "method") + "(" + value(rule, "arguments") + ")"; };
  if (goal_first || result_type == "SeriesScalar") {
    for (const auto* rule : ordered) append(*rule);
    code << "  const auto result = " << chain << ";\n  std::cout << \"result = \" << "
         << (result_type == "SeriesScalar" ? "result.item<double>()" : "result") << " << '\\n';\n";
  } else {
    std::vector<const Json*> reductions;
    for (const auto* rule : ordered) {
      if (value(*rule, "kind") == "transform") {
        const std::string next = next_type("Series1D", *rule);
        if (next.empty()) return std::nullopt;
        append(*rule);
      } else if (value(*rule, "kind") == "reduction") reductions.push_back(rule);
      else return std::nullopt;
    }
    if (chain != "input") code << "  const auto result = " << chain << ";\n";
    const std::string receiver = chain == "input" ? "input" : "result";
    if (reductions.empty()) code << "  std::cout << " << receiver << " << '\\n';\n";
    for (const auto* rule : reductions) {
      if (next_type("Series1D", *rule) != "SeriesScalar") return std::nullopt;
      const std::string method = value(*rule, "method");
      code << "  std::cout << \"" << method << " = \" << " << receiver << "." << method << "("
           << value(*rule, "arguments") << ").item<double>() << '\\n';\n";
    }
  }
  code << "}";
  return Program{code.str(), sources};
}

// Whole-sentence CSV requests (filter, sort, group, column statistics, ...), written from dataframe_patterns.json in the same
// way as the Series ones. A request that does not match one of them completely is left to the dataflow composer.

// A question about where something is asks for a position. A program that prints the value instead answers another question,
// so a request that asks for a position gets a program that finds one, or none.
inline std::optional<Program> compose_series_unguarded(const fs::path& prefix, const SearchIndex& index, const std::string& asked) {
  if (!request_is_clean(asked)) return std::nullopt;
  const std::string question = list_layout(asked);
  auto program = compose_series_core(prefix, index, question);
  if (!program) return program;
  std::string lowered;
  for (unsigned char ch : question) lowered += static_cast<char>(std::tolower(ch));
  static const std::regex position(R"(\b(?:where (?:is|are)|which (?:index|position|element|entry)|what (?:index|position)|at which|position of|index of|indices of|indexes of)\b)");
  if (std::regex_search(lowered, position) && program->code.find("arg") == std::string::npos) return std::nullopt;
  // A yes-or-no question is not answered with a result, and a number the request gives outside its lists has to be in the program.
  static const std::regex yes_no(R"(^\s*(?:is|are|does|do|did|has|have)\b)");
  if (std::regex_search(lowered, yes_no)) return std::nullopt;
  std::string outside;
  for (std::size_t at = 0, depth = 0; at < lowered.size(); ++at) {
    if (lowered[at] == '[') ++depth;
    else if (lowered[at] == ']' && depth) --depth;
    else if (!depth) outside += lowered[at];
  }
  static const std::regex digits(R"((^|[^a-z0-9_.])([0-9]+(?:\.[0-9]+)?)(?![a-z0-9_]|\s*%))");  // a percentage is checked where its keyword takes it
  for (auto it = std::sregex_iterator(outside.begin(), outside.end(), digits); it != std::sregex_iterator(); ++it) {
    // the number as a whole: "3" is not found inside "37.6"
    std::string escaped;
    const std::string written = (*it)[2].str();
    for (char c : written) { if (c == '.') escaped += '\\'; escaped += c; }
    const std::string tail = R"((?:\.0)?(?![0-9a-zA-Z_]|\.[0-9]))";
    // an unsigned 3 is not the 3 of -3, unless the request wrote the minus right in front of it
    const std::regex whole("(^|[^0-9a-zA-Z_.+-])" + escaped + tail);
    const std::regex signed_whole("(^|[^0-9a-zA-Z_.])" + escaped + tail);
    const std::size_t at = static_cast<std::size_t>((*it).position(2));
    const bool minus_before = at > 0 && outside[at - 1] == '-';
    if (!std::regex_search(program->code, whole) && !(minus_before && std::regex_search(program->code, signed_whole))) return std::nullopt;
  }
  return program;
}

inline std::optional<Program> compose_dataframe_pattern(const fs::path& prefix, const SearchIndex& index, std::string question) {
  const auto patterns = json_file(prefix / "share/pluss/docs/dataframe_patterns.json");
  if (!patterns || !patterns->get("version") || patterns->get("version")->scalar != "1") return std::nullopt;
  const Json* rules = patterns->get("patterns");
  if (!rules || rules->kind != Json::Kind::Array) return std::nullopt;
  while (!question.empty() && (question.back() == '.' || question.back() == '?' || question.back() == '!' || question.back() == ' ')) question.pop_back();
  while (!question.empty() && question.front() == ' ') question.erase(question.begin());
  const auto swap_in = [](std::string& where, const std::string& token, const std::string& with) {
    for (std::size_t at = 0; (at = where.find(token, at)) != std::string::npos; at += with.size()) where.replace(at, token.size(), with);
  };
  static const std::string lead =
      R"((?:(?:please |can you |could you )?(?:(?:write|make|create) (?:me )?(?:a )?(?:program|code|script)(?: that| to)? )?)"
      R"((?:(?:compute|calculate|find|show|print|give|get|return|do)(?:s|es)?(?: me)? )?)?)";
  for (const Json& rule : rules->array) {
    std::map<std::string, std::string> fill;
    if (const Json* bag = rule.get("bag")) {
      const auto hit = bag_match(*bag, question, 0, 0, false);
      if (!hit) continue;
      for (std::size_t n = 0; n < hit->files.size(); ++n) fill["f" + std::to_string(n + 1)] = cpp_quote(hit->files[n]);
      for (std::size_t n = 0; n < hit->columns.size(); ++n) {
        fill["c" + std::to_string(n + 1)] = cpp_quote(hit->columns[n]);
        fill["C" + std::to_string(n + 1)] = hit->columns[n];
      }
      for (std::size_t n = 0; n < hit->numbers.size(); ++n) fill["n" + std::to_string(n + 1)] = hit->numbers[n];
      for (const auto& [name, code_text] : hit->chosen) fill[name] = code_text;
    } else {
      // the captured groups follow the order the tokens appear in the pattern
      const std::string match = value(rule, "match");
      std::vector<char> kinds;
      std::string expression;
      for (std::size_t i = 0; i < match.size(); ++i) {
        if (match[i] == '#' && i + 1 < match.size() && std::string("fcni").find(match[i + 1]) != std::string::npos) {
          const char kind = match[++i];
          kinds.push_back(kind);
          expression += kind == 'f' ? R"(([A-Za-z0-9_./-]+\.csv))" : kind == 'c' ? R"(([A-Za-z_]\w*))"
                        : kind == 'n' ? R"(([+-]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)))" : R"(([0-9]+))";
        } else expression += match[i];
      }
      std::smatch found;
      try {
        if (!std::regex_match(question, found, std::regex(lead + "(?:" + expression + ")(?: please)?", std::regex::icase))) continue;
      } catch (const std::regex_error&) { continue; }
      std::map<char, int> seen;
      for (std::size_t k = 0; k < kinds.size(); ++k) {
        const std::string name = std::string(1, kinds[k] == 'i' ? 'n' : kinds[k]) + std::to_string(++seen[kinds[k] == 'i' ? 'n' : kinds[k]]);
        const std::string got = found[k + 1].matched ? found[k + 1].str() : std::string{};
        fill[name] = got.empty() ? std::string{} : (kinds[k] == 'n' || kinds[k] == 'i') ? got : cpp_quote(got);
        if (kinds[k] == 'c') fill["C" + name.substr(1)] = got;  // {C1}: the name as written, for text that is already inside quotes
      }

    }
    if (const Json* defaults = rule.get("defaults"))
      for (const auto& [name, text] : defaults->object) if (fill[name].empty()) fill[name] = cpp_quote(text.text());
    const Json* uses = rule.get("uses");
    const Json* lines = rule.get("lines");
    if (!uses || !lines || uses->kind != Json::Kind::Array || lines->kind != Json::Kind::Array) return std::nullopt;
    std::vector<std::string> sources;
    for (const Json& use : uses->array) {
      if (!documented(index, use)) return std::nullopt;
      if (std::find(sources.begin(), sources.end(), value(use, "slug")) == sources.end()) sources.push_back(value(use, "slug"));
    }
    std::ostringstream code;
    code << "#include <pluss/pluss.h>\n#include <iostream>\n\nint main() {\n  using pluss::table::DataFrame;\n";
    for (const Json& line : lines->array) {
      std::string text = line.text();
      for (const auto& [name, with] : fill) swap_in(text, "{" + name + "}", with);
      if (text.find("{f") != std::string::npos || text.find("{c") != std::string::npos || text.find("{n") != std::string::npos) return std::nullopt;
      code << "  " << text << "\n";
    }
    code << "}";
    return Program{code.str(), sources};
  }
  return std::nullopt;
}

inline std::optional<Program> compose_dataframe_unguarded(const fs::path& prefix, const SearchIndex& index, const std::string& asked) {
  if (!request_is_clean(asked)) return std::nullopt;
  const std::string question = normalize_request(prefix, asked);
  if (auto program = compose_dataframe_pattern(prefix, index, question)) return program;
  const auto knowledge = json_file(prefix / "share/pluss/docs/dataframe_knowledge.json");
  if (!knowledge || !knowledge->get("version") || knowledge->get("version")->scalar != "1") return std::nullopt;
  const Json* checks = knowledge->get("checks");
  if (!checks || checks->kind != Json::Kind::Array) return std::nullopt;
  std::unordered_map<std::string, const Json*> rules;
  for (const Json& check : checks->array) rules.emplace(value(check, "rule"), &check);
  const std::vector<std::pair<std::string, std::regex>> patterns = {
    {"input", std::regex(R"(\b(?:load|read)\s+([A-Za-z0-9_./-]+\.csv)\b)", std::regex::icase)},
    {"feature", std::regex(R"(\b(?:add|assign|create)\s+([A-Za-z_]\w*)\s+(?:as|from|equal to)\s+([A-Za-z_]\w*)\s*\*\s*(\d+(?:\.\d+)?)\b)", std::regex::icase)},
    {"plot", std::regex(R"(\b(?:plot|chart|graph)\s+([A-Za-z_]\w*)\s+(?:against|versus|vs\.?|with)\s+([A-Za-z_]\w*(?:\s*(?:,|and)\s*[A-Za-z_]\w*)*?)(?=\s*(?:,?\s*(?:then\s+)?(?:save|export)\b|$)))", std::regex::icase)},
    {"svg", std::regex(R"(\b(?:save|export)\s+(?:the\s+)?(?:chart|plot|figure)\s+(?:to|as)\s+([A-Za-z0-9_./-]+\.svg)\b)", std::regex::icase)},
    {"output", std::regex(R"(\b(?:save|export)\s+(?:the\s+)?(?:data|dataframe|frame|results?)\s+(?:to|as)\s+([A-Za-z0-9_./-]+\.csv)\b)", std::regex::icase)}
  };
  struct Match { std::size_t begin, end; std::vector<std::string> groups; };
  std::unordered_map<std::string, Match> matched;
  std::string residual = lower(question);
  for (const auto& [name, pattern] : patterns) {
    auto begin = std::sregex_iterator(question.begin(), question.end(), pattern);
    const auto end = std::sregex_iterator();
    if (begin == end) continue;
    auto next = begin; ++next;
    if (next != end) return std::nullopt;
    const auto& found = *begin;
    Match match{static_cast<std::size_t>(found.position()), static_cast<std::size_t>(found.position() + found.length()), {}};
    for (std::size_t i = 1; i < found.size(); ++i) match.groups.push_back(found[i].str());
    matched.emplace(name, std::move(match));
  }
  if (!matched.count("input") || (!matched.count("feature") && !matched.count("plot") && !matched.count("output")) ||
      matched.count("plot") != matched.count("svg")) return std::nullopt;
  for (const auto& [_, match] : matched) std::fill(residual.begin() + match.begin, residual.begin() + match.end, ' ');
  static const std::unordered_set<std::string> allowed = {
      "then", "and", "also", "please", "using", "use", "code", "program", "plussii", "pluss", "dataframe", "the", "it"};
  for (const auto& word : query_words(residual)) if (!allowed.count(word)) return std::nullopt;
  const std::vector<std::string> empty_groups;
  const auto& feature = matched.count("feature") ? matched.at("feature").groups : empty_groups;
  const auto& plot = matched.count("plot") ? matched.at("plot").groups : empty_groups;
  if (matched.count("feature") && feature[0] == feature[1]) return std::nullopt;
  std::vector<std::string> ys;
  if (matched.count("plot")) {
    static const std::regex split(R"(\s*(?:,|\band\b)\s*)", std::regex::icase);
    std::sregex_token_iterator part(plot[1].begin(), plot[1].end(), split, -1), end;
    for (; part != end; ++part) if (!part->str().empty()) ys.push_back(part->str());
    if (ys.empty() || ys.size() > 8 || std::set<std::string>(ys.begin(), ys.end()).size() != ys.size()) return std::nullopt;
    if (matched.count("feature") && (std::find(ys.begin(), ys.end(), feature[1]) == ys.end() ||
                                      std::find(ys.begin(), ys.end(), feature[0]) == ys.end())) return std::nullopt;
  }
  std::vector<std::string> requested{"load_csv"};
  if (matched.count("feature")) requested.insert(requested.end(), {"features", "mul", "assign"});
  if (matched.count("plot")) requested.insert(requested.end(), {"plot", "line", "headline", "save_svg"});
  if (matched.count("output")) requested.push_back("save_csv");
  std::vector<std::string> sources;
  for (const auto& name : requested) {
    const auto found = rules.find(name);
    if (found == rules.end() || !documented(index, *found->second)) return std::nullopt;
    const std::string slug = value(*found->second, "slug");
    if (std::find(sources.begin(), sources.end(), slug) == sources.end()) sources.push_back(slug);
  }
  std::unordered_map<std::string, std::string> variables, types;
  std::ostringstream code;
  code << "#include <pluss/table/table.h>\n\nint main() {\n  using pluss::table::DataFrame;\n";
  auto emit = [&](std::string name, std::vector<std::string> inputs, std::unordered_map<std::string, std::string> arguments) -> bool {
    const Json& rule = *rules.at(name);
    const Json* expected = rule.get("inputs");
    if (!expected || expected->array.size() != inputs.size()) return false;
    for (std::size_t i = 0; i < inputs.size(); ++i) if (types[inputs[i]] != expected->array[i].text()) return false;
    std::string expression = value(rule, "expression");
    if (expression.empty()) return false;
    for (std::size_t i = 0; i < inputs.size(); ++i) arguments.emplace("input" + std::to_string(i), variables[inputs[i]]);
    std::size_t at = 0;
    while ((at = expression.find('{', at)) != std::string::npos) {
      const auto end = expression.find('}', at + 1);
      if (end == std::string::npos) return false;
      const auto field = expression.substr(at + 1, end - at - 1);
      const auto replacement = arguments.find(field);
      if (replacement == arguments.end()) return false;
      expression.replace(at, end - at + 1, replacement->second);
      at += replacement->second.size();
    }
    const Json* output = rule.get("output");
    if (!output || output->scalar == "null") code << "  " << expression << ";\n";
    else {
      const std::string variable = value(rule, "variable");
      if (variable.empty() || variables.count(name)) return false;
      const std::string declaration = value(rule, "declaration");
      if (!declaration.empty() && declaration != "auto&") return false;
      code << "  " << (declaration.empty() ? "auto" : declaration) << ' ' << variable << " = " << expression << ";\n";
      variables[name] = variable; types[name] = output->text();
    }
    return true;
  };
  if (!emit("load_csv", {}, {{"path", cpp_quote(matched["input"].groups[0])}})) return std::nullopt;
  const std::string frame = matched.count("feature") ? "assign" : "load_csv";
  if (matched.count("feature")) {
    if (!emit("features", {"load_csv"}, {{"source", cpp_quote(feature[1])}}) ||
        !emit("mul", {"features"}, {{"factor", feature[2]}}) ||
        !emit("assign", {"load_csv", "mul"}, {{"target", cpp_quote(feature[0])}})) return std::nullopt;
  }
  if (matched.count("plot")) {
    std::string y_literal = "{";
    for (std::size_t i = 0; i < ys.size(); ++i) { if (i) y_literal += ", "; y_literal += cpp_quote(ys[i]); }
    y_literal += '}';
    const std::string title = matched.count("feature") ? feature[0] + " compared with " + feature[1] :
                              plot[0] + " versus " + plot[1];
    if (!emit("plot", {frame}, {}) ||
        !emit("line", {"plot"}, {{"x", cpp_quote(plot[0])}, {"ys", y_literal}}) ||
        !emit("headline", {"line"}, {{"title", cpp_quote(title)}}) ||
        !emit("save_svg", {"headline"}, {{"path", cpp_quote(matched["svg"].groups[0])}})) return std::nullopt;
  }
  if (matched.count("output") && !emit("save_csv", {frame}, {{"path", cpp_quote(matched["output"].groups[0])}})) return std::nullopt;
  code << '}';
  return Program{code.str(), sources};
}

// A standard library that rejects or exhausts on a pattern must end as "not composed", saying which, and not end the program.
inline std::optional<Program> compose_series(const fs::path& prefix, const SearchIndex& index, const std::string& question) {
  try {
    return compose_series_unguarded(prefix, index, question);
  } catch (const std::exception& problem) {
    std::cerr << "pluss ask: the Series composer failed on \"" << question << "\": " << problem.what() << '\n';
    return std::nullopt;
  }
}

inline std::optional<Program> compose_dataframe(const fs::path& prefix, const SearchIndex& index, const std::string& asked) {
  try {
    return compose_dataframe_unguarded(prefix, index, asked);
  } catch (const std::exception& problem) {
    std::cerr << "pluss ask: the CSV composer failed on \"" << asked << "\": " << problem.what() << '\n';
    return std::nullopt;
  }
}

}  // namespace pluss_cli::ask
