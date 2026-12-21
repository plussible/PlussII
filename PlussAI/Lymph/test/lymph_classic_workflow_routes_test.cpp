// lymph Workflow branches and routes against what they claim to do: each branch.route(...).add(stage) is one
// Model::append, and a Workflow with branches is the same flow as classic built by hand with add_column_stage. The
// bookkeeping (branches(), stage_count(), joined(), with()) is checked against what was added.

#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace lymph = pluss::ai::lymph;
namespace cls = pluss::ai::classic;
namespace wf = pluss::ai::lymph::workflow;
namespace m = pluss::ai::lymph::models;
namespace stage = pluss::ai::lymph::prep::stage;
namespace route = pluss::ai::lymph::prep::route;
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

static const pluss::Config f64 = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);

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

constexpr std::int64_t kRows = 90;

// Four feature columns on different scales and a two-class label from them.
struct Data {
  std::vector<double> x;  // row-major kRows x 4
  std::vector<double> y;
};

static Data make_data(std::uint64_t seed) {
  const Series noise = pluss::series::randn({kRows, 4}, ScalarType::Float64, static_cast<std::int64_t>(seed)).to(pluss::pCPU, ScalarType::Float64);
  Data d{flat(noise), std::vector<double>(static_cast<std::size_t>(kRows))};
  for (std::int64_t r = 0; r < kRows; ++r) {
    double* row = d.x.data() + r * 4;
    row[1] = row[1] * 20.0 + 50.0;
    row[2] = std::exp(row[2] * 0.4);
    row[3] = row[3] * 0.01;
    d.y[static_cast<std::size_t>(r)] = (row[0] + 0.02 * (row[1] - 50.0) > 0.0) ? 1.0 : 0.0;
  }
  return d;
}

static DataFrame frame_of(const Data& d, bool with_label) {
  std::vector<std::pair<std::string, Shelf>> cols;
  for (std::int64_t j = 0; j < 4; ++j) {
    std::vector<double> col(static_cast<std::size_t>(kRows));
    for (std::int64_t r = 0; r < kRows; ++r) col[static_cast<std::size_t>(r)] = d.x[static_cast<std::size_t>(r * 4 + j)];
    cols.emplace_back("f" + std::to_string(j), Shelf(pluss::make_series(col, {kRows}, f64)));
  }
  if (with_label) cols.emplace_back("y", Shelf(pluss::make_series(d.y, {kRows}, f64)));
  return DataFrame(cols);
}

static std::int64_t routed(const wf::Workflow& w) {
  std::int64_t total = 0;
  for (const auto& b : w.branches()) total += b.stage_count;
  return total;
}

static bool same(const std::vector<double>& u, const std::vector<double>& v) {
  if (u.size() != v.size()) return false;
  for (std::size_t i = 0; i < u.size(); ++i) {
    if (std::isnan(u[i]) && std::isnan(v[i])) continue;
    if (u[i] != v[i]) return false;
  }
  return true;
}

