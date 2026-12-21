// Ice against NodeK: the same model trained by `Model::learn` and by a loop written out by hand with the NodeK optimizers
// and losses must end with the same weights, in every combination of the options Ice offers (optimizer, loss, batch size,
// accumulation, shuffling, penalties, weight decay, clipping, validation, restoring the best weights).
//
// The hand-written loop is the definition Ice documents: epoch e visits the batches in the order of a shuffle seeded with
// `seed + e` (or in file order without shuffling); the loss of a batch is divided by the number of batches of its
// accumulation window and the optimizer steps at the end of each window, so a last window that is shorter than the others is
// still an average of its own batches.
#include <pluss/ai/ice.h>
#include <pluss/nn.h>
#include <pluss/pluss.h>

#include "pluss/detail/portable_random.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#ifdef PLUSS_AI_HAS_CATCH2
#include <catch2/catch_test_macros.hpp>
#endif

namespace {

using pluss::Config;
using pluss::ScalarType;
using pluss::Series;
namespace ice = pluss::ai::ice;
namespace nn = pluss::nn;

Config f64() { return Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU); }

struct Spec {
  std::string name;
  ice::OptimizerKind optimizer = ice::OptimizerKind::Adam;
  ice::LossKind loss = ice::LossKind::MSE;
  std::int64_t rows = 23;
  std::int64_t batch = 5;
  std::int64_t epochs = 3;
  std::int64_t accumulation = 1;
  bool shuffle = false;
  double weight_decay = 0.0;
  bool decoupled = false;
  double l1 = 0.0;
  double l2 = 0.0;
  double smoothing = 0.0;
  nn::optim::GradientClipMode clip = nn::optim::GradientClipMode::None;
  double clip_at = 0.0;
  double lr = 0.05;
  bool validate = false;
  bool restore_best = false;
  bool early_stop = false;
  std::int64_t patience = 2;
};

struct Data {
  Series x, y;       // training
  Series xv, yv;     // validation (undefined when unused)
};

Data make_data(const Spec& s) {
  Data d;
  d.x = pluss::series::randn({s.rows, 3}, f64(), 11);
  const bool classes = s.loss == ice::LossKind::CrossEntropy;
  const bool binary = s.loss == ice::LossKind::BCEWithLogits;
  const Series signal = d.x.matmul(pluss::make_series(std::vector<double>{1.2, -0.7, 0.4}, {3, 1}, f64()));
  if (classes) {
    d.y = signal.reshape({s.rows}).gt(0.4).to(ScalarType::Int64).add(signal.reshape({s.rows}).gt(-0.6).to(ScalarType::Int64));
  } else if (binary) {
    d.y = signal.gt(0.0).to(ScalarType::Float64);
  } else {
    d.y = signal.add(pluss::series::randn({s.rows, 1}, f64(), 12).mul(0.1));
  }
  if (s.validate) {
    const std::int64_t n = 9;
    d.xv = pluss::series::randn({n, 3}, f64(), 21);
    const Series sv = d.xv.matmul(pluss::make_series(std::vector<double>{1.2, -0.7, 0.4}, {3, 1}, f64()));
    d.yv = classes ? sv.reshape({n}).gt(0.4).to(ScalarType::Int64).add(sv.reshape({n}).gt(-0.6).to(ScalarType::Int64))
           : binary ? sv.gt(0.0).to(ScalarType::Float64)
                    : sv.add(pluss::series::randn({n, 1}, f64(), 22).mul(0.1));
  }
  return d;
}

const char* optimizer_name(ice::OptimizerKind kind) {
  switch (kind) {
    case ice::OptimizerKind::Adam: return "Adam";
    case ice::OptimizerKind::AdamW: return "AdamW";
    case ice::OptimizerKind::SGD: return "SGD";
    case ice::OptimizerKind::RMSProp: return "RMSProp";
    case ice::OptimizerKind::Adagrad: return "Adagrad";
    case ice::OptimizerKind::NAdam: return "NAdam";
  }
  return "?";
}

