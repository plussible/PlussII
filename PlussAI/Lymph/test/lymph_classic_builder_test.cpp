// lymph Builder against what it claims to do: it is a named registry whose benchmark() is selection::compare on the
// held models, and whose best()/worst() are classic fitted on every row. Each check does the call by hand and requires
// the same answer, exactly.

#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace lymph = pluss::ai::lymph;
namespace cls = pluss::ai::classic;
namespace sel = pluss::ai::lymph::selection;
namespace m = pluss::ai::lymph::models;
using pluss::ScalarType;
using pluss::Series;
using pluss::table::DataFrame;
using pluss::table::Shelf;

static int failures = 0;

static void check(bool ok, const std::string& what) {
  if (ok) return;
  ++failures;
  std::cout << "FAIL " << what << '\n';
}

static std::vector<double> flat(const Series& s) {
  return s.to(pluss::pCPU, ScalarType::Float64).reshape({-1}).contiguous().items<double>();
}

template <class F>
static bool refuses(F&& f) {
  try {
    f();
  } catch (const pluss::Error&) {
    return true;
  }
  return false;
}

static lymph::LabeledBatch make_batch(std::int64_t n, std::uint64_t seed) {
  lymph::LabeledBatch b{};
  b.features.x = pluss::series::randn({n, 3}, ScalarType::Float64, static_cast<std::int64_t>(seed)).to(pluss::pCPU, ScalarType::Float64);
  const Series s = b.features.x.select(1, 0) + b.features.x.select(1, 1) * 0.5;
  b.y = (s > 0.2).to(ScalarType::Float64);
  return b;
}

static DataFrame frame_of(const lymph::LabeledBatch& b, bool with_label) {
  std::vector<std::pair<std::string, Shelf>> cols;
  for (std::int64_t j = 0; j < 3; ++j) cols.emplace_back("f" + std::to_string(j), Shelf(b.features.x.select(1, j).contiguous()));
  if (with_label) cols.emplace_back("y", Shelf(b.y));
  return DataFrame(cols);
}

static m::Model fresh(const std::string& which) {
  if (which == "logistic") return m::logistic_regression();
  if (which == "tree") return m::decision_tree_classifier();
  if (which == "knn") return m::knn_classifier();
  return m::gaussian_nb_classifier();
}

static std::vector<std::string> kNames{"logistic", "tree", "knn", "bayes"};

