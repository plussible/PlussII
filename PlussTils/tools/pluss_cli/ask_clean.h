#pragma once

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <regex>
#include <string>
#include <vector>

namespace pluss_cli::ask {

// A request is answered only when everything in it can be read: a symbol that stands for nothing here, a quote inside a
// file name, or a number too large to hold would otherwise be dropped or changed on the way into the program.
inline bool request_is_clean(const std::string& question) {
  const auto digit = [](char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; };
  std::size_t quotes = 0;
  for (std::size_t i = 0; i < question.size(); ++i) {
    const char c = question[i];
    if (c == '\\' || c == '$' || c == '@' || c == '`' || c == '~' || c == '|') return false;
    if ((c == ';' || c == ':') && i + 1 < question.size() && question[i + 1] == c) return false;
    if (c == '%') {
      std::size_t before = i;
      while (before > 0 && question[before - 1] == ' ') --before;
      if (before == 0 || !digit(question[before - 1])) return false;
    }
    if (c == '"') {
      ++quotes;
      const bool left = i > 0 && !std::isspace(static_cast<unsigned char>(question[i - 1]));
      const bool right = i + 1 < question.size() && !std::isspace(static_cast<unsigned char>(question[i + 1]));
      if (left && right) return false;
    }
  }
  if (quotes % 2 != 0) return false;
  {  // brackets close in the order they open, and a list has no empty element
    std::string open;
    for (std::size_t i = 0; i < question.size(); ++i) {
      const char c = question[i];
      if (c == '[' || c == '{' || c == '(') open += c;
      else if (c == ']' || c == '}' || c == ')') {
        const char want = c == ']' ? '[' : c == '}' ? '{' : '(';
        if (open.empty() || open.back() != want) return false;
        open.pop_back();
      }
      if (c == ',' && !open.empty()) {
        std::size_t next = i + 1;
        while (next < question.size() && std::isspace(static_cast<unsigned char>(question[next]))) ++next;
        std::size_t before = i;
        while (before > 0 && std::isspace(static_cast<unsigned char>(question[before - 1]))) --before;
        if (next < question.size() && (question[next] == ',' || question[next] == ']' || question[next] == '}' || question[next] == ')')) return false;
        if (before > 0 && (question[before - 1] == '[' || question[before - 1] == '{' || question[before - 1] == '(')) return false;
      }
    }
    if (!open.empty()) return false;
  }
  for (std::size_t i = 0; i < question.size();) {  // a number that does not fit a double
    if (digit(question[i]) && (i == 0 || !std::isalnum(static_cast<unsigned char>(question[i - 1])))) {
      std::size_t j = i;
      while (j < question.size() && (digit(question[j]) || question[j] == '.')) ++j;
      if (j < question.size() && (question[j] == 'e' || question[j] == 'E')) {
        std::size_t k = j + 1;
        if (k < question.size() && (question[k] == '+' || question[k] == '-')) ++k;
        if (k < question.size() && digit(question[k])) { while (k < question.size() && digit(question[k])) ++k; j = k; }
      }
      if (!std::isfinite(std::strtod(question.substr(i, j - i).c_str(), nullptr))) return false;
      i = j;
    } else ++i;
  }
  return true;
}


// Numbers written as (1, 2, 3), {1, 2, 3}, [1 2 3] or a bare run "1, 2, 3" are the same list as [1, 2, 3]. A pair in
// parentheses stays a point, and a group written after a name stays an argument list.
inline std::string list_layout(const std::string& question) {
  static const std::regex one_number(R"(^[+-]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[eE][+-]?[0-9]+)?$)");
  const auto numbers_of = [&](const std::string& inside, bool& commas, bool& ok) {
    std::vector<std::string> found;
    std::string token;
    commas = false;
    ok = true;
    const auto close = [&] {
      if (token.empty()) return;
      if (!std::regex_match(token, one_number)) ok = false;
      found.push_back(token);
      token.clear();
    };
    for (char c : inside) {
      if (c == ',') { commas = true; close(); }
      else if (std::isspace(static_cast<unsigned char>(c))) close();
      else token += c;
    }
    close();
    return found;
  };
  const auto joined = [](const std::vector<std::string>& numbers) {
    std::string text = "[";
    for (std::size_t i = 0; i < numbers.size(); ++i) text += (i ? ", " : "") + numbers[i];
    return text + "]";
  };
  std::string out;
  for (std::size_t i = 0; i < question.size(); ++i) {
    const char open = question[i];
    const char close = open == '[' ? ']' : open == '{' ? '}' : open == '(' ? ')' : 0;
    if (close) {
      const std::size_t end = question.find(close, i + 1);
      const bool named = open == '(' && i > 0 && (std::isalnum(static_cast<unsigned char>(question[i - 1])) || question[i - 1] == '_');
      if (end != std::string::npos && !named && question.find_first_of("[{(", i + 1) >= end) {
        bool commas = false, ok = true;
        const auto numbers = numbers_of(question.substr(i + 1, end - i - 1), commas, ok);
        const std::size_t least = open == '(' ? 3 : 2;
        if (ok && numbers.size() >= least) { out += joined(numbers); i = end; continue; }
      }
    }
    out += open;
  }
  // a bare run of three or more numbers joined by commas
  static const std::string num = R"([+-]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+))";
  static const std::regex run("(^|[^0-9A-Za-z_.\\[,])(" + num + "(?:\\s*,\\s*(?:and\\s+)?" + num + "){2,})(?![0-9A-Za-z_.\\]])");
  static const std::regex spaced("\\b(values|numbers|elements|entries|items|of|in)\\s+(" + num + "(?:\\s+" + num + "){2,})(?![0-9A-Za-z_.\\]%])", std::regex::icase);
  const auto bare = [&](std::string text) {
    std::string result;
    std::smatch hit;
    while (std::regex_search(text, hit, run)) {
      bool commas = false, ok = true;
      std::string inside = hit[2].str();
      for (std::size_t at; (at = inside.find("and ")) != std::string::npos;) inside.erase(at, 4);
      const auto numbers = numbers_of(inside, commas, ok);
      result += hit.prefix().str() + hit[1].str() + (ok ? joined(numbers) : hit[2].str());
      text = hit.suffix().str();
    }
    text = result + text;
    result.clear();
    while (std::regex_search(text, hit, spaced)) {
      bool commas = false, ok = true;
      const auto numbers = numbers_of(hit[2].str(), commas, ok);
      result += hit.prefix().str() + hit[1].str() + " " + (ok ? joined(numbers) : hit[2].str());
      text = hit.suffix().str();
    }
    return result + text;
  };
  std::string result, outside;
  int depth = 0;
  for (char c : out) {
    if (c == '[' || c == '{' || c == '(') { if (depth == 0) { result += bare(outside); outside.clear(); } ++depth; result += c; continue; }
    if (c == ']' || c == '}' || c == ')') { if (depth > 0) --depth; result += c; continue; }
    if (depth > 0) result += c; else outside += c;
  }
  return result + bare(outside);
}

}  // namespace pluss_cli::ask
