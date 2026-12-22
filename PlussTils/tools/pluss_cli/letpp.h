// Native .pls declaration frontend. Keep the CLI independent of Pluss libraries:
// only the emitted translation unit includes SDK headers.
#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace pluss_cli::letpp {
namespace fs = std::filesystem;

inline bool marked(const fs::path& file) {
  std::ifstream in(file);
  char line[32]{};
  in.getline(line, sizeof line);
  return std::string_view(line) == "// pluss:let" || std::string_view(line) == "// pluss:let\r";
}

inline bool is_source(const fs::path& file) {
  auto ext = file.extension().string();
  for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return ext == ".pls" || ((ext == ".cpp" || ext == ".cc" || ext == ".cxx") && marked(file));
}

inline constexpr std::string_view prelude = R"PLS(
#ifndef PLUSS_CLI_LETPP_PRELUDE
#define PLUSS_CLI_LETPP_PRELUDE
#include <pluss/codem/series_factory.h>
#include <pluss/codem/stack_array.h>
#include <pluss/coden/note_factory.h>
#include <pluss/codeh/timeline_factory.h>
#include <pluss/queue.h>
#include <pluss/mic.h>
#include <pluss/pl.h>
#include <concepts>
#include <iostream>
#include <string_view>
#include <tuple>
#include <type_traits>