// The same two-branch flow three ways: lymph Workflow, lymph Model::append, classic add_column_stage.
static void branches_equal_classic() {
  const Data train = make_data(41), test = make_data(42);
  const DataFrame tr = frame_of(train, true), te = frame_of(test, false);
  const lymph::DataFrameBatchOptions opts{.label_feature = "y"};

  // classic by hand: f0,f1 standardised; f2 min-max scaled; f3 passes through.
  auto flow = cls::make_flow(m::logistic_regression().model_spec().value()).move_value();
  check(flow.add_column_stage("scale", lymph::TransformKind::StandardScaler, lymph::prep::StandardScalerOptions{},
                              pluss::msharp::RangeView::Int({0, 1}), lymph::RouteRemainderPolicy::PassThrough).ok(), "classic adds the first stage");
  check(flow.add_column_stage("range", lymph::TransformKind::MinMaxScaler, lymph::prep::MinMaxScalerOptions{},
                              pluss::msharp::RangeView::Int({2}), lymph::RouteRemainderPolicy::PassThrough).ok(), "classic adds the second stage");
  cls::LabeledBatch cb{};
  cb.features.x = pluss::make_series(train.x, {kRows, 4}, f64);
  cb.y = pluss::make_series(train.y, {kRows}, f64);
  cls::FeatureBatch ct{};
  ct.x = pluss::make_series(test.x, {kRows, 4}, f64);
  check(flow.learn(cb).ok(), "classic fits the flow");
  const std::vector<double> want_map = flat(flow.map(ct).value());
  const std::vector<double> want_infer = flat(flow.infer(ct).value());
  const std::vector<double> want_scores = flat(flow.infer_scores(ct).value());
  const std::vector<double> want_assess = flat(flow.assess(cb).value());

  // lymph Model::append with the same routes.
  m::Model model = m::logistic_regression();
  model.append(stage::standard_scaler(), route::names({"f0", "f1"}));
  model.append(stage::minmax_scaler(), route::names({"f2"}));
  model.learn_(tr, opts);

  // lymph Workflow, three spellings of the same branches.
  auto build_on = [&] {
    wf::Workflow w = wf::make(m::logistic_regression(), wf::Policy{});
    w.on("scale", {"f0", "f1"}).add(stage::standard_scaler());
    w.on("range", {"f2"}).add(stage::minmax_scaler());
    return w;
  };
  auto build_branch = [&] {
    wf::Workflow w = wf::make(m::logistic_regression(), wf::Policy{});
    w.branch("scale").route({"f0", "f1"}).add(stage::standard_scaler());
    w.branch("range").route(std::vector<std::string>{"f2"}).add(stage::minmax_scaler());
    return w;
  };
  auto build_predicate = [&] {
    wf::Workflow w = wf::make(m::logistic_regression(), wf::Policy{});
    w.on("scale", [](std::string_view n, std::string_view) { return n == "f0" || n == "f1"; }).add(stage::standard_scaler());
    w.branch("range").route([](std::string_view n, std::string_view) { return n == "f2"; }).add(stage::minmax_scaler());
    return w;
  };
  auto build_spec = [&] {
    return wf::make(wf::Policy{},
                    {wf::branch("scale", {"f0", "f1"}, {wf::WorkflowStepSpec{"standardise", stage::standard_scaler()}}),
                     wf::branch("range", {"f2"}, {wf::WorkflowStepSpec{"unit", stage::minmax_scaler()}})},
                    m::logistic_regression(), wf::WorkflowOptions{});
  };
  std::vector<std::pair<std::string, wf::Workflow>> flows;
  flows.emplace_back("on()", build_on());
  flows.emplace_back("branch().route()", build_branch());
  flows.emplace_back("predicate routes", build_predicate());
  flows.emplace_back("make(branch specs)", build_spec());

  const std::vector<double> model_map = flat(model.map(te));
  check(same(model_map, want_map), "Model with the same routes maps as classic does");

  for (auto& [tag, w] : flows) {
    check(routed(w) == 2 && w.stage_count() == 0, tag + ": two stages routed, none fitted before learn");
    check(w.branch_count() == 2 && w.branches().size() == 2, tag + ": two branches");
    check(w.branches()[0].name == "scale" && w.branches()[1].name == "range", tag + ": branch names in order");
    check(w.branches()[0].named && w.branches()[1].named, tag + ": both branches are named");
    check(w.branches()[0].stage_count == 1 && w.branches()[1].stage_count == 1, tag + ": one stage per branch");
    w.learn_(tr, opts);
    check(w.trained() && w.stage_count() == 2, tag + ": trained after learn_, both stages fitted");
    check(same(flat(w.map(te)), want_map), tag + ": map equals classic exactly");
    check(same(flat(w.infer(te)), want_infer), tag + ": infer equals classic exactly");
    check(same(flat(w.infer_scores(te)), want_scores), tag + ": infer_scores equal classic exactly");
    check(same(flat(w.infer(te)), flat(model.infer(te))), tag + ": infer equals the Model with the same routes");
    check(same(flat(w.assess(tr, opts).values), want_assess), tag + ": assess equals classic exactly");
    check(same(flat(w.model().map(te)), want_map), tag + ": the wrapped Model is the trained one");
  }
  check(flows[3].second.joined(), "make(branch specs) joins the workflow");
  check(!flows[0].second.joined(), "on() does not join by itself");
}