static void registry_bookkeeping() {
  // Single, batch, map and unordered_map inject all register the models they were given.
  {
    m::Builder b;
    b.inject("logistic", fresh("logistic"));
    b.inject({{"tree", fresh("tree")}, {"knn", fresh("knn")}});
    check(b.names() == std::vector<std::string>({"logistic", "tree", "knn"}), "names are in insertion order");
    check(b.list() == b.names(), "list() with no argument is names()");
    check(b.list(2) == std::vector<std::string>({"logistic", "tree"}), "list(2) is the first two names");
    check(b.list(0).empty(), "list(0) is empty");
    check(b.list(99) == b.names(), "list(n) past the size is every name");
    check(b.list(-5) == b.names(), "list(negative) is every name");
    check(b.size() == 3 && !b.empty(), "size and empty");
    check(b.has("tree") && !b.has("bayes") && !b.has(""), "has");

    const DataFrame report = b.report();
    check(report.shape().first == 3, "report has one row per model");
    check(report.features() == std::vector<std::string>({"name", "task_kind", "trained", "stage_count"}), "report columns");
    check(b.report(1).shape().first == 1 && b.report(0).shape().first == 0 && b.report(99).shape().first == 3, "report(n) clamps like list(n)");

    // get() is the model that was registered: same spec as the one built by hand.
    check(b.get("tree").model_spec().value().family == fresh("tree").model_spec().value().family, "get returns the registered model");
    check(refuses([&] { (void)b.get("nope"); }), "get of an unknown name is refused");
    check(refuses([&] { (void)b.eject("nope"); }), "eject of an unknown name is refused");

    const m::Model out = b.eject("tree");
    check(out.model_spec().value().family == fresh("tree").model_spec().value().family, "eject returns the model");
    check(b.names() == std::vector<std::string>({"logistic", "knn"}) && !b.has("tree"), "eject removes it and keeps the order");
    b.inject("tree", out);
    check(b.names().back() == "tree", "a re-injected name goes to the end");
  }

  // Refusals: empty names, duplicates, and an atomic batch.
  {
    m::Builder b;
    b.inject("a", fresh("tree"));
    check(refuses([&] { b.inject("", fresh("tree")); }), "an empty name is refused");
    check(refuses([&] { b.inject("a", fresh("tree")); }), "a duplicate name is refused");
    check(refuses([&] { b.inject({{"x", fresh("tree")}, {"a", fresh("knn")}}); }), "a batch holding a registered name is refused");
    check(b.names() == std::vector<std::string>({"a"}), "a refused batch registers nothing");
    check(refuses([&] { b.inject({{"y", fresh("tree")}, {"y", fresh("knn")}}); }), "a batch repeating a name is refused");
    check(b.names() == std::vector<std::string>({"a"}), "a batch repeating a name registers nothing");
    check(refuses([&] { b.inject({{"y", fresh("tree")}, {"", fresh("knn")}}); }), "a batch with an empty name is refused");
    check(b.names() == std::vector<std::string>({"a"}), "a batch with an empty name registers nothing");
    const std::map<std::string, m::Model> clash{{"a", fresh("tree")}, {"z", fresh("knn")}};
    check(refuses([&] { b.inject(clash); }), "a map holding a registered name is refused");
    check(b.names() == std::vector<std::string>({"a"}), "a refused map registers nothing");
    const std::unordered_map<std::string, m::Model> uclash{{"a", fresh("tree")}, {"z", fresh("knn")}};
    check(refuses([&] { b.inject(uclash); }), "an unordered_map holding a registered name is refused");
    check(b.names() == std::vector<std::string>({"a"}), "a refused unordered_map registers nothing");
  }

  // Map ordering is by key; an unordered_map is registered in key order too, so the registry is the same on every run.
  {
    const std::map<std::string, m::Model> ordered{{"b", fresh("tree")}, {"a", fresh("knn")}, {"c", fresh("bayes")}};
    const std::unordered_map<std::string, m::Model> hashed{{"b", fresh("tree")}, {"a", fresh("knn")}, {"c", fresh("bayes")}, {"d", fresh("logistic")}};
    m::Builder from_map;
    from_map.inject(ordered);
    check(from_map.names() == std::vector<std::string>({"a", "b", "c"}), "a map registers in key order");
    m::Builder from_hash;
    from_hash.inject(hashed);
    check(from_hash.names() == std::vector<std::string>({"a", "b", "c", "d"}), "an unordered_map registers in key order");
    const m::Builder built = m::build(std::vector<std::pair<std::string, m::Model>>{{"q", fresh("tree")}, {"p", fresh("knn")}});
    check(built.names() == std::vector<std::string>({"q", "p"}), "build(vector) keeps the given order");
    check(m::build(ordered).names() == std::vector<std::string>({"a", "b", "c"}), "build(map) registers in key order");
    check(m::build().empty(), "build() is empty");
  }

  // The report says what is true of each model.
  {
    const lymph::LabeledBatch batch = make_batch(60, 3);
    m::Builder b;
    b.inject("trained", fresh("tree").learn(batch));
    b.inject("untrained", fresh("tree"));
    std::ostringstream text;
    text << b.report();
    const std::string s = text.str();
    check(s.find("true") != std::string::npos && s.find("false") != std::string::npos, "report separates trained from untrained");
    check(s.find("classification") != std::string::npos, "report names the task kind");
  }
}

static void expect_same_report(const sel::CompareReport& got, const sel::CompareReport& want, const std::string& tag) {
  check(got.trials.size() == want.trials.size(), tag + ": same trial count");
  if (got.trials.size() != want.trials.size()) return;
  for (std::size_t i = 0; i < got.trials.size(); ++i) {
    check(got.trials[i].name == want.trials[i].name, tag + ": trial " + std::to_string(i) + " name");
    const double a = got.trials[i].objective, c = want.trials[i].objective;
    check((std::isnan(a) && std::isnan(c)) || a == c, tag + ": trial " + std::to_string(i) + " objective equal exactly");
    check(got.trials[i].cv.report.folds.size() == want.trials[i].cv.report.folds.size(), tag + ": fold count");
    for (std::size_t f = 0; f < got.trials[i].cv.report.folds.size() && f < want.trials[i].cv.report.folds.size(); ++f) {
      check(flat(got.trials[i].cv.report.folds[f].metrics) == flat(want.trials[i].cv.report.folds[f].metrics),
            tag + ": trial " + std::to_string(i) + " fold " + std::to_string(f) + " metrics equal exactly");
    }
  }
  check(got.best_index == want.best_index && got.best_name == want.best_name, tag + ": same winner");
  check(got.ranked_indices == want.ranked_indices, tag + ": same ranking");
  check(got.objective_rank == want.objective_rank, tag + ": same ranks");
  check(got.objective_name == want.objective_name && got.objective_minimize == want.objective_minimize, tag + ": same objective");
}

