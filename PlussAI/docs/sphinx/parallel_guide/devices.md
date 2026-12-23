# Training on several GPUs

You have a model and a batch on a machine with more than one GPU, and you want every step shared among the GPUs, one replica on each, without changing what the step computes. This page does that, checks the result against one GPU, and shows the choices and the errors you meet on the way.

## How it works

It is the same `pluss::ai::nn::parallel::DataParallel` as on the CPU ([Training with data-parallel replicas](replicas.md)), with one addition: each replica lives on a CUDA device of its own. A thread has a current device, 0 until it is changed, and everything it creates is allocated there; build replica `r` inside a `pluss::cuda::DeviceGuard` for device `r`. Each `step(batch, loss)` then:

1. cuts every tensor of the batch into one shard per replica and moves each shard to its replica's device;
2. runs `loss(replica, shard)` for every replica at the same time, each on its own device, each followed by backward;
3. brings the gradients to the primary's device and combines them weighted by shard size, so that the result is the gradient of the mean over the whole batch;
4. applies one optimizer step to the primary, and copies the new values to the replicas on their devices.

The gradients are combined in one of two ways, set by `DataParallelOptions::reduce`. `Peer` copies each replica's gradients to the primary's device over the direct link between the two GPUs and adds them there. `Collective` sums them across the devices with an all-reduce, which needs the collective library and a device for every replica. `Auto` takes the second when it can and the first otherwise. Whichever way, no value passes through host memory: a copy between devices that have no direct link is an error, not a slow path.

A Series remembers the device it was made on, and an operation given a Series of another device than the thread's current one is an error. Moving a Series to another device is always an explicit `to(pluss::pCUDA, device)`.

## Worked tour

### One GPU against two

The same regression trained for 30 steps once on a single model on device 0 and once on two replicas, one on each device. The two end at the same predictions.

<!-- example: NodeK/guide/parallel_8.cpp -->
```cpp
// The same regression trained on one GPU and on two GPUs (one replica on each): the results agree, and the program says
// where everything lives.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct RegressorImpl final : pluss::nn::Module {
  pluss::nn::Fusion hidden, head;
  explicit RegressorImpl(const pluss::Config& cfg)
      : Module(true), hidden(4, 16, true, cfg, 11ULL), head(16, 1, true, cfg, 12ULL) {
    module_record("hidden", hidden);
    module_record("head", head);
  }
  pluss::Series forward(const pluss::Series& x) const { return head->forward(hidden->forward(x).tanh()); }
};
PLUSS_MODULE(Regressor);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this guide program needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  out.writeln("devices", pluss::cuda::device_count(), "first two:", pluss::cuda::device_name(0), "and", pluss::cuda::device_name(1));

  // Data: y = sin(x0) + x1 * x2 - 0.5 * x3, 256 rows, on device 0.
  const pluss::Series x = pluss::series::randn({256, 4}, cfg, 1ULL);
  const pluss::Series y = (x.select(1, 0).sin() + x.select(1, 1) * x.select(1, 2) - x.select(1, 3) * 0.5).reshape({256, 1});

  // One GPU.
  Regressor alone(cfg);
  pluss::nn::optim::Adam alone_optimizer(alone->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});

  // Two GPUs: replica 0 on device 0 carries the optimizer; replica 1 is built inside a guard for device 1.
  Regressor primary(cfg);
  Regressor second = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return Regressor(cfg);
  }();
  pluss::nn::optim::Adam team_optimizer(primary->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});
  par::DataParallel team({primary.get(), second.get()}, team_optimizer);
  std::vector<Regressor*> replicas{&primary, &second};
  out.writeln("replica 0 on device", primary->parameters().front()->device_index(), "replica 1 on device", second->parameters().front()->device_index());

  double loss_one = 0.0;
  double loss_two = 0.0;
  for (int step = 0; step < 30; ++step) {
    alone_optimizer.clear();
    const pluss::Series whole = pluss::nn::losses::MSE(alone->forward(x), y);
    whole.reverse();
    alone_optimizer.step();
    loss_one = whole.to(pluss::pCPU).item<double>();
    loss_two = team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
    }).to(pluss::pCPU).item<double>();
  }
  out.writeln("loss after 30 steps on one GPU", loss_one, "on two GPUs", loss_two);
  const double gap = (alone->forward(x) - primary->forward(x)).abs().max().to(pluss::pCPU).item<double>();
  out.writeln("predictions agree to 1e-10", gap < 1e-10);
}
```

Output

```text
devices 2 first two: NVIDIA L40S and NVIDIA L40S
replica 0 on device 0 replica 1 on device 1
loss after 30 steps on one GPU 1.09454082 on two GPUs 1.09454082
predictions agree to 1e-10 true
```
<!-- /example -->

### Choosing how gradients come together

The peer route and the collective route give the same step. The program asks the machine what it has, then trains the same ten steps three times.