static void bookkeeping() {
  wf::Workflow w = wf::make(m::logistic_regression(), wf::Policy{});
  check(w.branch_count() == 0 && w.branches().empty() && w.stage_count() == 0 && !w.joined(), "a new workflow has no branches");

  auto first = w.on({"f0"});
  first.add(stage::standard_scaler()).add(stage::minmax_scaler());
  check(w.branch_count() == 1 && !w.branches()[0].named && w.branches()[0].name.empty(), "an unnamed branch has no name");
  check(w.branches()[0].stage_count == 2 && routed(w) == 2, "two stages added to one route");
  w.on("b", {"f1"}).add(stage::robust_scaler());
  check(w.branch_count() == 2 && w.branches()[1].named && w.branches()[1].name == "b", "a named branch");
  check(routed(w) == 3, "the branches together hold every stage");
  // Adding to the first route again lands in the first branch.
  first.add(stage::maxabs_scaler());
  check(w.branches()[0].stage_count == 3 && w.branches()[1].stage_count == 1 && routed(w) == 4, "a route keeps adding to its own branch");

  check(!w.joined(), "not joined before join()");
  w.join();
  check(w.joined(), "joined after join()");

  check(refuses([&] { (void)w.on("", {"f0"}); }), "on() with an empty branch name is refused");
  check(refuses([&] { (void)w.branch(""); }), "branch() with an empty name is refused");
  check(w.branch_count() == 2, "a refused branch leaves the count alone");

  // with(): the same branches and steps on a different model.
  wf::Workflow other = w.with(m::decision_tree_classifier());
  check(routed(other) == 4 && other.branch_count() == 2 && other.joined(), "with() replays every step");
  check(other.branches()[0].stage_count == 3 && other.branches()[1].name == "b", "with() keeps the branch bookkeeping");
  check(other.task_kind() == m::decision_tree_classifier().task_kind(), "with() uses the new model");
  check(routed(w) == 4, "with() leaves the original alone");

  // Options on the workflow.
  check(refuses([&] { (void)w.workers(0); }), "workers below 1 is refused");
  w.workers(3);
  check(w.workers() == 3 && w.options().workers == 3, "workers is recorded");
  check(w.with(m::logistic_regression()).workers() == 3, "with() keeps the options");
  wf::WorkflowOptions adaptive{};
  adaptive.schedule = wf::WorkflowSchedule::Adaptive;
  check(refuses([&] { (void)wf::make(wf::Policy{}, std::vector<wf::WorkflowBranchSpec>{}, adaptive); }), "Adaptive schedule is refused");
  wf::WorkflowOptions cached{};
  cached.cache = wf::WorkflowCache::Stage;
  check(refuses([&] { (void)wf::make(wf::Policy{}, std::vector<wf::WorkflowBranchSpec>{}, cached); }), "stage cache is refused");
  wf::WorkflowOptions bad_workers{};
  bad_workers.workers = 0;
  check(refuses([&] { (void)wf::make(wf::Policy{}, std::vector<wf::WorkflowBranchSpec>{}, bad_workers); }), "make with workers below 1 is refused");

  // Branch specs that cannot be applied.
  check(refuses([&] { (void)wf::make(wf::Policy{}, {wf::branch("", {"f0"}, {})}, m::logistic_regression(), wf::WorkflowOptions{}); }),
        "a branch spec with an empty name is refused");
  check(refuses([&] { (void)wf::make(wf::Policy{}, {wf::branch("x", std::vector<std::string>{}, {})}, m::logistic_regression(), wf::WorkflowOptions{}); }),
        "a branch spec with no columns is refused");
  check(refuses([&] {
          (void)wf::make(wf::Policy{}, {wf::branch("x", {"f0"}, {wf::WorkflowStepSpec{"", stage::standard_scaler()}})}, m::logistic_regression(),
                         wf::WorkflowOptions{});
        }),
        "a step spec with an empty name is refused");
}