std::int64_t outputs(const Spec& s) { return s.loss == ice::LossKind::CrossEntropy ? 3 : 1; }

ice::Outline make_model(const Spec& s, std::uint64_t seed) {
  nn::FusionOptions a;
  a.in_features = 3;
  a.out_features = 4;
  a.cfg = f64();
  a.seed = seed;
  nn::FusionOptions b;
  b.in_features = 4;
  b.out_features = outputs(s);
  b.cfg = f64();
  b.seed = seed + 7;
  return ice::Outline(nn::Fusion(a), nn::Tanh(), nn::Fusion(b));
}

std::vector<std::pair<std::string, Series*>> params_of(ice::Outline& m) {
  std::vector<std::pair<std::string, Series*>> out;
  for (auto& ref : m.schedule()->named_parameters()) out.emplace_back(ref.name, ref.series);
  return out;
}

std::vector<Series> snapshot(ice::Outline& m) {
  std::vector<Series> out;
  for (auto& [name, p] : params_of(m)) out.push_back(p->clone());
  return out;
}

void restore(ice::Outline& m, const std::vector<Series>& values) {
  const nn::DisableGrad guard;
  std::size_t i = 0;
  for (auto& [name, p] : params_of(m)) p->copy_(values[i++]);
}

Series base_loss(const Spec& s, const Series& prediction, const Series& y) {
  switch (s.loss) {
    case ice::LossKind::MSE: return nn::losses::MSE(prediction, y);
    case ice::LossKind::BCEWithLogits: return nn::losses::BCEWithLogits(prediction, y);
    case ice::LossKind::CrossEntropy:
      return s.smoothing != 0.0 ? nn::losses::CrossEntropy(prediction, y, {.label_smoothing = s.smoothing})
                                : nn::losses::CrossEntropy(prediction, y);
    default: break;
  }
  PLUSS_FAIL("equivalence test: unsupported loss");
}

Series penalties(const Spec& s, ice::Outline& m, Series loss) {
  if (s.l1 != 0.0) {
    Series l1 = pluss::series::full({}, 0.0, ScalarType::Float64);
    for (auto& [name, p] : params_of(m)) l1 = l1.add(p->abs().sum());
    loss = loss.add(l1.mul(s.l1));
  }
  if (s.l2 != 0.0) {
    Series l2 = pluss::series::full({}, 0.0, ScalarType::Float64);
    for (auto& [name, p] : params_of(m)) l2 = l2.add(p->mul(*p).sum());
    loss = loss.add(l2.mul(s.l2));
  }
  return loss;
}

std::unique_ptr<nn::optim::Optimizer> reference_optimizer(const Spec& s, std::vector<Series*> params) {
  namespace optim = nn::optim;
  const optim::GradientClipOptions clip{.mode = s.clip, .threshold = s.clip_at};
  const auto view = pluss::msharp::RangeView::Of<Series*>(params);
  switch (s.optimizer) {
    case ice::OptimizerKind::Adam: {
      optim::AdamOptions o;
      o.learning_rate = s.lr;
      o.weight_decay = s.weight_decay;
      o.clip = clip;
      return std::make_unique<optim::Adam>(view, o);
    }
    case ice::OptimizerKind::AdamW: {
      optim::AdamWOptions o;
      o.learning_rate = s.lr;
      o.weight_decay = s.weight_decay;
      o.clip = clip;
      return std::make_unique<optim::AdamW>(view, o);
    }
    case ice::OptimizerKind::SGD: {
      optim::SGDOptions o;
      o.learning_rate = s.lr;
      o.weight_decay = s.weight_decay;
      o.clip = clip;
      return std::make_unique<optim::SGD>(view, o);
    }
    case ice::OptimizerKind::RMSProp: {
      optim::RMSpropOptions o;
      o.learning_rate = s.lr;
      o.weight_decay = s.weight_decay;
      o.clip = clip;
      return std::make_unique<optim::RMSprop>(view, o);
    }
    case ice::OptimizerKind::Adagrad: {
      optim::AdagradOptions o;
      o.learning_rate = s.lr;
      o.weight_decay = s.weight_decay;
      o.clip = clip;
      return std::make_unique<optim::Adagrad>(view, o);
    }
    case ice::OptimizerKind::NAdam: {
      optim::NAdamOptions o;
      o.learning_rate = s.lr;
      o.weight_decay = s.weight_decay;
      o.decoupled_weight_decay = s.decoupled;
      o.clip = clip;
      return std::make_unique<optim::NAdam>(view, o);
    }
  }
  PLUSS_FAIL("equivalence test: unknown optimizer");
}

