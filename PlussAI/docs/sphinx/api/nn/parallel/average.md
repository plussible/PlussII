# `pluss::ai::nn::parallel::average`

[Back to parallel](../parallel.md)

## Signature

```cpp
std::vector<pluss::Series> pluss::ai::nn::parallel::average(const std::vector<std::vector<pluss::Series>>& packs, const std::vector<double>& weights = {})
```

## What It Does

Combines the gradients of several replicas into one set: for every parameter, the weighted mean of the replicas' gradients. The gradients are added in the order of the packs, so the result is the same however many threads produced them. With no weights every pack counts equally; with weights, pack `i` counts `weights[i]` divided by their sum, so only the ratio matters. Use shard sizes as weights when the shards differ in rows and each replica's loss is a mean over its own rows: the result then equals the gradient of the mean over the whole batch. The gradients stay on the platform they are on; none is moved to the host. Gradients that live on different CUDA devices are copied to the device of the first pack that has one, over the peer link, and the result lives there.

## Parameters

| Parameter | Meaning |
|---|---|
| `packs` | One pack per replica: the gradients of its parameters, in the same order in every pack. An undefined gradient (a parameter the replica's shard did not reach) counts as zero. |
| `weights` | One positive finite number per pack, or empty for equal weights. Change it when shards have different sizes. |


## Returns

One gradient per parameter, detached from any graph, on the platform and in the type of the inputs. A parameter whose gradient is undefined in every pack is undefined in the result.

## Errors

Raises `pluss::Error` when there are no packs, when the packs differ in length, when the gradients of one parameter differ in shape, platform or type, when the number of weights differs from the number of packs, and when a weight is not positive and finite.

## Practical Examples

### Example 1

Two replicas, a weight and a bias each: the mean of every gradient.

<!-- example: NodeK/reference/parallel/average_1.cpp -->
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
  // Two replicas, a weight and a bias each: the mean of every gradient.
  const std::vector<std::vector<pluss::Series>> packs{
      {pluss::make_series(std::vector<double>{1.0, 2.0}, {2}, cfg), pluss::make_series(std::vector<double>{4.0}, {1}, cfg)},
      {pluss::make_series(std::vector<double>{3.0, 6.0}, {2}, cfg), pluss::make_series(std::vector<double>{8.0}, {1}, cfg)}};
  const auto mean = par::average(packs);
  out.writeln("weight", mean[0].items<double>(), "bias", mean[1].items<double>());
}
```

Output

```text
weight [2.000000, 4.000000] bias [6.000000]
```
<!-- /example -->

### Example 2

Shards of 1 and 3 rows: the second counts three times as much.

<!-- example: NodeK/reference/parallel/average_2.cpp -->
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
  // Shards of 1 and 3 rows: the second counts three times as much.
  const std::vector<std::vector<pluss::Series>> packs{{pluss::make_series(std::vector<double>{1.0, 2.0}, {2}, cfg)},
                                                      {pluss::make_series(std::vector<double>{3.0, 6.0}, {2}, cfg)}};
  out.writeln("equal weights", par::average(packs)[0].items<double>());
  out.writeln("weights 1 and 3", par::average(packs, {1.0, 3.0})[0].items<double>());
  out.writeln("weights 10 and 30 (only the ratio counts)", par::average(packs, {10.0, 30.0})[0].items<double>());
}
```

Output

```text
equal weights [2.000000, 4.000000]
weights 1 and 3 [2.500000, 5.000000]
weights 10 and 30 (only the ratio counts) [2.500000, 5.000000]
```
<!-- /example -->

### Example 3

A replica whose shard did not reach a parameter has no gradient for it: it counts as zero.

<!-- example: NodeK/reference/parallel/average_3.cpp -->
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
  // A replica whose shard did not reach a parameter has no gradient for it: it counts as zero.
  const std::vector<std::vector<pluss::Series>> packs{
      {pluss::make_series(std::vector<double>{2.0, 4.0}, {2}, cfg), pluss::make_series(std::vector<double>{1.0}, {1}, cfg)},
      {pluss::make_series(std::vector<double>{4.0, 8.0}, {2}, cfg), pluss::series::undefined()}};
  const auto mean = par::average(packs);
  out.writeln("weight", mean[0].items<double>(), "bias", mean[1].items<double>());
}
```

Output

```text
weight [3.000000, 6.000000] bias [0.500000]
```
<!-- /example -->

### Example 4

Packs of different lengths cannot be combined; neither can a weight that is not positive.

<!-- example: NodeK/reference/parallel/average_4.cpp -->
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
  // Packs of different lengths cannot be combined; neither can a weight that is not positive.
  const std::vector<std::vector<pluss::Series>> uneven{{pluss::series::ones({2}, cfg)}, {}};
  try {
    (void)par::average(uneven);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    (void)par::average({{pluss::series::ones({2}, cfg)}, {pluss::series::ones({2}, cfg)}}, {1.0, 0.0});
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::nn::parallel::average: pack 1 holds 0 gradients but pack 0 holds 1
pluss::nn::parallel::average: every weight must be positive and finite
```
<!-- /example -->

### Example 5

Gradients that live on different devices are combined on the first pack's device.

<!-- example: NodeK/reference/parallel/average_5.cpp -->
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
  // Gradients that live on different devices are combined on the first pack's device.
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  std::vector<std::vector<pluss::Series>> packs;
  for (std::int32_t d = 0; d < 2; ++d) {
    const pluss::cuda::DeviceGuard guard(d);
    packs.push_back({pluss::series::full({3}, d + 1.0, cfg)});
  }
  const auto mean = par::average(packs, {1.0, 3.0});
  out.writeln("device", mean[0].device_index(), "value", mean[0].to(pluss::pCPU).items<double>().front());
}
```

Output

```text
device 0 value 1.750000
```
<!-- /example -->

## See Also

- [`total`](total.md)
- [`split`](split.md)
- [`DataParallel::step`](DataParallel/step.md)
