// Multi-GPU data-parallel training: the time of one training step with 1, 2 and 4 replicas, replica r on CUDA device r,
// and the parameters against one-device training. The global batch, the model, the data and the seeds are the same for
// every replica count, so the work per step is the same and only its split changes.
//
//   nn_multi_gpu_bench [--devices N] [--runs R] [--steps S] [--cpu]
//
// Every run starts a fresh model, takes 5 warm-up steps that are not timed, and times S steps; the table reports the median of R runs.

#include <pluss/pluss.h>
#include <pluss/ai.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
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
  MlpImpl(const Config& cfg, std::int64_t width, std::int64_t in)
      : Module(true), a(in, width, true, cfg, 1ULL), b(width, width, true, cfg, 2ULL), c(width, 1, true, cfg, 3ULL) {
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
        head(channels * 32 * 32, 1, true, cfg, 22ULL) {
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
        lstm(pluss::nn::LSTMOptions{.input_size = 1, .hidden_size = 256, .num_layers = 1, .bias = true, .batch_first = true,
                                    .dropout = 0.0, .bidirectional = false, .split_bias = true, .proj_size = 0, .cfg = cfg,
                                    .seed = 31ULL, .training = true}),
        head(256, 1, true, cfg, 32ULL) {
    module_record("lstm", lstm);
    module_record("head", head);
  }
  Series forward(const Series& x) const {
    const auto [features, state] = lstm->forward(x);
    (void)state;
    return head->forward(features.slice(1, x.sizes()[1] - 1, x.sizes()[1]).reshape({x.sizes()[0], 256}));
  }
};
PLUSS_MODULE_IMPL(Lstm, LstmImpl);


struct Spec {
  std::string name;
  std::vector<std::int64_t> x_shape;
  int kind;  // 0 mlp, 1 conv, 2 lstm
};

template <class Net>
Net make_net(const Spec& spec, const Config& cfg) {
  if constexpr (std::is_same_v<Net, Mlp>) return Mlp(cfg, 4096, spec.x_shape[1]);
  else if constexpr (std::is_same_v<Net, Conv>) return Conv(cfg, 16);
  else return Lstm(cfg);
}

double median(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  return v[v.size() / 2];
}

double read_loss(const Series& s) { return s.to(pluss::pCPU, ScalarType::Float64).item<double>(); }

// One run: a fresh team of `replicas` models (replica r on device r when `gpu`), 5 warm-up steps, then `steps` timed.
template <class Net>
double one_run(const Spec& spec, bool gpu, std::int64_t replicas, par::Reduce reduce, int steps, double* loss_out) {
  const Config cfg = Config{}.with_dtype(ScalarType::Float32).with_platform(gpu ? pluss::pCUDA : pluss::pCPU);
  std::vector<Net> nets;
  for (std::int64_t r = 0; r < replicas; ++r) {
    if (gpu) {
      const pluss::cuda::DeviceGuard guard(static_cast<std::int32_t>(r));
      nets.push_back(make_net<Net>(spec, cfg));
    } else {
      nets.push_back(make_net<Net>(spec, cfg));
    }
  }
  pluss::nn::optim::AdamOptions options{};
  options.learning_rate = 1e-3;
  pluss::nn::optim::Adam optimizer(nets[0]->parameters(), options);
  std::vector<pluss::nn::Module*> modules;
  for (auto& n : nets) modules.push_back(n.get());
  par::DataParallelOptions team;
  team.reduce = reduce;
  par::DataParallel dp(modules, optimizer, team);
  const Series x = pluss::series::randn(spec.x_shape, cfg, 7ULL);
  const Series y = pluss::series::randn({spec.x_shape[0], 1}, cfg, 8ULL);
  auto loss = [&](std::int64_t r, const std::vector<Series>& shard) {
    return pluss::nn::losses::MSE(nets[static_cast<std::size_t>(r)]->forward(shard[0]), shard[1]);
  };
  Series last = pluss::series::undefined();
  for (int s = 0; s < 5; ++s) last = dp.step(x, y, loss);
  (void)read_loss(last);  // everything of the warm-up has finished
  const auto start = std::chrono::steady_clock::now();
  for (int s = 0; s < steps; ++s) last = dp.step(x, y, loss);
  *loss_out = read_loss(last);  // waits for the device
  const auto stop = std::chrono::steady_clock::now();
  return std::chrono::duration<double>(stop - start).count() * 1e3 / steps;
}

template <class Net>
void report(const Spec& spec, bool gpu, std::int64_t max_replicas, int runs, int steps) {
  std::cout << spec.name << ", " << (gpu ? "GPU" : "CPU") << ", " << steps << " timed steps per run, median of " << runs << " runs\n";
  std::cout << "  replicas  reduce  ms/step  steps/s  speed-up  loss after the last step\n";
  double base = 0.0;
  for (std::int64_t replicas = 1; replicas <= max_replicas; replicas *= 2) {
    for (const par::Reduce reduce : {par::Reduce::Peer, par::Reduce::Collective}) {
      if (replicas == 1 && reduce == par::Reduce::Collective) continue;
      if (!gpu && reduce == par::Reduce::Collective) continue;
      if (reduce == par::Reduce::Collective && !pluss::cuda::collective_available()) continue;
      std::vector<double> times;
      double loss = 0.0;
      for (int run = 0; run < runs; ++run) times.push_back(one_run<Net>(spec, gpu, replicas, reduce, steps, &loss));
      const double ms = median(times);
      if (replicas == 1) base = ms;
      std::cout << "  " << std::setw(8) << replicas << std::setw(8) << (reduce == par::Reduce::Peer ? "peer" : "collective") << std::fixed
                << std::setprecision(2) << std::setw(9) << ms << std::setw(9) << 1e3 / ms << "   x" << std::setw(5) << base / ms
                << std::setprecision(5) << std::setw(14) << loss << "\n";
    }
  }
  std::cout << std::endl;
}

// The parameters after training with `replicas` over devices against one device, in float64 where the device has it.
template <class Net>
void accuracy(const Spec& spec, std::int64_t replicas, par::Reduce reduce) {
  const Config cfg = Config{}.with_dtype(ScalarType::Float64).with_platform(pluss::pCUDA);
  Net single = make_net<Net>(spec, cfg);
  std::vector<Net> nets;
  for (std::int64_t r = 0; r < replicas; ++r) {
    const pluss::cuda::DeviceGuard guard(static_cast<std::int32_t>(r));
    nets.push_back(make_net<Net>(spec, cfg));
  }
  pluss::nn::optim::AdamOptions options{};
  options.learning_rate = 0.01;
  pluss::nn::optim::Adam single_optimizer(single->parameters(), options);
  pluss::nn::optim::Adam team_optimizer(nets[0]->parameters(), options);
  nets[0]->restore(single->snapshot());
  std::vector<pluss::nn::Module*> modules;
  for (auto& n : nets) modules.push_back(n.get());
  par::DataParallelOptions team;
  team.reduce = reduce;
  par::DataParallel dp(modules, team_optimizer, team);
  double worst_loss = 0.0;
  for (int s = 0; s < 5; ++s) {
    const Series x = pluss::series::randn(spec.x_shape, cfg, 100 + static_cast<std::uint64_t>(s));
    const Series y = pluss::series::randn({spec.x_shape[0], 1}, cfg, 200 + static_cast<std::uint64_t>(s));
    single_optimizer.clear();
    const Series whole = pluss::nn::losses::MSE(single->forward(x), y);
    whole.reverse();
    single_optimizer.step();
    const Series joined = dp.step(x, y, [&](std::int64_t r, const std::vector<Series>& shard) {
      return pluss::nn::losses::MSE(nets[static_cast<std::size_t>(r)]->forward(shard[0]), shard[1]);
    });
    worst_loss = std::max(worst_loss, std::abs(read_loss(whole) - read_loss(joined)));
  }
  double worst = 0.0;
  const auto pa = single->parameters();
  const auto pb = nets[0]->parameters();
  for (std::size_t k = 0; k < pa.size(); ++k) worst = std::max(worst, read_loss(pa[k]->detach().sub(pb[k]->detach()).abs().max()));
  std::cout << "  " << std::left << std::setw(14) << spec.name << std::setw(6) << (reduce == par::Reduce::Peer ? "peer" : "collective") << std::right
            << std::setw(6) << replicas << std::scientific << std::setprecision(2) << std::setw(14) << worst << std::setw(10) << worst_loss << std::endl;
}

}  // namespace

