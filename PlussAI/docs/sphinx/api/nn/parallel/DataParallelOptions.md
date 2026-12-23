# `pluss::ai::nn::parallel::DataParallelOptions`

[Back to parallel](../parallel.md)

## Signature

```cpp
pluss::ai::nn::parallel::DataParallelOptions
```

## What It Does

The settings of a [`DataParallel`](DataParallel.md): what to do with the running statistics of a model, how the loss of a shard was reduced, how many replicas may run at once, and how gradients of replicas on different GPUs come together.

## Fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `buffers` | `pluss::ai::nn::parallel::BufferPolicy` | `Refuse` | What happens to the buffers of a model, such as the running statistics of batch normalization, which each replica updates from its own shard. `Refuse` rejects a model that has buffers, because its result would depend on how the batch is cut. `Primary` keeps the primary's buffers and drops the others' updates. `Average` averages the replicas' buffers by shard size and gives the average to every replica. With `Primary` or `Average` a step is not equal to the one-device step: the statistics used inside the forward pass are those of the shard. |
| `reduction` | `pluss::ai::nn::LossReduction` | `Mean` | How `loss` reduced over the rows of its shard. `Mean` weighs a shard's gradient by its share of the rows, so the combined gradient is that of the mean over the batch. `Sum` adds the shards' gradients, for a loss that is a sum over rows. `None` is an error. |
| `reduce` | `pluss::ai::nn::parallel::Reduce` | `Peer` | How the gradients of replicas on different CUDA devices come together. `Peer` copies every replica's gradients to the primary's device over the peer link and adds them there. `Collective` sums them across the devices with an all-reduce, so the sum is made on every device at once; it needs every replica on a device of its own and the collective library (`pluss::cuda::collective_available()`), and is an error otherwise. `Auto` takes `Collective` when both hold and `Peer` otherwise. The three give the same step up to the rounding of a different order of additions. Replicas on the CPU use `Peer`, which does no device copies. |
| `shards` | `pluss::ai::nn::parallel::Shards` | `Equal` | How the rows of a batch are shared among the replicas. `Equal` gives every replica the same number of rows, within one. `Speed` sizes each shard by the measured speed of the replica's device times the share of its memory that is free (`pluss::cuda::speed`, `pluss::cuda::free_memory`), so a faster device takes more rows and a team of unlike GPUs finishes its shards together; it needs every replica on a CUDA device. `Given` sizes the shards by `weights`. Every shard keeps at least one row. Gradients are combined by shard size in all three, so the step equals the one-device step whatever the choice; only the time changes. Change it when the devices of the team are not alike. |
| `weights` | `std::vector<double>` | empty | One positive number per replica, read when `shards` is `Given`: the rows go to the replicas in proportion to them. Ignored for `Equal` and `Speed`. |
| `workers` | `std::int64_t` | `0` | The most replicas run at once; 0 allows every thread of the pool. 1 runs the replicas one after the other, with the same result. Change it to leave cores to other work. |

## Returns

Not applicable: the options are read by the constructor of [`DataParallel`](DataParallel.md).

## Errors

A negative `workers` raises `pluss::Error` in the constructor; a `reduction` of `None` raises in `step`, and so does `reduce` set to `Collective` when the replicas do not each have a CUDA device of their own or the collective library cannot be loaded. `shards` set to `Given` raises in `step` unless `weights` holds one number for each replica, and a weight that is not positive raises there too; `Speed` raises when a replica is not on a CUDA device, and when a device has no memory free.

## Practical Examples

### Example 1

The defaults: a model with buffers is refused, the loss is a mean, every thread may run a replica.

