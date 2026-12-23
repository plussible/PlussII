// Data-parallel training against one-device training: the same model, the same batches, the same optimizer; the
// replicated run must end at the same parameters.

#include <pluss/pluss.h>
#include <pluss/ai.h>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

namespace {

using pluss::Config;
using pluss::ScalarType;
using pluss::Series;
namespace par = pluss::nn::parallel;

Config f64() { return Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU); }
Config f32() { return Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU); }

struct MlpImpl final : pluss::nn::Module {
  pluss::nn::Fusion first;
  pluss::nn::Fusion second;
  explicit MlpImpl(const Config& cfg) : Module(true), first(4, 8, true, cfg, 11ULL), second(8, 1, true, cfg, 12ULL) {
    module_record("first", first);
    module_record("second", second);
  }
  Series forward(const Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Mlp);

struct ConvNetImpl final : pluss::nn::Module {
  pluss::nn::Conv conv;
  pluss::nn::Fusion head;
  explicit ConvNetImpl(const Config& cfg)
      : Module(true),
        conv(pluss::nn::ConvOptions{.in_channels = 1, .out_channels = 2, .kernel_size = {3, 3}, .padding = {1, 1}, .cfg = cfg, .seed = 21ULL}),
        head(2 * 4 * 4, 1, true, cfg, 22ULL) {
    module_record("conv", conv);
    module_record("head", head);
  }
  Series forward(const Series& x) const {
    const std::int64_t n = x.sizes()[0];
    return head->forward(conv->forward(x).tanh().reshape({n, 2 * 4 * 4}));
  }
};
PLUSS_MODULE(ConvNet);

struct LstmNetImpl final : pluss::nn::Module {
  pluss::nn::LSTM lstm;
  pluss::nn::Fusion head;
  explicit LstmNetImpl(const Config& cfg)
      : Module(true),
        lstm(pluss::nn::LSTMOptions{.input_size = 1, .hidden_size = 5, .num_layers = 1, .bias = true, .batch_first = true,
                                    .dropout = 0.0, .bidirectional = false, .split_bias = true, .proj_size = 0, .cfg = cfg,
                                    .seed = 31ULL, .training = true}),
        head(5, 1, true, cfg, 32ULL) {
    module_record("lstm", lstm);
    module_record("head", head);
  }
  Series forward(const Series& x) const {
    const auto [features, state] = lstm->forward(x);
    (void)state;
    const std::int64_t n = x.sizes()[0];
    const std::int64_t t = x.sizes()[1];
    return head->forward(features.slice(1, t - 1, t).reshape({n, 5}));
  }
};
PLUSS_MODULE(LstmNet);

struct BatchNetImpl final : pluss::nn::Module {
  pluss::nn::Conv conv;
  pluss::nn::BatchNorm norm;
  pluss::nn::Fusion head;
  explicit BatchNetImpl(const Config& cfg)
      : Module(true),
        conv(pluss::nn::ConvOptions{.in_channels = 1, .out_channels = 2, .kernel_size = {3, 3}, .padding = {1, 1}, .cfg = cfg, .seed = 41ULL}),
        norm(pluss::nn::BatchNormOptions{.channels = 2, .cfg = cfg}),
        head(2 * 4 * 4, 1, true, cfg, 42ULL) {
    module_record("conv", conv);
    module_record("norm", norm);
    module_record("head", head);
  }
  Series forward(const Series& x) const {
    const std::int64_t n = x.sizes()[0];
    return head->forward(norm->forward(conv->forward(x)).reshape({n, 2 * 4 * 4}));
  }
};
PLUSS_MODULE(BatchNet);

Series data(std::vector<std::int64_t> shape, std::uint64_t seed, const Config& cfg) { return pluss::series::randn(shape, cfg, seed); }

Series mse(const Series& prediction, const Series& target) { return pluss::nn::losses::MSE(prediction, target); }

double max_difference(pluss::nn::Module& a, pluss::nn::Module& b) {
  const auto pa = a.parameters();
  const auto pb = b.parameters();
  double worst = 0.0;
  for (std::size_t k = 0; k < pa.size(); ++k) {
    const Series d = pa[k]->detach().sub(pb[k]->detach()).abs().max();
    worst = std::max(worst, d.to(pluss::pCPU, ScalarType::Float64).template item<double>());
  }
  return worst;
}

enum class Kind { Sgd, Adam };

std::unique_ptr<pluss::nn::optim::Optimizer> make_optimizer(pluss::nn::Module& m, Kind kind) {
  if (kind == Kind::Sgd) {
    pluss::nn::optim::SGDOptions o{};
    o.learning_rate = 0.05;
    o.momentum = 0.9;
    return std::make_unique<pluss::nn::optim::SGD>(m.parameters(), o);
  }
  pluss::nn::optim::AdamOptions o{};
  o.learning_rate = 0.01;
  return std::make_unique<pluss::nn::optim::Adam>(m.parameters(), o);
}

// Trains `steps` steps of whole-batch updates on `single` and of `replicas`-way updates on `many`, from identical
// initial values, and returns the largest parameter difference seen at the end.
template <class Net>
double compare(const Config& cfg, std::vector<std::int64_t> x_shape, std::int64_t replicas, int steps, Kind kind,
               std::int64_t workers = 0) {
  Net single(cfg);
  std::vector<Net> copies;
  for (std::int64_t r = 0; r < replicas; ++r) copies.emplace_back(cfg);
  auto single_optimizer = make_optimizer(*single.get(), kind);
  auto many_optimizer = make_optimizer(*copies[0].get(), kind);
  // the copies start from the single model's values
  copies[0]->restore(single->snapshot());
  std::vector<pluss::nn::Module*> modules;
  for (auto& c : copies) modules.push_back(c.get());
  par::DataParallelOptions options;
  options.workers = workers;
  par::DataParallel dp(modules, *many_optimizer, options);

  for (int s = 0; s < steps; ++s) {
    const Series x = data(x_shape, 100 + static_cast<std::uint64_t>(s), cfg);
    const Series y = data({x_shape[0], 1}, 200 + static_cast<std::uint64_t>(s), cfg);
    single_optimizer->clear();
    const Series loss = mse(single->forward(x), y);
    loss.reverse();
    single_optimizer->step();

    const Series dp_loss = dp.step(x, y, [&](std::int64_t r, const std::vector<Series>& shard) {
      return mse(copies[static_cast<std::size_t>(r)]->forward(shard[0]), shard[1]);
    });
    REQUIRE(std::abs(dp_loss.template item<double>() - loss.template item<double>()) < (x.scalar_type() == ScalarType::Float32 ? 1e-5 : 1e-9));
  }
  double worst = max_difference(*single.get(), *copies[0].get());
  for (std::int64_t r = 1; r < replicas; ++r) worst = std::max(worst, max_difference(*copies[0].get(), *copies[static_cast<std::size_t>(r)].get()));
  return worst;
}

bool raises(const auto& fn) {
  try {
    fn();
  } catch (const pluss::Error&) {
    return true;
  }
  return false;
}

}  // namespace