namespace letpp {
template<class T> using bare = std::remove_cvref_t<T>;
// One list drives deduction, arguments, results, fields and inspect().
// Register concrete types only. A standard container alias would also admit
// unrelated C++ values with the same underlying type.
template<class T> inline constexpr std::string_view type_name{};
#define PLUSS_LETPP_TYPE(name) template<> inline constexpr std::string_view type_name<::pluss::name> = "pluss::" #name;
PLUSS_LETPP_TYPE(Series)
PLUSS_LETPP_TYPE(Note)
PLUSS_LETPP_TYPE(Timeline)
PLUSS_LETPP_TYPE(Duration)
PLUSS_LETPP_TYPE(Queue)
PLUSS_LETPP_TYPE(sign_list)

PLUSS_LETPP_TYPE(table::Shelf)
PLUSS_LETPP_TYPE(table::DataFrame)
PLUSS_LETPP_TYPE(table::Atlas)
PLUSS_LETPP_TYPE(table::DFDataset)
PLUSS_LETPP_TYPE(table::DFDatasetOptions)

PLUSS_LETPP_TYPE(kindle::Stream)
PLUSS_LETPP_TYPE(kindle::Catalog)
PLUSS_LETPP_TYPE(kindle::Archive)

PLUSS_LETPP_TYPE(scribble::Slot)
PLUSS_LETPP_TYPE(scribble::Registry)
PLUSS_LETPP_TYPE(scribble::Axel)

PLUSS_LETPP_TYPE(bundle::Locus)
PLUSS_LETPP_TYPE(bundle::Nexus)

PLUSS_LETPP_TYPE(loader::LoadResult)
PLUSS_LETPP_TYPE(loader::SheetNames)
PLUSS_LETPP_TYPE(loader::CsvBatch)
PLUSS_LETPP_TYPE(loader::CsvRawBatch)
PLUSS_LETPP_TYPE(loader::ReadCsvOptions)
PLUSS_LETPP_TYPE(loader::WriteCsvOptions)
PLUSS_LETPP_TYPE(loader::ReadExcelOptions)
PLUSS_LETPP_TYPE(loader::WriteExcelOptions)

PLUSS_LETPP_TYPE(pl::Studio)
PLUSS_LETPP_TYPE(pl::Pane)
PLUSS_LETPP_TYPE(pl::Trace)
PLUSS_LETPP_TYPE(pl::Theme)
PLUSS_LETPP_TYPE(pl::PaletteRamp)
PLUSS_LETPP_TYPE(pl::Lens)
PLUSS_LETPP_TYPE(pl::LightRig)
PLUSS_LETPP_TYPE(pl::LightSpec)
PLUSS_LETPP_TYPE(pl::AxisState)
PLUSS_LETPP_TYPE(pl::AxisTicks)
PLUSS_LETPP_TYPE(pl::ScalePolicy)
PLUSS_LETPP_TYPE(pl::StyleOptions)
PLUSS_LETPP_TYPE(pl::StyleSpacing)
PLUSS_LETPP_TYPE(pl::StyleMaterial)
PLUSS_LETPP_TYPE(pl::Rgba)
PLUSS_LETPP_TYPE(pl::Vec3d)
PLUSS_LETPP_TYPE(pl::Range1d)
PLUSS_LETPP_TYPE(pl::Extent2d)
PLUSS_LETPP_TYPE(pl::MosaicLayout)
PLUSS_LETPP_TYPE(pl::PanePlacement)
PLUSS_LETPP_TYPE(pl::LabeledTicks)
PLUSS_LETPP_TYPE(pl::ViolinOptions)

PLUSS_LETPP_TYPE(pl::views::Group)
PLUSS_LETPP_TYPE(pl::views::Option)

PLUSS_LETPP_TYPE(pl::flash::Dataset)
PLUSS_LETPP_TYPE(pl::flash::FromFrameOptions)
PLUSS_LETPP_TYPE(pl::flash::ToFrameOptions)
PLUSS_LETPP_TYPE(pl::flash::ColumnSelection)
PLUSS_LETPP_TYPE(pl::flash::TableColumns)
PLUSS_LETPP_TYPE(pl::flash::MatrixFrameOptions)
PLUSS_LETPP_TYPE(pl::flash::MatrixJointOptions)
PLUSS_LETPP_TYPE(pl::flash::Hist3DOptions)
PLUSS_LETPP_TYPE(pl::flash::RegPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::QqPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::ResidHistPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::JointPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::HeatmapOptions)
PLUSS_LETPP_TYPE(pl::flash::ClusterMapOptions)
PLUSS_LETPP_TYPE(pl::flash::BarPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::CatPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::CatBucketStats)
PLUSS_LETPP_TYPE(pl::flash::CatSummary)
PLUSS_LETPP_TYPE(pl::flash::RelGridPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::CatGridPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::DisGridPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::PairPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::TriplotOptions)
PLUSS_LETPP_TYPE(pl::flash::ParallelCoordinatesOptions)
PLUSS_LETPP_TYPE(pl::flash::AndrewsCurvesOptions)
PLUSS_LETPP_TYPE(pl::flash::RadvizOptions)
PLUSS_LETPP_TYPE(pl::flash::LagPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::AutocorrelationPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::AcfPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::ResidAcfPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::PacfPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::CcfPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::BootstrapPlotOptions)
PLUSS_LETPP_TYPE(pl::flash::SummaryOptions)
#undef PLUSS_LETPP_TYPE
template<class T> concept Payload = !type_name<bare<T>>.empty();

template<class> inline constexpr bool group = false;
template<Payload... T> inline constexpr bool group<std::tuple<T...>> = sizeof...(T) > 0;
template<Payload A, Payload B> inline constexpr bool group<std::pair<A,B>> = true;
template<class T> concept Result = Payload<T> || group<bare<T>>;
template<Payload T> using Field = const bare<T>;

struct Origin { const char* file; int line; const char* function; };

template<Payload T>
void inspect(const T& value, const char* name, Origin source) {
    constexpr bool list = std::same_as<T, pluss::sign_list>;
    constexpr bool handle = requires { { value.defined() } -> std::convertible_to<bool>; };
    const auto state = [&] {
        if constexpr (handle) return value.defined() ? "Initialized" : "Undefined";
        else if constexpr (requires { { value.empty() } -> std::convertible_to<bool>; })
            return value.empty() ? "Empty" : "Initialized";
        else return "Initialized";
    }();
    std::cout << "Name          " << name
              << "\nType          " << type_name<bare<T>>
              << "\nBinding       const"
              << "\nOwnership     " << (list ? "Native container" : handle ? "Native handle" : "Native value")
              << "\nState         " << state
              << "\nDeclared in   " << source.file
              << "\nLine          " << source.line
              << "\nFunction      " << source.function << "\n\n";
}
} // namespace letpp
#endif
)PLS";

class Translator {
  using Index = std::size_t;
  using View = std::string_view;
  using Range = std::pair<Index, Index>;
  struct Token {
    View text;
    Index pos, line, mate;
  };
  View src_;
  std::string file_;
  std::vector<Token> tokens_;
  std::set<View> used_;
  std::map<View, std::string> origins_;
  std::map<Index, Index> returns_;
  std::map<Index, View> fields_;
  std::vector<Range> includes_;

