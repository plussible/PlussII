// lymph with awkward inputs, against a direct classic call: a single class, tiny data, duplicate columns, string
// labels and categorical features, missing values handled by an imputer, and shuffled training rows.

#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <cmath>
#include <filesystem>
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

static bool same(const std::vector<double>& u, const std::vector<double>& v) {
  if (u.size() != v.size()) return false;
  for (std::size_t i = 0; i < u.size(); ++i) {
    if (std::isnan(u[i]) && std::isnan(v[i])) continue;
    if (u[i] != v[i]) return false;
  }
  return true;
}

// Fits lymph and classic on the same batch. Both predict the same numbers, or both refuse.
static void agree(const std::string& tag, const lymph::models::Model& model, const lymph::LabeledBatch& train,
                  const lymph::FeatureBatch& test) {
  const auto spec = model.model_spec().value();
  const bool clf = spec.task == lymph::TaskKind::Classification;
  cls::LabeledBatch cb{};
  cb.features.x = train.features.x;
  cb.y = train.y;
  cls::FeatureBatch ct{};
  ct.x = test.x;
  bool classic_ok = true;
  std::vector<double> want, want_scores;
  if (clf) {
    auto est = cls::make_classifier(spec).move_value();
    classic_ok = est->learn(cb).ok();
    if (classic_ok) {
      want = flat(est->infer(ct).value());
      want_scores = flat(est->infer_scores(ct).value());
    }
  } else {
    auto est = cls::make_regressor(spec).move_value();
    classic_ok = est->learn(cb).ok();
    if (classic_ok) want = flat(est->infer(ct).value());
  }
  try {
    lymph::models::Model m = model.clone();
    m.learn_(train);
    check(classic_ok, tag + ": lymph fitted where classic refused");
    if (!classic_ok) return;
    check(same(flat(m.infer(test)), want), tag + ": predictions equal classic");
    if (clf) check(same(flat(m.infer_scores(test)), want_scores), tag + ": scores equal classic");
  } catch (const pluss::Error&) {
    check(!classic_ok, tag + ": lymph refused where classic fitted");
  }
}

static std::vector<lymph::models::Model> classifiers() {
  namespace m = lymph::models;
  return {m::logistic_regression(), m::decision_tree_classifier(), m::knn_classifier(), m::gaussian_nb_classifier(),
          m::random_forest_classifier({.learners = 8}), m::svm_classifier()};
}