int main(int argc, char** argv) {
  std::int64_t devices = pluss::cuda::is_ready() ? pluss::cuda::device_count() : 0;
  int runs = 5;
  int steps = 30;
  bool cpu = false;
  for (int i = 1; i < argc; ++i) {
    if (!std::strcmp(argv[i], "--devices") && i + 1 < argc) devices = std::min<std::int64_t>(devices, std::atoll(argv[++i]));
    else if (!std::strcmp(argv[i], "--runs") && i + 1 < argc) runs = std::atoi(argv[++i]);
    else if (!std::strcmp(argv[i], "--steps") && i + 1 < argc) steps = std::atoi(argv[++i]);
    else if (!std::strcmp(argv[i], "--cpu")) cpu = true;
  }
  std::cout << "cuda devices used: " << devices << "\n";
  for (std::int64_t d = 0; d < devices; ++d) std::cout << "  device " << d << ": " << pluss::cuda::device_name(static_cast<std::int32_t>(d)) << "\n";
  std::cout << "cuda runtime " << pluss::cuda::runtime_version() << ", driver " << pluss::cuda::driver_version() << ", collective "
            << (pluss::cuda::collective_available() ? "available" : std::string("not available: ") + pluss::cuda::collective_error())
            << ", hardware threads " << std::thread::hardware_concurrency() << "\n\n";

  const Spec mlp{"mlp 1024-4096-4096-1, batch 16384", {16384, 1024}, 0};
  const Spec conv{"conv 1->16 channels 3x3 on 32x32, batch 2048", {2048, 1, 32, 32}, 1};
  const Spec lstm{"lstm 1->256, 64 steps, batch 2048", {2048, 64, 1}, 2};
  if (devices >= 2) {
    std::cout << "Accuracy: largest parameter difference after 5 Adam steps, and largest loss difference, against one device (float64)\n";
    std::cout << "  model         reduce replicas  parameters  loss\n";
    const Spec small_mlp{"mlp", {16, 64}, 0};
    const Spec small_conv{"conv", {16, 1, 32, 32}, 1};
    const Spec small_lstm{"lstm", {16, 10, 1}, 2};
    for (std::int64_t replicas = 2; replicas <= devices; replicas *= 2) {
      for (const par::Reduce reduce : {par::Reduce::Peer, par::Reduce::Collective}) {
        if (reduce == par::Reduce::Collective && !pluss::cuda::collective_available()) continue;
        accuracy<Mlp>(small_mlp, replicas, reduce);
        accuracy<Conv>(small_conv, replicas, reduce);
        accuracy<Lstm>(small_lstm, replicas, reduce);
      }
    }
    std::cout << "\nPerformance: milliseconds per training step\n";
  }
  if (devices >= 1) {
    report<Mlp>(mlp, true, devices, runs, steps);
    report<Conv>(conv, true, devices, runs, steps);
    report<Lstm>(lstm, true, devices, runs, steps);
  }
  if (cpu) {
    report<Mlp>(mlp, false, 4, 1, 3);
    report<Conv>(conv, false, 4, 1, 3);
    report<Lstm>(lstm, false, 4, 1, 3);
  }
  return 0;
}
