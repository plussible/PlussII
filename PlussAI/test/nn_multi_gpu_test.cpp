// Data-parallel training over several CUDA devices against training on one device: the same model, the same batches,
// the same optimizer; the replicated run must end at the same parameters. Every case skips when the machine has fewer
// than two CUDA devices (or no CUDA at all).

#include <pluss/pluss.h>
#include <pluss/ai.h>

#include <algorithm>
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

template <class F>
bool throws(F&& f) {
  try {
    f();
  } catch (const pluss::Error&) {
    return true;
  }
  return false;
}

std::int32_t devices() { return pluss::cuda::is_ready() ? pluss::cuda::device_count() : 0; }

Config gpu(ScalarType type) { return Config{}.with_dtype(type).with_platform(pluss::pCUDA); }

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

Series data(std::vector<std::int64_t> shape, std::uint64_t seed, const Config& cfg) { return pluss::series::randn(shape, cfg, seed); }

Series mse(const Series& prediction, const Series& target) { return pluss::nn::losses::MSE(prediction, target); }

// The largest difference between two models' parameters, which may live on different devices: b is brought to a's.
double max_difference(pluss::nn::Module& a, pluss::nn::Module& b) {
  const auto pa = a.parameters();
  const auto pb = b.parameters();
  double worst = 0.0;
  for (std::size_t k = 0; k < pa.size(); ++k) {
    const pluss::cuda::DeviceGuard guard(pa[k]->device_index());
    const Series other = pb[k]->detach().to(pluss::pCUDA, pa[k]->device_index());
    const Series d = pa[k]->detach().sub(other).abs().max();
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

// Trains `steps` steps of whole-batch updates on device 0 and of `replicas`-way updates with replica r on device r,
// from identical initial values, and returns the largest parameter difference seen at the end.
template <class Net>
double compare(ScalarType type, std::vector<std::int64_t> x_shape, std::int64_t replicas, int steps, Kind kind,
               par::Reduce reduce = par::Reduce::Peer, par::Shards shards = par::Shards::Equal,
               std::vector<double> weights = {}, bool own_optimizers = false) {
  const Config cfg = gpu(type);
  Net single(cfg);
  std::vector<Net> copies;
  for (std::int64_t r = 0; r < replicas; ++r) {
    const pluss::cuda::DeviceGuard guard(static_cast<std::int32_t>(r));
    copies.emplace_back(cfg);
  }
  auto single_optimizer = make_optimizer(*single.get(), kind);
  auto many_optimizer = make_optimizer(*copies[0].get(), kind);
  copies[0]->restore(single->snapshot());
  std::vector<pluss::nn::Module*> modules;
  for (auto& c : copies) modules.push_back(c.get());
  par::DataParallelOptions options;
  options.reduce = reduce;
  options.shards = shards;
  options.weights = std::move(weights);
  std::vector<std::unique_ptr<pluss::nn::optim::Optimizer>> own;
  std::vector<pluss::nn::optim::Optimizer*> own_pointers;
  if (own_optimizers) {
    for (std::int64_t r = 1; r < replicas; ++r) own.push_back(make_optimizer(*copies[static_cast<std::size_t>(r)].get(), kind));
    own_pointers.push_back(many_optimizer.get());
    for (auto& o : own) own_pointers.push_back(o.get());
  }
  par::DataParallel dp = own_optimizers ? par::DataParallel(modules, own_pointers, options)
                                        : par::DataParallel(modules, *many_optimizer, options);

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
    REQUIRE(dp_loss.device_index() == 0);
    REQUIRE(std::abs(dp_loss.template item<double>() - loss.template item<double>()) < (type == ScalarType::Float32 ? 1e-5 : 1e-9));
  }
  double worst = max_difference(*single.get(), *copies[0].get());
  for (std::int64_t r = 1; r < replicas; ++r) {
    worst = std::max(worst, max_difference(*copies[0].get(), *copies[static_cast<std::size_t>(r)].get()));
    // every replica really lives on its own device
    REQUIRE(copies[static_cast<std::size_t>(r)]->parameters().front()->device_index() == static_cast<std::int32_t>(r));
  }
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

TEST_CASE("multi_gpu_series_move_between_devices_only_through_to") {
  if (devices() < 2) return;
  const Series a = pluss::series::randn({4, 3}, gpu(ScalarType::Float64), 7ULL);
  REQUIRE(a.device_index() == 0);
  const Series b = a.to(pluss::pCUDA, 1);
  REQUIRE(b.device_index() == 1);
  REQUIRE(b.platform() == pluss::pCUDA);
  REQUIRE(a.to(pluss::pCUDA, 0).device_index() == 0);  // already there
  // the values survive the trip, and come back
  const Series back = b.to(pluss::pCUDA, 0);
  REQUIRE(back.device_index() == 0);
  REQUIRE(a.sub(back).abs().max().to(pluss::pCPU).item<double>() == 0.0);
  // a view moves as the values it shows
  const Series part = a.slice(0, 1, 3).to(pluss::pCUDA, 1);
  REQUIRE(part.device_index() == 1);
  REQUIRE(part.sizes()[0] == 2);
  // work on a Series of another device than the thread's is refused, never run elsewhere
  REQUIRE(raises([&] { (void)a.add(b); }));
  {
    const pluss::cuda::DeviceGuard on_one(1);
    REQUIRE(pluss::cuda::current_device() == 1);
    REQUIRE(b.add(b).device_index() == 1);
    REQUIRE(raises([&] { (void)a.add(a); }));
  }
  REQUIRE(pluss::cuda::current_device() == 0);
  REQUIRE(raises([&] { (void)a.to(pluss::pCUDA, devices()); }));
  REQUIRE(raises([&] { (void)a.to(pluss::pCPU, 1); }));
  REQUIRE(raises([&] { pluss::cuda::DeviceGuard bad(devices()); }));
}

TEST_CASE("multi_gpu_new_series_are_made_on_the_current_device") {
  if (devices() < 2) return;
  const pluss::cuda::DeviceGuard on_one(1);
  const Series x = pluss::series::randn({8}, gpu(ScalarType::Float32), 3ULL);
  REQUIRE(x.device_index() == 1);
  REQUIRE(x.mul(x).sum().device_index() == 1);
  REQUIRE(x.matmul(x).device_index() == 1);
}

TEST_CASE("multi_gpu_gradients_are_combined_on_the_primary_device") {
  if (devices() < 2) return;
  const Config cfg = gpu(ScalarType::Float64);
  std::vector<std::vector<Series>> packs;
  for (std::int32_t r = 0; r < 2; ++r) {
    const pluss::cuda::DeviceGuard guard(r);
    packs.push_back({pluss::series::full({3}, static_cast<double>(r + 1), cfg)});
  }
  const auto mean = par::average(packs, {1.0, 3.0});  // (1 * 1 + 2 * 3) / 4 = 1.75
  REQUIRE(mean[0].device_index() == 0);
  REQUIRE(std::abs(mean[0].to(pluss::pCPU).items<double>()[0] - 1.75) < 1e-15);
  const auto sum = par::total(packs);
  REQUIRE(sum[0].device_index() == 0);
  REQUIRE(std::abs(sum[0].to(pluss::pCPU).items<double>()[2] - 3.0) < 1e-15);
}

TEST_CASE("multi_gpu_mlp_equals_one_gpu_float64") {
  for (const std::int64_t replicas : {2, 4}) {
    if (devices() < replicas) continue;
    REQUIRE(compare<Mlp>(ScalarType::Float64, {16, 4}, replicas, 5, Kind::Sgd) < 1e-12);
    REQUIRE(compare<Mlp>(ScalarType::Float64, {16, 4}, replicas, 5, Kind::Adam) < 1e-12);
  }
}

TEST_CASE("multi_gpu_mlp_equals_one_gpu_float32") {
  for (const std::int64_t replicas : {2, 4}) {
    if (devices() < replicas) continue;
    REQUIRE(compare<Mlp>(ScalarType::Float32, {16, 4}, replicas, 5, Kind::Adam) < 1e-5);
  }
}

TEST_CASE("multi_gpu_unequal_shards_are_weighted_by_rows") {
  if (devices() < 2) return;
  REQUIRE(compare<Mlp>(ScalarType::Float64, {7, 4}, 2, 5, Kind::Adam) < 1e-12);
  if (devices() >= 3) REQUIRE(compare<Mlp>(ScalarType::Float64, {10, 4}, 3, 5, Kind::Sgd) < 1e-12);
  if (devices() >= 4) REQUIRE(compare<Mlp>(ScalarType::Float64, {10, 4}, 4, 5, Kind::Sgd) < 1e-12);
}

TEST_CASE("multi_gpu_convolution_equals_one_gpu") {
  if (devices() < 2) return;
  REQUIRE(compare<ConvNet>(ScalarType::Float64, {8, 1, 4, 4}, 2, 4, Kind::Sgd) < 1e-12);
  REQUIRE(compare<ConvNet>(ScalarType::Float64, {7, 1, 4, 4}, 2, 4, Kind::Sgd) < 1e-12);
  REQUIRE(compare<ConvNet>(ScalarType::Float32, {8, 1, 4, 4}, 2, 4, Kind::Sgd) < 1e-5);
}

TEST_CASE("multi_gpu_recurrent_equals_one_gpu") {
  if (devices() < 2) return;
  REQUIRE(compare<LstmNet>(ScalarType::Float64, {8, 6, 1}, 2, 4, Kind::Adam) < 1e-12);
  REQUIRE(compare<LstmNet>(ScalarType::Float64, {7, 6, 1}, 2, 4, Kind::Adam) < 1e-12);
  REQUIRE(compare<LstmNet>(ScalarType::Float32, {8, 6, 1}, 2, 4, Kind::Adam) < 1e-5);
}

TEST_CASE("multi_gpu_replicas_on_mixed_platforms_are_refused") {
  if (devices() < 1) return;
  Mlp gpu_model(gpu(ScalarType::Float32));
  Mlp cpu_model(Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU));
  auto optimizer = make_optimizer(*gpu_model.get(), Kind::Sgd);
  std::vector<pluss::nn::Module*> modules{gpu_model.get(), cpu_model.get()};
  REQUIRE(raises([&] { par::DataParallel dp(modules, *optimizer); }));
}

TEST_CASE("multi_gpu_collective_all_reduces_the_parts") {
  if (devices() < 2 || !pluss::cuda::collective_available()) {
    std::cout << "nccl: skipped (" << (devices() < 2 ? "fewer than two devices" : pluss::cuda::collective_error()) << ")\n";
    return;
  }
  const std::int32_t n = std::min<std::int32_t>(devices(), 4);
  for (const ScalarType type : {ScalarType::Float64, ScalarType::Float32}) {
    std::vector<Series> parts;
    for (std::int32_t r = 0; r < n; ++r) {
      const pluss::cuda::DeviceGuard guard(r);
      parts.push_back(pluss::series::full({5, 3}, static_cast<double>(r + 1), gpu(type)));
    }
    pluss::cuda::all_reduce(parts);
    const double expect = n * (n + 1) / 2.0;
    for (std::int32_t r = 0; r < n; ++r) {
      REQUIRE(parts[static_cast<std::size_t>(r)].device_index() == r);
      const pluss::cuda::DeviceGuard guard(r);
      REQUIRE(parts[static_cast<std::size_t>(r)].sub(pluss::series::full({5, 3}, expect, gpu(type))).abs().max().to(pluss::pCPU, ScalarType::Float64).item<double>() == 0.0);
    }
  }
  REQUIRE(raises([&] {
    std::vector<Series> twice{pluss::series::ones({2}, gpu(ScalarType::Float32)), pluss::series::ones({2}, gpu(ScalarType::Float32))};
    pluss::cuda::all_reduce(twice);  // both on device 0
  }));
}

TEST_CASE("multi_gpu_collective_step_equals_one_gpu") {
  if (devices() < 2 || !pluss::cuda::collective_available()) return;
  for (const std::int64_t replicas : {2, 4}) {
    if (devices() < replicas) continue;
    REQUIRE(compare<Mlp>(ScalarType::Float64, {16, 4}, replicas, 5, Kind::Adam, par::Reduce::Collective) < 1e-12);
    REQUIRE(compare<Mlp>(ScalarType::Float64, {10, 4}, replicas, 5, Kind::Sgd, par::Reduce::Collective) < 1e-12);
  }
  REQUIRE(compare<ConvNet>(ScalarType::Float64, {7, 1, 4, 4}, 2, 4, Kind::Sgd, par::Reduce::Collective) < 1e-12);
  REQUIRE(compare<LstmNet>(ScalarType::Float64, {8, 6, 1}, 2, 4, Kind::Adam, par::Reduce::Collective) < 1e-12);
  REQUIRE(compare<Mlp>(ScalarType::Float32, {16, 4}, 2, 5, Kind::Adam, par::Reduce::Collective) < 1e-5);
}

TEST_CASE("split_by_weights_is_proportional_and_never_empty") {
  const Series batch = pluss::series::arange(0.0, 20.0, 1.0, ScalarType::Float64).reshape({10, 2});
  const auto parts = par::split(batch, std::vector<double>{3.0, 1.0, 1.0});
  REQUIRE(parts.size() == 3);
  REQUIRE(parts[0].sizes()[0] == 5);
  REQUIRE(parts[1].sizes()[0] == 3);
  REQUIRE(parts[2].sizes()[0] == 2);
  const auto tiny = par::split(batch, std::vector<double>{1000.0, 1.0});
  REQUIRE(tiny[0].sizes()[0] == 9);
  REQUIRE(tiny[1].sizes()[0] == 1);
  const auto equal = par::split(batch, std::vector<double>{1.0, 1.0, 1.0});
  REQUIRE(equal[0].sizes()[0] + equal[1].sizes()[0] + equal[2].sizes()[0] == 10);
  REQUIRE(throws([&] { (void)par::split(batch, std::vector<double>{1.0, -1.0}); }));
  REQUIRE(throws([&] { (void)par::split(batch, std::vector<double>(11, 1.0)); }));
}

TEST_CASE("multi_gpu_weighted_shards_equal_one_gpu") {
  if (devices() < 2) return;
  REQUIRE(compare<Mlp>(ScalarType::Float64, {16, 4}, 2, 5, Kind::Adam, par::Reduce::Peer, par::Shards::Given, {3.0, 1.0}) < 1e-12);
  REQUIRE(compare<Mlp>(ScalarType::Float64, {16, 4}, 2, 5, Kind::Sgd, par::Reduce::Peer, par::Shards::Speed) < 1e-12);
  REQUIRE(compare<ConvNet>(ScalarType::Float64, {9, 1, 4, 4}, 2, 4, Kind::Sgd, par::Reduce::Peer, par::Shards::Given, {1.0, 2.0}) < 1e-12);
  REQUIRE(compare<LstmNet>(ScalarType::Float64, {8, 6, 1}, 2, 4, Kind::Adam, par::Reduce::Peer, par::Shards::Given, {2.0, 1.0}) < 1e-12);
  REQUIRE(throws([&] { (void)compare<Mlp>(ScalarType::Float64, {16, 4}, 2, 1, Kind::Sgd, par::Reduce::Peer, par::Shards::Given, {1.0}); }));
}

TEST_CASE("best_devices_ranks_free_devices_and_refuses_too_many") {
  if (devices() < 1) {
    REQUIRE(throws([&] { (void)pluss::cuda::best_devices(1); }));
    return;
  }
  const auto one = pluss::cuda::best_devices(1);
  REQUIRE(one.size() == 1);
  REQUIRE(pluss::cuda::speed(one[0]) > 0.0);
  REQUIRE(pluss::cuda::free_memory(one[0]) > 0);
  REQUIRE(pluss::cuda::free_memory(one[0]) <= pluss::cuda::total_memory(one[0]));
  REQUIRE(throws([&] { (void)pluss::cuda::best_devices(devices() + 1); }));
  REQUIRE(throws([&] { (void)pluss::cuda::best_devices(0); }));
  if (devices() >= 2) {
    const auto two = pluss::cuda::best_devices(2);
    REQUIRE(two[0] != two[1]);
  }
}

TEST_CASE("multi_gpu_optimizer_state_follows_its_parameters") {
  if (devices() < 2) return;
  const Config cfg = gpu(ScalarType::Float64);
  // The primary lives on device 1 while the thread that builds the optimizer computes on device 0.
  Mlp net = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return Mlp(cfg);
  }();
  auto optimizer = make_optimizer(*net.get(), Kind::Adam);
  const pluss::cuda::DeviceGuard guard(1);
  const Series x = data({6, 4}, 5ULL, cfg);
  const Series y = data({6, 1}, 6ULL, cfg);
  optimizer->clear();
  mse(net->forward(x), y).reverse();
  REQUIRE_NOTHROW(optimizer->step());
}

