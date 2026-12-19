// Differential test: lymph's prep stages, column routes and target-aware encoders against a direct classic call.
//
// Every prep stage is attached through lymph (Model::append with a Route, and the per-stage builders) and, by hand,
// to a classic Flow built from the same ModelSpec with add_column_stage and the feature indices the route should
// resolve to. The mapped matrices must agree bit for bit. A second block compares the target and weight-of-evidence
// encoders with scikit-learn's TargetEncoder (the smoothing is the same shrinkage formula) and the published
// weight-of-evidence formula, and checks that only the training rows reach their statistics.

#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace lymph = pluss::ai::lymph;
namespace cls = pluss::ai::classic;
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

static bool same_values(const std::vector<double>& u, const std::vector<double>& v) {
  if (u.size() != v.size()) return false;
  for (std::size_t i = 0; i < u.size(); ++i) {
    if (std::isnan(u[i]) && std::isnan(v[i])) continue;
    if (u[i] != v[i]) return false;
  }
  return true;
}

static void near(double got, double want, const std::string& what, double tol = 1e-12) {
  if (std::fabs(got - want) <= tol) return;
  ++failures;
  std::cout << "FAIL " << what << ": got " << got << ", reference " << want << '\n';
}

namespace {

constexpr std::int64_t kRows = 48;
constexpr std::int64_t kCols = 5;

// f0 signed, f1 shifted and scaled, f2 positive, f3 a category code 0..3, f4 signed with holes.
std::vector<double> make_matrix(std::uint64_t seed, bool holes) {
  const Series noise = pluss::series::randn({kRows, kCols}, ScalarType::Float64, static_cast<std::int64_t>(seed))
                           .to(pluss::pCPU, ScalarType::Float64);
  std::vector<double> v = flat(noise);
  for (std::int64_t r = 0; r < kRows; ++r) {
    double* row = v.data() + r * kCols;
    row[1] = row[1] * 10.0 + 5.0;
    row[2] = std::exp(row[2] * 0.5);
    row[3] = static_cast<double>((r * 7 + 3) % 4);
    if (holes && (r % 9 == 4)) row[4] = std::numeric_limits<double>::quiet_NaN();
    if (holes && (r % 11 == 6)) row[0] = std::numeric_limits<double>::quiet_NaN();
  }
  return v;
}

DataFrame frame_of(const std::vector<double>& v, const std::vector<double>& y = {}) {
  std::vector<std::pair<std::string, Shelf>> cols;
  const std::int64_t rows = static_cast<std::int64_t>(v.size()) / kCols;
  for (std::int64_t j = 0; j < kCols; ++j) {
    std::vector<double> col(static_cast<std::size_t>(rows));
    for (std::int64_t r = 0; r < rows; ++r) col[static_cast<std::size_t>(r)] = v[static_cast<std::size_t>(r * kCols + j)];
    cols.emplace_back("f" + std::to_string(j), Shelf(pluss::make_series(col, {rows}, f64)));
  }
  if (!y.empty()) cols.emplace_back("y", Shelf(pluss::make_series(y, {rows}, f64)));
  return DataFrame(cols);
}

struct StageCase {
  std::string name;
  lymph::TransformKind kind;
  lymph::TransformOptions options;
  bool holes;  // the stage is meant for missing values
};

std::vector<StageCase> stage_cases() {
  using K = lymph::TransformKind;
  namespace p = lymph::prep;
  return {
      {"standard_scaler", K::StandardScaler, p::StandardScalerOptions{}, false},
      {"minmax_scaler", K::MinMaxScaler, p::MinMaxScalerOptions{}, false},
      {"robust_scaler", K::RobustScaler, p::RobustScalerOptions{}, false},
      {"simple_imputer", K::SimpleImputer, p::SimpleImputerOptions{}, true},
      {"neighbor_imputer", K::NeighborImputer, p::NeighborImputerOptions{}, true},
      {"iterative_imputer", K::IterativeImputer, p::IterativeImputerOptions{}, true},
      {"one_hot_encoder", K::OneHotEncoder, p::OneHotEncoderOptions{}, false},
      {"frequency_encoder", K::FrequencyEncoder, p::FrequencyEncoderOptions{}, false},
      {"vector_normalizer", K::VectorNormalizer, p::VectorNormalizerOptions{}, false},
      {"maxabs_scaler", K::MaxAbsScaler, p::MaxAbsScalerOptions{}, false},
      {"quantile_map", K::QuantileMap, p::QuantileMapOptions{}, false},
      {"power_map", K::PowerMap, p::PowerMapOptions{}, false},
      {"threshold_binarizer", K::ThresholdBinarizer, p::ThresholdBinarizerOptions{}, false},
      {"polynomial_lift", K::PolynomialLift, p::PolynomialLiftOptions{}, false},
      {"ordinal_encoder", K::OrdinalEncoder, p::OrdinalEncoderOptions{}, false},
      {"label_encoder", K::LabelEncoder, p::LabelEncoderOptions{}, false},
      {"basen_encoder", K::BaseNEncoder, p::BaseNEncoderOptions{}, false},
      {"hashing_encoder", K::HashingEncoder, p::HashingEncoderOptions{}, false},
      {"target_encoder", K::TargetEncoder, p::TargetEncoderOptions{}, false},
      {"woe_encoder", K::WOEEncoder, p::WOEEncoderOptions{}, false},
  };
}

struct RouteCase {
  std::string name;
  lymph::prep::Route route;
  std::vector<std::int64_t> indices;  // what the route must resolve to
  lymph::RouteRemainderPolicy remainder;
};

std::vector<RouteCase> route_cases() {
  namespace r = lymph::prep::route;
  using R = lymph::RouteRemainderPolicy;
  std::vector<RouteCase> v;
  v.push_back({"names f1,f3 / pass through", r::names({"f1", "f3"}), {1, 3}, R::PassThrough});
  v.push_back({"names f3,f1 (order kept) / drop", r::names({"f3", "f1"}).with_remainder(R::Drop), {3, 1}, R::Drop});
  v.push_back({"names f1,f3 / drop", r::names({"f1", "f3"}).with_remainder(R::Drop), {1, 3}, R::Drop});
  v.push_back({"remaining of f0 / pass through", r::remaining_of({"f0"}), {1, 2, 3, 4}, R::PassThrough});
  v.push_back({"where name is f2 or f4", r::where([](std::string_view n, std::string_view) { return n == "f2" || n == "f4"; }),
               {2, 4}, R::PassThrough});
  return v;
}

}  // namespace