// A workflow with no branches, learn from a frame with and without the label routed, equals the plain Model.
static void learn_paths_equal_model() {
  const Data train = make_data(7), test = make_data(8);
  const DataFrame tr = frame_of(train, true), te = frame_of(test, false);
  const lymph::DataFrameBatchOptions opts{.label_feature = "y"};

  m::Model model = m::logistic_regression();
  model.append(stage::standard_scaler(), route::names({"f0", "f1", "f2", "f3"}));
  model.learn_(tr, opts);

  wf::Workflow w = wf::make(m::logistic_regression(), wf::Policy{});
  w.on({"f0", "f1", "f2", "f3"}).add(stage::standard_scaler());
  const wf::Workflow learned = w.learn(tr, opts);
  check(!w.trained() && learned.trained(), "learn() returns a trained copy and leaves the original untrained");
  check(same(flat(learned.infer(te)), flat(model.infer(te))), "learn() and Model::learn_ predict the same");

  // (x, y) form.
  const DataFrame x_only = frame_of(train, false);
  const Series y = pluss::make_series(train.y, {kRows}, f64);
  const wf::Workflow xy = w.learn(x_only, y);
  check(same(flat(xy.infer(te)), flat(model.infer(te))), "learn(x, y) predicts the same");
}

// A policy that rejects rows shortens the predictions; kept() says which rows of the frame they belong to.
static void policy_rows_are_recoverable() {
  Data train = make_data(15), test = make_data(16);
  // Holes in f0 of the test frame at known rows.
  std::vector<std::int64_t> expected;
  for (std::int64_t r = 0; r < kRows; ++r) {
    if (r % 7 == 3) {
      test.x[static_cast<std::size_t>(r * 4)] = std::numeric_limits<double>::quiet_NaN();
    } else {
      expected.push_back(r);
    }
  }
  const DataFrame tr = frame_of(train, true), te = frame_of(test, false);
  const lymph::DataFrameBatchOptions opts{.label_feature = "y"};

  wf::Policy policy;
  policy.reject({"f0"});
  const std::vector<double> kept = flat(policy.kept(te).to(ScalarType::Float64));
  check(kept.size() == expected.size(), "kept() lists exactly the admitted rows");
  bool same_rows = kept.size() == expected.size();
  for (std::size_t i = 0; same_rows && i < kept.size(); ++i) same_rows = static_cast<std::int64_t>(kept[i]) == expected[i];
  check(same_rows, "kept() holds the original row positions in order");
  check(static_cast<std::int64_t>(policy.apply(te).shape().first) == static_cast<std::int64_t>(expected.size()), "kept() agrees with apply()");
  check(static_cast<std::int64_t>(wf::Policy{}.kept(te).numel()) == kRows, "an empty policy keeps every row");

  wf::Workflow w = wf::make(m::logistic_regression(), policy);
  w.on({"f0", "f1"}).add(stage::standard_scaler());
  w.learn_(tr, opts);
  const std::vector<double> predicted = flat(w.infer(te));
  check(predicted.size() == expected.size(), "predictions cover the admitted rows only");

  // Row by row: the prediction for admitted row k is what the workflow gives that row on its own.
  bool aligned = predicted.size() == kept.size();
  for (std::size_t k = 0; aligned && k < kept.size(); k += 5) {
    const std::int64_t row = static_cast<std::int64_t>(kept[k]);
    std::vector<std::pair<std::string, Shelf>> cols;
    for (std::int64_t j = 0; j < 4; ++j) {
      cols.emplace_back("f" + std::to_string(j),
                        Shelf(pluss::make_series(std::vector<double>{test.x[static_cast<std::size_t>(row * 4 + j)]}, {1}, f64)));
    }
    aligned = flat(w.infer(DataFrame(cols)))[0] == predicted[k];
  }
  check(aligned, "each prediction belongs to the row kept() names");
}

int main() {
  branches_equal_classic();
  bookkeeping();
  learn_paths_equal_model();
  policy_rows_are_recoverable();
  if (failures != 0) {
    std::cout << failures << " check(s) failed\n";
    return 1;
  }
  std::cout << "lymph_classic_workflow_routes: all checks passed\n";
  return 0;
}