// The recurrent layer and the optimizer each have a CUDA path of their own; each must give what the CPU gives.
namespace {

struct LstmRun {
  Series out, cell, grad_weight_ih, grad_weight_hh, grad_bias_ih, grad_input;
};

LstmRun run_lstm(pluss::Platform where, const std::vector<Series>& host) {
  auto place = [&](const Series& s) {
    Series t = where == pluss::pCUDA ? s.detach().to(pluss::pCUDA) : s.detach().clone();
    t.tracks_slope_(true);
    t.clear();
    return t;
  };
  Series x = place(host[0]);
  pluss::ai::rnn::NetWeight w{.weight_ih = place(host[1]), .weight_hh = place(host[2]), .bias_ih = place(host[3]), .bias_hh = place(host[4])};
  pluss::ai::rnn::NetConfig run_cfg{};
  run_cfg.split_bias = true;
  run_cfg.training = true;
  run_cfg.cfg = Config{}.with_dtype(ScalarType::Float64).with_platform(where);
  auto [y, state] = pluss::ai::rnn::lstm(x, w, run_cfg);
  const auto& [h, c] = state;
  (y.mul(y).sum().add(h.sum()).add(c.mul(c).sum().mul(0.5))).reverse();
  return LstmRun{y.detach(), c.detach(), w.weight_ih.sensitivity(), w.weight_hh.sensitivity(), w.bias_ih.sensitivity(), x.sensitivity()};
}

double distance(const Series& a, const Series& b) {
  return a.to(pluss::pCPU, ScalarType::Float64).sub(b.to(pluss::pCPU, ScalarType::Float64)).abs().max().item<double>();
}

}  // namespace