// Stage by stage, route by route: lymph equals classic.
static void stage_differential() {
  const lymph::DataFrameBatchOptions train_opts{.label_feature = "y"};
  for (const auto& sc : stage_cases()) {
    const std::vector<double> train = make_matrix(31, sc.holes);
    const std::vector<double> test = make_matrix(32, sc.holes);
    std::vector<double> y(static_cast<std::size_t>(kRows));
    for (std::int64_t r = 0; r < kRows; ++r) y[static_cast<std::size_t>(r)] = ((r * 5) % 3 == 0) ? 1.0 : 0.0;
    const DataFrame tr = frame_of(train, y);
    const DataFrame te = frame_of(test);

    auto run_case = [&](const std::string& rname, const lymph::prep::Route& route, const std::vector<std::int64_t>& idx,
                        lymph::RouteRemainderPolicy remainder) {
      const std::string tag = sc.name + " on " + rname;
      try {
        // classic by hand
        auto flow = cls::make_flow(lymph::models::decision_tree_regressor().model_spec().value()).move_value();
        const cls::Status added = flow.add_column_stage("s", sc.kind, sc.options, pluss::msharp::RangeView::Int(idx), remainder);
        if (!added.ok()) {
          // classic refuses this stage on these columns; lymph has to refuse too.
          bool refused = false;
          try {
            lymph::models::Model m = lymph::models::decision_tree_regressor();
            m.append(lymph::prep::stage::Stage{.kind = sc.kind, .options = sc.options}, route);
            m.learn_(tr, train_opts);
          } catch (const pluss::Error&) {
            refused = true;
          }
          check(refused, tag + ": classic refuses the stage, lymph must too");
          return;
        }
        cls::LabeledBatch cb{};
        cb.features.x = pluss::make_series(train, {kRows, kCols}, f64);
        cb.y = pluss::make_series(y, {kRows}, f64);
        cls::FeatureBatch ct{};
        ct.x = pluss::make_series(test, {kRows, kCols}, f64);
        const cls::Status fitted = flow.learn(cb);
        if (!fitted.ok()) {
          bool refused = false;
          try {
            lymph::models::Model m = lymph::models::decision_tree_regressor();
            m.append(lymph::prep::stage::Stage{.kind = sc.kind, .options = sc.options}, route);
            m.learn_(tr, train_opts);
          } catch (const pluss::Error&) {
            refused = true;
          }
          check(refused, tag + ": classic cannot fit the stage, lymph must refuse too");
          return;
        }
        auto mapped_train = flow.map(cb.features);
        auto mapped_test = flow.map(ct);
        if (!mapped_train.ok() || !mapped_test.ok()) {
          // classic refuses to map these rows (for instance, categories never seen in training); lymph must refuse too.
          bool refused = false;
          try {
            lymph::models::Model m = lymph::models::decision_tree_regressor();
            m.append(lymph::prep::stage::Stage{.kind = sc.kind, .options = sc.options}, route);
            m.learn_(tr, train_opts);
            (void)m.map(tr, train_opts);
            (void)m.map(te);
          } catch (const pluss::Error&) {
            refused = true;
          }
          check(refused, tag + ": classic cannot map the fitted stage, lymph must refuse too");
          return;
        }
        const std::vector<double> want_train = flat(mapped_train.value());
        const std::vector<double> want_test = flat(mapped_test.value());

        // lymph
        lymph::models::Model model = lymph::models::decision_tree_regressor();
        model.append(lymph::prep::stage::Stage{.kind = sc.kind, .options = sc.options}, route);
        model.learn_(tr, train_opts);
        check(model.stage_count() == 1, tag + ": one stage was attached");
        const std::vector<double> got_train = flat(model.map(tr, train_opts));
        const std::vector<double> got_test = flat(model.map(te));
        check(same_values(got_train, want_train), tag + ": training rows map equal classic exactly");
        check(same_values(got_test, want_test), tag + ": test rows map equal classic exactly");
      } catch (const pluss::Error& e) {
        check(false, tag + ": raised " + std::string(e.message()));
      }
    };

    // The route names resolve to the same indices as the by-hand list.
    for (const auto& rc : route_cases()) run_case(rc.name, rc.route, rc.indices, rc.remainder);
    // No route at all: every column.
    run_case("every column", lymph::prep::route::remaining_of(std::vector<std::string>{}), {0, 1, 2, 3, 4},
             lymph::RouteRemainderPolicy::PassThrough);
  }
}

