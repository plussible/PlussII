<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f8c830880900 -->
# `pluss::ai::nn::parallel::DataParallel::step`

[Back to DataParallel](../DataParallel.md)

## Signature

```cpp
pluss::Series pluss::ai::nn::parallel::DataParallel::step(const std::vector<pluss::Series>& batch, const pluss::ai::nn::parallel::ShardLoss& loss)
pluss::Series pluss::ai::nn::parallel::DataParallel::step(const pluss::Series& inputs, const pluss::Series& targets, const pluss::ai::nn::parallel::ShardLoss& loss)

std::function<pluss::Series(std::int64_t replica, const std::vector<pluss::Series>& shard)>  // pluss::ai::nn::parallel::ShardLoss
```

## What It Does

One data-parallel training step. Every tensor of the batch is cut along its first dimension into one shard per replica ([`split`](../split.md)); the replicas run `loss` at the same time, each on its shard, then backward; the gradients are combined by shard size (or added, see [`DataParallelOptions`](../DataParallelOptions.md)); one optimizer step is applied to the primary; and the new values are copied to the other replicas. The optimizer's gradient clipping acts on the combined gradient, as it would on a whole-batch gradient.

`loss` is called as `loss(replica, shard)`: `replica` counts from 0 (0 is the primary) and `shard` holds that replica's piece of every tensor of the batch, in the order given. It must use the model of that replica, and return one number: the loss of the shard, reduced as `options.reduction` says. The two-tensor overload is the common case of inputs and targets.

The replicas run on the worker threads of `parfor`; a single replica runs on the calling thread. The result does not depend on the number of threads.

With replicas on different CUDA devices, each shard is moved to its replica's device before `loss` is called, and `loss` runs inside a `pluss::cuda::DeviceGuard` for that device. The batch may be on the CPU or on any device. The gradients are combined on the primary's device, so the returned loss lives there.

## Parameters

| Parameter | Meaning |
|---|---|
| `batch` | The tensors of the batch, all with the same number of rows, at least as many as there are replicas. |
| `inputs, targets` | The two-tensor form of `batch`: the shards arrive as `shard[0]` and `shard[1]`. |
| `loss` | Computes one replica's loss on its shard. It is called from a worker thread, so it must not write shared state. |
| `replica` | The first argument of `loss`: the replica's number, from 0 (the primary). |
| `shard` | The second argument of `loss`: that replica's piece of every tensor of the batch, in the order given. |


## Returns

The loss of the whole batch, as one detached number: the shard losses weighted as their gradients are.

## Errors

Raises `pluss::Error` when the batch is empty or its tensors have different numbers of rows, when there are fewer rows than replicas, when `loss` is empty or does not return one number, when `options.reduction` is `None`, and when the model has buffers and `options.buffers` is `Refuse`. An error inside a replica stops the step before the optimizer is touched; it is raised with the iteration of the parallel loop that failed, which is the replica's number.

## Practical Examples

### Example 1

Four replicas and one device take the same step on the same batch: same loss, same parameters.

<!-- example: NodeK/reference/parallel/step_1.cpp -->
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
  // Four replicas and one device take the same step on the same batch: same loss, same parameters.
  Net single(cfg, 1ULL), a(cfg, 1ULL), b(cfg, 1ULL), c(cfg, 1ULL), d(cfg, 1ULL);
  pluss::nn::optim::Adam single_optimizer(single->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.05});
  pluss::nn::optim::Adam team_optimizer(a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.05});
  par::DataParallel dp({a.get(), b.get(), c.get(), d.get()}, team_optimizer);
  std::vector<Net*> models{&a, &b, &c, &d};

  const pluss::Series x = pluss::series::randn({16, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({16, 1}, cfg, 3ULL);
  single_optimizer.clear();
  const pluss::Series whole = pluss::nn::losses::MSE(single->forward(x), y);
  whole.reverse();
  single_optimizer.step();
  const pluss::Series team = dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*models[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  });
  out.writeln("loss on one device", whole.item<double>(), "loss on four replicas", team.item<double>());
  out.writeln("largest parameter difference", gap(*single.get(), *a.get()).item<double>());
}
```

Output

```text
loss on one device 1.138287 loss on four replicas 1.138287
largest parameter difference 0.000000
```
<!-- /example -->

### Example 2

A training loop: a new batch every step, the loss falls.

<!-- example: NodeK/reference/parallel/step_2.cpp -->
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
  // A training loop: a new batch every step, the loss falls.
  Net a(cfg, 1ULL), b(cfg, 1ULL);
  pluss::nn::optim::Adam optimizer(a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.05});
  par::DataParallel dp({a.get(), b.get()}, optimizer);
  std::vector<Net*> models{&a, &b};
  const pluss::Series x = pluss::series::randn({64, 3}, cfg, 2ULL);
  const pluss::Series y = x.select(1, 0).mul(x.select(1, 1)).reshape({64, 1});
  for (int step = 0; step < 5; ++step) {
    const pluss::Series loss = dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*models[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
    });
    out.writeln("step", step, "loss", loss.item<double>());
  }
}
```

