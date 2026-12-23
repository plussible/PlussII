// pluss::nn::parallel::DataParallel on the CPU: (1) accuracy, the parameters after training with R replicas against the
// parameters after the same training on one device; (2) performance, the time of a step with 1, 2 and 4 replicas.
// The batch is the same for every replica count, so the work per step is the same and only its split changes.
// Run it with `pluss run --project <checkout> PlussAI/benchmarks/nn_data_parallel_bench.cpp`.

#include <pluss/pluss.h>
#include <pluss/ai.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {

using pluss::Config;
using pluss::ScalarType;
using pluss::Series;
namespace par = pluss::nn::parallel;

struct MlpImpl final : pluss::nn::Module {
  pluss::nn::Fusion a, b, c;
  MlpImpl(const Config& cfg, std::int64_t width)
      : Module(true), a(64, width, true, cfg, 1ULL), b(width, width, true, cfg, 2ULL), c(width, 1, true, cfg, 3ULL) {
    module_record("a", a);
    module_record("b", b);
    module_record("c", c);
  }
  Series forward(const Series& x) const { return c->forward(b->forward(a->forward(x).tanh()).tanh()); }
};
PLUSS_MODULE_IMPL(Mlp, MlpImpl);

struct ConvImpl final : pluss::nn::Module {
  pluss::nn::Conv conv;
  pluss::nn::Fusion head;
  ConvImpl(const Config& cfg, std::int64_t channels)
      : Module(true),
        conv(pluss::nn::ConvOptions{.in_channels = 1, .out_channels = channels, .kernel_size = {3, 3}, .padding = {1, 1}, .cfg = cfg, .seed = 21ULL}),
        head(channels * 16 * 16, 1, true, cfg, 22ULL) {
    module_record("conv", conv);
    module_record("head", head);
  }
  Series forward(const Series& x) const {
    return head->forward(conv->forward(x).tanh().reshape({x.sizes()[0], head->weight().sizes()[1]}));
  }
};
PLUSS_MODULE_IMPL(Conv, ConvImpl);

struct LstmImpl final : pluss::nn::Module {
  pluss::nn::LSTM lstm;
  pluss::nn::Fusion head;
  explicit LstmImpl(const Config& cfg)
      : Module(true),
        lstm(pluss::nn::LSTMOptions{.input_size = 1, .hidden_size = 8, .num_layers = 1, .bias = true, .batch_first = true,
                                    .dropout = 0.0, .bidirectional = false, .split_bias = true, .proj_size = 0, .cfg = cfg,
                                    .seed = 31ULL, .training = true}),
        head(8, 1, true, cfg, 32ULL) {
    module_record("lstm", lstm);
    module_record("head", head);
  }
  Series forward(const Series& x) const {
    const auto [features, state] = lstm->forward(x);
    (void)state;
    return head->forward(features.slice(1, x.sizes()[1] - 1, x.sizes()[1]).reshape({x.sizes()[0], 8}));
  }
};
PLUSS_MODULE_IMPL(Lstm, LstmImpl);

double largest_gap(pluss::nn::Module& a, pluss::nn::Module& b) {
  const auto pa = a.parameters();
  const auto pb = b.parameters();
  double worst = 0.0;
  for (std::size_t k = 0; k < pa.size(); ++k) {
    worst = std::max(worst, pa[k]->detach().sub(pb[k]->detach()).abs().max().to(pluss::pCPU, ScalarType::Float64).item<double>());
  }
  return worst;
}

template <class Net, class Make>
std::pair<double, double> accuracy(Make make, const std::vector<std::int64_t>& x_shape, ScalarType type, std::int64_t replicas, int steps) {
  const Config cfg = Config{}.with_dtype(type).with_platform(pluss::pCPU);
  Net single = make(cfg);
  std::vector<Net> nets;
  for (std::int64_t r = 0; r < replicas; ++r) nets.push_back(make(cfg));
  pluss::nn::optim::AdamOptions options{};
  options.learning_rate = 0.01;
  pluss::nn::optim::Adam single_optimizer(single->parameters(), options);
  pluss::nn::optim::Adam team_optimizer(nets[0]->parameters(), options);
  nets[0]->restore(single->snapshot());
  std::vector<pluss::nn::Module*> modules;
  for (auto& n : nets) modules.push_back(n.get());
  par::DataParallel dp(modules, team_optimizer);
  double worst_loss = 0.0;
  for (int s = 0; s < steps; ++s) {
    const Series x = pluss::series::randn(x_shape, cfg, 100 + static_cast<std::uint64_t>(s));
    const Series y = pluss::series::randn({x_shape[0], 1}, cfg, 200 + static_cast<std::uint64_t>(s));
    single_optimizer.clear();
    const Series whole = pluss::nn::losses::MSE(single->forward(x), y);
    whole.reverse();
    single_optimizer.step();
    const Series team = dp.step(x, y, [&](std::int64_t r, const std::vector<Series>& shard) {
      return pluss::nn::losses::MSE(nets[static_cast<std::size_t>(r)]->forward(shard[0]), shard[1]);
    });
    worst_loss = std::max(worst_loss, std::abs(whole.to(pluss::pCPU, ScalarType::Float64).item<double>() - team.to(pluss::pCPU, ScalarType::Float64).item<double>()));
  }
  return {largest_gap(*single.get(), *nets[0].get()), worst_loss};
}