TEST_CASE("data_parallel_mlp_equals_single_device_float64") {
  for (const std::int64_t replicas : {1, 2, 4}) {
    REQUIRE(compare<Mlp>(f64(), {16, 4}, replicas, 5, Kind::Sgd) < 1e-12);
    REQUIRE(compare<Mlp>(f64(), {16, 4}, replicas, 5, Kind::Adam) < 1e-12);
  }
}

TEST_CASE("data_parallel_mlp_equals_single_device_float32") {
  for (const std::int64_t replicas : {2, 4}) REQUIRE(compare<Mlp>(f32(), {16, 4}, replicas, 5, Kind::Adam) < 1e-5);
}

TEST_CASE("data_parallel_convolution_equals_single_device") {
  for (const std::int64_t replicas : {2, 4}) REQUIRE(compare<ConvNet>(f64(), {8, 1, 4, 4}, replicas, 4, Kind::Sgd) < 1e-12);
}

TEST_CASE("data_parallel_recurrent_equals_single_device") {
  for (const std::int64_t replicas : {2, 4}) REQUIRE(compare<LstmNet>(f64(), {8, 6, 1}, replicas, 4, Kind::Adam) < 1e-12);
}

TEST_CASE("data_parallel_unequal_shards_are_weighted_by_rows") {
  // 10 rows over 4 replicas: shards of 3, 3, 2, 2 -- the weighted mean still equals the whole-batch mean
  REQUIRE(compare<Mlp>(f64(), {10, 4}, 4, 5, Kind::Sgd) < 1e-12);
  REQUIRE(compare<Mlp>(f64(), {7, 4}, 3, 5, Kind::Adam) < 1e-12);
}

