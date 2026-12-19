// lymph Workflow (a model plus a Policy on raw frames) against a bare Model on the frame the Policy would hand it,
// and save/load/clone round trips of models and workflows.

#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace lymph = pluss::ai::lymph;
namespace wf = pluss::ai::lymph::workflow;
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

static bool raises(const std::function<void()>& fn) {
  try {
    fn();
  } catch (const pluss::Error&) {
    return true;
  }
  return false;
}

static DataFrame make_frame(std::int64_t n, bool holes) {
  std::vector<double> a, b, junk, y;
  for (std::int64_t i = 0; i < n; ++i) {
    const double u = std::sin(1.7 * static_cast<double>(i)), v = std::cos(0.9 * static_cast<double>(i));
    a.push_back(holes && i % 9 == 4 ? std::numeric_limits<double>::quiet_NaN() : u);
    b.push_back(v);
    junk.push_back(static_cast<double>(i));
    y.push_back(u + 0.5 * v > 0.1 ? 1.0 : 0.0);
  }
  return DataFrame({{"a", Shelf(pluss::make_series(a, {n}, f64))},
                    {"b", Shelf(pluss::make_series(b, {n}, f64))},
                    {"junk", Shelf(pluss::make_series(junk, {n}, f64))},
                    {"y", Shelf(pluss::make_series(y, {n}, f64))}});
}

static const lymph::DataFrameBatchOptions kOpts{.label_feature = "y"};

static void policy_matches_bare_model() {
  const DataFrame frame = make_frame(80, false);
  // An empty policy changes nothing.
  {
    auto bare = lymph::models::logistic_regression();
    bare.learn_(frame, kOpts);
    wf::Workflow w = wf::make(lymph::models::logistic_regression(), wf::Policy{});
    w.learn_(frame, kOpts);
    check(flat(w.infer(frame, kOpts)) == flat(bare.infer(frame, kOpts)), "an empty policy predicts as the bare model");
    check(flat(w.infer_scores(frame, kOpts)) == flat(bare.infer_scores(frame, kOpts)), "and scores as the bare model");
  }
  // Dropped columns never reach the model.
  {
    auto bare = lymph::models::logistic_regression();
    bare.learn_(frame.drop({"junk"}), kOpts);
    wf::Policy policy;
    policy.drop({"junk"});
    wf::Workflow w = wf::make(lymph::models::logistic_regression(), policy);
    w.learn_(frame, kOpts);
    check(flat(w.infer(frame, kOpts)) == flat(bare.infer(frame.drop({"junk"}), kOpts)), "drop(junk) equals dropping the column by hand");
    // The junk column differs from what an unfiltered model sees.
    auto raw = lymph::models::logistic_regression();
    raw.learn_(frame, kOpts);
    check(flat(raw.infer_scores(frame, kOpts)) != flat(w.infer_scores(frame, kOpts)), "the dropped column would have changed the model");
  }
  // Rows with a missing value in a rejected column are not trained on.
  {
    const DataFrame holes = make_frame(80, true);
    wf::Policy policy;
    policy.reject({"a"});
    wf::Workflow w = wf::make(lymph::models::logistic_regression(), policy);
    w.learn_(holes, kOpts);
    const Series keep = holes.features("a").isnan().as_series().logical_not();
    const DataFrame clean = holes.filter(keep);
    auto bare = lymph::models::logistic_regression();
    bare.learn_(clean, kOpts);
    check(flat(w.infer_scores(clean, kOpts)) == flat(bare.infer_scores(clean, kOpts)), "reject(a) trains on the rows without holes only");
    // The x,y path cannot keep labels in step with dropped rows, so it refuses.
    check(raises([&] {
            wf::Workflow v = wf::make(lymph::models::logistic_regression(), policy);
            v.learn_(holes.drop({"y"}), holes.features("y").as_series());
          }),
          "a row-dropping policy on the (x, y) path is refused");
    // Inference on a frame with holes: the rows dropped are the rows without a prediction.
    const Series out = w.infer(holes, kOpts);
    check(out.numel() == clean.ncases(), "infer returns one prediction per row the policy kept");
    // A frame that was filtered before it reached the policy keeps every row the policy did not reject.
    check(flat(w.infer_scores(clean, kOpts)) == flat(bare.infer_scores(clean, kOpts)) && w.infer(clean, kOpts).numel() == clean.ncases(),
          "a frame filtered beforehand loses no extra rows to the policy");
    const DataFrame reordered = clean.take(std::vector<std::int64_t>{5, 3, 1, 0, 2, 4});
    check(w.infer(reordered, kOpts).numel() == 6, "a frame with reordered rows loses no rows to the policy");
  }
  // Required and forbidden columns.
  {
    wf::Policy need;
    need.require({"missing_col"});
    check(raises([&] { wf::make(lymph::models::logistic_regression(), need).learn_(frame, kOpts); }), "a required column that is absent is refused");
    wf::Policy no;
    no.forbid({"junk"});
    check(raises([&] { wf::make(lymph::models::logistic_regression(), no).learn_(frame, kOpts); }), "a forbidden column that is present is refused");
  }
}

