// Multi-GPU data-parallel training: the time of one training step with 1, 2 and 4 replicas, replica r on CUDA device r,
// and the parameters against one-device training. The global batch, the model, the data and the seeds are the same for
// every replica count, so the work per step is the same and only its split changes.
//
//   nn_multi_gpu_bench [--devices N] [--runs R] [--steps S] [--cpu] [--profile]
//
// --profile times the parts of a two-device step one at a time instead of the tables.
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
double one_run(const Spec& spec, bool gpu, std::int64_t replicas, par::Reduce reduce, int steps, double* loss_out,
               par::Shards shards = par::Shards::Equal, const std::vector<double>& weights = {}, bool own = false) {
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
  team.shards = shards;
  team.weights = weights;
  std::vector<std::unique_ptr<pluss::nn::optim::Adam>> extra;
  std::vector<pluss::nn::optim::Optimizer*> every{&optimizer};
  if (own) {
    for (std::int64_t r = 1; r < replicas; ++r) {
      extra.push_back(std::make_unique<pluss::nn::optim::Adam>(nets[static_cast<std::size_t>(r)]->parameters(), options));
      every.push_back(extra.back().get());
    }
  }
  auto dp_owner = own ? std::make_unique<par::DataParallel>(modules, every, team)
                      : std::make_unique<par::DataParallel>(modules, optimizer, team);
  par::DataParallel& dp = *dp_owner;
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

// The same step with the rows shared in different ways over the devices of this machine.
template <class Net>
void report_shards(const Spec& spec, std::int64_t replicas, int runs, int steps) {
  std::cout << spec.name << ", " << replicas << " devices, " << steps << " timed steps per run, median of " << runs << " runs\n";
  std::cout << "  shards                      ms/step  steps/s\n";
  struct Row {
    const char* name;
    par::Shards kind;
    std::vector<double> weights;
  };
  std::vector<double> skewed(static_cast<std::size_t>(replicas), 1.0);
  skewed[0] = 3.0;
  std::vector<double> slow_last(static_cast<std::size_t>(replicas), 1.0);
  slow_last.back() = 0.25;
  for (const Row& row : {Row{"equal", par::Shards::Equal, {}}, Row{"speed (measured)", par::Shards::Speed, {}},
                         Row{"given: first device 3x", par::Shards::Given, skewed},
                         Row{"given: last device 0.25x", par::Shards::Given, slow_last}}) {
    std::vector<double> times;
    double loss = 0.0;
    for (int run = 0; run < runs; ++run) times.push_back(one_run<Net>(spec, true, replicas, par::Reduce::Peer, steps, &loss, row.kind, row.weights));
    const double ms = median(times);
    std::cout << "  " << std::left << std::setw(26) << row.name << std::right << std::fixed << std::setprecision(2) << std::setw(9) << ms
              << std::setw(9) << 1e3 / ms << "\n";
  }
  std::cout << std::endl;
}

template <class Net>
void report(const Spec& spec, bool gpu, std::int64_t max_replicas, int runs, int steps) {
  std::cout << spec.name << ", " << (gpu ? "GPU" : "CPU") << ", " << steps << " timed steps per run, median of " << runs << " runs\n";
  std::cout << "  replicas  reduce  ms/step  steps/s  speed-up  loss after the last step\n";
  double base = 0.0;
  for (std::int64_t replicas = 1; replicas <= max_replicas; replicas *= 2) {
    struct Way {
      par::Reduce reduce;
      bool own;
      const char* label;
    };
    for (const Way way : {Way{par::Reduce::Peer, false, "peer"}, Way{par::Reduce::Collective, false, "collective"},
                          Way{par::Reduce::Collective, true, "own optimizers"}}) {
      const par::Reduce reduce = way.reduce;
      if (replicas == 1 && way.reduce == par::Reduce::Collective) continue;
      if (!gpu && reduce == par::Reduce::Collective) continue;
      if (reduce == par::Reduce::Collective && !pluss::cuda::collective_available()) continue;
      std::vector<double> times;
      double loss = 0.0;
      for (int run = 0; run < runs; ++run) times.push_back(one_run<Net>(spec, gpu, replicas, reduce, steps, &loss, par::Shards::Equal, {}, way.own));
      const double ms = median(times);
      if (replicas == 1) base = ms;
      std::cout << "  " << std::setw(8) << replicas << std::setw(16) << way.label << std::fixed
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

// The parts of a two-device step, each timed alone (median of 10, after 3 that are not timed).
// One device: where the time of a plain training step goes (forward, backward, optimizer step), whole batch.
// The convolution model one operation at a time (each line is forward alone or forward and backward from a sum), to see
// which operation the step goes to.
void profile_conv_ops() {
  const Config cfg = Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCUDA);
  pluss::nn::Conv conv(pluss::nn::ConvOptions{.in_channels = 1, .out_channels = 16, .kernel_size = {3, 3}, .padding = {1, 1}, .cfg = cfg, .seed = 21ULL});
  pluss::nn::Fusion head(16 * 32 * 32, 1, true, cfg, 22ULL);
  const Series x = pluss::series::randn({2048, 1, 32, 32}, cfg, 7ULL);
  auto settle = [](const Series& s) { (void)s.sum().to(pluss::pCPU, ScalarType::Float64).item<double>(); };
  auto time_it = [&](const char* what, auto&& fn) {
    std::vector<double> times;
    for (int i = 0; i < 13; ++i) {
      const auto start = std::chrono::steady_clock::now();
      fn();
      const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() * 1e3;
      if (i >= 3) times.push_back(ms);
    }
    std::cout << "  " << std::left << std::setw(58) << what << std::right << std::fixed << std::setprecision(2) << std::setw(10) << median(times) << " ms" << std::endl;
  };
  const auto clear_all = [&] {
    for (auto* p : conv->parameters()) p->clear();
    for (auto* p : head->parameters()) p->clear();
  };
  std::cout << "conv model, operation by operation\n";
  time_it("convolution forward", [&] { settle(conv->forward(x)); });
  time_it("convolution forward, tanh", [&] { settle(conv->forward(x).tanh()); });
  time_it("convolution forward, tanh, head forward", [&] {
    settle(head->forward(conv->forward(x).tanh().reshape({2048, 16 * 32 * 32})));
  });
  time_it("convolution forward and backward (from a sum)", [&] {
    clear_all();
    auto l = conv->forward(x).sum();
    l.reverse();
    settle(l);
  });
  time_it("convolution, tanh: forward and backward (from a sum)", [&] {
    clear_all();
    auto l = conv->forward(x).tanh().sum();
    l.reverse();
    settle(l);
  });
  time_it("whole model: forward and backward (from a sum)", [&] {
    clear_all();
    auto l = head->forward(conv->forward(x).tanh().reshape({2048, 16 * 32 * 32})).sum();
    l.reverse();
    settle(l);
  });
  std::cout << std::endl;
}

template <class Net>
void profile_single(const Spec& spec) {
  const Config cfg = Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCUDA);
  const std::int64_t rows = spec.x_shape[0];
  Net m = make_net<Net>(spec, cfg);
  const Series x = pluss::series::randn(spec.x_shape, cfg, 7ULL);
  const Series y = pluss::series::randn({rows, 1}, cfg, 8ULL);
  pluss::nn::optim::AdamOptions options{};
  pluss::nn::optim::Adam optimizer(m->parameters(), options);
  auto settle = [](const Series& s) { (void)s.sum().to(pluss::pCPU, ScalarType::Float64).item<double>(); };
  auto time_it = [&](const char* what, auto&& fn) {
    std::vector<double> times;
    for (int i = 0; i < 13; ++i) {
      const auto start = std::chrono::steady_clock::now();
      fn();
      const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() * 1e3;
      if (i >= 3) times.push_back(ms);
    }
    std::cout << "  " << std::left << std::setw(58) << what << std::right << std::fixed << std::setprecision(2) << std::setw(10) << median(times) << " ms" << std::endl;
  };
  std::cout << spec.name << " (one device)\n";
  time_it("forward only", [&] { settle(m->forward(x)); });
  time_it("forward and loss", [&] { settle(pluss::nn::losses::MSE(m->forward(x), y)); });
  time_it("forward, loss and backward", [&] {
    for (auto* p : m->parameters()) p->clear();
    auto l = pluss::nn::losses::MSE(m->forward(x), y);
    l.reverse();
    settle(l);
  });
  {
    for (auto* p : m->parameters()) p->clear();
    auto l = pluss::nn::losses::MSE(m->forward(x), y);
    l.reverse();
    settle(l);
  }
  std::vector<Series> grads;
  for (auto* p : m->parameters()) grads.push_back(p->sensitivity().detach());
  time_it("optimizer step alone", [&] {
    optimizer.step(grads);
    settle(*m->parameters().front());
  });
  time_it("whole step: forward, loss, backward, optimizer", [&] {
    for (auto* p : m->parameters()) p->clear();
    auto l = pluss::nn::losses::MSE(m->forward(x), y);
    l.reverse();
    std::vector<Series> g;
    for (auto* p : m->parameters()) g.push_back(p->sensitivity().detach());
    optimizer.step(g);
    settle(l);
  });
  {
    const Series xv = x.slice(0, 0, rows);
    const Series yv = y.slice(0, 0, rows);
    time_it("whole step, input given as a slice of the batch", [&] {
      for (auto* p : m->parameters()) p->clear();
      auto l = pluss::nn::losses::MSE(m->forward(xv), yv);
      l.reverse();
      std::vector<Series> g;
      for (auto* p : m->parameters()) g.push_back(p->sensitivity().detach());
      optimizer.step(g);
      settle(l);
    });
  }
  {
    std::vector<pluss::nn::Module*> modules{m.get()};
    par::DataParallel dp(modules, optimizer);
    auto loss = [&](std::int64_t, const std::vector<Series>& shard) {
      return pluss::nn::losses::MSE(m->forward(shard[0]), shard[1]);
    };
    time_it("DataParallel::step with one replica", [&] { settle(dp.step(x, y, loss)); });
  }
}

template <class Net>
void profile(const Spec& spec) {
  const Config cfg = Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCUDA);
  const std::int64_t rows = spec.x_shape[0];
  auto half_shape = spec.x_shape;
  half_shape[0] = rows / 2;
  Net m0 = make_net<Net>(spec, cfg);
  Net m1 = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return make_net<Net>(spec, cfg);
  }();
  const Series x0 = pluss::series::randn(spec.x_shape, cfg, 7ULL);
  const Series y0 = pluss::series::randn({rows, 1}, cfg, 8ULL);
  const Series xh0 = x0.slice(0, 0, rows / 2).contiguous();
  const Series yh0 = y0.slice(0, 0, rows / 2).contiguous();
  Series xh1 = pluss::series::undefined();
  Series yh1 = pluss::series::undefined();
  {
    const pluss::cuda::DeviceGuard guard(1);
    xh1 = xh0.to(pluss::pCUDA, 1);
    yh1 = yh0.to(pluss::pCUDA, 1);
  }
  auto settle = [](const Series& s) { (void)s.sum().to(pluss::pCPU, ScalarType::Float64).item<double>(); };
  auto time_it = [&](const char* what, auto&& fn) {
    std::vector<double> times;
    for (int i = 0; i < 13; ++i) {
      const auto start = std::chrono::steady_clock::now();
      try {
        fn();
      } catch (const pluss::Error& e) {
        std::cout << "  " << what << ": " << e.message() << std::endl;
        return;
      }
      const double ms = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() * 1e3;
      if (i >= 3) times.push_back(ms);
    }
    std::cout << "  " << std::left << std::setw(58) << what << std::right << std::fixed << std::setprecision(2) << std::setw(10) << median(times) << " ms" << std::endl;
  };
  std::cout << spec.name << "\n";
  time_it("forward and backward, whole batch, device 0", [&] {
    for (auto* p : m0->parameters()) p->clear();
    auto l = pluss::nn::losses::MSE(m0->forward(x0), y0);
    l.reverse();
    settle(l);
  });
  time_it("forward and backward, half batch, device 0", [&] {
    for (auto* p : m0->parameters()) p->clear();
    auto l = pluss::nn::losses::MSE(m0->forward(xh0), yh0);
    l.reverse();
    settle(l);
  });
  time_it("forward and backward, half batch, device 1", [&] {
    const pluss::cuda::DeviceGuard guard(1);
    for (auto* p : m1->parameters()) p->clear();
    auto l = pluss::nn::losses::MSE(m1->forward(xh1), yh1);
    l.reverse();
    settle(l);
  });
  time_it("move the half batch to device 1", [&] {
    const pluss::cuda::DeviceGuard guard(1);
    Series moved = xh0.to(pluss::pCUDA, 1);
    settle(moved);
  });
  time_it("move every parameter of device 1 to device 0", [&] {
    Series last = pluss::series::undefined();
    for (auto* p : m1->parameters()) last = p->detach().to(pluss::pCUDA, 0);
    settle(last);
  });
  pluss::nn::optim::AdamOptions options{};
  pluss::nn::optim::Adam optimizer(m0->parameters(), options);
  std::vector<pluss::nn::Module*> modules{m0.get(), m1.get()};
  par::DataParallel dp(modules, optimizer);
  time_it("DataParallel::sync", [&] {
    dp.sync();
    const pluss::cuda::DeviceGuard guard(1);
    settle(m1->parameters().front()->detach());
  });
  time_it("both half batches at once, one thread each", [&] {
    pluss::tils::parfor(2, [&](std::int64_t r) {
      const pluss::cuda::DeviceGuard guard(static_cast<std::int32_t>(r));
      auto& model = r == 0 ? m0 : m1;
      for (auto* p : model->parameters()) p->clear();
      auto l = pluss::nn::losses::MSE(model->forward(r == 0 ? xh0 : xh1), r == 0 ? yh0 : yh1);
      l.reverse();
      settle(l);
    });
  });
  std::vector<std::vector<Series>> packs(2);
  for (std::int64_t r = 0; r < 2; ++r) {
    const pluss::cuda::DeviceGuard guard(static_cast<std::int32_t>(r));
    for (auto* p : (r == 0 ? m0 : m1)->parameters()) packs[static_cast<std::size_t>(r)].push_back(p->sensitivity().detach().contiguous());
  }
  {
    std::size_t big = 0;
    for (std::size_t k = 0; k < packs[1].size(); ++k) if (packs[1][k].numel() > packs[1][big].numel()) big = k;
    const Series far = packs[1][big];
    const Series near = packs[0][big];
    time_it("largest gradient: move from device 1 to device 0", [&] { settle(far.to(pluss::pCUDA, 0)); });
    time_it("largest gradient: multiply by a number made with make_series", [&] {
      settle(near.mul(pluss::make_series(0.5, Config{}.with_dtype(near.scalar_type()).with_platform(pluss::pCUDA))));
    });
    time_it("largest gradient: add two, on device 0", [&] { settle(near.add(near)); });
    time_it("largest gradient: multiply by a scalar Series of its own type", [&] {
      const Series half = pluss::series::full({}, 0.5, near.scalar_type(), pluss::pCUDA);
      settle(near.mul(half));
    });
  }
  time_it("average the two gradient packs on device 0", [&] {
    const auto mean = par::average(packs, {1.0, 1.0});
    settle(mean.front());
  });
  const std::vector<Series> mean = par::average(packs, {1.0, 1.0});
  time_it("optimizer step on device 0", [&] {
    optimizer.step(mean);
    settle(m0->parameters().front()->detach());
  });
  if (pluss::cuda::collective_available()) {
    std::int64_t total = 0;
    for (auto* p : m0->parameters()) total += p->numel();
    std::vector<Series> flats;
    for (std::int32_t d = 0; d < 2; ++d) {
      const pluss::cuda::DeviceGuard guard(d);
      flats.push_back(pluss::series::randn({total}, cfg, 40ULL + static_cast<std::uint64_t>(d)));
    }
    time_it("all-reduce of one flat buffer of every gradient, 2 devices", [&] {
      pluss::cuda::all_reduce(flats);
      const pluss::cuda::DeviceGuard guard(1);
      settle(flats[1]);
    });
    std::vector<Series> small;
    for (std::int32_t d = 0; d < 2; ++d) {
      const pluss::cuda::DeviceGuard guard(d);
      small.push_back(pluss::series::randn({1 << 20}, cfg, 50ULL + static_cast<std::uint64_t>(d)));
    }
    time_it("all-reduce of 4 MB, 2 devices", [&] {
      pluss::cuda::all_reduce(small);
      const pluss::cuda::DeviceGuard guard(1);
      settle(small[1]);
    });
  }
  auto loss = [&](std::int64_t r, const std::vector<Series>& shard) {
    return pluss::nn::losses::MSE((r == 0 ? m0 : m1)->forward(shard[0]), shard[1]);
  };
  time_it("DataParallel::step, 2 devices", [&] {
    Series l = dp.step(x0, y0, loss);
    settle(l);
  });
  std::cout << std::endl;
}

}  // namespace