std::vector<std::vector<std::int64_t>> epoch_batches(const Spec& s, std::int64_t epoch, std::uint64_t seed) {
  std::vector<std::int64_t> order(static_cast<std::size_t>(s.rows));
  std::iota(order.begin(), order.end(), std::int64_t{0});
  if (s.shuffle && s.rows > 1) {
    std::mt19937_64 rng(seed + static_cast<std::uint64_t>(epoch));
    pluss::detail::portable_shuffle(order.begin(), order.end(), rng);
  }
  std::vector<std::vector<std::int64_t>> out;
  for (std::int64_t at = 0; at < s.rows; at += s.batch)
    out.emplace_back(order.begin() + at, order.begin() + std::min(s.rows, at + s.batch));
  return out;
}

Series rows_of(const Series& x, const std::vector<std::int64_t>& rows) {
  return x.index_select(0, pluss::make_series(rows, {static_cast<std::int64_t>(rows.size())},
                                              Config{}.with_dtype(ScalarType::Int64).with_platform(pluss::pCPU)));
}

struct Outcome {
  std::vector<Series> weights;
  std::vector<double> train_loss;
  std::vector<double> val_loss;
};

// What Ice documents, written with NodeK only.
Outcome reference_run(const Spec& s, const Data& d, std::uint64_t seed) {
  ice::Outline m = make_model(s, 3);
  m.to(pluss::pCPU);
  m.train(true);
  std::vector<Series*> ptrs;
  for (auto& [name, p] : params_of(m)) ptrs.push_back(p);
  auto opt = reference_optimizer(s, ptrs);
  Outcome out;
  double best = std::numeric_limits<double>::infinity();
  std::vector<Series> best_weights;
  std::int64_t stale = 0;
  for (std::int64_t epoch = 0; epoch < s.epochs; ++epoch) {
    const auto batches = epoch_batches(s, epoch, seed);
    const std::int64_t count = static_cast<std::int64_t>(batches.size());
    double weighted = 0.0;
    std::int64_t total = 0;
    for (std::int64_t i = 0; i < count; ++i) {
      if (i % s.accumulation == 0) opt->clear();
      const Series xb = rows_of(d.x, batches[i]), yb = rows_of(d.y, batches[i]);
      const Series loss = penalties(s, m, base_loss(s, m.forward(xb), yb));
      const std::int64_t rows = static_cast<std::int64_t>(batches[i].size());
      weighted += loss.item<double>() * static_cast<double>(rows);
      total += rows;
      const std::int64_t window = std::min<std::int64_t>(s.accumulation, count - (i - i % s.accumulation));
      loss.div(static_cast<double>(window)).reverse();
      if ((i + 1) % s.accumulation == 0 || i + 1 == count) opt->step();
    }
    out.train_loss.push_back(weighted / static_cast<double>(total));
    if (s.validate) {
      m.eval();
      const nn::DisableGrad guard;
      const double v = base_loss(s, m.forward(d.xv), d.yv).item<double>();  // the validation loss carries no penalty
      m.train(true);
      out.val_loss.push_back(v);
      if (v < best - 1e-6) {
        best = v;
        best_weights = snapshot(m);
        stale = 0;
      } else {
        ++stale;
      }
      if (s.early_stop && stale >= s.patience) break;
    }
  }
  if (s.validate && s.restore_best && !best_weights.empty()) restore(m, best_weights);
  out.weights = snapshot(m);
  return out;
}