Output

```text
step 0 loss 0.903107
step 1 loss 0.824213
step 2 loss 0.770323
step 3 loss 0.732167
step 4 loss 0.701413
```
<!-- /example -->

### Example 3

Ten rows over four replicas: shards of 3, 3, 2 and 2 rows; the larger shards weigh more, and the step still equals

<!-- example: NodeK/reference/parallel/step_3.cpp -->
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
  // Ten rows over four replicas: shards of 3, 3, 2 and 2 rows; the larger shards weigh more, and the step still equals
  // the one-device step.
  Net single(cfg, 1ULL), a(cfg, 1ULL), b(cfg, 1ULL), c(cfg, 1ULL), d(cfg, 1ULL);
  pluss::nn::optim::SGD single_optimizer(single->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  pluss::nn::optim::SGD team_optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get(), c.get(), d.get()}, team_optimizer);
  std::vector<Net*> models{&a, &b, &c, &d};
  const pluss::Series x = pluss::series::randn({10, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({10, 1}, cfg, 3ULL);
  single_optimizer.clear();
  pluss::nn::losses::MSE(single->forward(x), y).reverse();
  single_optimizer.step();
  (void)dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    out.writeln("replica", r, "rows", shard[0].sizes()[0]);
    return pluss::nn::losses::MSE((*models[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  });
  out.writeln("largest parameter difference", gap(*single.get(), *a.get()).item<double>());
}
```

Output

```text
replica 0 rows 3
replica 1 rows 3
replica 2 rows 2
replica 3 rows 2
largest parameter difference 0.000000
```
<!-- /example -->

### Example 4

A loss that is a sum over rows: LossReduction::Sum adds the shards' gradients instead of averaging them.

<!-- example: NodeK/reference/parallel/step_4.cpp -->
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
  // A loss that is a sum over rows: LossReduction::Sum adds the shards' gradients instead of averaging them.
  Net single(cfg, 1ULL), a(cfg, 1ULL), b(cfg, 1ULL);
  pluss::nn::optim::SGD single_optimizer(single->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.01});
  pluss::nn::optim::SGD team_optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.01});
  par::DataParallelOptions options;
  options.reduction = pluss::nn::LossReduction::Sum;
  par::DataParallel dp({a.get(), b.get()}, team_optimizer, options);
  std::vector<Net*> models{&a, &b};
  const pluss::nn::losses::MSEOptions sum{.reduction = pluss::nn::LossReduction::Sum};
  const pluss::Series x = pluss::series::randn({12, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({12, 1}, cfg, 3ULL);
  single_optimizer.clear();
  const pluss::Series whole = pluss::nn::losses::MSE(single->forward(x), y, sum);
  whole.reverse();
  single_optimizer.step();
  const pluss::Series team = dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*models[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1], sum);
  });
  out.writeln("summed loss on one device", whole.item<double>(), "on two replicas", team.item<double>());
  out.writeln("largest parameter difference", gap(*single.get(), *a.get()).item<double>());
}
```

Output

```text
summed loss on one device 15.882558 on two replicas 15.882558
largest parameter difference 0.000000
```
<!-- /example -->

### Example 5

Batch normalization keeps running statistics. BufferPolicy::Average averages the replicas' statistics by shard size

<!-- example: NodeK/reference/parallel/step_5.cpp -->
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
  // Batch normalization keeps running statistics. BufferPolicy::Average averages the replicas' statistics by shard size
  // and gives every replica the result, so all replicas hold the same statistics after the step.
  NormNet a(cfg), b(cfg);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.buffers = par::BufferPolicy::Average;
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  std::vector<NormNet*> models{&a, &b};
  const pluss::Series x = pluss::series::randn({8, 1, 4, 4}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({8, 1}, cfg, 3ULL);
  (void)dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return pluss::nn::losses::MSE((*models[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
  });
  const auto buffers_a = a->named_buffers();
  const auto buffers_b = b->named_buffers();
  for (std::size_t k = 0; k < buffers_a.size(); ++k) {
    out.writeln(buffers_a[k].name, buffers_a[k].series->items<double>(), "difference between replicas", buffers_a[k].series->sub(*buffers_b[k].series).abs().max().item<double>());
  }
}
```

Output

```text
norm.running_mean [0.018606, -0.008031] difference between replicas 0.000000
norm.running_var [0.918836, 0.922877] difference between replicas 0.000000
```
<!-- /example -->

### Example 6

Tensors of a batch cut together: inputs, a weight per row and targets.

<!-- example: NodeK/reference/parallel/step_6.cpp -->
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
  // Tensors of a batch cut together: inputs, a weight per row and targets.
  Net a(cfg, 1ULL), b(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get()}, optimizer);
  std::vector<Net*> models{&a, &b};
  const pluss::Series x = pluss::series::randn({8, 3}, cfg, 2ULL);
  const pluss::Series weight = pluss::series::linspace(0.5, 1.5, 8, cfg).reshape({8, 1});
  const pluss::Series y = pluss::series::randn({8, 1}, cfg, 3ULL);
  const pluss::Series loss = dp.step({x, weight, y}, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    const pluss::Series error = (*models[static_cast<std::size_t>(r)])->forward(shard[0]).sub(shard[2]);
    return error.square().mul(shard[1]).mean();
  });
  out.writeln("weighted loss", loss.item<double>());
}
```

Output

```text
weighted loss 1.774766
```
<!-- /example -->

### Example 7

Errors: a loss that is not one number, tensors with different row counts, and more replicas than rows.

<!-- example: NodeK/reference/parallel/step_7.cpp -->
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
  // Errors: a loss that is not one number, tensors with different row counts, and more replicas than rows.
  Net a(cfg, 1ULL), b(cfg, 1ULL), c(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get(), c.get()}, optimizer);
  std::vector<Net*> models{&a, &b, &c};
  const pluss::Series x = pluss::series::randn({6, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({6, 1}, cfg, 3ULL);
  auto per_row = [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    return (*models[static_cast<std::size_t>(r)])->forward(shard[0]).sub(shard[1]).square();
  };
  try {
    (void)dp.step(x, y, per_row);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    (void)dp.step(x, y.slice(0, 0, 4), per_row);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    (void)dp.step(x.slice(0, 0, 2), y.slice(0, 0, 2), per_row);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
parfor: iteration 0 failed: pluss::nn::parallel::DataParallel::step: the loss of replica 0 must be one number
pluss::nn::parallel::DataParallel::step: every tensor of the batch needs the same number of rows
pluss::nn::parallel::split: 2 rows cannot fill 3 shards: a shard would be empty
```
<!-- /example -->

### Example 8

Each replica receives its shard on its own device.

<!-- example: NodeK/reference/parallel/step_8.cpp -->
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
  // Each replica receives its shard on its own device.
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
  dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
    if (r == 0) out.writeln("shard 0 on device", shard[0].device_index());
    return pluss::nn::losses::MSE((r == 0 ? a : b)->forward(shard[0]), shard[1]);
  });
}
```

Output

```text
shard 0 on device 0
```
<!-- /example -->

### Example 9

The returned loss lives on the primary's device and is the loss of the whole batch.

<!-- example: NodeK/reference/parallel/step_9.cpp -->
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
  // The returned loss lives on the primary's device and is the loss of the whole batch.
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
  const pluss::Series whole = dp.step(x, y, loss);
  Net single(cfg, 1ULL);
  const double expected = pluss::nn::losses::MSE(single->forward(x), y).to(pluss::pCPU).item<double>();
  out.writeln("loss on device", whole.device_index(), "equals one device", std::abs(whole.to(pluss::pCPU).item<double>() - expected) < 1e-12);
}
```

Output

```text
loss on device 0 equals one device true
```
<!-- /example -->

## See Also

- [`split`](../split.md)
- [`average`](../average.md)
- [`DataParallelOptions`](../DataParallelOptions.md)
- [`sync`](sync.md)
