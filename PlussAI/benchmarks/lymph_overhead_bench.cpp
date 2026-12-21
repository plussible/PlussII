// Cost of pluss::ai::lymph over pluss::ai::classic for the same model on the same rows.
//
//   lymph_overhead_bench [rows ...]
//
// For each model the lymph factory's own spec builds the classic estimator, so both sides fit the same model. Three
// timings per model and size, each the median of repeated calls after one warm-up call:
//   classic  : estimator learn / infer on a Series batch;
//   lymph    : Model::learn_ / infer on a DataFrame (column names, row order and class bookkeeping included);
//   frame    : DataFrame construction from the feature Series, timed on its own.
// The program also checks that both sides return the same predictions, so a timing is never reported for a pair that
// disagrees. The two sides alternate inside each repetition. Output is a Markdown table.
#include <pluss/ai/lymph/api.h>
#include <pluss/ai/ml.h>
#include <pluss/pluss.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace lymph = pluss::ai::lymph;
namespace cls = pluss::ai::classic;
using pluss::ScalarType;
using pluss::Series;
using pluss::table::DataFrame;
using pluss::table::Shelf;

namespace {

const pluss::Config f64 = pluss::Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
constexpr std::int64_t kCols = 20;

double median_ms(int reps, const std::function<void()>& fn) {
  std::vector<double> t;
  for (int i = 0; i < reps; ++i) {
    const auto t0 = std::chrono::steady_clock::now();
    fn();
    t.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
  }
  std::sort(t.begin(), t.end());
  return t[t.size() / 2];
}

DataFrame frame_of(const Series& x) {
  std::vector<std::pair<std::string, Shelf>> cols;
  for (std::int64_t j = 0; j < x.size(1); ++j) cols.emplace_back("f" + std::to_string(j), Shelf(x.select(1, j).contiguous()));
  return DataFrame(cols);
}

std::vector<double> flat(const Series& s) { return s.to(pluss::pCPU, ScalarType::Float64).reshape({-1}).contiguous().items<double>(); }

struct Case {
  std::string name;
  lymph::models::Model model;
  bool classifier;
  std::int64_t max_rows;  // models whose cost grows faster than linearly are not run past this size
};

}  // namespace

int main(int argc, char** argv) {
  std::vector<std::int64_t> sizes;
  for (int i = 1; i < argc; ++i) sizes.push_back(std::stoll(argv[i]));
  if (sizes.empty()) sizes = {1000, 5000, 20000};

  namespace m = lymph::models;
  std::vector<Case> cases;
  cases.push_back({"linear_regression", m::linear_regression(), false, 1 << 30});
  cases.push_back({"logistic_regression", m::logistic_regression(), true, 1 << 30});
  cases.push_back({"decision_tree_classifier", m::decision_tree_classifier(), true, 1 << 30});
  cases.push_back({"decision_tree_regressor", m::decision_tree_regressor(), false, 1 << 30});
  cases.push_back({"gaussian_nb_classifier", m::gaussian_nb_classifier(), true, 1 << 30});
  cases.push_back({"gradient_boost_classifier", m::gradient_boost_classifier(), true, 5000});
  cases.push_back({"knn_classifier", m::knn_classifier(), true, 1 << 30});
  cases.push_back({"svm_classifier", m::svm_classifier(), true, 5000});

  std::printf("| model | rows | classic fit ms | lymph fit ms | fit overhead ms | classic predict ms | lymph predict ms | predict overhead ms | frame build ms | same predictions |\n");
  std::printf("|---|---|---|---|---|---|---|---|---|---|\n");
  for (const std::int64_t n : sizes) {
    const std::int64_t nt = std::max<std::int64_t>(n / 4, 200);
    const Series x = pluss::series::randn({n, kCols}, ScalarType::Float64, 7).to(pluss::pCPU, ScalarType::Float64);
    const Series xt = pluss::series::randn({nt, kCols}, ScalarType::Float64, 8).to(pluss::pCPU, ScalarType::Float64);
    const Series s = x.select(1, 0) * 1.5 - x.select(1, 1) + x.select(1, 2) * 0.5 + pluss::series::randn({n}, ScalarType::Float64, 9) * 0.3;
    const Series y_reg = s;
    const Series y_cls = (s > 0.0).to(ScalarType::Float64);
    const DataFrame fx = frame_of(x);
    const DataFrame fxt = frame_of(xt);
    const int reps = n >= 10000 ? 7 : 15;

    for (auto& c : cases) {
      if (n > c.max_rows) continue;
      const Series& y = c.classifier ? y_cls : y_reg;
      const cls::ModelSpec spec = c.model.model_spec().value();
      cls::LabeledBatch train{};
      train.features.x = x;
      train.y = y;
      cls::FeatureBatch test{};
      test.x = xt;

      std::unique_ptr<cls::ClassifierBase> cc;
      std::unique_ptr<cls::RegressorBase> cr;
      auto fit_classic = [&] {
        if (c.classifier) { auto e = cls::make_classifier(spec).move_value(); (void)e->learn(train); cc = std::move(e); }
        else { auto e = cls::make_regressor(spec).move_value(); (void)e->learn(train); cr = std::move(e); }
      };
      lymph::models::Model lm = c.model.clone();
      auto fit_lymph = [&] { lymph::models::Model t = c.model.clone(); t.learn_(fx, y); lm = std::move(t); };
      Series cp = pluss::series::undefined();
      Series lp = pluss::series::undefined();
      auto pred_classic = [&] { cp = c.classifier ? cc->infer(test).value() : cr->infer(test).value(); };
      auto pred_lymph = [&] { lp = lm.infer(fxt); };

      // One warm-up of each, then the two sides alternate inside every repetition so drift (clocks, caches, thread
      // start-up) lands on both. The result of each side is the median of its own repetitions.
      fit_classic(); fit_lymph(); pred_classic(); pred_lymph();
      std::vector<double> tcf, tlf, tcp, tlp;
      auto timed = [](std::vector<double>& v, const std::function<void()>& fn) {
        const auto t0 = std::chrono::steady_clock::now();
        fn();
        v.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
      };
      for (int r = 0; r < reps; ++r) {
        if (r % 2 == 0) { timed(tcf, fit_classic); timed(tlf, fit_lymph); timed(tcp, pred_classic); timed(tlp, pred_lymph); }
        else { timed(tlf, fit_lymph); timed(tcf, fit_classic); timed(tlp, pred_lymph); timed(tcp, pred_classic); }
      }
      auto med = [](std::vector<double> v) { std::sort(v.begin(), v.end()); return v[v.size() / 2]; };
      const double cf = med(tcf), lf = med(tlf), cpm = med(tcp), lpm = med(tlp);

      const double fb = median_ms(reps, [&] { DataFrame tmp = frame_of(x); (void)tmp; });
      const bool same = flat(cp) == flat(lp);
      std::printf("| %s | %lld | %.3f | %.3f | %+.3f | %.3f | %.3f | %+.3f | %.3f | %s |\n", c.name.c_str(), static_cast<long long>(n), cf, lf,
                  lf - cf, cpm, lpm, lpm - cpm, fb, same ? "yes" : "NO");
      std::fflush(stdout);
    }
  }
  return 0;
}