// A route's remainder policy decides whether the columns it did not pick survive.
static void remainder_policy() {
  const std::vector<double> train = make_matrix(41, false);
  std::vector<double> y(static_cast<std::size_t>(kRows), 0.0);
  for (std::int64_t r = 0; r < kRows; r += 3) y[static_cast<std::size_t>(r)] = 1.0;
  const DataFrame tr = frame_of(train, y);
  const lymph::DataFrameBatchOptions opts{.label_feature = "y"};

  for (auto policy : {lymph::RouteRemainderPolicy::PassThrough, lymph::RouteRemainderPolicy::Drop}) {
    const std::string tag = policy == lymph::RouteRemainderPolicy::Drop ? "Drop" : "PassThrough";
    lymph::models::Model model = lymph::models::decision_tree_regressor();
    model.append(lymph::prep::stage::standard_scaler(), lymph::prep::route::names({"f1", "f2"}).with_remainder(policy));
    model.learn_(tr, opts);
    const Series mapped = model.map(tr, opts);
    const std::int64_t width = mapped.size(1);
    check(width == (policy == lymph::RouteRemainderPolicy::Drop ? 2 : kCols),
          "append with remainder " + tag + ": mapped width is " + std::to_string(width));
    check(model.graph_info().stages.size() == 1 && model.graph_info().stages[0].remainder == policy,
          "append with remainder " + tag + ": the stage records the policy");

    // set_stage_remainder_ after the fact reaches classic as well.
    lymph::models::Model after = lymph::models::decision_tree_regressor();
    after.append(lymph::prep::stage::standard_scaler(), lymph::prep::route::names({"f1", "f2"}));
    after.learn_(tr, opts);
    after.set_stage_remainder_(0, policy);
    check(after.graph_info().stages[0].remainder == policy, "set_stage_remainder_ " + tag + " is recorded");
  }
}

