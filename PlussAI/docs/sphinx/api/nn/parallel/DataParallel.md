# `pluss::ai::nn::parallel::DataParallel`

[Back to parallel](../parallel.md)

## Signature

```cpp
pluss::ai::nn::parallel::DataParallel::DataParallel(std::vector<pluss::ai::nn::Module*> replicas, pluss::ai::nn::optim::Optimizer& optimizer, pluss::ai::nn::parallel::DataParallelOptions options = {})
```

## What It Does

One training step shared by several replicas of a model on one machine. The caller builds the replicas, models of the same architecture, and an optimizer on the first of them, the primary. Each call to [`step`](DataParallel/step.md) cuts a batch into one shard per replica, runs the replicas at the same time, combines their gradients and applies one optimizer step to the primary; the new values are copied to the others, so all replicas stay identical. With shards of equal size and a loss that is a mean over rows, the step equals the one-device step on the whole batch up to the rounding of a different order of additions. The constructor checks the replicas against the primary and copies the primary's values into them.

All replicas must be on one platform and in one type, and no value is ever moved through the host to combine gradients. On CUDA the replicas may live on different devices, one per shard: replica `r` built inside a `pluss::cuda::DeviceGuard` for device `r`. Each replica's shard is moved to its device, its work runs there, its gradients come to the primary's device over the peer link (or by an all-reduce, see [`DataParallelOptions`](DataParallelOptions.md)), and the primary's optimizer steps once, so the step still equals the one-device step. Layers that draw random numbers (dropout) give each replica its own draws, and layers with running statistics are governed by [`DataParallelOptions`](DataParallelOptions.md); in both cases a step is not expected to equal the one-device step.

The methods are [`step`](DataParallel/step.md), [`sync`](DataParallel/sync.md), [`size`](DataParallel/size.md) and [`primary`](DataParallel/primary.md).

## Parameters