<!-- example: NodeK/guide/parallel_9.cpp -->
```cpp
// Two ways to combine the gradients of replicas on different GPUs, and what each needs: the peer route copies each
// replica's gradients to the primary's device; the collective route sums them across the devices. Both give the same step.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct RegressorImpl final : pluss::nn::Module {
  pluss::nn::Fusion hidden, head;
  explicit RegressorImpl(const pluss::Config& cfg)
      : Module(true), hidden(4, 16, true, cfg, 11ULL), head(16, 1, true, cfg, 12ULL) {
    module_record("hidden", hidden);
    module_record("head", head);
  }
  pluss::Series forward(const pluss::Series& x) const { return head->forward(hidden->forward(x).tanh()); }
};
PLUSS_MODULE(Regressor);

// Trains 10 steps on two GPUs with the given way of combining, and returns the first parameter's values.
pluss::Series train(par::Reduce how, const pluss::Series& x, const pluss::Series& y, const pluss::Config& cfg) {
  Regressor primary(cfg);
  Regressor second = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return Regressor(cfg);
  }();
  pluss::nn::optim::SGD optimizer(primary->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.05});
  par::DataParallelOptions options;
  options.reduce = how;
  par::DataParallel team({primary.get(), second.get()}, optimizer, options);
  std::vector<Regressor*> replicas{&primary, &second};
  for (int step = 0; step < 10; ++step) {
    (void)team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*replicas[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
    });
  }
  return primary->parameters().front()->detach().clone();
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this guide program needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Series x = pluss::series::randn({64, 4}, cfg, 1ULL);
  const pluss::Series y = pluss::series::randn({64, 1}, cfg, 2ULL);
  out.writeln("peer access between devices 0 and 1", pluss::cuda::peer_access(0, 1) && pluss::cuda::peer_access(1, 0));
  out.writeln("collective route available", pluss::cuda::collective_available());
  const pluss::Series by_peer = train(par::Reduce::Peer, x, y, cfg);
  if (pluss::cuda::collective_available()) {
    const pluss::Series by_collective = train(par::Reduce::Collective, x, y, cfg);
    out.writeln("peer and collective end within 1e-12", (by_peer - by_collective).abs().max().to(pluss::pCPU).item<double>() < 1e-12);
  }
  const pluss::Series by_auto = train(par::Reduce::Auto, x, y, cfg);
  out.writeln("auto ends within 1e-12 of peer", (by_peer - by_auto).abs().max().to(pluss::pCPU).item<double>() < 1e-12);
}
```

Output

```text
peer access between devices 0 and 1 true
collective route available true
peer and collective end within 1e-12 true
auto ends within 1e-12 of peer true
```
<!-- /example -->

### GPUs that are not alike

A machine, or a rented cloud, may offer GPUs of different generations, and some of them may already be busy. `pluss::cuda::best_devices(n)` returns the `n` best free devices, best first: a device is free when no more than a tenth of its memory is in use, and the free ones are ranked by `pluss::cuda::speed` (a short matrix-product measurement, made once per device) times the share of memory that is free. It raises `pluss::Error` when fewer than `n` are free. Build one replica on each device it returns, and give `DataParallelOptions::shards` the value `Shards::Speed`: each device then takes a share of the rows in proportion to its speed and free memory, so the slow ones are not waited for. `Shards::Given` with `weights` does the same by hand.

Sharing the rows unevenly does not change the step. The gradients are combined by shard size, so the step is still the gradient of the mean over the whole batch, and it equals the one-GPU step to the same tolerance as with equal shards.

<!-- example: NodeK/guide/parallel_11.cpp -->
```cpp
// Training on the best free GPUs of a machine whose GPUs may not be alike: best_devices picks them, one replica goes on
// each, and the rows are shared by the speed of each device. The result is checked against one GPU.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct RegressorImpl final : pluss::nn::Module {
  pluss::nn::Fusion hidden, head;
  explicit RegressorImpl(const pluss::Config& cfg)
      : Module(true), hidden(4, 16, true, cfg, 11ULL), head(16, 1, true, cfg, 12ULL) {
    module_record("hidden", hidden);
    module_record("head", head);
  }
  pluss::Series forward(const pluss::Series& x) const { return head->forward(hidden->forward(x).tanh()); }
};
PLUSS_MODULE(Regressor);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this guide program needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const std::vector<std::int32_t> devices = pluss::cuda::best_devices(2);
  out.writeln("two best devices are distinct", devices[0] != devices[1]);

  // One replica on each chosen device; the first of them is the primary and carries the optimizer.
  std::vector<Regressor> replicas;
  for (const std::int32_t d : devices) {
    const pluss::cuda::DeviceGuard guard(d);
    replicas.emplace_back(cfg);
  }
  pluss::nn::optim::Adam optimizer(replicas[0]->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});
  par::DataParallelOptions options;
  options.shards = par::Shards::Speed;
  par::DataParallel team({replicas[0].get(), replicas[1].get()}, optimizer, options);

  // The same model on the primary's device alone, with the whole batch.
  Regressor alone = [&] {
    const pluss::cuda::DeviceGuard guard(devices[0]);
    return Regressor(cfg);
  }();
  pluss::nn::optim::Adam alone_optimizer(alone->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.02});

  // The batch lives on the primary's device.
  const pluss::cuda::DeviceGuard on_primary(devices[0]);
  const pluss::Series x = pluss::series::randn({256, 4}, cfg, 1ULL);
  const pluss::Series y = (x.select(1, 0).sin() + x.select(1, 1) * x.select(1, 2) - x.select(1, 3) * 0.5).reshape({256, 1});
  for (int step = 0; step < 30; ++step) {
    alone_optimizer.clear();
    pluss::nn::losses::MSE(alone->forward(x), y).reverse();
    alone_optimizer.step();
    (void)team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE(replicas[static_cast<std::size_t>(r)]->forward(shard[0]), shard[1]);
    });
  }
  const double gap = (alone->forward(x) - replicas[0]->forward(x)).abs().max().to(pluss::pCPU).item<double>();
  out.writeln("predictions agree to 1e-10", gap < 1e-10);
}
```