Outcome ice_run(const Spec& s, const Data& d, std::uint64_t seed) {
  ice::Outline m = make_model(s, 3);
  ice::TrainOptions o;
  o.loss = s.loss;
  o.optimizer = s.optimizer;
  o.batch_size = s.batch;
  o.learning_rate = s.lr;
  o.shuffle = s.shuffle;
  o.seed = seed;
  o.execution.max_epochs = s.epochs;
  o.execution.accumulation_steps = s.accumulation;
  o.execution.precision = ScalarType::Float64;
  o.execution.grad_clip = {.mode = s.clip, .threshold = s.clip_at};
  o.validation.split_ratio = 0.0;
  o.objective_regularization.weight_decay = s.weight_decay;
  o.objective_regularization.decoupled_weight_decay = s.decoupled;
  o.objective_regularization.l1_penalty = s.l1;
  o.objective_regularization.l2_penalty = s.l2;
  o.objective_regularization.label_smoothing = s.smoothing;
  o.loop_regularization.early_stopping = s.early_stop;
  o.loop_regularization.patience = s.patience;
  o.loop_regularization.min_delta = 1e-6;
  o.loop_regularization.restore_best_weights = s.restore_best;
  if (s.validate) m.learn(d.x, d.y, d.xv, d.yv, o);
  else m.learn(d.x, d.y, o);
  Outcome out;
  out.weights = snapshot(m);
  for (const auto& e : m.training_report().epochs) {
    out.train_loss.push_back(e.train_loss);
    if (e.val_loss) out.val_loss.push_back(*e.val_loss);
  }
  return out;
}

double gap(const std::vector<Series>& a, const std::vector<Series>& b) {
  double worst = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const auto x = a[i].reshape({a[i].numel()}).host<double>();
    const auto y = b[i].reshape({b[i].numel()}).host<double>();
    for (std::size_t j = 0; j < x.size(); ++j) worst = std::max(worst, std::abs(x[j] - y[j]));
  }
  return worst;
}

double gap(const std::vector<double>& a, const std::vector<double>& b) {
  if (a.size() != b.size()) return 1e30;
  double worst = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) worst = std::max(worst, std::abs(a[i] - b[i]));
  return worst;
}

std::vector<Spec> specs() {
  std::vector<Spec> out;
  using K = ice::OptimizerKind;
  using L = ice::LossKind;
  for (const auto [name, kind] : {std::pair{"Adam", K::Adam}, {"AdamW", K::AdamW}, {"SGD", K::SGD}, {"RMSProp", K::RMSProp},
                                  {"Adagrad", K::Adagrad}, {"NAdam", K::NAdam}}) {
    Spec s;
    s.name = std::string(name) + " MSE";
    s.optimizer = kind;
    out.push_back(s);
  }
  for (const auto [name, loss] : {std::pair{"BCEWithLogits", L::BCEWithLogits}, {"CrossEntropy", L::CrossEntropy}}) {
    Spec s;
    s.name = name;
    s.loss = loss;
    out.push_back(s);
  }
  for (const std::int64_t acc : {2, 3, 4, 5, 7}) {  // 23 rows in batches of 5 make 5 batches: windows that do not divide them
    Spec s;
    s.name = "accumulation " + std::to_string(acc);
    s.accumulation = acc;
    s.optimizer = K::SGD;
    out.push_back(s);
    s.optimizer = K::Adam;
    s.name = "accumulation " + std::to_string(acc) + " Adam";
    out.push_back(s);
  }
  {
    Spec s;
    s.name = "shuffle, 4 epochs";
    s.shuffle = true;
    s.epochs = 4;
    out.push_back(s);
    s.name = "shuffle with accumulation 2";
    s.accumulation = 2;
    out.push_back(s);
  }
  for (const double wd : {0.05}) {
    for (const K kind : {K::Adam, K::AdamW, K::SGD, K::RMSProp, K::Adagrad, K::NAdam}) {
      Spec s;
      s.name = std::string("weight decay with ") + optimizer_name(kind);
      s.optimizer = kind;
      s.weight_decay = wd;
      out.push_back(s);
    }
    Spec s;
    s.name = "NAdam decoupled weight decay";
    s.optimizer = K::NAdam;
    s.weight_decay = wd;
    s.decoupled = true;
    out.push_back(s);
  }
  {
    Spec s;
    s.name = "L1 and L2 penalties";
    s.l1 = 0.01;
    s.l2 = 0.03;
    out.push_back(s);
    s.name = "L2 penalty with SGD and accumulation 2";
    s.l1 = 0.0;
    s.optimizer = K::SGD;
    s.accumulation = 2;
    out.push_back(s);
  }
  {
    Spec s;
    s.name = "clipping by value";
    s.clip = nn::optim::GradientClipMode::ByValue;
    s.clip_at = 0.05;
    out.push_back(s);
    s.name = "clipping by norm";
    s.clip = nn::optim::GradientClipMode::ByNorm;
    s.clip_at = 0.1;
    out.push_back(s);
  }
  {
    Spec s;
    s.name = "label smoothing";
    s.loss = L::CrossEntropy;
    s.smoothing = 0.1;
    out.push_back(s);
  }
  {
    Spec s;
    s.name = "validation loss with penalties";
    s.validate = true;
    s.l1 = 0.01;
    s.l2 = 0.03;
    s.epochs = 4;
    out.push_back(s);
    s.name = "restore best weights";
    s.restore_best = true;
    s.epochs = 8;
    s.lr = 0.5;  // a rate high enough that the best epoch is not the last
    out.push_back(s);
    s.name = "early stopping";
    s.restore_best = false;
    s.early_stop = true;
    s.epochs = 12;
    out.push_back(s);
  }
  return out;
}

