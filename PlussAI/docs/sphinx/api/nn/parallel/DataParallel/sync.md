<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e3b80a95a518 -->
# `pluss::ai::nn::parallel::DataParallel::sync`

[Back to DataParallel](../DataParallel.md)

## Signature

```cpp
void pluss::ai::nn::parallel::DataParallel::sync()
```

## What It Does

Copies the primary's parameters and buffers into every other replica. [`step`](step.md) does it after every update and the constructor does it once, so you call it only after changing the primary yourself: loading a checkpoint, restoring a snapshot or setting a value by hand. The replicas are checked against the primary again first. A replica on another CUDA device receives the values over the peer link.

## Parameters

None.

## Returns

Nothing.

## Errors

Raises `pluss::Error` when a replica no longer matches the primary in parameters, shapes, platform or type.

## Practical Examples

### Example 1

After changing the primary by hand, sync() brings the replicas along.

<!-- example: NodeK/reference/parallel/sync_1.cpp -->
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
  // After changing the primary by hand, sync() brings the replicas along.
  Net a(cfg, 1ULL), b(cfg, 1ULL);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get()}, optimizer);
  *a->parameters()[0] = pluss::series::zeros(a->parameters()[0]->sizes(), cfg).tracks_slope_(true);
  out.writeln("before sync", gap(*a.get(), *b.get()).item<double>());
  dp.sync();
  out.writeln("after sync", gap(*a.get(), *b.get()).item<double>());
}
```

Output

```text
before sync 0.543867
after sync 0.000000
```
<!-- /example -->

### Example 2

Loading saved values into the primary, then sync().

<!-- example: NodeK/reference/parallel/sync_2.cpp -->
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
  // Loading saved values into the primary, then sync().
  Net trained(cfg, 7ULL), a(cfg, 1ULL), b(cfg, 1ULL);
  const auto saved = trained->snapshot();
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallel dp({a.get(), b.get()}, optimizer);
  a->restore(saved);
  dp.sync();
  out.writeln("primary vs saved", gap(*a.get(), *trained.get()).item<double>(), "replica vs saved", gap(*b.get(), *trained.get()).item<double>());
}
```

Output

```text
primary vs saved 0.000000 replica vs saved 0.000000
```
<!-- /example -->

### Example 3

Buffers are copied too: the primary's running statistics reach the replica.

<!-- example: NodeK/reference/parallel/sync_3.cpp -->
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
  // Buffers are copied too: the primary's running statistics reach the replica.
  NormNet a(cfg), b(cfg);
  pluss::nn::optim::SGD optimizer(a->parameters(), pluss::nn::optim::SGDOptions{.learning_rate = 0.1});
  par::DataParallelOptions options;
  options.buffers = par::BufferPolicy::Primary;
  par::DataParallel dp({a.get(), b.get()}, optimizer, options);
  *a->buffers()[0] = pluss::series::full({2}, 3.0, cfg);
  dp.sync();
  out.writeln("replica's running mean", b->buffers()[0]->items<double>());
}
```

Output

```text
replica's running mean [3.000000, 3.000000]
```
<!-- /example -->

### Example 4

After changing the primary by hand, sync copies its values to the replica on the other device.

<!-- example: NodeK/reference/parallel/sync_4.cpp -->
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
  // After changing the primary by hand, sync copies its values to the replica on the other device.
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
  a->parameters().front()->detach().fill_(0.5);
  dp.sync();
  out.writeln("replica on device", b->parameters().front()->device_index(), "value", b->parameters().front()->detach().to(pluss::pCPU).sum().item<double>() / static_cast<double>(b->parameters().front()->numel()));
}
```

Output

```text
replica on device 1 value 0.500000
```
<!-- /example -->

## See Also

- [`step`](step.md)
- [`primary`](primary.md)
