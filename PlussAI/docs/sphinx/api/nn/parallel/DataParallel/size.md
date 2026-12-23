<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5e8e10c6f9ac -->
# `pluss::ai::nn::parallel::DataParallel::size`

[Back to DataParallel](../DataParallel.md)

## Signature

```cpp
std::int64_t pluss::ai::nn::parallel::DataParallel::size() const noexcept
```

## What It Does

The number of replicas, the primary included. It is also the fewest rows a batch can have and the number of shards [`step`](step.md) makes.

## Parameters

None.

## Returns

The number of replicas.

## Errors

None.

## Practical Examples

### Example 1

Three replicas.

<!-- example: NodeK/reference/parallel/size_1.cpp -->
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
  // Three replicas.
  Net a(cfg, 1ULL), b(cfg, 1ULL), c(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get(), c.get()}, optimizer);
  out.writeln("replicas", dp.size());
}
```

Output

```text
replicas 3
```
<!-- /example -->

### Example 2

One replica.

<!-- example: NodeK/reference/parallel/size_2.cpp -->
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
  // One replica.
  Net a(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get()}, optimizer);
  out.writeln("replicas", dp.size());
}
```

Output

```text
replicas 1
```
<!-- /example -->

### Example 3

size() is also the largest number of shards a batch can have: a batch needs at least that many rows.

<!-- example: NodeK/reference/parallel/size_3.cpp -->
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
  // size() is also the largest number of shards a batch can have: a batch needs at least that many rows.
  Net a(cfg, 1ULL), b(cfg, 1ULL), c(cfg, 1ULL), d(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get(), c.get(), d.get()}, optimizer);
  const pluss::Series batch = pluss::series::randn({dp.size(), 3}, cfg, 2ULL);
  out.writeln("rows needed", dp.size(), "shards", par::split(batch, dp.size()).size());
}
```

Output

```text
rows needed 4 shards 4
```
<!-- /example -->

## See Also

- [`step`](step.md)
- [`split`](../split.md)