// When ICE_EQUIVALENCE_TABLE names a file, every case is also written there as one tab-separated row:
// group, case, weights gap, training-loss gap, validation-loss gap. The report generator reads it.
std::ofstream& table() {
  static std::ofstream out = [] {
    const char* path = std::getenv("ICE_EQUIVALENCE_TABLE");
    return path ? std::ofstream(path, std::ios::app) : std::ofstream();
  }();
  return out;
}

bool run_ice_nodek_equivalence_checks(std::ostream* err = nullptr) {
  bool ok = true;
  for (const Spec& s : specs()) {
    const Data d = make_data(s);
    const std::uint64_t seed = 29;
    Outcome expected, got;
    try {
      expected = reference_run(s, d, seed);
      got = ice_run(s, d, seed);
    } catch (const std::exception& e) {
      if (err) *err << "[" << s.name << "] threw: " << e.what() << "\n";
      ok = false;
      continue;
    }
    const double w = gap(got.weights, expected.weights);
    const double t = gap(got.train_loss, expected.train_loss);
    const double v = gap(got.val_loss, expected.val_loss);
    if (table().is_open()) table() << "training\t" << s.name << "\t" << w << "\t" << t << "\t" << (s.validate ? std::to_string(v) : "-") << "\n";
    if (w > 1e-11 || t > 1e-11 || v > 1e-11) {
      if (err) *err << "[" << s.name << "] weights differ by " << w << ", training loss by " << t << ", validation loss by " << v << "\n";
      ok = false;
    }
  }
  return ok;
}


