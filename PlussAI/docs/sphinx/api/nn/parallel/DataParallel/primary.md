<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 608e164e82a9 -->
# `pluss::ai::nn::parallel::DataParallel::primary`

[Back to DataParallel](../DataParallel.md)

## Signature

```cpp
pluss::ai::nn::Module& pluss::ai::nn::parallel::DataParallel::primary() noexcept
```

## What It Does

The first replica: the model the optimizer works on. After training it holds the same values as every other replica, so it is the one to evaluate, save or hand on.

## Parameters

None.

## Returns

A reference to the primary model.

## Errors

None.

## Practical Examples

### Example 1

The primary is the first replica: the one the optimizer works on.

<!-- example: NodeK/reference/parallel/primary_1.cpp -->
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
  // The primary is the first replica: the one the optimizer works on.
  Net a(cfg, 1ULL), b(cfg, 2ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get()}, optimizer);
  out.writeln("parameters", dp.primary().parameters().size(), "is the first replica", &dp.primary() == a.get());
}
```

Output

```text
parameters 4 is the first replica true
```
<!-- /example -->

### Example 2

The names of the primary's parameters.

<!-- example: NodeK/reference/parallel/primary_2.cpp -->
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
  // The names of the primary's parameters.
  Net a(cfg, 1ULL), b(cfg, 2ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get()}, optimizer);
  for (const auto& named : dp.primary().named_parameters()) out.writeln(named.name, named.series->sizes());
}
```

Output

```text
first.weight [4, 3]
first.bias [4]
second.weight [1, 4]
second.bias [1]
```
<!-- /example -->

### Example 3

After training, evaluate or save the primary: the replicas hold the same values.

<!-- example: NodeK/reference/parallel/primary_3.cpp -->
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
  // After training, evaluate or save the primary: the replicas hold the same values.
  Net a(cfg, 1ULL), b(cfg, 2ULL);
  pluss::nn::optim::Adam optimizer(a->parameters(), pluss::nn::optim::AdamOptions{.learning_rate = 0.05});
  par::DataParallel dp({a.get(), b.get()}, optimizer);
  std::vector<Net*> models{&a, &b};
  const pluss::Series x = pluss::series::randn({16, 3}, cfg, 2ULL);
  const pluss::Series y = pluss::series::randn({16, 1}, cfg, 3ULL);
  for (int step = 0; step < 3; ++step) {
    (void)dp.step(x, y, [&](std::int64_t r, const std::vector<pluss::Series>& shard) {
      return pluss::nn::losses::MSE((*models[static_cast<std::size_t>(r)])->forward(shard[0]), shard[1]);
    });
  }
  dp.primary().eval();
  out.writeln("training", dp.primary().is_training(), "loss of the primary on the whole batch", pluss::nn::losses::MSE(a->forward(x), y).item<double>());
}
```

Output

```text
training false loss of the primary on the whole batch 0.861085
```
<!-- /example -->

## See Also

- [`sync`](sync.md)
- [`step`](step.md)