TEST_CASE("cuda_lstm_layer_equals_the_cpu_layer") {
  if (devices() < 1) return;
  const Config cpu = Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  const std::int64_t steps = 7, batch = 5, width = 3, hidden = 6;
  const std::vector<Series> host{
      pluss::series::randn({steps, batch, width}, cpu, 1ULL), pluss::series::randn({4 * hidden, width}, cpu, 2ULL),
      pluss::series::randn({4 * hidden, hidden}, cpu, 3ULL),  pluss::series::randn({4 * hidden}, cpu, 4ULL),
      pluss::series::randn({4 * hidden}, cpu, 5ULL)};
  const LstmRun a = run_lstm(pluss::pCPU, host);
  const LstmRun b = run_lstm(pluss::pCUDA, host);
  CHECK(distance(a.out, b.out) < 1e-10);
  CHECK(distance(a.cell, b.cell) < 1e-10);
  CHECK(distance(a.grad_weight_ih, b.grad_weight_ih) < 1e-9);
  CHECK(distance(a.grad_weight_hh, b.grad_weight_hh) < 1e-9);
  CHECK(distance(a.grad_bias_ih, b.grad_bias_ih) < 1e-9);
  CHECK(distance(a.grad_input, b.grad_input) < 1e-9);
}

TEST_CASE("cuda_adam_update_is_the_adam_formula") {
  if (devices() < 1) return;
  const Config cfg = gpu(ScalarType::Float64);
  Mlp net(cfg);
  const auto params = net->parameters();
  pluss::nn::optim::AdamOptions o{};
  o.learning_rate = 0.01;
  pluss::nn::optim::Adam optimizer(net->parameters(), o);
  const Series x = data({6, 4}, 5ULL, cfg);
  const Series y = data({6, 1}, 6ULL, cfg);
  optimizer.clear();
  mse(net->forward(x), y).reverse();
  std::vector<Series> before, grads;
  for (auto* p : params) {
    before.push_back(p->detach().clone());
    grads.push_back(p->sensitivity().detach().clone());
  }
  optimizer.step();
  // The first step of Adam moves a parameter by lr * g / (|g| + epsilon), whatever the size of the gradient.
  for (std::size_t k = 0; k < params.size(); ++k) {
    const Series expected = before[k].sub(grads[k].div(grads[k].abs().add(o.epsilon)).mul(o.learning_rate));
    CHECK(distance(params[k]->detach(), expected) < 1e-12);
  }
}