  static bool alpha(unsigned char c) { return std::isalpha(c) || c == '_'; }
  static bool alnum(unsigned char c) { return alpha(c) || std::isdigit(c); }
  static bool identifier(View s) {
    return !s.empty() && alpha(s.front()) && std::all_of(s.begin(), s.end(), alnum);
  }
  static bool among(View s, std::initializer_list<View> options) {
    return std::find(options.begin(), options.end(), s) != options.end();
  }
  View word(Index i) const { return i < tokens_.size() ? tokens_[i].text : View{}; }
  Index next(Index i) const { return std::max(i, tokens_[i].mate) + 1; }
  std::string span(Index a, Index b) const {
    const auto& last = tokens_[b-1];
    return std::string(src_.substr(tokens_[a].pos, last.pos + last.text.size() - tokens_[a].pos));
  }
  [[noreturn]] void fail_at(Index pos, Index line, const std::string& why) const {
    const auto start = pos ? src_.rfind('\n', pos-1) : View::npos;
    const auto column = start == View::npos ? pos+1 : pos-start;
    throw std::runtime_error(file_ + ":" + std::to_string(line) + ":" +
                             std::to_string(column) + ": error: " + why);
  }
  [[noreturn]] void fail(Index i, const std::string& why) const {
    const auto& tok = tokens_[std::min(i, tokens_.size()-1)];
    fail_at(tok.pos, tok.line, why);
  }

  // Skip quoted text, comments and directive lines without tokenizing their
  // contents. A delimiter index lets the parser skip entire nested expressions.
  void lex() {
    std::vector<Index> stack;
    Index line = 1;
    bool leading = true;
    for (Index pos = 0; pos < src_.size();) {
      const char c = src_[pos];
      if (std::isspace(static_cast<unsigned char>(c))) {
        if (c == '\n') { ++line; leading = true; }
        ++pos;
        continue;
      }
      const auto begin = pos;
      const auto rest = src_.substr(pos);
      bool skip = false;
      if ((leading && c == '#') || rest.starts_with("//")) {
        skip = true;
        if (c == '#') {
          auto directive = rest.substr(0, rest.find('\n'));
          auto p = directive.find_first_not_of(" \t", 1);
          if (p != View::npos && directive.substr(p).starts_with("include")) {
            p = directive.find_first_not_of(" \t", p+7);
            if (p != View::npos && directive[p] == '"') {
              auto q = directive.find('"', p+1);
              if (q != View::npos) includes_.emplace_back(begin+p+1, begin+q);
            }
          }
        }
        do {
          pos = src_.find('\n', pos);
          if (pos == View::npos) { pos = src_.size(); break; }
          ++pos;
        } while (pos >= 2 && src_[pos-2] == '\\');
      } else if (rest.starts_with("/*")) {
        skip = true;
        pos = src_.find("*/", pos+2);
        if (pos == View::npos) fail_at(begin, line, "unterminated block comment");
        pos += 2;
      } else if (alpha(c)) {
        while (pos < src_.size() && alnum(src_[pos])) ++pos;
        if (pos < src_.size() && src_[pos] == '"' &&
            among(src_.substr(begin, pos-begin), {"R","u8R","uR","UR","LR"})) {
          const auto open = src_.find('(', pos+1);
          if (open == View::npos || open-pos > 17) fail_at(begin, line, "invalid raw literal");
          const auto end = ")" + std::string(src_.substr(pos+1, open-pos-1)) + "\"";
          pos = src_.find(end, open+1);
          if (pos == View::npos) fail_at(begin, line, "unterminated raw literal");
          pos += end.size();
        }
      } else if (c == '"' || c == '\'') {
        ++pos;
        while (pos < src_.size() && src_[pos] != c) {
          if (src_[pos] == '\\') ++pos;
          ++pos;
        }
        if (pos >= src_.size()) fail_at(begin, line, "unterminated literal");
        ++pos;
      } else if (std::isdigit(static_cast<unsigned char>(c))) {
        while (pos < src_.size() && (alnum(src_[pos]) || src_[pos] == '\'')) ++pos;
      } else {
        pos += among(rest.substr(0, 2), {"::","->","==","!=","<=",">=","+=","-=","*=",
                                         "/=","%=","&=","|=","^=","&&"}) ? 2 : 1;
      }
      const auto text = src_.substr(begin, pos-begin);
      if (!skip) {
        leading = false;
        const auto i = tokens_.size();
        tokens_.push_back({text, begin, line, i});
        if (identifier(text)) used_.insert(text);
        if (among(text, {"(", "[", "{"})) stack.push_back(i);
        else if (among(text, {")", "]", "}"})) {
          if (stack.empty() || word(stack.back()) != (c == ')' ? "(" : c == ']' ? "[" : "{"))
            fail(i, "unmatched " + std::string(text));
          tokens_[i].mate = stack.back();
          tokens_[stack.back()].mate = i;
          stack.pop_back();
        }
      }
      const auto lines = std::count(text.begin(), text.end(), '\n');
      line += lines;
      if (skip && lines) leading = true;
    }
    if (!stack.empty()) fail(stack.back(), "unclosed " + std::string(word(stack.back())));
    tokens_.push_back({{}, src_.size(), line, tokens_.size()});
  }