template <class Net, class Make>
double seconds_per_step(Make make, const std::vector<std::int64_t>& x_shape, std::int64_t replicas, int steps, double* loss_out) {
  const Config cfg = Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  std::vector<Net> nets;
  for (std::int64_t r = 0; r < replicas; ++r) nets.push_back(make(cfg));
  pluss::nn::optim::AdamOptions options{};
  options.learning_rate = 1e-3;
  pluss::nn::optim::Adam optimizer(nets[0]->parameters(), options);
  std::vector<pluss::nn::Module*> modules;
  for (auto& n : nets) modules.push_back(n.get());
  par::DataParallel dp(modules, optimizer);
  const Series x = pluss::series::randn(x_shape, cfg, 7ULL);
  const Series y = pluss::series::randn({x_shape[0], 1}, cfg, 8ULL);
  auto loss = [&](std::int64_t r, const std::vector<Series>& shard) {
    return pluss::nn::losses::MSE(nets[static_cast<std::size_t>(r)]->forward(shard[0]), shard[1]);
  };
  (void)dp.step(x, y, loss);  // warm-up
  const auto start = std::chrono::steady_clock::now();
  Series last = pluss::series::undefined();
  for (int s = 0; s < steps; ++s) last = dp.step(x, y, loss);
  const auto stop = std::chrono::steady_clock::now();
  *loss_out = last.to(pluss::pCPU, ScalarType::Float64).item<double>();
  return std::chrono::duration<double>(stop - start).count() / steps;
}

template <class Net, class Make>
void timing(const std::string& title, Make make, const std::vector<std::int64_t>& x_shape, int steps) {
  std::cout << title << ", " << steps << " steps per run, best of 5\n";
  std::cout << "  replicas  ms/step  steps/s  loss after the last step\n";
  double base = 0.0;
  for (const std::int64_t replicas : {1, 2, 4}) {
    double best = 1e300;
    double loss = 0.0;
    for (int rep = 0; rep < 5; ++rep) best = std::min(best, seconds_per_step<Net>(make, x_shape, replicas, steps, &loss));
    if (replicas == 1) base = best;
    std::cout << "  " << std::setw(8) << replicas << std::fixed << std::setprecision(2) << std::setw(9) << best * 1e3
              << std::setw(9) << 1.0 / best << std::setprecision(5) << std::setw(14) << loss << "   x" << std::setprecision(2) << base / best << "\n";
  }
}

}  // namespace

int main() {
  std::cout << "hardware threads: " << std::thread::hardware_concurrency() << "\n\n";

  std::cout << "Accuracy: largest parameter difference after 5 Adam steps, and largest loss difference, against one device\n";
  std::cout << "  model       type     replicas  parameters  loss\n";
  auto mlp = [](const Config& cfg) { return Mlp(cfg, 32); };
  auto conv = [](const Config& cfg) { return Conv(cfg, 4); };
  auto lstm = [](const Config& cfg) { return Lstm(cfg); };
  auto row = [](const char* name, const char* type, std::int64_t replicas, std::pair<double, double> r) {
    std::cout << "  " << std::left << std::setw(10) << name << std::setw(9) << type << std::right << std::setw(6) << replicas << std::scientific
              << std::setprecision(2) << std::setw(14) << r.first << std::setw(10) << r.second << "\n";
  };
  for (const std::int64_t replicas : {2, 4}) {
    row("mlp", "float64", replicas, accuracy<Mlp>(mlp, {16, 64}, ScalarType::Float64, replicas, 5));
    row("mlp", "float32", replicas, accuracy<Mlp>(mlp, {16, 64}, ScalarType::Float32, replicas, 5));
    row("conv", "float64", replicas, accuracy<Conv>(conv, {16, 1, 16, 16}, ScalarType::Float64, replicas, 5));
    row("conv", "float32", replicas, accuracy<Conv>(conv, {16, 1, 16, 16}, ScalarType::Float32, replicas, 5));
    row("lstm", "float64", replicas, accuracy<Lstm>(lstm, {16, 10, 1}, ScalarType::Float64, replicas, 5));
    row("lstm", "float32", replicas, accuracy<Lstm>(lstm, {16, 10, 1}, ScalarType::Float32, replicas, 5));
  }
  row("mlp odd", "float64", 4, accuracy<Mlp>(mlp, {10, 64}, ScalarType::Float64, 4, 5));

  std::cout << "\nPerformance: time of one data-parallel training step (the last column is the speed-up over 1 replica)\n";
  timing<Mlp>("mlp 64-64-64-1, batch 256", [](const Config& c) { return Mlp(c, 64); }, {256, 64}, 40);
  timing<Mlp>("mlp 64-256-256-1, batch 1024", [](const Config& c) { return Mlp(c, 256); }, {1024, 64}, 20);
  timing<Mlp>("mlp 64-512-512-1, batch 2048", [](const Config& c) { return Mlp(c, 512); }, {2048, 64}, 8);
  timing<Conv>("conv 1->8 channels 3x3 on 16x16, batch 64", [](const Config& c) { return Conv(c, 8); }, {64, 1, 16, 16}, 20);
}