<!-- example: NodeK/reference/parallel/DataParallelOptions_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // The defaults: a model with buffers is refused, the loss is a mean, every thread may run a replica.
  const par::DataParallelOptions defaults;
  out.writeln("buffers refused", defaults.buffers == par::BufferPolicy::Refuse, "mean", defaults.reduction == pluss::nn::LossReduction::Mean,
              "workers", defaults.workers);
}
```

Output

```text
buffers refused true mean true workers 0
```
<!-- /example -->

### Example 2

workers = 1 runs the replicas one after the other: the result is the same, bit for bit.

<!-- example: NodeK/reference/parallel/DataParallelOptions_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

// The largest difference between the parameters of two models.
pluss::Series gap(pluss::nn::Module& a, pluss::nn::Module& b) {
  const auto pa = a.parameters();
  const auto pb = b.parameters();
  pluss::Series worst = pluss::series::zeros({}, pluss::Config{}.with_dtype(pluss::ScalarType::Float64));
  for (std::size_t k = 0; k < pa.size(); ++k) worst = worst.maximum(pa[k]->detach().sub(pb[k]->detach()).abs().max());
  return worst;
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // workers = 1 runs the replicas one after the other: the result is the same, bit for bit.
  const pluss::Series x = pluss::series::randn({8, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({8, 1}, cfg, 3ULL);
  Net first_a(cfg, 1ULL), first_b(cfg, 1ULL), second_a(cfg, 1ULL), second_b(cfg, 1ULL);
  pluss::nn::optim::Adam first_optimizer(first_a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.05});
  pluss::nn::optim::Adam second_optimizer(second_a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.05});
  par::DataParallelOptions serial;
  serial.workers = 1;
  par::DataParallel first({first_a.get(), first_b.get()}, first_optimizer);
  par::DataParallel second({second_a.get(), second_b.get()}, second_optimizer, serial);
  std::vector<Net*> first_models{&first_a, &first_b};
  std::vector<Net*> second_models{&second_a, &second_b};
  for (int step = 0; step < 3; ++step) {
    (void)first.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& s) {
      return pluss::nn::losses::MSE((*first_models[static_cast<std::size_t>(r)])->forward(s[0]), s[1]);
    });
    (void)second.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& s) {
      return pluss::nn::losses::MSE((*second_models[static_cast<std::size_t>(r)])->forward(s[0]), s[1]);
    });
  }
  out.writeln("largest difference between all threads and one", gap(*first_a.get(), *second_a.get()).item<double>());
}
```

Output

```text
largest difference between all threads and one 0.000000
```
<!-- /example -->

### Example 3

The policies are values of two enumerations: BufferPolicy::Refuse, Primary, Average; LossReduction::Mean, Sum.

<!-- example: NodeK/reference/parallel/DataParallelOptions_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // The policies are values of two enumerations: BufferPolicy::Refuse, Primary, Average; LossReduction::Mean, Sum.
  par::DataParallelOptions options;
  options.buffers = par::BufferPolicy::Average;
  options.reduction = pluss::nn::LossReduction::Sum;
  out.writeln("averaged buffers", options.buffers == par::BufferPolicy::Average, "summed loss", options.reduction == pluss::nn::LossReduction::Sum);
}
```

Output

```text
averaged buffers true summed loss true
```
<!-- /example -->

### Example 4

The default way gradients of replicas on different devices come together: copied to the primary's device and added there.

<!-- example: NodeK/reference/parallel/DataParallelOptions_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // The default way gradients of replicas on different devices come together: copied to the primary's device and added there.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  const par::DataParallelOptions defaults;
  out.writeln("reduce is peer", defaults.reduce == par::Reduce::Peer);
}
```

Output

```text
reduce is peer true
```
<!-- /example -->

### Example 5

Reduce::Collective sums the gradients across the devices; the step equals the one-device step.