| Parameter | Meaning |
|---|---|
| `replicas` | The models, as `Module*` (a holder's `get()`). The first is the primary. They need the same parameter names, shapes, platform and type, and the same buffers. One replica is allowed. |
| `optimizer` | An optimizer built on the primary's parameters. The gradients are applied through its `step(gradients)`, so its clipping and options apply to the combined gradient. |
| `options` | Buffers, loss reduction and worker count; see [`DataParallelOptions`](DataParallelOptions.md). |


## Methods

| Method | What it does |
|---|---|
| [`step`](DataParallel/step.md) | one training step on a batch |
| [`sync`](DataParallel/sync.md) | copies the primary into the replicas |
| [`size`](DataParallel/size.md) | the number of replicas |
| [`primary`](DataParallel/primary.md) | the model the optimizer works on |

## Returns

A `DataParallel` that holds the replicas and the optimizer by reference: all of them must outlive it.

## Errors

Raises `pluss::Error` when there is no replica or one is empty, when `workers` is negative, and when a replica differs from the primary in the number or names of its parameters, in a shape, in platform, in type, or in its buffers, and when one replica's parameters are spread over more than one CUDA device.

## Practical Examples

### Example 1

Replicas built from other seeds start different; the constructor copies the primary into them.

<!-- example: NodeK/reference/parallel/DataParallel_1.cpp -->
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
  // Replicas built from other seeds start different; the constructor copies the primary into them.
  Net primary(cfg, 1ULL);
  Net second(cfg, 100ULL);
  Net third(cfg, 200ULL);
  out.writeln("before: primary vs second", gap(*primary.get(), *second.get()).item<double>());
  pluss::nn::optim::SGD optimizer(primary->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({primary.get(), second.get(), third.get()}, optimizer);
  out.writeln("after: primary vs second", gap(*primary.get(), *second.get()).item<double>(), "primary vs third", gap(*primary.get(), *third.get()).item<double>());
  out.writeln("replicas", dp.size());
}
```

Output

```text
before: primary vs second 0.864956
after: primary vs second 0.000000 primary vs third 0.000000
replicas 3
```
<!-- /example -->

### Example 2

One replica is ordinary training with the same call.

<!-- example: NodeK/reference/parallel/DataParallel_2.cpp -->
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
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // One replica is ordinary training with the same call.
  Net model(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(model->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({model.get()}, optimizer);
  const pluss::Series x = pluss::series::randn({8, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({8, 1}, cfg, 3ULL);
  const pluss::Series loss = dp.step(x, y, [&](std::int64_t, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE(model->forward(shard[0]), shard[1]);
  });
  out.writeln("replicas", dp.size(), "loss", loss.item<double>());
}
```

Output

```text
replicas 1 loss 1.649914
```
<!-- /example -->

### Example 3

A model with a running statistic is refused at the first step unless the buffers are given a policy.

<!-- example: NodeK/reference/parallel/DataParallel_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/ai.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace par = pluss::nn::parallel;

struct NormNetImpl final : pluss::nn::Module {
  pluss::nn::Conv conv;
  pluss::nn::BatchNorm norm;
  pluss::nn::Fusion head;
  explicit NormNetImpl(const pluss::Config& cfg)
      : Module(true),
        conv(pluss::nn::ConvOptions{.in_channels = 1, .out_channels = 2, .kernel_size = {3, 3}, .padding = {1, 1}, .cfg = cfg, .seed = 5ULL}),
        norm(pluss::nn::BatchNormOptions{.channels = 2, .cfg = cfg}),
        head(2 * 4 * 4, 1, true, cfg, 6ULL) {
    module_record("conv", conv);
    module_record("norm", norm);
    module_record("head", head);
  }
  pluss::Series forward(const pluss::Series& x) const {
    return head->forward(norm->forward(conv->forward(x)).reshape({x.sizes()[0], 2 * 4 * 4}));
  }
};
PLUSS_MODULE(NormNet);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // A model with a running statistic is refused at the first step unless the buffers are given a policy.
  NormNet a(cfg);
  NormNet b(cfg);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  const pluss::Series x = pluss::series::randn({4, 1, 4, 4}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({4, 1}, cfg, 3ULL);
  std::vector<NormNet*> models{&a, &b};
  auto loss = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*models[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  };
  par::DataParallel refused({a.get(), b.get()}, optimizer);
  try {
    (void)refused.step(x, y, loss);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  par::DataParallelOptions options;
  options.buffers = par::BufferPolicy::Primary;
  par::DataParallel accepted({a.get(), b.get()}, optimizer, options);
  out.writeln("loss with BufferPolicy::Primary", accepted.step(x, y, loss).item<double>());
}
```

Output

```text
pluss::nn::parallel::DataParallel::step: the model has buffers (the running statistics of a normalization layer), which depend on how the batch is cut; set DataParallelOptions::buffers to Primary or Average to accept that
loss with BufferPolicy::Primary 2.656166
```
<!-- /example -->

### Example 4

Replicas that do not match the primary are refused when the object is built.

<!-- example: NodeK/reference/parallel/DataParallel_4.cpp -->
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

struct NormNetImpl final : pluss::nn::Module {
  pluss::nn::Conv conv;
  pluss::nn::BatchNorm norm;
  pluss::nn::Fusion head;
  explicit NormNetImpl(const pluss::Config& cfg)
      : Module(true),
        conv(pluss::nn::ConvOptions{.in_channels = 1, .out_channels = 2, .kernel_size = {3, 3}, .padding = {1, 1}, .cfg = cfg, .seed = 5ULL}),
        norm(pluss::nn::BatchNormOptions{.channels = 2, .cfg = cfg}),
        head(2 * 4 * 4, 1, true, cfg, 6ULL) {
    module_record("conv", conv);
    module_record("norm", norm);
    module_record("head", head);
  }
  pluss::Series forward(const pluss::Series& x) const {
    return head->forward(norm->forward(conv->forward(x)).reshape({x.sizes()[0], 2 * 4 * 4}));
  }
};
PLUSS_MODULE(NormNet);

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  // Replicas that do not match the primary are refused when the object is built.
  Net primary(cfg, 1ULL);
  Net single(pluss::Config{}.with_dtype(pluss::ScalarType::Float32).with_platform(pluss::pCPU), 1ULL);
  NormNet other(cfg);
  pluss::nn::optim::SGD optimizer(primary->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  try {
    par::DataParallel dp({primary.get(), single.get()}, optimizer);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    par::DataParallel dp({primary.get(), other.get()}, optimizer);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    par::DataParallel dp(std::vector<pluss::nn::Module*>{}, optimizer);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::nn::parallel::DataParallel: replica 1: parameter first.weight has a different type from the primary's
pluss::nn::parallel::DataParallel: replica 1 has 6 parameters but the primary has 4
pluss::nn::parallel::DataParallel: at least one replica is needed
```
<!-- /example -->

### Example 5

Two replicas on two devices: replica 0 on device 0 and replica 1 on device 1, trained as one.

<!-- example: NodeK/reference/parallel/DataParallel_5.cpp -->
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
  // Two replicas on two devices: replica 0 on device 0 and replica 1 on device 1, trained as one.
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
  par::DataParallel dp({a.get(), b.get()}, optimizer);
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
  out.writeln("devices", a->parameters().front()->device_index(), b->parameters().front()->device_index());
  out.writeln("equals one device", gap < 1e-12);
}
```

Output

```text
devices 0 1
equals one device true
```
<!-- /example -->

### Example 6

Replicas on mixed platforms are an error: nothing is copied through the host.

<!-- example: NodeK/reference/parallel/DataParallel_6.cpp -->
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
  // Replicas on mixed platforms are an error: nothing is copied through the host.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Config host = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);
  Net a(cfg, 1ULL), b(host, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  try {
    par::DataParallel dp({a.get(), b.get()}, optimizer);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::nn::parallel::DataParallel: replica 1: parameter first.weight lives on a different platform from the primary's; all replicas must share one platform, and nothing is copied through the host
```
<!-- /example -->

## See Also

- [`step`](DataParallel/step.md)
- [`DataParallelOptions`](DataParallelOptions.md)

## Changelog

Added with the data-parallel training step.