  Index find(Index a, Index b, View needle) const {
    for (; a < b; a = next(a)) {
      if (word(a) == needle) return a;
      if (word(a) == "}") break;
    }
    return b;
  }

  std::vector<Range> parts(Index a, Index b, const char* missing = "empty declaration or initializer") const {
    std::vector<Range> result;
    for (;;) {
      const auto end = find(a, b, ",");
      if (end == a) fail(a, missing);
      result.emplace_back(a, end);
      if (end == b) return result;
      a = end+1;
    }
  }

  // Limit comma returns to let functions. Skip nested lambda and class bodies.
  void scan_returns(Index body) {
    const auto end = tokens_[body].mate;
    for (Index i = body+1; i < end; i = next(i)) {
      if (word(i) == "return") {
        const auto semi = find(i+1, end, ";");
        if (semi == end) fail(i, "expected ; after return");
        if (semi > i+1 && parts(i+1, semi, "empty return value").size() > 1) returns_[i] = semi;
        i = semi;
      } else if (word(i) == "{") {
        const auto prev = word(i-1);
        if (among(prev, {"{","}",";","else","do","try",":"}) ||
            (prev == ")" && among(word(tokens_[i-1].mate-1), {"if","constexpr","for","while","switch","catch"})))
          scan_returns(i);
      }
    }
  }

  std::string fresh(std::string name) const {
    while (used_.contains(name)) name += '_';
    return name;
  }

  // Only declarations directly inside a record are fields. Skip parameters,
  // method bodies and initializers, including any nested braces.
  void record(Index i) {
    if (word(i-1) == "enum" || !identifier(word(i+1))) return;
    auto body = i+2;
    if (word(body) == "final") ++body;
    if (word(body) == ":") {
      while (body < tokens_.size()-1 && !among(word(body), {"{",";","}"})) body = next(body);
    }
    if (word(body) != "{") return;
    for (Index k = body+1; k < tokens_[body].mate; k = next(k))
      if (word(k) == "let") fields_[k] = word(i+1);
  }