<!-- example: NodeK/reference/parallel/DataParallelOptions_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Reduce::Collective sums the gradients across the devices; the step equals the one-device step.
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  Net a(cfg, 1ULL);
  Net b = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return Net(cfg, 1ULL);
  }();
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.reduce = par::Reduce::Collective;
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  const pluss::Series x = pluss::series::randn({8, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({8, 1}, cfg, 3ULL);
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
  };
  Net single(cfg, 1ULL);
  pluss::nn::optim::SGD single_optimizer(single->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  single_optimizer.clear();
  pluss::nn::losses::MSE(single->forward(x), y).reverse();
  single_optimizer.step();
  dp.step(x, y, loss);
  double gap = 0.0;
  const auto p = single->parameters();
  const auto q = a->parameters();
  for (std::size_t k = 0; k < p.size(); ++k) gap = std::max(gap, p[k]->detach().sub(q[k]->detach()).abs().max().to(pluss::pCPU).item<double>());
  out.writeln("largest parameter difference below 1e-12", gap < 1e-12);
}
```

Output

```text
largest parameter difference below 1e-12 true
```
<!-- /example -->

### Example 6

Reduce::Auto takes the collective route when it can be loaded, the peer route otherwise; either way the step is the same.

<!-- example: NodeK/reference/parallel/DataParallelOptions_6.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Reduce::Auto takes the collective route when it can be loaded, the peer route otherwise; either way the step is the same.
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  Net a(cfg, 1ULL);
  Net b = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return Net(cfg, 1ULL);
  }();
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.reduce = par::Reduce::Auto;
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  const pluss::Series x = pluss::series::randn({8, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({8, 1}, cfg, 3ULL);
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
  };
  Net single(cfg, 1ULL);
  pluss::nn::optim::SGD single_optimizer(single->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  single_optimizer.clear();
  pluss::nn::losses::MSE(single->forward(x), y).reverse();
  single_optimizer.step();
  dp.step(x, y, loss);
  double gap = 0.0;
  const auto p = single->parameters();
  const auto q = a->parameters();
  for (std::size_t k = 0; k < p.size(); ++k) gap = std::max(gap, p[k]->detach().sub(q[k]->detach()).abs().max().to(pluss::pCPU).item<double>());
  out.writeln("collective available", pluss::cuda::collective_available(), "largest parameter difference below 1e-12", gap < 1e-12);
}
```

Output

```text
collective available true largest parameter difference below 1e-12 true
```
<!-- /example -->

### Example 7

Reduce::Collective needs every replica on a device of its own; replicas on the CPU are an error.

<!-- example: NodeK/reference/parallel/DataParallelOptions_7.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Reduce::Collective needs every replica on a device of its own; replicas on the CPU are an error.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  Net a(cfg, 1ULL), b(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.reduce = par::Reduce::Collective;
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  const pluss::Series x = pluss::series::randn({4, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({4, 1}, cfg, 3ULL);
  try {
    dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
    });
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::nn::parallel::DataParallel::step: Reduce::Collective needs every replica on a CUDA device of its own
```
<!-- /example -->

### Example 8

The default shares the rows equally: row counts differ by at most one.

<!-- example: NodeK/reference/parallel/DataParallelOptions_8.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // The default shares the rows equally: row counts differ by at most one.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  const par::DataParallelOptions defaults;
  out.writeln("equal shards", defaults.shards == par::Shards::Equal, "weights given", defaults.weights.size());
}
```

Output

```text
equal shards true weights given 0
```
<!-- /example -->

### Example 9

Shards::Given sizes the shards by the weights: here the first device takes three times the rows of the second, and the step still equals the one-device step.

<!-- example: NodeK/reference/parallel/DataParallelOptions_9.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Shards::Given sizes the shards by the weights: here the first device takes three times the rows of the second, and the step still equals the one-device step.
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  Net a(cfg, 1ULL);
  Net b = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return Net(cfg, 1ULL);
  }();
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.shards = par::Shards::Given;
  options.weights = {3.0, 1.0};
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  const pluss::Series x = pluss::series::randn({8, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({8, 1}, cfg, 3ULL);
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
  };
  Net single(cfg, 1ULL);
  pluss::nn::optim::SGD single_optimizer(single->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  single_optimizer.clear();
  pluss::nn::losses::MSE(single->forward(x), y).reverse();
  single_optimizer.step();
  dp.step(x, y, loss);
  double gap = 0.0;
  const auto p = single->parameters();
  const auto q = a->parameters();
  for (std::size_t k = 0; k < p.size(); ++k) gap = std::max(gap, p[k]->detach().sub(q[k]->detach()).abs().max().to(pluss::pCPU).item<double>());
  out.writeln("largest parameter difference below 1e-12", gap < 1e-12);
}
```

Output

```text
largest parameter difference below 1e-12 true
```
<!-- /example -->

### Example 10

Shards::Speed sizes the shards by the measured speed of each device times its free memory; on two devices of one kind it is close to equal, and the step is the same either way.

<!-- example: NodeK/reference/parallel/DataParallelOptions_10.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Shards::Speed sizes the shards by the measured speed of each device times its free memory; on two devices of one kind it is close to equal, and the step is the same either way.
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  Net a(cfg, 1ULL);
  Net b = [&] {
    const pluss::cuda::DeviceGuard guard(1);
    return Net(cfg, 1ULL);
  }();
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.shards = par::Shards::Speed;
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  const pluss::Series x = pluss::series::randn({8, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({8, 1}, cfg, 3ULL);
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
  };
  Net single(cfg, 1ULL);
  pluss::nn::optim::SGD single_optimizer(single->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  single_optimizer.clear();
  pluss::nn::losses::MSE(single->forward(x), y).reverse();
  single_optimizer.step();
  dp.step(x, y, loss);
  double gap = 0.0;
  const auto p = single->parameters();
  const auto q = a->parameters();
  for (std::size_t k = 0; k < p.size(); ++k) gap = std::max(gap, p[k]->detach().sub(q[k]->detach()).abs().max().to(pluss::pCPU).item<double>());
  out.writeln("largest parameter difference below 1e-12", gap < 1e-12);
}
```

Output

```text
largest parameter difference below 1e-12 true
```
<!-- /example -->

### Example 11

Shards::Given needs one weight for each replica.

<!-- example: NodeK/reference/parallel/DataParallelOptions_11.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Shards::Given needs one weight for each replica.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  Net a(cfg, 1ULL), b(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.shards = par::Shards::Given;
  options.weights = {1.0};
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  const pluss::Series x = pluss::series::randn({4, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({4, 1}, cfg, 3ULL);
  try {
    dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
    });
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::nn::parallel::DataParallel: 1 weights for 2 replicas; Shards::Given needs one per replica
```
<!-- /example -->

### Example 12

Shards::Speed measures CUDA devices, so replicas on the CPU are an error; give them weights instead.

<!-- example: NodeK/reference/parallel/DataParallelOptions_12.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NetImpl final : pluss::nn::Module {
  pluss::nn::Fusion first, second;
  NetImpl(const pluss::Config& cfg, std::uint64_t seed)
      : Module(true), first(3, 4, true, cfg, seed), second(4, 1, true, cfg, seed + 1) {
    module_record("first", first);
    module_record("second", second);
  }
  pluss::Series forward(const pluss::Series& x) const { return second->forward(first->forward(x).tanh()); }
};
PLUSS_MODULE(Net);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // Shards::Speed measures CUDA devices, so replicas on the CPU are an error; give them weights instead.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  Net a(cfg, 1ULL), b(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.shards = par::Shards::Speed;
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  const pluss::Series x = pluss::series::randn({4, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({4, 1}, cfg, 3ULL);
  try {
    dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
    });
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::nn::parallel::DataParallel: Shards::Speed measures CUDA devices, and a replica is on the CPU; use Shards::Given to weigh it
```
<!-- /example -->

## See Also

- [`DataParallel`](DataParallel.md)
- [`DataParallel::step`](DataParallel/step.md)