int main(int argc, char** argv) {
  std::int64_t devices = pluss::cuda::is_ready() ? pluss::cuda::device_count() : 0;
  int runs = 5;
  int steps = 30;
  bool cpu = false;
  bool profiling = false;
  bool single = false;
  std::string only;
  for (int i = 1; i < argc; ++i) {
    if (!std::strcmp(argv[i], "--devices") && i + 1 < argc) devices = std::min<std::int64_t>(devices, std::atoll(argv[++i]));
    else if (!std::strcmp(argv[i], "--runs") && i + 1 < argc) runs = std::atoi(argv[++i]);
    else if (!std::strcmp(argv[i], "--steps") && i + 1 < argc) steps = std::atoi(argv[++i]);
    else if (!std::strcmp(argv[i], "--cpu")) cpu = true;
    else if (!std::strcmp(argv[i], "--profile")) profiling = true;
    else if (!std::strcmp(argv[i], "--single")) single = true;
    else if (!std::strcmp(argv[i], "--only") && i + 1 < argc) only = argv[++i];
  }
  std::cout << "cuda devices used: " << devices << "\n";
  for (std::int64_t d = 0; d < devices; ++d) std::cout << "  device " << d << ": " << pluss::cuda::device_name(static_cast<std::int32_t>(d)) << "\n";
  std::cout << "cuda runtime " << pluss::cuda::runtime_version() << ", driver " << pluss::cuda::driver_version() << ", collective "
            << (pluss::cuda::collective_available() ? "available" : std::string("not available: ") + pluss::cuda::collective_error())
            << ", hardware threads " << std::thread::hardware_concurrency() << "\n\n";

  if (single) {
    if (only.empty() || only == "mlp") profile_single<Mlp>(Spec{"mlp 1024-4096-4096-1, batch 16384", {16384, 1024}, 0});
    if (only.empty() || only == "conv") {
      profile_single<Conv>(Spec{"conv 1->16 channels 3x3 on 32x32, batch 2048", {2048, 1, 32, 32}, 1});
      profile_conv_ops();
    }
    if (only.empty() || only == "lstm") profile_single<Lstm>(Spec{"lstm 1->256, 64 steps, batch 2048", {2048, 64, 1}, 2});
    return 0;
  }
  if (profiling) {
    PLUSS_CHECK(devices >= 2, "--profile needs two devices");
    profile<Mlp>(Spec{"mlp 1024-4096-4096-1, batch 16384", {16384, 1024}, 0});
    profile<Conv>(Spec{"conv 1->16 channels 3x3 on 32x32, batch 2048", {2048, 1, 32, 32}, 1});
    return 0;
  }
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
  if (devices >= 2) {
    std::cout << "Performance: shard sizing, milliseconds per training step\n";
    std::cout << "  measured speed in Gflop/s and free memory in MiB:";
    for (std::int64_t d = 0; d < devices; ++d) {
      std::cout << "  [" << d << "] " << std::fixed << std::setprecision(0) << pluss::cuda::speed(static_cast<std::int32_t>(d)) << " / "
                << pluss::cuda::free_memory(static_cast<std::int32_t>(d)) / (1024 * 1024);
    }
    std::cout << "\n";
    report_shards<Mlp>(mlp, devices, runs, steps);
  }
  if (cpu) {
    report<Mlp>(mlp, false, 4, 1, 3);
    report<Conv>(conv, false, 4, 1, 3);
    report<Lstm>(lstm, false, 4, 1, 3);
  }
  return 0;
}
