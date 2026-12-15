#include "../tools/pluss_cli/ask_compose.h"
#include "../tools/pluss_cli/ask_algorithm.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace fs = std::filesystem;

void u16(std::string& bytes, std::uint16_t value) {
  bytes += static_cast<char>(value & 255);
  bytes += static_cast<char>((value >> 8) & 255);
}
void u32(std::string& bytes, std::uint32_t value) {
  for (int shift = 0; shift < 32; shift += 8) bytes += static_cast<char>((value >> shift) & 255);
}
void field(std::string& bytes, const std::string& value) {
  u16(bytes, static_cast<std::uint16_t>(value.size()));
  bytes += value;
}
void row(std::string& bytes, const std::string& name, const std::string& signature) {
  field(bytes, "qit/api/series/" + name);
  field(bytes, "PlussQit/docs/sphinx/api/series/" + name + ".md");
  field(bytes, "Series::" + name);
  const std::string facts = signature + "\nA documented Series method.";
  u32(bytes, static_cast<std::uint32_t>(facts.size())); bytes += facts;
  u32(bytes, static_cast<std::uint32_t>(signature.size())); bytes += signature;
}
bool require(bool value, const char* message) {
  if (!value) std::cerr << "ask native test: " << message << '\n';
  return value;
}

int main() {
  const fs::path root = fs::temp_directory_path() /
      ("pluss_ask_native_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  fs::create_directories(root / "share/pluss/docs");
  const fs::path docs = root / "share/pluss/docs";
  std::string index = "PLASKIDX1";
  u32(index, 4);
  row(index, "sqrt", "Series Series::sqrt() const");
  row(index, "mean", "Series Series::mean() const");
  row(index, "abs", "Series Series::abs() const");
  row(index, "sum", "Series Series::sum() const");
  const std::map<std::string, std::uint32_t> terms = {{"abs", 2}, {"mean", 1}, {"sqrt", 0}, {"sum", 3}};
  u32(index, static_cast<std::uint32_t>(terms.size()));
  for (const auto& [term, id] : terms) {
    field(index, term); u32(index, 1); u32(index, id); u16(index, 3);
  }
  std::ofstream(docs / "ask-index.bin", std::ios::binary) << index;
  std::ofstream(docs / "series_knowledge.json") << R"({"version":1,"operations":[
    {"rule":"sqrt","inputs":["SeriesAny"],"output":"$0","method":"sqrt","kind":"transform","aliases":["square roots"],"slug":"qit/api/series/sqrt","signature":"Series Series::sqrt() const","arguments":""},
    {"rule":"mean","inputs":["Series1D"],"output":"SeriesScalar","method":"mean","kind":"reduction","aliases":["mean"],"slug":"qit/api/series/mean","signature":"Series Series::mean() const","arguments":""},
    {"rule":"abs","inputs":["SeriesAny"],"output":"$0","method":"abs","kind":"transform","aliases":["absolute value"],"slug":"qit/api/series/abs","signature":"Series Series::abs() const","arguments":""},
    {"rule":"sum","inputs":["Series1D"],"output":"SeriesScalar","method":"sum","kind":"reduction","aliases":["sum"],"slug":"qit/api/series/sum","signature":"Series Series::sum() const","arguments":""}
  ]})";
  std::ofstream(docs / "series_cases.json") << R"({"version":1,"examples":[
    {"input_type":"Series1D","steps":["sqrt","mean"],"output_type":"SeriesScalar"},
    {"input_type":"Series1D","steps":["abs","sum"],"output_type":"SeriesScalar"}
  ]})";
  pluss_cli::ask::SearchIndex search;
  bool okay = require(search.load(docs / "ask-index.bin"), "load binary index");
  auto found = search.rank("Series::mean", 1);
  okay &= require(!found.empty() && found[0]->slug == "qit/api/series/mean", "rank exact method");
  const auto* suggested = search.suggest("Series::meen");
  okay &= require(suggested && suggested->slug == "qit/api/series/mean", "suggest typo");
  const auto program = pluss_cli::ask::compose_series(root, search,
      "Create a Series from [1, 4, 9], take square roots, then compute mean");
  okay &= require(program && program->code.find("input.sqrt()") != std::string::npos &&
                  program->code.find("result.mean()") != std::string::npos, "compose Series chain");
  const auto goal = pluss_cli::ask::compose_series(root, search,
      "Find the mean of square roots of Series [1, 4, 9]");
  okay &= require(goal && goal->code.find("input.sqrt().mean()") != std::string::npos, "compose goal-first chain");
  okay &= require(!pluss_cli::ask::compose_series(root, search,
      "Plot [1, 4, 9] and compute mean"), "refuse unhandled intent");
  const std::string manifest = R"([{"slug":"qit/api/series/mean","source":"mean.md","title":"Series::mean"},{"slug":"qit/api/series/new","source":"new.md","title":"Series::new"}])";
  const std::string published = R"({"entries":[{"slug":"qit/api/series/mean","terms":"mean series"},{"slug":"qit/api/series/new","terms":"new series"}]})";
  okay &= require(search.load_published(manifest, published), "load published index");
  found = search.rank("Series::new", 1);
  okay &= require(!found.empty() && found[0]->slug == "qit/api/series/new", "find new published method");
  okay &= require(search.save_binary(docs / "published.bin"), "cache published index");
  pluss_cli::ask::SearchIndex restored;
  okay &= require(restored.load(docs / "published.bin"), "reload cached index");
  found = restored.rank("Series::new", 1);
  okay &= require(!found.empty() && found[0]->slug == "qit/api/series/new", "search cached published index");
  pluss_cli::ask::SearchIndex manifest_only;
  okay &= require(manifest_only.load(docs / "ask-index.bin") &&
                  manifest_only.load_manifest_only(manifest), "load manifest without published term index");
  found = manifest_only.rank("Series::new", 1);
  okay &= require(!found.empty() && found[0]->slug == "qit/api/series/new", "find new manifest method");
  found = manifest_only.rank("Series::mean", 1);
  okay &= require(!found.empty() && found[0]->slug == "qit/api/series/mean", "preserve bundled postings");
  okay &= require(manifest_only.save_binary(docs / "manifest.bin"), "cache manifest-only index");
  pluss_cli::ask::SearchIndex manifest_restored;
  okay &= require(manifest_restored.load(docs / "manifest.bin"), "reload manifest-only index");
  found = manifest_restored.rank("Series::new", 1);
  okay &= require(!found.empty() && found[0]->slug == "qit/api/series/new", "search cached manifest-only index");
  // Retrieval on a small index of its own: names taken apart, other words for an operation, swapped letters.
  {
    using pluss_cli::ask::identifier_parts;
    const auto known = [](const std::string& word) { return word == "mean" || word == "ing"; };
    okay &= require(identifier_parts("movmean", known) == std::vector<std::string>{"mov", "mean"}, "split a joined name");
    okay &= require(identifier_parts("moving", known) == std::vector<std::string>{"moving"}, "keep a word's ending");
    okay &= require(identifier_parts("DirectStepModel", known) == std::vector<std::string>{"direct", "step", "model"},
                    "split a class name");
    okay &= require(pluss_cli::ask::edit_distance("movmaen", "movmean", 7) == 1, "a swap is one typo");
    okay &= require(pluss_cli::ask::says({"round", "a", "series", "down"}, "round down"), "an idiom with words between");
    okay &= require(!pluss_cli::ask::says({"down", "then", "round"}, "round down"), "an idiom keeps its order");

    std::string small = "PLASKIDX1";
    u32(small, 3);
    row(small, "mean", "Series Series::mean() const");
    row(small, "movmean", "Series Series::movmean(std::int64_t window) const");
    row(small, "movmax", "Series Series::movmax(std::int64_t window) const");
    u32(small, 1);
    field(small, "mean"); u32(small, 2); u32(small, 0); u16(small, 5); u32(small, 1); u16(small, 5);
    std::ofstream(docs / "small.bin", std::ios::binary) << small;
    pluss_cli::ask::SearchIndex ranked;
    okay &= require(ranked.load(docs / "small.bin"), "load ranking index");
    for (const char* question : {"rolling mean of a Series", "moving average over a Series"}) {
      const auto best = ranked.rank(question, 1);
      okay &= require(!best.empty() && best[0]->slug == "qit/api/series/movmean", question);
    }
    const auto plain = ranked.rank("mean of a Series", 1);
    okay &= require(!plain.empty() && plain[0]->slug == "qit/api/series/mean", "the plain method stays first");
    const auto misspelt = ranked.suggest("Series::movmaen");
    okay &= require(misspelt && misspelt->slug == "qit/api/series/movmean", "suggest past a swap");
  }
  const fs::path algorithms = root / "share/pluss/ask/algorithms";
  fs::create_directories(algorithms);
  std::ofstream(algorithms / "index.json") << R"(["solver.json"])";
  std::ofstream(algorithms / "solver.json") << R"contract({
    "version":2,"id":"solver","title":"Checked solver","template":"solver.cpp",
    "code_marker":"int main()","description":"A checked numerical workflow.",
    "usage":"pluss run main.cpp","match":{"required":[["root"],["bisection","bisect"]],
    "accepted":["find","the","a","root","with","bisection","bisect","please"]},
    "inputs":["interval"],"preconditions":["interval is finite"],"checks":["root residual is small"],
    "references":["https://plussible.org/docs/qit/api/series/sum"]
  })contract";
  std::ofstream(algorithms / "solver.cpp") << "int main() { return 0; }\n";
  const auto algorithm = pluss_cli::ask::algorithm_contract_answer(root, "find a root with bisection");
  okay &= require(algorithm && algorithm->find("int main()") != std::string::npos,
                  "render algorithm from contract");
  okay &= require(!pluss_cli::ask::algorithm_contract_answer(root, "find a root with bisection and plot"),
                  "refuse unaccounted algorithm request");
  okay &= require(!pluss_cli::ask::parse_algorithm_contract(R"contract({
    "version":2,"id":"bad","title":"Bad","template":"../escape.cpp","code_marker":"int main()",
    "description":"bad","usage":"bad","match":{"required":[["bad"]],"accepted":[]},
    "references":["https://plussible.org/docs"]
  })contract"), "reject contract path traversal");
  std::error_code ignored;
  fs::remove_all(root, ignored);
  if (okay) std::cout << "native ask index and composer: passed\n";
  return okay ? 0 : 1;
}