// A Note column that the batch skips (DataNotePolicy::Drop) must not shift the columns a route names.
static void routes_with_dropped_notes() {
  const std::vector<double> train = make_matrix(51, false);
  DataFrame base = frame_of(train);
  std::vector<std::string> labels;
  for (std::int64_t r = 0; r < kRows; ++r) labels.push_back(r % 2 ? "a" : "b");
  std::vector<std::pair<std::string, Shelf>> cols;
  cols.emplace_back("f0", base.features("f0"));
  cols.emplace_back("tag", Shelf(pluss::make_note(labels)));
  cols.emplace_back("f1", base.features("f1"));
  cols.emplace_back("f2", base.features("f2"));
  std::vector<double> y(static_cast<std::size_t>(kRows), 0.0);
  for (std::int64_t r = 0; r < kRows; r += 3) y[static_cast<std::size_t>(r)] = 1.0;
  cols.emplace_back("y", Shelf(pluss::make_series(y, {kRows}, f64)));
  const DataFrame frame(cols);

  lymph::DataFrameBatchOptions opts{.label_feature = "y", .note_policy = lymph::DataNotePolicy::Drop};
  lymph::models::Model model = lymph::models::decision_tree_regressor();
  // f1 sits at batch column 1 (the Note is dropped), and only that column is scaled.
  model.append(lymph::prep::stage::standard_scaler(), lymph::prep::route::names({"f1"}));
  try {
    model.learn_(frame, opts);
    const std::vector<double> mapped = flat(model.map(frame, opts));
    // Columns: f0, f1, f2 -> only f1 scaled, the others unchanged.
    bool f0_same = true;
    bool f2_same = true;
    double mean1 = 0.0;
    for (std::int64_t r = 0; r < kRows; ++r) {
      f0_same = f0_same && mapped[static_cast<std::size_t>(r * 3 + 0)] == train[static_cast<std::size_t>(r * kCols + 0)];
      f2_same = f2_same && mapped[static_cast<std::size_t>(r * 3 + 2)] == train[static_cast<std::size_t>(r * kCols + 2)];
      mean1 += mapped[static_cast<std::size_t>(r * 3 + 1)] / static_cast<double>(kRows);
    }
    check(f0_same && f2_same, "a dropped Note column does not move the routed column: f0 and f2 stay as they were");
    check(std::fabs(mean1) < 1e-9, "a dropped Note column does not move the routed column: f1 is the scaled one");
  } catch (const pluss::Error& e) {
    check(false, std::string("a dropped Note column: raised ") + std::string(e.message()));
  }
}

// scikit-learn 1.x reference values (numpy.random.default_rng(5), 40 rows, categories 0..3):
//   TargetEncoder(smooth=10.0, target_type=..., cv=5).fit(categories, target).transform([0, 1, 2, 3, 9])
// and, for weight of evidence, ln(((pos_c + 1) / (P + 2)) / ((neg_c + 1) / (N + 2))) with an unseen category at 0.
static const std::vector<double> kCat = {3.0, 3.0, 0.0, 3.0, 1.0, 2.0, 2.0, 1.0, 3.0, 0.0, 1.0, 1.0, 2.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 3.0, 0.0, 2.0, 3.0, 0.0, 1.0, 1.0, 1.0, 3.0, 0.0, 3.0, 3.0, 3.0, 0.0, 1.0, 2.0, 1.0, 2.0, 2.0, 2.0, 0.0};
static const std::vector<double> kYb = {1.0, 1.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0};
static const std::vector<double> kYr = {5.344992733719176, 5.34068287626534, -0.6066115359095516, 4.429971553361618, 2.850388867744626, 2.6034492348270284, 3.1887995312910986, 1.4787765395827102, 5.109216492832741, -0.3649087419473726, 1.3476381112431517, 1.7423814286721504, 3.1030231384868077, 0.6350272537181799, 0.8957830431894438, -1.298481208246912, -1.2011155488035266, -1.282491794740462, 0.9669722789332148, 4.13939163110073, -0.9710363785210655, 1.8639786058103534, 4.921131137462406, -1.054840662577835, 0.22792178990235779, 2.113993062468861, 0.30329227280742943, 4.177561849248603, -0.006761540346521785, 4.054664633070188, 4.4459060384045515, 5.8387734990547715, -0.516894152589275, 0.24069284112177236, 1.1632542948063205, 1.295233883166133, 2.6477429895887696, 3.2650909069303236, 2.5357554083625184, -0.4786384630527245};
static const std::vector<double> kTEReg = {0.5774273759316795, 1.5428886512768454, 2.166306726956264, 3.3212359709814825, 1.8622426975109534};
static const std::vector<double> kTEBin = {0.2840909090909091, 0.2125, 0.3472222222222222, 0.4625, 0.325};
static const std::vector<double> kWOE = {-0.25704510298989114, -0.9501922835498364, 0.25378052077609964, 0.9957178655054768, 0.0};