  std::pair<Index, std::string> declare(Index start) const {
    const bool field = fields_.contains(start);
    const auto a = start+1;
    const auto end = find(a, tokens_.size()-1, ";");
    if (end == tokens_.size()-1) fail(start, "expected ; after let declaration");
    std::set<std::string> seen;
    auto name = [&](Index i, bool discard = false) {
      if (!identifier(word(i)) || word(i) == "let") fail(i, "expected a binding name");
      auto n = discard && word(i) == "_" ? fresh("pls_discard_" + std::to_string(i)) : std::string(word(i));
      if (!seen.insert(n).second) fail(i, "duplicate binding " + n);
      return n;
    };
    std::string out;
    if (word(a) == "[")
      fail(a, "remove the brackets from let bindings, for example let x, y = values();");
    if (word(a+1) == ",") {
      if (field) fail(start, "use a separate initializer for each let field");
      const auto eq = find(a, end, "=");
      if (eq+1 >= end || word(eq) != "=") fail(start, "expected a destructuring initializer");
      std::vector<std::string> names;
      for (auto [i,j] : parts(a, eq)) {
        if (j != i+1) fail(i, "expected one binding name");
        names.push_back(name(i, true));
      }
      const auto rhs = eq+1;
      const bool literal = word(rhs) == "{" && next(rhs) == end;
      const auto values = parts(rhs+literal, end-literal);
      const bool tuple = literal || values.size() > 1;
      if (tuple && values.size() != names.size()) fail(rhs, "destructuring arity mismatch");
      // C++ introduces the binding names before evaluating the initializer.
      // If a name occurs there, resolve it first in the surrounding scope.
      // Own the result once and destructure by reference to avoid a second copy.
      std::string temp;
      for (Index k = rhs; k < end; ++k) {
        if (identifier(word(k)) && unqualified(k) && seen.contains(std::string(word(k)))) {
          temp = fresh("pls_result_" + std::to_string(start));
          break;
        }
      }
      auto expr = span(rhs+literal, end-literal);
      if (tuple) expr = "std::tuple{" + expr + "}";
      if (!temp.empty()) out = "const auto " + temp + " = " + expr + "; ";
      out += temp.empty() ? "const auto [" : "const auto& [";
      for (const auto& n : names) out += (n == names.front() ? "" : ", ") + n;
      out += "] = " + (temp.empty() ? expr : temp) + ";";
      for (const auto& n : names)
        out += " static_assert(::letpp::Payload<decltype(" + n + ")>, \"expected Pluss payload for " + n + "\");";
    } else {
      for (auto [i,j] : parts(a, end)) {
        std::vector<std::string> names;
        while (i+1 < j && word(i+1) == "=") {
          names.push_back(name(i));
          i += 2;
        }
        if (names.empty() || i == j) fail(i, "expected name = expression");
        for (const auto& n : names) {
          if (!out.empty()) out += ' ';
          auto expr = n == names.front() ? span(i,j) : names.front();
          if (field) {
            out += "::letpp::Field<decltype(" + expr + ")> ";
            if (expr.find('\n') != std::string::npos)
              out += "\n#line " + std::to_string(tokens_[i].line) + "\n";
          } else out += "const ::letpp::Payload auto ";
          out += n + " = " + expr + ";";
        }
      }
    }
    for (const auto& n : seen) {
      if (auto it = origins_.find(n); it != origins_.end())
        out += std::string(field ? " inline static constexpr " : " constexpr ") +
               "::letpp::Origin " + it->second + "{__FILE__, " + std::to_string(tokens_[start].line) +
               ", " + (field ? "\"" + std::string(fields_.at(start)) + "\"" : "__func__") + "};";
    }
    return {end+1, out};
  }

  bool unqualified(Index i) const { return !among(word(i-1), {"::", ".", "->"}); }
  bool inspection(Index i) const {
    return word(i) == "inspect" && unqualified(i) && word(i+1) == "(" &&
           identifier(word(i+2)) && word(i+3) == ")";
  }

public:
  Translator(View source, std::string file) : src_(source), file_(std::move(file)) {}

