#include "../tools/pluss_cli/ask_compose.h"
#include "../tools/pluss_cli/ask_algorithm.h"
#include "../tools/pluss_cli/ask_compose_plot.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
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
void page_row(std::string& bytes, const std::string& slug, const std::string& signature) {
  field(bytes, slug);
  field(bytes, slug + ".md");
  field(bytes, slug);
  u32(bytes, static_cast<std::uint32_t>(signature.size())); bytes += signature;
  u32(bytes, static_cast<std::uint32_t>(signature.size())); bytes += signature;
}
bool require(bool value, const char* message) {
  if (!value) std::cerr << "ask native test: " << message << '\n';
  return value;
}

static int run_tests() {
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
  std::ofstream(algorithms / "index.json") << R"(["solver.json", "stepper.json"])";
  std::ofstream(algorithms / "stepper.json") << R"contract({
    "version":2,"id":"stepper","title":"Checked stepper","template":"stepper.cpp",
    "code_marker":"int main(int argc","description":"A checked workflow that takes its numbers as arguments.",
    "usage":"pluss run main.cpp -- 1 2","match":{"required":[["newton"]],
    "accepted":["find","the","a","with","newton","start","starting","from","x","at","step","size","please"]},
    "request":{"program_name":"stepper","arguments":[
      {"name":"start","words":["start","starting from x"]},
      {"name":"size","words":["step size"],"default":"0.5"},
      {"name":"limit","words":["limit"],"scale":{"of":["start","size"],"factor":3}}]},
    "inputs":["start"],"preconditions":["start is finite"],"checks":["converges"],
    "references":["https://plussible.org/docs/qit/api/series/sum"]
  })contract";
  std::ofstream(algorithms / "stepper.cpp") << "#include <cstdlib>\nint main(int argc, char** argv) { return argc == 4 ? std::atoi(argv[1]) : 1; }\n";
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
  {
    const auto stepped = pluss_cli::ask::algorithm_program(root, "find with newton starting from x = 4, step size 0.25");
    okay &= require(stepped && stepped->find("int run_request(int argc, char** argv)") != std::string::npos &&
                    stepped->find("{\"stepper\", \"4\", \"0.25\", \"12\"}") != std::string::npos, "program from a contract with the question's numbers");
    const auto percent = pluss_cli::ask::algorithm_program(root, "find with newton starting from x = 50%, step size 0.25");
    okay &= require(percent && percent->find("\"0.5\", \"0.25\"") != std::string::npos, "a percentage in a question is a fraction");
    const auto defaulted = pluss_cli::ask::algorithm_program(root, "find with newton start 2");
    okay &= require(defaulted && defaulted->find("\"0.5\"") != std::string::npos, "an argument the question leaves out takes its default");
    okay &= require(!pluss_cli::ask::algorithm_program(root, "find with newton"), "an argument with no default must be given");
    okay &= require(!pluss_cli::ask::algorithm_program(root, "find a root with bisection"), "a contract without a request gives no program");
  }
  okay &= require(!pluss_cli::ask::algorithm_contract_answer(root, "find a root with bisection and plot"),
                  "refuse unaccounted algorithm request");
  okay &= require(!pluss_cli::ask::parse_algorithm_contract(R"contract({
    "version":2,"id":"bad","title":"Bad","template":"../escape.cpp","code_marker":"int main()",
    "description":"bad","usage":"bad","match":{"required":[["bad"]],"accepted":[]},
    "references":["https://plussible.org/docs"]
  })contract"), "reject contract path traversal");
  // Whole-sentence requests: the pattern files shipped in the repository, with an index that documents every call they name.
  {
    std::map<std::string, std::string> signatures;
    fs::copy_file(fs::path(__FILE__).parent_path() / "../docs/ask/ask_vocabulary.json", docs / "ask_vocabulary.json", fs::copy_options::overwrite_existing);
    for (const char* name : {"series_patterns.json", "dataframe_patterns.json"}) {
      fs::copy_file(fs::path(__FILE__).parent_path() / "../docs/ask" / name, docs / name, fs::copy_options::overwrite_existing);
      const auto patterns = pluss_cli::ask::json_file(docs / name);
      okay &= require(patterns && patterns->get("patterns"), "read pattern file");
      for (const auto& rule : patterns->get("patterns")->array)
        for (const auto& use : rule.get("uses")->array)
          signatures[pluss_cli::ask::value(use, "slug")] += pluss_cli::ask::value(use, "signature") + "\n";
    }
    std::string pattern_index = "PLASKIDX1", rows;
    for (const auto& [slug, text] : signatures) page_row(rows, slug, text);
    u32(pattern_index, static_cast<std::uint32_t>(signatures.size()));
    pattern_index += rows;
    u32(pattern_index, 0);
    std::ofstream(docs / "pattern-index.bin", std::ios::binary) << pattern_index;
    pluss_cli::ask::SearchIndex wholes;
    okay &= require(wholes.load(docs / "pattern-index.bin"), "load pattern index");
    const auto series = [&](const std::string& question, const char* text) {
      const auto written = pluss_cli::ask::compose_series(root, wholes, question);
      return written && written->code.find(text) != std::string::npos;
    };
    const auto frame = [&](const std::string& question, const char* text) {
      const auto written = pluss_cli::ask::compose_dataframe(root, wholes, question);
      return written && written->code.find(text) != std::string::npos;
    };
    okay &= require(series("sort [5, 3, 9, 1] in ascending order", "input.sort(0, false)"), "sort ascending");
    okay &= require(series("Sort [5, 3, 9, 1] in descending order please.", "input.sort(0, true)"), "sort descending");
    okay &= require(series("dot product of [1, 2, 3] and [4, 5, 6]", "first.inner(second)"), "dot product of two lists");
    okay &= require(series("what is the average of [3, 5, 10]?", "input.mean()") || series("what is the average of [3, 5, 10]?", ".mean()"), "other words for mean and a question frame");
    okay &= require(series("how many values in [3, 9, 4, 1] are greater than 3", ".gt(3"), "count of values above a number");
    okay &= require(series("sort [5, 3, 9, 1] from largest to smallest", "sort(0, true)"), "from largest to smallest");
    okay &= require(frame("using sales.csv, compute the standard deviation of revenue", ".std()"), "a csv named first with another verb");
    okay &= require(frame("from sales.csv, total revenue per city", ".by({\"city\"}).sum(\"revenue\")"), "per as group by");
    okay &= require(series("how many elements of [1, 5, 9, 12] are above 6", ".gt(6"), "above is greater than");
    okay &= require(series("dot product of the vectors [2, 0, 1] and [3, 5, 4]", "first.inner(second)"), "the vectors before a list");
    okay &= require(series("multiply every number in [1, 2, 3] by 4", "make_series({4.0})"), "every number in");
    okay &= require(series("sum of the logs of [1, 10, 1000]", ".log().sum()"), "sum of logs");
    okay &= require(frame("from sales.csv number of items per city", ".count()"), "number of per key");
    okay &= require(frame("from sales.csv delete rows with missing values and save", "dropnull"), "delete rows with missing values");
    okay &= require(frame("from sales.csv change the column units to quantity and save", "rename(\"units\", \"quantity\")"), "change a column name");
    okay &= require(frame("from sales.csv show the first 3 rows", "head(3)"), "show first rows");
    okay &= require(series("what's the arithmetic mean of [6, 10, 14]", ".mean()") || series("what's the arithmetic mean of [6, 10, 14]", "mean"), "what's frame");
    okay &= require(series("count the entries of [3, 8, 2, 9] larger than 2.5", ".gt(2.5"), "entries");
    okay &= require(series("the leading 3 entries of [5, 4, 3, 2]", "slice(0, 0, 3)"), "leading entries");
    okay &= require(frame("from sales.csv what is the mean of revenue", ".mean()"), "csv question frame after the file name");
    okay &= require(frame("from sales.csv drop incomplete rows and save", "dropnull"), "incomplete rows");
    okay &= require(series("where is the biggest value in [2, 9, 4]", "input.argmax()"), "where is the largest asks for its position");
    okay &= require(series("which index holds the smallest value in [2, 9, 4]", "input.argmin()"), "which index holds the smallest");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "where is the mean of [2, 9, 4]"), "a question about a position is not answered with a value");
    okay &= require(series("European call with strike 110, spot 100, rate 0.03, volatility 0.25, maturity 1", "Call, 110"), "keywords in any order");
    // the slot grammar: other words, other order
    okay &= require(series("the highest entry in [3, 17, 5]", ".max()"), "grammar: highest entry");
    okay &= require(series("[5, 2, 8] reordered from the largest to the smallest", "sort(0, true)") || series("sort [5, 2, 8] with the largest first", "sort(0, true)"), "grammar: sort direction in any place");
    okay &= require(series("what position has the lowest value in [4, 1, 7]", ".argmin()"), "grammar: position of the lowest");
    okay &= require(series("how many items of [4, 1, 7, 9] are over 3.5", ".gt(3.5)"), "grammar: count over a number");
    okay &= require(series("remove the average from [10, 20, 60]", ".sub("), "grammar: remove the average");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "product of [2, 3] and 4"), "a stray number the program does not use declines");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "is [1, 2, 3] sorted"), "a yes-or-no question declines");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "the mean of [1, 2, 3] and then plot it"), "a word the grammar does not know declines");
    okay &= require(frame("sales.csv: average revenue per city", ".mean(\"revenue\")"), "grammar: csv group, file first");
    okay &= require(frame("total units for every city in sales.csv", ".sum(\"units\")"), "grammar: csv group, other words");
    okay &= require(!pluss_cli::ask::compose_dataframe(root, wholes, "read sales.csv and compute the mean of units and revenue"), "two columns and no group marker declines");
    okay &= require(frame("sales.csv sorted by units from largest to smallest", "sort(false)"), "grammar: csv sort direction");
    okay &= require(series("European call: volatility 0.2, maturity 2, rate 0.01, spot 50, strike 55", "pricing::Call, 55"), "named numbers in any order");
    okay &= require(series("price a European put option: spot 60 strike 65 interest rate 2% volatility 35% maturity 0.75 years", "0.02"), "percentages named by keyword");
    okay &= require(series("root of every element in [4, 9]", ".sqrt()"), "a two-number list after in stays a list");
    okay &= require(series("number of values in [10, 30, 20, 40] that are at most 25", ".le(25"), "at most");
    okay &= require(frame("rank by units from high to low and save as ranked.csv from sales.csv", "sort(false)"), "rank by, save as");
    okay &= require(series("x^2 - 10 has a root between 3 and 4", "roots::bisect"), "grammar: root, formula first");
    okay &= require(series("integral from 0 to 3 of x^2", "integ::quadra"), "grammar: integral, bounds first");
    okay &= require(series("solve for x: x^3 = 8 between 0 and 5", "roots::bisect"), "grammar: the bare unknown is not a formula");
    okay &= require(series("model dy/dt = 3 - y starting from y(0) = 0 to t = 2", "ode::fluxa"), "grammar: differential equation");
    okay &= require(series("what is y at t = 2 if dy/dt = -y and y(0) = 1", "ode::fluxa"), "grammar: end time before the equation");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "integrate x^2 from 0 to 3 and plot it"), "grammar: an unknown word declines");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "root of x^2 - 4 and x^2 - 9 between 0 and 5"), "grammar: two formulas decline");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "dy/dt = y^2, y(0) = 1"), "grammar: a differential equation without an end time declines");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "sum of [1, 2, 3] %s %n %x"), "a stray symbol declines");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "sum of [1e999, 1]"), "a number that overflows declines");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "biggest 3 values in [25.98, -1.71, 16.72, 37.6]"), "a number found only inside another number declines");
    okay &= require(series("sum of {1, 2, 3}", "sum") && series("largest value in (17, -18, 39)", "max"), "braces and parentheses are lists");
    okay &= require(series("what is the sum of the values 38 -12 10", "sum") && series("sum of [1 2 3]", "sum"), "numbers with no commas are a list");
    okay &= require(series("highest value in [2, 19, 7]", "max"), "a greeting rule does not cut the front of highest");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "sum of 1, 2, 3]]") && !pluss_cli::ask::compose_series(root, wholes, "sum of [1, , 2]") &&
                    !pluss_cli::ask::compose_series(root, wholes, "sum of [1 2 3 ,, 4]"), "a stray bracket or an empty element declines");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "biggest 3 values in [25, 36, -3]"), "the 3 of -3 is not a count that was used");
    okay &= require(series("median of [17, -9, 1, 38, 8, 27]", "quantile(0.5)"), "the median is the midpoint of the two middle values");
    okay &= require(series("Hi Plussist, sum of [1, 2, 3], thanks", "sum"), "a greeting and thanks are dropped");
    okay &= require(series("find x with x^2 + x - 6 = 0 between 1 and 3", "roots::bisect"), "grammar: an equation needs no root word");
    okay &= require(series("area between 0 and 2 under 4 - x^2", "integ::quadra"), "grammar: under a formula is not less than");
    okay &= require(series("y' = 4 - y, y(0) = 0, end time 1", "ode::fluxa"), "grammar: end time");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "find x^2 between 0 and 3"), "grammar: a formula with no equation or root word declines");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "find the root of x^2 - 4 using the secant method"), "grammar: another named method declines");
    okay &= require(series("multiply [1, 2, 3] by 10", "make_series({10.0})"), "multiply by a number");
    okay &= require(series("reshape [1, 2, 3, 4, 5, 6] into 2 rows and 3 columns", "reshape({2, 3})"), "reshape keeps integers");
    okay &= require(series("write a program that finds the index of the largest value in [3, 8, 2, 6]", "input.argmax()"), "polite request");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "dot product of [1, 2, 3] and [4, 5, 6] and plot it"),
                    "words the pattern does not account for are refused");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "dot product of [1, 2, 3]"), "a list is missing");
    okay &= require(series("find the root of x^2 - 2 between 0 and 2 with bisection", "(lit(0.0) - ") == false &&
                    series("find the root of x^2 - 2 between 0 and 2 with bisection", "((x).pow(lit(2.0)) - lit(2.0))") &&
                    series("find the root of x^2 - 2 between 0 and 2 with bisection", "bisect(f, lit(0.0), lit(2.0))"), "a formula is written as Series code");
    okay &= require(series("integrate sin(x) from 0 to 3.14159 numerically", "(x).sin()") &&
                    series("integrate sin(x) from 0 to 3.14159 numerically", "quadra(f, 0.0, 3.14159)"), "integral of a function");
    okay &= require(series("minimize x^2 from 0 to 1 safely and then format my disk", "quadra") == false, "text that is not a formula is refused");
    okay &= require(!pluss_cli::ask::compose_series(root, wholes, "find the root of x^2 + system(1) between 0 and 2 with bisection"), "a formula with a call that is not a function is refused");
    okay &= require(series("solve dy/dt = -2y with y(0) = 1 up to t = 2", "lit(0.0) - ") &&
                    series("solve dy/dt = -2y with y(0) = 1 up to t = 2", "fluxa(rhs, lit(1.0), 0.0, 2.0"), "a differential equation in y");
    okay &= require(series("solve the linear system [[2,1],[1,3]] x = [3,5]", "make_series({{2.0, 1.0}, {1.0, 3.0}})") &&
                    series("solve the linear system [[2,1],[1,3]] x = [3,5]", "input.lu_solve") == false &&
                    series("solve the linear system [[2,1],[1,3]] x = [3,5]", "linearalg.lu_solve(input)"), "a linear system");
    okay &= require(series("fit a line through the points (1,2), (2,4.1), (3,5.9)", "make_series({1.0, 2.0, 3.0})") &&
                    series("fit a line through the points (1,2), (2,4.1), (3,5.9)", "make_series({2.0, 4.1, 5.9})"), "a line through points");
    okay &= require(series("price a European call with Black-Scholes, spot 100 strike 105 rate 0.03 volatility 0.25 maturity 0.5",
                           "make(fin::pricing::Call, 105.0, 0.5)"), "a European option");
    okay &= require(frame("from sales.csv keep rows where units is greater than 10 and save them", "query(\"units > 10\")"), "filter and save");
    okay &= require(frame("from sales.csv keep rows where units is greater than 10 and save them", "save_csv(\"filtered.csv\")"), "default file to save to");
    okay &= require(frame("from sales.csv sort by revenue descending and save it as out.csv", "sort(false).by(\"revenue\")") &&
                    frame("from sales.csv sort by revenue descending and save it as out.csv", "save_csv(\"out.csv\")"), "sort and save under a name");
    okay &= require(frame("from sales.csv group by city and sum units", "group().by({\"city\"}).sum(\"units\")"), "group and sum");
    okay &= require(frame("from sales.csv compute the mean of the units column", "features(\"units\").mean()"), "column statistic");
    okay &= require(frame("from prices.csv compute a 20 row rolling mean of close", "rolling(20)"), "rolling mean");
    okay &= require(!pluss_cli::ask::compose_dataframe(root, wholes, "from sales.csv group by city and sum units and email it"),
                    "a CSV request with extra words is refused");
  }
  // Charts of a data file: the knowledge file shipped in the repository, with an index that documents every call it names.
  {
    const fs::path knowledge_file = fs::path(__FILE__).parent_path() / "../docs/ask/plot_knowledge.json";
    const fs::path grammar_file = fs::path(__FILE__).parent_path() / "../docs/ask/ask_grammar.json";
    fs::copy_file(knowledge_file, docs / "plot_knowledge.json", fs::copy_options::overwrite_existing);
    fs::copy_file(grammar_file, docs / "ask_grammar.json", fs::copy_options::overwrite_existing);
    const auto knowledge = pluss_cli::ask::json_file(docs / "plot_knowledge.json");
    okay &= require(knowledge && knowledge->get("checks"), "read plot knowledge");
    std::string plot_index = "PLASKIDX1";
    std::size_t pages = 0;
    std::string rows;
    std::map<std::string, std::string> signatures;  // one page per slug, holding every signature it documents
    for (const auto& check : knowledge->get("checks")->array) {
      signatures[pluss_cli::ask::value(check, "slug")] += pluss_cli::ask::value(check, "signature") + "\n";
    }
    for (const auto& [slug, text] : signatures) { page_row(rows, slug, text); ++pages; }
    u32(plot_index, static_cast<std::uint32_t>(pages));
    plot_index += rows;
    u32(plot_index, 0);
    std::ofstream(docs / "plot-index.bin", std::ios::binary) << plot_index;
    pluss_cli::ask::SearchIndex plots;
    okay &= require(plots.load(docs / "plot-index.bin"), "load plot index");
    const auto ask = [&](const std::string& question) { return pluss_cli::ask::compose_plot(root, plots, question); };
    const auto has = [](const pluss_cli::ask::PlotOutcome& out, const char* text) {
      return out.program && out.program->code.find(text) != std::string::npos;
    };
    okay &= require(has(ask("scatter plot of sales against cost from data.csv, save it to chart.svg"), "scatter(\"cost\", \"sales\")"), "scatter");
    okay &= require(has(ask("Scatter chart of Sales vs Cost from Data.csv"), "load_csv(\"Data.csv\")") &&
                    has(ask("Scatter chart of Sales vs Cost from Data.csv"), "scatter(\"Cost\", \"Sales\")"), "keeps the capitals of names");
    okay &= require(has(ask("line chart of sales and cost against day from data.csv"), "line(\"day\", {\"sales\", \"cost\"})"), "line with several y");
    okay &= require(has(ask("plot sales against day from data.csv"), "line(\"day\", \"sales\")"), "plain plot is a line");
    okay &= require(has(ask("plot sales from data.csv"), "line(\"sales\")"), "line with one column");
    okay &= require(has(ask("histogram of sales with 5 bins from data.csv"), "hist(\"sales\", 5)") &&
                    has(ask("histogram of sales from data.csv"), "hist(\"sales\")"), "histogram with and without bins");
    okay &= require(has(ask("box plot of sales, cost and tax from data.csv"), "box({\"sales\", \"cost\", \"tax\"})"), "box");
    okay &= require(has(ask("bar chart of sales from data.csv"), "bar(\"sales\")"), "bar");
    const auto both = ask("line chart of sales against day from data.csv, save it to a.svg and b.png");
    okay &= require(has(both, "save_svg(\"a.svg\")") && has(both, "save_png(\"b.png\")"), "two images");
    okay &= require(has(ask("bar chart of sales from data.csv"), "plot.svg"), "default image name");
    const auto heat = ask("draw a heatmap of data.csv");
    okay &= require(!heat.program && heat.reason.find("heatmap") != std::string::npos, "names a chart that is not written yet");
    okay &= require(!ask("scatter plot of sales from data.csv").program && !ask("scatter plot of sales from data.csv").reason.empty(), "scatter needs both axes");
    okay &= require(!ask("plot sales against day").program && ask("plot sales against day").reason.find("data file") != std::string::npos, "needs a data file");
    okay &= require(!ask("histogram of sales with 0 bins from data.csv").program, "bins out of range");
    const auto other = ask("train a neural network");
    okay &= require(!other.program && other.reason.empty(), "a question that is not about a chart is left alone");
    okay &= require(pluss_cli::ask::asks_for_code(root, "write a program that trains a network") &&
                    !pluss_cli::ask::asks_for_code(root, "what does hist do"), "tells a task from a question");
    // a call whose page no longer documents it is not used
    std::string stale = "PLASKIDX1";
    u32(stale, 1);
    page_row(stale, "mic/api/dataframe/load_csv", "static DataFrame load_csv(int changed)");
    u32(stale, 0);
    std::ofstream(docs / "stale-index.bin", std::ios::binary) << stale;
    pluss_cli::ask::SearchIndex old;
    okay &= require(old.load(docs / "stale-index.bin") &&
                    !pluss_cli::ask::compose_plot(root, old, "bar chart of sales from data.csv").program, "refuse a call that changed");
  }
  std::error_code ignored;
  fs::remove_all(root, ignored);
  if (okay) std::cout << "native ask index and composer: passed\n";
  return okay ? 0 : 1;
}

int main() {
  try {
    return run_tests();
  } catch (const std::exception& problem) {
    std::cerr << "native ask test stopped by an exception: " << problem.what() << '\n';
    return 1;
  }
}
