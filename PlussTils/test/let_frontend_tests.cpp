#include "../tools/pluss_cli/letpp.h"
#include <filesystem>
#include <fstream>
#include <iostream>

using pluss_cli::letpp::translate;

int main() {
  for (const auto* bad : {"let a, b = x,y,z;", "let a,b = {x};", "let a = x, a = y;",
                          "let one,one = f();", "let a = ;", "let [x = f();",
                          "let [a,b] = f();", "let [a,b] = {x,y};", "let [only] = f();",
                          "let f() { return x,; }", "let g() { return x,,y; }",
                          "let h() { return x,y }", "let x = /*", "let x = \"open",
                          "let f() { return R\"(broken; }", "let x = a);", "let = 2;"}) {
    try {
      translate(std::string("// comment\n") + bad, "bad.pls");
    } catch (const std::runtime_error& error) {
      if (std::string_view(error.what()).starts_with("bad.pls:2:")) continue;
      std::cerr << error.what() << '\n';
      return 1;
    }
    std::cerr << "unexpected success for " << bad << '\n';
    return 2;
  }
  const std::string opaque = R"test(// let nope;
#define FOO let nope
/* let x = x; */
const char* s = R"tag(let x = y;)tag";
const auto c = '}';
const char* t = "return a, b;";)test";
  if (!translate(opaque, "opaque.pls").ends_with(opaque)) return 3;
  const auto result = translate(R"test(auto native() { return x, y; }
const let f(const let& x, let... args) noexcept {
    auto inner = []() { return x, y; };
    if (flag) { return (x, y); }
    return f(x, y), g({1, 2});
})test", "mixed.pls");
  for (auto text : {"auto native() { return x, y; }", "[]() { return x, y; }",
                    "return (x, y);", "return std::tuple{f(x, y), g({1, 2})};",
                    "const ::letpp::Result auto f(const ::letpp::Payload auto& x, ::letpp::Payload auto... args)"}) {
    if (result.find(text) == std::string::npos) {
      std::cerr << "missing " << text << '\n';
      return 4;
    }
  }
  const auto members = translate(
      "struct Stats { let evaluate(const let& x) const & noexcept { return x.mean(), x.sum(); } };",
      "members.pls");
  if (members.find("return std::tuple{x.mean(), x.sum()};") == std::string::npos) return 6;
  const auto record = translate(
      "class Stats { public: let scores = f(); let summary() const; }; "
      "inline let Stats::summary() const { let avg = scores.mean(); return avg, scores.sum(); }",
      "Stats.h");
  for (auto fragment : {"::letpp::Field<decltype(f())> scores = f();",
                        "inline ::letpp::Result auto Stats::summary() const",
                        "const ::letpp::Payload auto avg", "return std::tuple{avg, scores.sum()}"})
    if (record.find(fragment) == std::string::npos) return 7;
  const auto chain = translate("let x = y = z = make_once();", "chain.pls");
  const auto shadow = translate("let grades, weights = grades(scores);", "grades.pls");
  if (shadow.find("const auto pls_result_0 = grades(scores); const auto& [grades, weights] = pls_result_0;") == std::string::npos) return 8;
  if (translate("let a,b = lookup(x);", "plain.pls").find("const auto [a, b] = lookup(x);") == std::string::npos) return 9;
  const std::string native = "auto [a,b] = f();";
  if (!translate(native, "native.pls").ends_with(native)) return 10;
  if (translate("let _,_,x = f();", "discard.pls").find("pls_discard_") == std::string::npos) return 11;
  if (chain.find("make_once()") == std::string::npos || chain.find("make_once()") != chain.rfind("make_once()")) return 5;
  // f-strings in format / format
  const auto fs = translate(R"test(void f() {
  out.format("My name is {name} and I am {age:>3} years old, {{ok}} {p.score:.2f} {std::max(a, b)}");
  out.format("{} of {}", 3, 10);
  out.format("{x}, {x}", opts);
  out.format("{m[\"key\"]} {s.substr(0, 3)} {ok ? \"yes\" : \"no\"} {n > 1 ? 1 : 2:>4} {a::b::c} {x=} {x * 2 = :.1f} {a == b}");
  out.format("{v:{width}.{prec}f} {w:>{n + 1}}");
  out.format(R"({m["key"]} and {name.substr(0, 2)})");
})test", "fstring.pls");
  for (auto fragment : {"out.format(\"My name is {} and I am {:>3} years old, {{ok}} {:.2f} {}\", name, age, p.score, std::max(a, b));",
                        "out.format(\"{} of {}\", 3, 10);", "out.format(\"{}, {}\", x, x, opts);",
                        "out.format(\"{} {} {} {:>4} {} x={} x * 2 = {:.1f} {}\", m[\"key\"], s.substr(0, 3), ok ? \"yes\" : \"no\", n > 1 ? 1 : 2, a::b::c, x, x * 2, a == b);",
                        "out.format(\"{:{}.{}f} {:>{}}\", v, width, prec, w, n + 1);",
                        "out.format(\"{} and {}\", m[\"key\"], name.substr(0, 2));"})
    if (fs.find(fragment) == std::string::npos) { std::cerr << "missing " << fragment << '\n'; return 20; }
  try {
    translate("void f() { out.format(\"{} and {name}\", 1); }", "mix.pls");
    return 21;
  } catch (const std::runtime_error& error) {
    if (!std::string_view(error.what()).starts_with("mix.pls:1:")) return 22;
  }
  // A file asks for the extra syntax by including <pluss/tils/niche.h> itself, before its first line of code.
  const std::filesystem::path folder = std::filesystem::temp_directory_path() / "pluss_niche_include_test";
  std::filesystem::create_directories(folder);
  const auto asks = [&](const std::string& text) {
    const std::filesystem::path file = folder / "probe.cpp";
    std::ofstream(file, std::ios::trunc) << text;
    return pluss_cli::letpp::is_source(file);
  };
  if (!asks("#include <pluss/tils/niche.h>\nint main() {}\n")) return 30;
  if (!asks("// notes\n/* a\n   block */\n  #  include \"pluss/tils/niche.h\"\nint main() {}\n")) return 31;
  if (!asks("#pragma once\n#include <vector>\n#include <pluss/tils/niche.h>\nint main() {}\n")) return 32;
  if (asks("#include <pluss/tils.h>\nint main() {}\n")) return 33;
  if (asks("#include <pluss/tils/let.h>\nint main() {}\n")) return 34;
  if (asks("#include <pluss/tils/kit/output.h>\nint main() {}\n")) return 35;
  if (asks("// #include <pluss/tils/niche.h>\nint main() {}\n")) return 36;
  if (asks("/* #include <pluss/tils/niche.h> */\nint main() {}\n")) return 37;
  if (asks("int main() {}\n#include <pluss/tils/niche.h>\n")) return 38;
  if (asks("")) return 39;
  std::filesystem::remove_all(folder);
  return 0;
}