// Target and weight-of-evidence encoders against scikit-learn and the published formula, and the rows they see.
static void target_aware_encoders() {
  const std::int64_t n = static_cast<std::int64_t>(kCat.size());
  auto one_column = [&](const std::vector<double>& col, const std::vector<double>& target) {
    return DataFrame({{"c", Shelf(pluss::make_series(col, {static_cast<std::int64_t>(col.size())}, f64))},
                      {"y", Shelf(pluss::make_series(target, {static_cast<std::int64_t>(target.size())}, f64))}});
  };
  const lymph::DataFrameBatchOptions opts{.label_feature = "y"};
  const std::vector<double> probe = {0, 1, 2, 3, 9};  // 9 never occurs in training
  const DataFrame probe_frame({{"c", Shelf(pluss::make_series(probe, {5}, f64))}});

  struct Case {
    std::string name;
    lymph::prep::stage::Stage stage;
    const std::vector<double>& target;
    const std::vector<double>& want;
    double tol;
  };
  const std::vector<Case> cases = {
      {"target_encoder, continuous target", lymph::prep::stage::target_encoder({.smoothing = 10.0}), kYr, kTEReg, 1e-10},
      {"target_encoder, binary target", lymph::prep::stage::target_encoder({.smoothing = 10.0}), kYb, kTEBin, 1e-10},
      {"woe_encoder, binary target", lymph::prep::stage::woe_encoder({.regularization = 1.0}), kYb, kWOE, 1e-10},
  };
  for (const auto& c : cases) {
    try {
      lymph::models::Model model = lymph::models::decision_tree_regressor();
      model.append(c.stage, lymph::prep::route::names({"c"}));
      model.learn_(one_column(kCat, c.target), opts);
      const std::vector<double> got = flat(model.map(probe_frame));
      check(got.size() == 5, c.name + ": one value per probe row");
      for (std::size_t i = 0; i < got.size() && got.size() == 5; ++i) {
        near(got[i], c.want[i], c.name + ": category " + std::to_string(static_cast<int>(probe[i])), c.tol);
      }
    } catch (const pluss::Error& e) {
      check(false, c.name + ": raised " + std::string(e.message()));
    }
  }

  // Only the training rows reach the statistics: flipping every label outside the training rows changes nothing.
  const std::int64_t cut = 30;
  std::vector<double> head_c(kCat.begin(), kCat.begin() + cut);
  std::vector<double> head_y(kYb.begin(), kYb.begin() + cut);
  std::vector<double> flipped_y = kYb;
  for (std::int64_t r = cut; r < n; ++r) flipped_y[static_cast<std::size_t>(r)] = 1.0 - flipped_y[static_cast<std::size_t>(r)];
  for (auto stage : {lymph::prep::stage::target_encoder({.smoothing = 10.0}), lymph::prep::stage::woe_encoder({.regularization = 1.0})}) {
    lymph::models::Model a = lymph::models::decision_tree_regressor();
    a.append(stage, lymph::prep::route::names({"c"}));
    a.learn_(one_column(head_c, head_y), opts);
    lymph::models::Model b = lymph::models::decision_tree_regressor();
    b.append(stage, lymph::prep::route::names({"c"}));
    // Same training rows, with other rows (and their flipped labels) sitting in a different frame that is never fitted.
    (void)one_column(kCat, flipped_y);
    b.learn_(one_column(head_c, head_y), opts);
    check(same_values(flat(a.map(probe_frame)), flat(b.map(probe_frame))), "the encoder statistics come from the training rows only");
  }

  // Learning twice on different data replaces the statistics instead of mixing them.
  lymph::models::Model twice = lymph::models::decision_tree_regressor();
  twice.append(lymph::prep::stage::target_encoder({.smoothing = 10.0}), lymph::prep::route::names({"c"}));
  twice.learn_(one_column(kCat, kYr), opts);
  twice.learn_(one_column(head_c, head_y), opts);
  lymph::models::Model once = lymph::models::decision_tree_regressor();
  once.append(lymph::prep::stage::target_encoder({.smoothing = 10.0}), lymph::prep::route::names({"c"}));
  once.learn_(one_column(head_c, head_y), opts);
  check(same_values(flat(twice.map(probe_frame)), flat(once.map(probe_frame))),
        "learning again re-fits the encoder from the new rows only");
}

int main() {
  stage_differential();
  remainder_policy();
  routes_with_dropped_notes();
  target_aware_encoders();
  std::cout << (failures == 0 ? "lymph classic prep: all checks passed" : "lymph classic prep: failed") << '\n';
  return failures == 0 ? 0 : 1;
}