TEST_CASE("data_parallel_result_does_not_depend_on_the_thread_count") {
  // Bit for bit: the gradients are added in replica order whatever runs them.
  REQUIRE(compare<Mlp>(f32(), {16, 4}, 4, 4, Kind::Adam, 1) < 1e-5);
  auto run = [](std::int64_t workers) {
    Mlp a(f32());
    std::vector<Mlp> copies;
    for (int r = 0; r < 4; ++r) copies.emplace_back(f32());
    copies[0]->restore(a->snapshot());
    pluss::nn::optim::AdamOptions o{};
    o.learning_rate = 0.01;
    pluss::nn::optim::Adam optimizer(copies[0]->parameters(), o);
    std::vector<pluss::nn::Module*> modules;
    for (auto& c : copies) modules.push_back(c.get());
    par::DataParallelOptions options;
    options.workers = workers;
    par::DataParallel dp(modules, optimizer, options);
    for (int s = 0; s < 4; ++s) {
      const Series x = data({16, 4}, 300 + static_cast<std::uint64_t>(s), f32());
      const Series y = data({16, 1}, 400 + static_cast<std::uint64_t>(s), f32());
      (void)dp.step(x, y, [&](std::int64_t r, const std::vector<Series>& shard) {
        return mse(copies[static_cast<std::size_t>(r)]->forward(shard[0]), shard[1]);
      });
    }
    return copies[0];
  };
  Mlp one = run(1);
  Mlp four = run(4);
  Mlp zero = run(0);
  REQUIRE(max_difference(*one.get(), *four.get()) == 0.0);
  REQUIRE(max_difference(*one.get(), *zero.get()) == 0.0);
}