  // f-strings: out.format("{name} is {age:>3}") becomes out.format("{} is {:>3}", name, age). The text of a
  // placeholder before its format spec is a C++ expression, taken as written and passed as the next argument:
  // arithmetic, calls, members, indexing, quoted strings (\" inside the literal), and a conditional
  // {ok ? "yes" : "no"} (its colon is not a spec). {x=} prints "x=" and then the value. Fields inside a spec,
  // {x:{width}.{prec}}, are expressions too and follow the value in order. {{ and }} are braces. A literal
  // with only {} / {N} placeholders is left alone, and one cannot mix both kinds.
  static std::string unescape(View s) {
    std::string out;
    for (Index i = 0; i < s.size(); ++i) {
      if (s[i] == '\\' && i+1 < s.size() && among(s.substr(i+1, 1), {"\"", "\\", "'"})) ++i;
      out += s[i];
    }
    return out;
  }
  static std::string escape(View s) {
    std::string out;
    for (char c : s) {
      if (c == '\\' || c == '"') out += '\\';
      out += c;
    }
    return out;
  }
  static std::string trimmed(View s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return std::string(s);
  }
  // Index of the colon that starts the format spec, or npos. Skips quoted text, nested brackets, `::`
  // and the colon of a conditional.
  static Index spec_colon(View e) {
    int nest = 0, open = 0;
    for (Index m = 0; m < e.size(); ++m) {
      const char c = e[m];
      if (c == '"' || c == '\'') {
        for (++m; m < e.size() && e[m] != c; ++m) if (e[m] == '\\') ++m;
      } else if (c == '(' || c == '[' || c == '{') ++nest;
      else if (c == ')' || c == ']' || c == '}') --nest;
      else if (nest == 0 && c == '?') ++open;
      else if (nest == 0 && c == ':') {
        if (m+1 < e.size() && e[m+1] == ':') ++m;
        else if (open > 0) --open;
        else return m;
      }
    }
    return View::npos;
  }
  static std::string braces(View s) {
    std::string out;
    for (char c : s) {
      out += c;
      if (c == '{' || c == '}') out += c;
    }
    return out;
  }
  bool fstring(Index i, std::string& out) const {
    const auto text = word(i);
    // A raw literal, format(R"(... {m["key"]} ...)"), needs no escapes for the quotes inside the braces.
    const bool raw = text.starts_with("R\"");
    if (i < 2 || text.size() < 2 || (text.front() != '"' && !raw) || word(i-1) != "(" ||
        word(i-2) != "format" || !among(word(i-3), {".", "->"}))
      return false;
    View body = text.substr(1, text.size()-2);
    if (raw) {
      const auto open = text.find('(');
      const auto delimiter = open - 2;
      body = text.substr(open+1, text.size() - (open+1) - (delimiter+2));
    }
    std::string pattern, args;
    bool named = false, positional = false;
    for (Index k = 0; k < body.size();) {
      if ((body[k] == '{' || body[k] == '}') && k+1 < body.size() && body[k+1] == body[k]) {
        pattern += body.substr(k, 2);
        k += 2;
        continue;
      }
      if (body[k] != '{') {
        if (raw && body[k] == '\n') pattern += "\\n";
        else if (raw && (body[k] == '"' || body[k] == '\\')) { pattern += '\\'; pattern += body[k]; }
        else pattern += body[k];
        ++k;
        continue;
      }
      Index e = k+1;
      int depth = 0;
      while (e < body.size() && (body[e] != '}' || depth > 0)) {
        depth += body[e] == '{' ? 1 : body[e] == '}' ? -1 : 0;
        ++e;
      }
      if (e >= body.size()) fail(i, "unclosed '{' in a format string");
      const auto inner = raw ? std::string(body.substr(k+1, e-k-1)) : unescape(body.substr(k+1, e-k-1));
      k = e+1;
      const auto colon = spec_colon(inner);
      auto expr = View(inner).substr(0, colon);
      auto spec = colon == View::npos ? View{} : View(inner).substr(colon);
      const auto name = trimmed(expr);
      if (name.empty() || std::all_of(name.begin(), name.end(), [](unsigned char c) { return std::isdigit(c); })) {
        positional = true;
        pattern += "{" + escape(inner) + "}";
        continue;
      }
      named = true;
      std::string label;
      if (name.back() == '=' && name.size() > 1 && !among(View(name).substr(name.size()-2), {"==","!=","<=",">="})) {
        label = escape(braces(expr));
        expr = View(name).substr(0, name.size()-1);
      }
      std::string fields, extra;
      for (Index m = 0; m < spec.size(); ++m) {
        if (spec[m] != '{') { fields += spec[m]; continue; }
        const auto close = spec.find('}', m);
        if (close == View::npos) fail(i, "unclosed '{' in a format spec");
        const auto field = trimmed(spec.substr(m+1, close-m-1));
        if (field.empty() || std::all_of(field.begin(), field.end(), [](unsigned char c) { return std::isdigit(c); })) {
          positional = true;
          fields += "{" + field + "}";
        } else {
          fields += "{}";
          extra += ", " + field;
        }
        m = close;
      }
      pattern += label + "{" + escape(fields) + "}";
      args += ", " + trimmed(expr) + extra;
    }
    if (!named) return false;
    if (positional) fail(i, "a format string cannot mix {} or {N} placeholders with {expression} placeholders");
    out = "\"" + pattern + "\"" + args;
    return true;
  }