// Stopping a run after some epochs and resuming it from the checkpoint must end where an uninterrupted run ends: the
// weights, the optimizer's running averages, the order of the batches, and what early stopping has seen all come back.
Outcome ice_resume_run(const Spec& s, const Data& d, std::uint64_t seed, std::int64_t first, const std::string& folder, bool resume) {
  ice::Outline m = make_model(s, 3);
  ice::TrainOptions o;
  o.loss = s.loss;
  o.optimizer = s.optimizer;
  o.batch_size = s.batch;
  o.learning_rate = s.lr;
  o.shuffle = s.shuffle;
  o.seed = seed;
  o.execution.max_epochs = resume ? s.epochs : first;
  o.execution.accumulation_steps = s.accumulation;
  o.execution.precision = ScalarType::Float64;
  o.execution.grad_clip = {.mode = s.clip, .threshold = s.clip_at};
  o.validation.split_ratio = 0.0;
  o.loop_regularization.early_stopping = s.early_stop;
  o.loop_regularization.patience = s.patience;
  o.loop_regularization.min_delta = 1e-6;
  o.loop_regularization.restore_best_weights = s.restore_best;
  o.checkpoint.enabled = true;
  o.checkpoint.save_last = true;
  o.checkpoint.save_best = s.validate;
  o.checkpoint.dirpath = folder;
  o.checkpoint.filename = "run";
  if (resume) o.checkpoint.resume_from = folder + "/run-last.ckpt";
  if (s.validate) m.learn(d.x, d.y, d.xv, d.yv, o);
  else m.learn(d.x, d.y, o);
  Outcome out;
  out.weights = snapshot(m);
  for (const auto& e : m.training_report().epochs) {
    out.train_loss.push_back(e.train_loss);
    if (e.val_loss) out.val_loss.push_back(*e.val_loss);
  }
  return out;
}

bool run_ice_resume_checks(std::ostream* err) {
  bool ok = true;
  using K = ice::OptimizerKind;
  std::vector<Spec> cases;
  for (const K kind : {K::Adam, K::AdamW, K::SGD, K::RMSProp, K::Adagrad, K::NAdam}) {
    Spec s;
    s.name = std::string("resume with ") + optimizer_name(kind) + ", shuffle and accumulation 2";
    s.optimizer = kind;
    s.epochs = 6;
    s.shuffle = true;
    s.accumulation = 2;
    cases.push_back(s);
  }
  {
    Spec s;
    s.name = "resume with validation and restore best weights";
    s.epochs = 9;
    s.validate = true;
    s.restore_best = true;
    s.lr = 0.3;
    s.shuffle = true;
    cases.push_back(s);
    s.name = "resume with early stopping";
    s.restore_best = false;
    s.early_stop = true;
    s.epochs = 14;
    s.patience = 3;
    cases.push_back(s);
  }
  const auto base = std::filesystem::temp_directory_path() / "ice_resume_equivalence";
  for (const Spec& s : cases) {
    const Data d = make_data(s);
    std::error_code ignore;
    std::filesystem::remove_all(base / "straight", ignore);
    std::filesystem::remove_all(base / "split", ignore);
    try {
      const Outcome whole = ice_resume_run(s, d, 29, s.epochs, (base / "straight").string(), false);
      const std::int64_t first = 3;
      static_cast<void>(ice_resume_run(s, d, 29, first, (base / "split").string(), false));
      const Outcome resumed = ice_resume_run(s, d, 29, first, (base / "split").string(), true);
      const double w = gap(resumed.weights, whole.weights);
      if (!s.early_stop && static_cast<std::int64_t>(resumed.train_loss.size()) != s.epochs - first) {
        if (err) *err << "[" << s.name << "] the resumed run trained " << resumed.train_loss.size() << " epochs, expected " << s.epochs - first << "\n";
        ok = false;
      }
      if (table().is_open()) table() << "resume\t" << s.name << "\t" << w << "\t-\t-\n";
      if (w > 1e-11) {
        if (err) *err << "[" << s.name << "] resumed weights differ from the uninterrupted run by " << w << "\n";
        ok = false;
      }
    } catch (const std::exception& e) {
      if (err) *err << "[" << s.name << "] threw: " << e.what() << "\n";
      ok = false;
    }
  }
  return ok;
}

}  // namespace

#ifdef PLUSS_AI_HAS_CATCH2
TEST_CASE("Ice training equals the hand-written NodeK loop") {
  REQUIRE(run_ice_nodek_equivalence_checks(&std::cerr));
}
TEST_CASE("Ice training resumed from a checkpoint equals the uninterrupted run") {
  REQUIRE(run_ice_resume_checks(&std::cerr));
}
#else
int main() {
  if (!run_ice_nodek_equivalence_checks(&std::cerr)) return 1;
  if (!run_ice_resume_checks(&std::cerr)) return 1;
  std::cout << "ice_nodek_equivalence_test passed\n";
  return 0;
}
#endif
