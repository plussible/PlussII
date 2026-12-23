# `pluss::ai::nn::parallel::DataParallelOptions`

[Back to parallel](../parallel.md)

## Signature

```cpp
pluss::ai::nn::parallel::DataParallelOptions
```

## What It Does

The settings of a [`DataParallel`](DataParallel.md): what to do with the running statistics of a model, how the loss of a shard was reduced, and how many replicas may run at once.

## Fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `buffers` | `pluss::ai::nn::parallel::BufferPolicy` | `Refuse` | What happens to the buffers of a model, such as the running statistics of batch normalization, which each replica updates from its own shard. `Refuse` rejects a model that has buffers, because its result would depend on how the batch is cut. `Primary` keeps the primary's buffers and drops the others' updates. `Average` averages the replicas' buffers by shard size and gives the average to every replica. With `Primary` or `Average` a step is not equal to the one-device step: the statistics used inside the forward pass are those of the shard. |
| `reduction` | `pluss::ai::nn::LossReduction` | `Mean` | How `loss` reduced over the rows of its shard. `Mean` weighs a shard's gradient by its share of the rows, so the combined gradient is that of the mean over the batch. `Sum` adds the shards' gradients, for a loss that is a sum over rows. `None` is an error. |
| `workers` | `std::int64_t` | `0` | The most replicas run at once; 0 allows every thread of the pool. 1 runs the replicas one after the other, with the same result. Change it to leave cores to other work. |

## Returns

Not applicable: the options are read by the constructor of [`DataParallel`](DataParallel.md).

## Errors

A negative `workers` raises `pluss::Error` in the constructor; a `reduction` of `None` raises in `step`.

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

## See Also

- [`DataParallel`](DataParallel.md)
- [`DataParallel::step`](DataParallel/step.md)