static void benchmark_is_compare() {
  const lymph::LabeledBatch batch = make_batch(120, 21);
  m::Builder b;
  for (const auto& n : kNames) b.inject(n, fresh(n));

  sel::CrossValOptions cv{};
  cv.folds = 4;
  cv.random_state = 5;

  // Every overload, by hand.
  {
    const auto want = sel::compare(b.candidates(), batch, cv);
    const auto got = b.benchmark(batch, cv);
    expect_same_report(got.report, want.report, "LabeledBatch");
    check(b.benchmarked(), "benchmarked() after a benchmark");
    for (const auto& n : kNames) check(!b.get(n).trained(), n + ": the builder's own model is untouched by benchmark");
  }
  {
    const DataFrame x = frame_of(batch, false);
    const auto want = sel::compare(b.candidates(), x, batch.y, cv);
    const auto got = b.benchmark(x, batch.y, cv);
    expect_same_report(got.report, want.report, "(x, y)");
    const auto lab = b.benchmark(batch, cv);
    expect_same_report(got.report, lab.report, "(x, y) against the LabeledBatch form");
  }
  {
    const DataFrame frame = frame_of(batch, true);
    const lymph::DataFrameBatchOptions data{.label_feature = "y"};
    const auto want = sel::compare(b.candidates(), frame, data, cv);
    const auto got = b.benchmark(frame, data, cv);
    expect_same_report(got.report, want.report, "(frame, options)");
  }

  // Options reach compare: objective, policy, assess metrics and train options.
  {
    lymph::AssessOptions assess{};
    assess.metrics = {lymph::MetricKind::Accuracy, lymph::MetricKind::LogLoss};
    lymph::TrainOptions train{};
    train.random.seed = 11;
    const auto want = sel::compare(b.candidates(), batch, cv, train, assess, lymph::MetricKind::LogLoss, lymph::TuneObjectivePolicy::Minimize);
    const auto got = b.benchmark(batch, cv, train, assess, lymph::MetricKind::LogLoss, lymph::TuneObjectivePolicy::Minimize);
    expect_same_report(got.report, want.report, "LogLoss minimised");
    check(got.report.objective_minimize, "a loss is minimised");
  }

  // best() and worst() are classic fitted on every row, for the ranked first and last.
  {
    const auto result = b.benchmark(batch, cv);
    const std::int64_t first = result.report.ranked_indices.front();
    const std::int64_t last = result.report.ranked_indices.back();
    for (int which = 0; which < 2; ++which) {
      const std::int64_t index = which == 0 ? first : last;
      const std::string& name = kNames[static_cast<std::size_t>(index)];
      check(result.report.trials[static_cast<std::size_t>(index)].name == name, "ranked index points at the named trial");
      auto est = cls::make_classifier(fresh(name).model_spec().value()).move_value();
      check(est->learn(cls::LabeledBatch{{batch.features.x}, batch.y}).ok(), "classic fits every row");
      const m::Model chosen = which == 0 ? b.best() : b.worst();
      check(chosen.trained(), std::string(which == 0 ? "best" : "worst") + " is trained");
      check(flat(chosen.infer(batch.features)) == flat(est->infer(cls::FeatureBatch{batch.features.x}).value()),
            std::string(which == 0 ? "best" : "worst") + " (" + name + ") predicts as classic fitted on every row does");
    }
    check(b.best().trained() && b.has(result.report.best_name), "the winner is one of the registered names");
  }
}

static void benchmark_state() {
  const lymph::LabeledBatch batch = make_batch(80, 9);
  sel::CrossValOptions cv{};
  cv.folds = 3;
  cv.random_state = 1;

  m::Builder b;
  check(refuses([&] { (void)b.best(); }), "best before any benchmark is refused");
  check(refuses([&] { (void)b.worst(); }), "worst before any benchmark is refused");
  check(!b.benchmarked(), "a new builder has not benchmarked");
  check(refuses([&] { (void)b.benchmark(batch, cv); }), "benchmark of an empty builder is refused");

  b.inject("tree", fresh("tree"));
  b.inject("knn", fresh("knn"));
  (void)b.benchmark(batch, cv);
  check(b.benchmarked(), "benchmarked after benchmark");

  // The remembered result describes the models that were benchmarked; once the registry changes it no longer does.
  b.inject("bayes", fresh("bayes"));
  check(!b.benchmarked() && refuses([&] { (void)b.best(); }), "inject drops the remembered benchmark");
  (void)b.benchmark(batch, cv);
  (void)b.eject("knn");
  check(!b.benchmarked() && refuses([&] { (void)b.worst(); }), "eject drops the remembered benchmark");

  // Eject, then benchmark: only what is held is compared.
  const auto after = b.benchmark(batch, cv);
  check(after.report.trials.size() == 2, "benchmark after eject compares the remaining models");
  for (const auto& t : after.report.trials) check(t.name != "knn", "the ejected model is not benchmarked");
  (void)b.get("tree");
  check(!b.benchmarked(), "mutable get drops the remembered benchmark");
  const m::Builder& view = b;
  (void)b.benchmark(batch, cv);
  (void)view.get("tree");
  check(b.benchmarked(), "reading through a const reference keeps the remembered benchmark");

  // Moving a builder keeps its models and its result.
  m::Builder moved = std::move(b);
  check(moved.size() == 2 && moved.benchmarked(), "a moved builder keeps its models and its result");
}

int main() {
  registry_bookkeeping();
  benchmark_is_compare();
  benchmark_state();
  if (failures != 0) {
    std::cout << failures << " check(s) failed\n";
    return 1;
  }
  std::cout << "lymph_classic_builder: all checks passed\n";
  return 0;
}