TEST_CASE("multi_gpu_an_optimizer_for_each_replica_equals_one_gpu") {
  if (devices() < 2) return;
  const auto mlp64 = compare<Mlp>(ScalarType::Float64, {12, 4}, 2, 4, Kind::Adam, par::Reduce::Auto, par::Shards::Equal, {}, true);
  CHECK(mlp64 < 1e-12);
  const auto mlp32 = compare<Mlp>(ScalarType::Float32, {12, 4}, 2, 4, Kind::Adam, par::Reduce::Peer, par::Shards::Equal, {}, true);
  CHECK(mlp32 < 1e-5);
  const auto uneven = compare<Mlp>(ScalarType::Float64, {13, 4}, 2, 3, Kind::Sgd, par::Reduce::Collective, par::Shards::Equal, {}, true);
  CHECK(uneven < 1e-12);
  const auto lstm = compare<LstmNet>(ScalarType::Float64, {6, 5, 1}, 2, 3, Kind::Adam, par::Reduce::Auto, par::Shards::Equal, {}, true);
  CHECK(lstm < 1e-11);
}

TEST_CASE("an_optimizer_for_each_replica_equals_one_optimizer_on_the_cpu") {
  const Config cfg = Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  Mlp single(cfg), a(cfg), b(cfg);
  pluss::nn::optim::AdamOptions o{};
  o.learning_rate = 0.01;
  pluss::nn::optim::Adam single_optimizer(single->parameters(), o), first(a->parameters(), o), second(b->parameters(), o);
  a->restore(single->snapshot());
  std::vector<pluss::nn::Module*> modules{a.get(), b.get()};
  std::vector<pluss::nn::optim::Optimizer*> optimizers{&first, &second};
  par::DataParallel dp(modules, optimizers);
  for (int s = 0; s < 4; ++s) {
    const Series x = data({12, 4}, 100 + static_cast<std::uint64_t>(s), cfg);
    const Series y = data({12, 1}, 200 + static_cast<std::uint64_t>(s), cfg);
    single_optimizer.clear();
    mse(single->forward(x), y).reverse();
    single_optimizer.step();
    dp.step(x, y, [&](std::int64_t r, const std::vector<Series>& shard) {
      return mse((r == 0 ? a : b)->forward(shard[0]), shard[1]);
    });
  }
  const auto ps = single->parameters();
  const auto pa = a->parameters();
  const auto pb = b->parameters();
  for (std::size_t k = 0; k < ps.size(); ++k) {
    CHECK(pa[k]->detach().sub(ps[k]->detach()).abs().max().item<double>() < 1e-12);
    CHECK(pb[k]->detach().sub(ps[k]->detach()).abs().max().item<double>() < 1e-12);
  }
  CHECK(throws([&] { par::DataParallel bad(modules, std::vector<pluss::nn::optim::Optimizer*>{&first}); }));
}

TEST_CASE("cuda_tanh_gradient_equals_the_cpu_gradient") {
  if (devices() < 1) return;
  const Config cpu = Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCPU);
  const Config gpu_cfg = gpu(ScalarType::Float64);
  Mlp on_cpu(cpu), on_gpu(gpu_cfg);
  on_gpu->restore(on_cpu->snapshot());
  const Series x = data({9, 4}, 31ULL, cpu), y = data({9, 1}, 32ULL, cpu);
  for (auto* p : on_cpu->parameters()) p->clear();
  for (auto* p : on_gpu->parameters()) p->clear();
  mse(on_cpu->forward(x), y).reverse();
  mse(on_gpu->forward(x.to(pluss::pCUDA)), y.to(pluss::pCUDA)).reverse();
  const auto a = on_cpu->parameters();
  const auto b = on_gpu->parameters();
  for (std::size_t k = 0; k < a.size(); ++k) {
    CHECK(distance(a[k]->sensitivity().detach(), b[k]->sensitivity().detach().to(pluss::pCPU)) < 1e-12);
  }
}