Output

```text
two best devices are distinct true
predictions agree to 1e-10 true
```
<!-- /example -->

## Decisions

- **Which route.** Leave `reduce` at `Peer` unless the machine has the collective library and one replica per device; then `Auto` picks the all-reduce. The results agree to rounding either way.
- **How many replicas.** One per device is the usual choice. Two replicas on one device work with `Peer`, and share that device's time.
- **Where the batch lives.** On the CPU, on the primary's device or on any other device: every shard is moved to its replica's device before `loss` runs.
- **Equal or sized shards.** Leave `shards` at `Equal` when the GPUs are alike. Use `Speed` when they are not, and `Given` when you already know the proportions.
- **Which type.** Float64 where the device has it, for results that equal the one-device step to about 1e-15; Float32 to about 1e-7.

## Pitfalls

Each of these is an error with a message that names the cause.

<!-- example: NodeK/guide/parallel_10.cpp -->
```cpp
// Pitfalls of replicas on several GPUs, each with the error that shows it: a model built on the wrong device, replicas
// on different platforms, and a Series of one device used on another.
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct RegressorImpl final : pluss::nn::Module {
  pluss::nn::Fusion hidden, head;
  explicit RegressorImpl(const pluss::Config& cfg)
      : Module(true), hidden(4, 16, true, cfg, 11ULL), head(16, 1, true, cfg, 12ULL) {
    module_record("hidden", hidden);
    module_record("head", head);
  }
  pluss::Series forward(const pluss::Series& x) const { return head->forward(hidden->forward(x).tanh()); }
};
PLUSS_MODULE(Regressor);

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this guide program needs two GPUs");
    return 0;
  }
  const pluss::Config gpu = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Config host = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  // 1. A replica on the CPU beside one on a GPU: refused, nothing is moved through the host.
  {
    Regressor a(gpu), b(host);
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
    try {
      par::DataParallel team({a.get(), b.get()}, optimizer);
    } catch (const pluss::Error& e) {
      out.writeln("mixed platforms:", e.message());
    }
  }

  // 2. Two replicas built on the same device are fine, but the collective route needs a device each.
  {
    Regressor a(gpu), b(gpu);
    pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
    par::DataParallelOptions options;
    options.reduce = par::Reduce::Collective;
    par::DataParallel team({a.get(), b.get()}, optimizer, options);
    const pluss::Series x = pluss::series::randn({8, 4}, gpu, 1ULL);
    const pluss::Series y = pluss::series::randn({8, 1}, gpu, 2ULL);
    try {
      (void)team.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
        return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
      });
    } catch (const pluss::Error& e) {
      out.writeln("one device twice:", e.message());
    }
  }

  // 3. A Series of device 1 used on the thread of device 0.
  {
    const pluss::Series on_zero = pluss::series::ones({3}, gpu);
    const pluss::Series on_one = on_zero.to(pluss::pCUDA, 1);
    try {
      (void)on_zero.add(on_one);
    } catch (const pluss::Error& e) {
      out.writeln("two devices in one operation:", e.message());
    }
  }
}
```

Output

```text
mixed platforms: pluss::nn::parallel::DataParallel: replica 1: parameter hidden.weight lives on a different platform from the primary's; all replicas must share one platform, and nothing is copied through the host
one device twice: pluss::nn::parallel::DataParallel::step: Reduce::Collective needs every replica on a CUDA device of its own
two devices in one operation: a CUDA operation was given a Series that lives on device 1 while this thread computes on device 0. Work on a device runs inside a pluss::cuda::DeviceGuard for it, and a Series reaches another device only through to(pluss::pCUDA, device); nothing is copied between devices on its own.
```
<!-- /example -->

## Where next

- [`DataParallel`](../api/nn/parallel/DataParallel.md), [`step`](../api/nn/parallel/DataParallel/step.md), [`sync`](../api/nn/parallel/DataParallel/sync.md)
- [`DataParallelOptions`](../api/nn/parallel/DataParallelOptions.md)
- [`average`](../api/nn/parallel/average.md), [`total`](../api/nn/parallel/total.md)