static void save_load_round_trips() {
  const DataFrame frame = make_frame(90, false);
  const auto dir = std::filesystem::temp_directory_path() / "lymph_roundtrip_audit";
  std::filesystem::create_directories(dir);
  using lymph::models::Model;
  namespace m = lymph::models;
  const std::vector<std::pair<std::string, Model>> models = {
      {"logistic", m::logistic_regression()},
      {"tree", m::decision_tree_classifier()},
      {"knn", m::knn_classifier()},
      {"forest", m::random_forest_classifier({.learners = 6})},
      {"bayes", m::gaussian_nb_classifier()},
      {"linear", m::linear_regression()},
  };
  for (const auto& [name, base] : models) {
    Model model = base;
    model.append(lymph::prep::stage::standard_scaler(), lymph::prep::route::names({"a", "b"}));
    DataFrame data = frame;
    if (name == "linear") data = DataFrame({{"a", frame.features("a")}, {"b", frame.features("b")},
                        {"y", Shelf(frame.features("a").as_series() * 2.0 + frame.features("b").as_series())}});
    model.learn_(data, kOpts);
    const std::vector<double> want = flat(model.infer(data, kOpts));
    // clone
    check(flat(model.clone().infer(data, kOpts)) == want, name + ": a clone predicts the same");
    // save then load
    const std::string path = (dir / (name + ".bundle")).string();
    model.save(path, data, kOpts);
    const Model loaded = Model::load(path);
    check(flat(loaded.infer(data, kOpts)) == want, name + ": a loaded model predicts the same");
    if (name != "linear") {
      check(flat(loaded.infer_scores(data, kOpts)) == flat(model.infer_scores(data, kOpts)), name + ": and scores the same");
    }
    // learning again from scratch on the same data gives the same model
    Model again = base;
    again.append(lymph::prep::stage::standard_scaler(), lymph::prep::route::names({"a", "b"}));
    again.learn_(data, kOpts);
    check(flat(again.infer(data, kOpts)) == want, name + ": learning twice gives the same model");
  }
  // A workflow keeps its policy through save and load.
  {
    wf::Policy policy;
    policy.drop({"junk"});
    wf::Workflow w = wf::make(lymph::models::logistic_regression(), policy);
    w.learn_(frame, kOpts);
    const std::string path = (dir / "workflow.bundle").string();
    w.save(path, frame, kOpts);
    const wf::Workflow back = wf::load(path);
    check(back.policy().drop_columns == policy.drop_columns, "a loaded workflow keeps its policy");
    check(flat(back.infer(frame, kOpts)) == flat(w.infer(frame, kOpts)), "and predicts the same");
  }
  std::filesystem::remove_all(dir);
}

// Transformer models keep their fitted state through save and load too.
static void transformers_round_trip() {
  namespace m = lymph::models;
  const auto dir = std::filesystem::temp_directory_path() / "lymph_roundtrip_audit_transformers";
  std::filesystem::create_directories(dir);
  lymph::FeatureBatch fb{};
  fb.x = pluss::series::randn({90, 3}, ScalarType::Float64, 8).to(pluss::pCPU, ScalarType::Float64);
  const DataFrame frame({{"a", Shelf(fb.x.select(1, 0))}, {"b", Shelf(fb.x.select(1, 1))}, {"c", Shelf(fb.x.select(1, 2))}});
  const lymph::DataFrameBatchOptions opts{};
  const std::vector<std::pair<std::string, lymph::models::Model>> models = {
      {"kmeans", m::kmeans({.clusters = 3})}, {"pca", m::pca({.components = 2})},
      {"one_class_svm", m::one_class_svm()}, {"isolation_detector", m::isolation_detector()}};
  for (const auto& [name, base] : models) {
    lymph::models::Model model = base;
    const Series mapped = model.learn_map(frame, opts);
    check(flat(model.clone().map(frame, opts)) == flat(model.map(frame, opts)), name + ": a clone maps the same");
    check(flat(model.map(frame, opts)).size() == flat(mapped).size(), name + ": map and learn_map agree in size");
    const std::string path = (dir / (name + ".bundle")).string();
    try {
      model.save(path);
      const auto loaded = lymph::models::Model::load(path);
      check(flat(loaded.map(frame, opts)) == flat(model.map(frame, opts)), name + ": a loaded model maps the same");
    } catch (const pluss::Error& e) {
      check(false, name + ": save and load raised " + std::string(e.message()));
    }
  }
  std::filesystem::remove_all(dir);
}

int main() {
  policy_matches_bare_model();
  save_load_round_trips();
  transformers_round_trip();
  std::cout << (failures == 0 ? "lymph classic workflow: all checks passed" : "lymph classic workflow: failed") << '\n';
  return failures == 0 ? 0 : 1;
}