TEST_CASE("data_parallel_sum_reduction_adds_the_shard_gradients") {
  Mlp a(f64());
  Mlp b(f64());
  Mlp whole(f64());
  b->restore(a->snapshot());
  whole->restore(a->snapshot());
  pluss::nn::optim::SGDOptions o{};
  o.learning_rate = 0.001;
  pluss::nn::optim::SGD opt_dp(a->parameters(), o);
  pluss::nn::optim::SGD opt_whole(whole->parameters(), o);
  par::DataParallelOptions options;
  options.reduction = pluss::nn::LossReduction::Sum;
  par::DataParallel dp({a.get(), b.get()}, opt_dp, options);
  const Series x = data({12, 4}, 1, f64());
  const Series y = data({12, 1}, 2, f64());
  opt_whole.clear();
  pluss::nn::losses::MSE(whole->forward(x), y, pluss::nn::losses::MSEOptions{.reduction = pluss::nn::LossReduction::Sum}).reverse();
  opt_whole.step();
  std::vector<Mlp*> models{&a, &b};
  (void)dp.step(x, y, [&](std::int64_t r, const std::vector<Series>& shard) {
    return pluss::nn::losses::MSE((*models[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1],
                                  pluss::nn::losses::MSEOptions{.reduction = pluss::nn::LossReduction::Sum});
  });
  REQUIRE(max_difference(*a.get(), *whole.get()) < 1e-12);
}

TEST_CASE("data_parallel_average_and_total_of_packs") {
  const Config cfg = f64();
  const std::vector<std::vector<Series>> packs{
      {pluss::make_series(std::vector<double>{1.0, 2.0}, {2}, cfg)},
      {pluss::make_series(std::vector<double>{3.0, 6.0}, {2}, cfg)},
  };
  const auto mean = par::average(packs);
  REQUIRE(std::abs(mean[0].select(0, 0).item<double>() - 2.0) < 1e-15);
  REQUIRE(std::abs(mean[0].select(0, 1).item<double>() - 4.0) < 1e-15);
  const auto weighted = par::average(packs, {1.0, 3.0});
  REQUIRE(std::abs(weighted[0].select(0, 0).item<double>() - 2.5) < 1e-15);
  const auto sum = par::total(packs);
  REQUIRE(std::abs(sum[0].select(0, 1).item<double>() - 8.0) < 1e-15);
}

TEST_CASE("data_parallel_errors") {
  const Config cfg = f64();
  // an empty shard
  REQUIRE(raises([&] { (void)par::split(data({3, 2}, 1, cfg), 4); }));
  REQUIRE(raises([&] { (void)par::split(data({3, 2}, 1, cfg), 0); }));
  {
    Mlp a(cfg);
    Mlp b(cfg);
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{});
    par::DataParallel dp({a.get(), b.get()}, optimizer);
    REQUIRE(raises([&] { (void)dp.step(data({1, 4}, 1, cfg), data({1, 1}, 2, cfg), [&](std::int64_t, const std::vector<Series>&) { return Series{}; }); }));
    // tensors with different row counts
    REQUIRE(raises([&] { (void)dp.step(data({4, 4}, 1, cfg), data({3, 1}, 2, cfg), [&](std::int64_t, const std::vector<Series>&) { return Series{}; }); }));
    // a loss that is not one number
    REQUIRE(raises([&] {
      (void)dp.step(data({4, 4}, 1, cfg), data({4, 1}, 2, cfg),
                    [&](std::int64_t r, const std::vector<Series>& s) { return (r == 0 ? a : b)->forward(s[0]); });
    }));
  }
  // parameter sets that do not match: another architecture
  {
    Mlp a(cfg);
    ConvNet other(cfg);
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{});
    REQUIRE(raises([&] { par::DataParallel dp({a.get(), other.get()}, optimizer); }));
  }
  // the same architecture, another type
  {
    Mlp a(f64());
    Mlp b(f32());
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{});
    REQUIRE(raises([&] { par::DataParallel dp({a.get(), b.get()}, optimizer); }));
  }
  REQUIRE(raises([&] {
    Mlp a(cfg);
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{});
    par::DataParallel dp(std::vector<pluss::nn::Module*>{}, optimizer);
  }));
  // packs of different lengths, no packs, a bad weight
  const std::vector<std::vector<Series>> uneven{{pluss::series::ones({2}, cfg)}, {}};
  REQUIRE(raises([&] { (void)par::average(uneven); }));
  REQUIRE(raises([&] { (void)par::average({}); }));
  REQUIRE(raises([&] { (void)par::average({{pluss::series::ones({2}, cfg)}}, {0.0}); }));
}

TEST_CASE("data_parallel_buffers_follow_the_policy") {
  const Config cfg = f64();
  BatchNet a(cfg);
  BatchNet b(cfg);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{});
  const Series x = data({8, 1, 4, 4}, 5, cfg);
  const Series y = data({8, 1}, 6, cfg);
  std::vector<BatchNet*> models{&a, &b};
  auto loss = [&](std::int64_t r, const std::vector<Series>& s) { return mse((*models[static_cast<std::size_t>(r)])->forward(s[0]), s[1]); };
  {
    par::DataParallel refuse({a.get(), b.get()}, optimizer);
    REQUIRE(raises([&] { (void)refuse.step(x, y, loss); }));
  }
  for (const auto policy : {par::BufferPolicy::Primary, par::BufferPolicy::Average}) {
    par::DataParallelOptions options;
    options.buffers = policy;
    par::DataParallel dp({a.get(), b.get()}, optimizer, options);
    (void)dp.step(x, y, loss);
    // after the step every replica holds the same buffers and parameters
    REQUIRE(max_difference(*a.get(), *b.get()) == 0.0);
    const auto ba = a->buffers();
    const auto bb = b->buffers();
    for (std::size_t k = 0; k < ba.size(); ++k) {
      REQUIRE(ba[k]->detach().sub(bb[k]->detach()).abs().max().item<double>() == 0.0);
    }
  }
}