  // note::format("Hello, {name}! {xs[0] + n}") becomes note::format("...", {{"name", name}, {"xs", xs}, {"n", n}}):
  // every name in a placeholder is bound from your code. Names that are called ({std::sqrt(x)}, {shout('hi')}),
  // follow a '.' or '::', sit inside quotes, or are true/false are not bound. A call that already has bindings
  // keeps them and gets the names it did not give.
  bool note_format(Index i, std::string& out) const {
    if (word(i) != "format" || i < 2 || word(i-1) != "::" || word(i-2) != "note" || word(i+1) != "(")
      return false;
    // format("tpl") or format("tpl", {{"name", value}, ...}); with bindings, the names they do not give are added.
    const auto close = tokens_[i+1].mate;
    std::vector<std::string> given;
    std::string kept;
    if (word(i+3) == ",") {
      if (word(i+4) != "{" || tokens_[i+4].mate + 1 != close) return false;
      const auto list = tokens_[i+4].mate;
      for (Index k = i+5; k < list; k = next(k)) {
        if (word(k) == ",") continue;
        if (word(k) != "{" || !word(k+1).starts_with("\"")) return false;
        given.emplace_back(word(k+1).substr(1, word(k+1).size()-2));
      }
      if (given.empty()) return false;
      kept = span(i+5, list);
      while (!kept.empty() && (kept.back() == ',' || std::isspace(static_cast<unsigned char>(kept.back())))) kept.pop_back();
    } else if (word(i+3) != ")") {
      return false;
    }
    const auto text = word(i+2);
    const bool raw = text.starts_with("R\"");
    if (text.size() < 2 || (text.front() != '"' && !raw)) return false;
    std::string body;
    if (raw) {
      const auto open = text.find('(');
      body = std::string(text.substr(open+1, text.size() - (open+1) - (open-2+2)));
    } else {
      body = unescape(text.substr(1, text.size()-2));
    }
    std::vector<std::string> names;
    for (Index k = 0; k < body.size(); ++k) {
      if ((body[k] == '{' || body[k] == '}') && k+1 < body.size() && body[k+1] == body[k]) { ++k; continue; }
      if (body[k] != '{') continue;
      const auto close = body.find('}', k);
      if (close == std::string::npos) return false;
      const View e = View(body).substr(k+1, close-k-1);
      for (Index m = 0; m < e.size();) {
        const char c = e[m];
        if (c == '\'' || c == '"') {
          for (++m; m < e.size() && e[m] != c; ++m) if (e[m] == '\\') ++m;
          ++m;
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
          while (m < e.size() && (alnum(e[m]) || e[m] == '.')) ++m;
        } else if (alpha(c)) {
          const auto a = m;
          while (m < e.size() && alnum(e[m])) ++m;
          const auto name = std::string(e.substr(a, m-a));
          auto before = a;
          while (before && e[before-1] == ' ') --before;
          auto after = m;
          while (after < e.size() && e[after] == ' ') ++after;
          const bool member = before && (e[before-1] == '.' || e[before-1] == ':');
          const bool call = after < e.size() && (e[after] == '(' || (e[after] == ':' && after+1 < e.size() && e[after+1] == ':'));
          if (!member && !call && name != "true" && name != "false" &&
              std::find(names.begin(), names.end(), name) == names.end() &&
              std::find(given.begin(), given.end(), name) == given.end())
            names.push_back(name);
        } else {
          ++m;
        }
      }
      k = close;
    }
    if (names.empty()) return false;
    std::string bindings = kept;
    for (const auto& name : names) bindings += std::string(bindings.empty() ? "" : ", ") + "{\"" + name + "\", " + name + "}";
    out = "format(" + std::string(text) + ", {" + bindings + "})";
    return true;
  }