int main() {
  const Series x = pluss::series::randn({20, 3}, ScalarType::Float64, 3).to(pluss::pCPU, ScalarType::Float64);
  const Series xt = pluss::series::randn({6, 3}, ScalarType::Float64, 4).to(pluss::pCPU, ScalarType::Float64);

  // A single class.
  for (auto& model : classifiers()) {
    lymph::LabeledBatch b{};
    b.features.x = x;
    b.y = pluss::series::zeros({20}, ScalarType::Float64).to(pluss::pCPU, ScalarType::Float64) + 1.0;
    agree("single class", model, b, {xt});
  }
  // Tiny data: three rows, two classes.
  for (auto& model : classifiers()) {
    lymph::LabeledBatch b{};
    b.features.x = x.narrow_copy(0, 0, 3);
    b.y = pluss::make_series(std::vector<double>{0, 1, 0}, {3}, f64);
    agree("three rows", model, b, {xt});
  }
  // One row.
  for (auto& model : classifiers()) {
    lymph::LabeledBatch b{};
    b.features.x = x.narrow_copy(0, 0, 1);
    b.y = pluss::make_series(std::vector<double>{1}, {1}, f64);
    agree("one row", model, b, {xt});
  }
  // Duplicate columns.
  for (auto& model : classifiers()) {
    lymph::LabeledBatch b{};
    const Series c0 = x.narrow_copy(1, 0, 1);
    b.features.x = c0.unite({c0, x.narrow_copy(1, 1, 2)}, 1);
    b.y = (x.select(1, 0) > 0.0).to(ScalarType::Float64);
    const Series t0 = xt.narrow_copy(1, 0, 1);
    agree("duplicate columns", model, b, {t0.unite({t0, xt.narrow_copy(1, 1, 2)}, 1)});
  }
  // Integer-typed labels reach the model the same as Float64 ones.
  {
    lymph::LabeledBatch b{};
    b.features.x = x;
    b.y = (x.select(1, 0) > 0.0).to(ScalarType::Float64);
    lymph::LabeledBatch bi = b;
    bi.y = b.y.to(ScalarType::Int64);
    auto a = lymph::models::decision_tree_classifier();
    auto c = lymph::models::decision_tree_classifier();
    a.learn_(b);
    c.learn_(bi);
    check(same(flat(a.infer({xt})), flat(c.infer({xt}))), "Int64 labels give the Float64 model");
  }

  // String labels and categorical features through a frame: codes follow sorted category order.
  {
    const std::vector<std::string> animal = {"dog", "cat", "bird", "dog", "cat", "bird", "dog", "cat", "bird", "dog", "cat", "bird"};
    std::vector<double> size, weight;
    for (std::size_t i = 0; i < animal.size(); ++i) {
      const double base = animal[i] == "bird" ? 1.0 : animal[i] == "cat" ? 4.0 : 9.0;
      size.push_back(base + 0.01 * static_cast<double>(i));
      weight.push_back(base * 2.0);
    }
    const std::vector<std::string> colour = {"red", "blue", "red", "blue", "red", "blue", "red", "blue", "red", "blue", "red", "blue"};
    const DataFrame frame({{"size", Shelf(pluss::make_series(size, {12}, f64))},
                           {"colour", Shelf(pluss::make_note(colour))},
                           {"kind", Shelf(pluss::make_note(animal))}});
    const lymph::DataFrameBatchOptions opts{.label_feature = "kind", .note_policy = lymph::DataNotePolicy::Factorize};
    auto model = lymph::models::decision_tree_classifier();
    model.learn_(frame, opts);
    const std::vector<double> predicted = flat(model.infer(frame, opts));
    bool codes = predicted.size() == 12;
    for (std::size_t i = 0; codes && i < 12; ++i) {
      const double code = animal[i] == "bird" ? 0.0 : animal[i] == "cat" ? 1.0 : 2.0;  // alphabetical
      codes = codes && predicted[i] == code;
    }
    check(codes, "string labels are coded alphabetically (bird 0, cat 1, dog 2) and predictions keep their rows");
    const std::vector<std::string> names = model.categories("kind");
    check(names == std::vector<std::string>({"bird", "cat", "dog"}), "categories(label) lists the labels in code order");
    const std::vector<std::string> words = model.decode(model.infer(frame, opts), "kind");
    check(words == animal, "decode() turns predicted codes back into the original labels");
    try {
      (void)model.categories("size");
      check(false, "categories() of a numeric column raises");
    } catch (const pluss::Error&) {
    }
    try {
      (void)model.decode(pluss::make_series(std::vector<double>{7.0}, {1}, f64), "kind");
      check(false, "decode() of an unknown code raises");
    } catch (const pluss::Error&) {
    }
    check(model.clone().categories("kind") == names, "a clone keeps the categories");
    {
      const std::string path = (std::filesystem::temp_directory_path() / "lymph_categories_audit.bundle").string();
      model.save(path);
      const lymph::models::Model loaded = lymph::models::Model::load(path);
      bool same_categories = false;
      try {
        same_categories = loaded.categories("kind") == names && loaded.decode(model.infer(frame, opts), "kind") == animal;
      } catch (const pluss::Error&) {
      }
      check(same_categories, "a saved and loaded model keeps the categories");
      std::filesystem::remove(path);
    }
    // Rows in another order get their own predictions.
    const DataFrame shuffled = frame.take(std::vector<std::int64_t>{11, 3, 0, 5, 7, 1, 2, 4, 6, 8, 9, 10});
    const std::vector<double> again = flat(model.infer(shuffled, opts));
    const std::vector<std::int64_t> order = {11, 3, 0, 5, 7, 1, 2, 4, 6, 8, 9, 10};
    bool aligned = again.size() == 12;
    for (std::size_t i = 0; aligned && i < 12; ++i) aligned = aligned && again[i] == predicted[static_cast<std::size_t>(order[i])];
    check(aligned, "predictions follow shuffled rows of a frame with categorical columns");
    // An unseen category in a feature is a clear error under the default policy (opts), a bucket under MissingBucket.
    const DataFrame unseen({{"size", Shelf(pluss::make_series(std::vector<double>{1.0}, {1}, f64))},
                            {"colour", Shelf(pluss::make_note({"green"}))}});
    try {
      lymph::DataFrameBatchOptions strict = opts;
      strict.factorize_unknown_categorical = lymph::UnknownCategoryPolicy::Error;
      (void)model.infer(unseen, strict);
      check(false, "an unseen category under the Error policy raises");
    } catch (const pluss::Error&) {
    }
    lymph::DataFrameBatchOptions bucket = opts;
    bucket.factorize_unknown_categorical = lymph::UnknownCategoryPolicy::MissingBucket;
    check(flat(model.infer(unseen, bucket)).size() == 1, "an unseen category under MissingBucket predicts one row");
  }

  // Missing values handled by an imputer stage.
  {
    std::vector<double> a, b, y;
    for (int i = 0; i < 30; ++i) {
      a.push_back(i % 7 == 3 ? std::numeric_limits<double>::quiet_NaN() : 0.3 * i);
      b.push_back(std::sin(static_cast<double>(i)));
      y.push_back(i % 2);
    }
    const DataFrame frame({{"a", Shelf(pluss::make_series(a, {30}, f64))},
                           {"b", Shelf(pluss::make_series(b, {30}, f64))},
                           {"y", Shelf(pluss::make_series(y, {30}, f64))}});
    const lymph::DataFrameBatchOptions opts{.label_feature = "y"};
    auto model = lymph::models::logistic_regression();
    model.append(lymph::prep::stage::simple_imputer(), lymph::prep::route::names({"a"}));
    model.learn_(frame, opts);

    auto flow = cls::make_flow(lymph::models::logistic_regression().model_spec().value()).move_value();
    (void)flow.add_simple_imputer(lymph::prep::SimpleImputerOptions{}, std::vector<std::int64_t>{0});
    cls::LabeledBatch cb{};
    cb.features.x = pluss::make_series(std::vector<double>(), {0}, f64);
    std::vector<double> xs;
    for (int i = 0; i < 30; ++i) {
      xs.push_back(a[static_cast<std::size_t>(i)]);
      xs.push_back(b[static_cast<std::size_t>(i)]);
    }
    cb.features.x = pluss::make_series(xs, {30, 2}, f64);
    cb.y = pluss::make_series(y, {30}, f64);
    check(flow.learn(cb).ok(), "classic fits the imputed model");
    check(same(flat(model.infer_scores(frame, opts)), flat(flow.infer_scores(cb.features).value())),
          "a frame with missing values, imputed, scores as classic does");
    // Without the imputer, missing values are refused rather than silently handled.
    auto bare = lymph::models::logistic_regression();
    try {
      bare.learn_(frame, opts);
      check(false, "missing values without an imputer are refused");
    } catch (const pluss::Error&) {
    }
  }

  std::cout << (failures == 0 ? "lymph classic awkward inputs: all checks passed" : "lymph classic awkward inputs: failed") << '\n';
  return failures == 0 ? 0 : 1;
}