  std::string translate(const std::function<std::string(View)>& resolve = {}) {
    lex();
    // Rewrite only quoted directives seen by the lexer, never strings or comments.
    std::string rewritten;
    if (resolve && !includes_.empty()) {
      rewritten = src_;
      std::reverse(includes_.begin(), includes_.end());
      for (auto [a,b] : includes_)
        rewritten.replace(a, b-a, resolve(src_.substr(a,b-a)));
      return Translator(rewritten, file_).translate();
    }
    const auto end = tokens_.size()-1;
    for (Index i = 0; i < end; ++i) {
      if (inspection(i)) origins_[word(i+2)] = fresh("pls_origin_" + std::string(word(i+2)));
      if (among(word(i), {"class", "struct"})) record(i);
    }
    std::string output(prelude);
    output += "#line 1 \"";
    for (char c : file_) {
      if (c == '\\' || c == '"') output += '\\';
      output += c;
    }
    output += "\"\n";
    Index cursor = 0;
    for (Index i = 0; i < end;) {
      Index j;
      std::string replacement;
      if (inspection(i)) {
        const std::string name(word(i+2));
        replacement = "::letpp::inspect(" + name + ", \"" + name + "\", " + origins_.at(name) + ")";
        j = i+4;
      } else if (auto ret = returns_.find(i); ret != returns_.end()) {
        j = ret->second;
        replacement = "return std::tuple{" + span(i+1,j) + "}";
      } else if (word(i) == "let" && unqualified(i)) {
        j = i+1;
        auto method = j;
        while (identifier(word(method)) && word(method+1) == "::") method += 2;
        if (identifier(word(method)) && word(method+1) == "(") {
          replacement = "::letpp::Result auto";
          auto body = next(method+1);
          // Member cv and ref qualifiers precede the exception specification.
          while (among(word(body), {"const", "volatile", "&", "&&"})) ++body;
          if (word(body) == "noexcept") {
            ++body;
            if (word(body) == "(") body = next(body);
          }
          if (word(body) == "{") scan_returns(body);
        } else if (among(word(i-1), {"(", ",", "const"}) || among(word(j), {"&","&&"})) {
          replacement = "::letpp::Payload auto";
        } else {
          if (i && !among(word(i-1), {";", "{", "}"}) && !(fields_.contains(i) && word(i-1) == ":"))
            fail(i, "use a block for this let declaration");
          auto declaration = declare(i);
          j = declaration.first;
          replacement = std::move(declaration.second);
        }
      } else if (fstring(i, replacement)) {
        j = i+1;
      } else if (note_format(i, replacement)) {
        j = tokens_[i+1].mate + 1;
      } else {
        ++i;
        continue;
      }
      output += src_.substr(cursor, tokens_[i].pos-cursor);
      output += replacement;
      cursor = tokens_[j-1].pos + word(j-1).size();
      const auto lines = tokens_[j-1].line - tokens_[i].line;
      const auto emitted = static_cast<Index>(std::count(replacement.begin(), replacement.end(), '\n'));
      if (lines > emitted) output.append(lines-emitted, '\n');
      i = j;
    }
    output += src_.substr(cursor);
    return output;
  }
};

inline std::string translate(std::string_view source, const std::string& filename) {
  return Translator(source, filename).translate();
}

inline void generate_file(const fs::path& source, const fs::path& generated, const std::string& label,
                          std::map<fs::path, fs::path>& outputs, const fs::path& headers) {
  std::ifstream input(source, std::ios::binary);
  if (!input) throw std::runtime_error(label + ": cannot read .pls source");
  const std::string text{std::istreambuf_iterator<char>(input), {}};
  const auto result = Translator(text, label).translate([&](std::string_view name) {
    auto path = source.parent_path() / name;
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) return std::string(name);
    path = fs::canonical(path);
    if (auto it = outputs.find(path); it != outputs.end()) return it->second.generic_string();
    if (!marked(path)) return path.generic_string();
    auto dest = headers / (std::to_string(outputs.size()) + "-" + path.filename().string());
    outputs.emplace(path, dest);
    generate_file(path, dest, path.generic_string(), outputs, headers);
    return dest.generic_string();
  });
  std::ifstream previous(generated, std::ios::binary);
  if (previous && std::string(std::istreambuf_iterator<char>(previous), {}) == result) return;
  previous.close();
  fs::create_directories(generated.parent_path());
  std::ofstream out(generated, std::ios::binary | std::ios::trunc);
  out << result;
  out.close();
  if (!out) throw std::runtime_error("cannot write " + generated.string());
}
inline void generate(const fs::path& source, const fs::path& generated, const std::string& label) {
  std::map<fs::path, fs::path> outputs;
  generate_file(source, generated, label, outputs, fs::absolute(generated.string() + ".headers"));
}
} // namespace pluss_cli::letpp
