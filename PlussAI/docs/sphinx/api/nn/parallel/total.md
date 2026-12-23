# `pluss::ai::nn::parallel::total`

[Back to parallel](../parallel.md)

## Signature

```cpp
std::vector<pluss::Series> pluss::ai::nn::parallel::total(const std::vector<std::vector<pluss::Series>>& packs)
```

## What It Does

The sum of the replicas' gradients, parameter by parameter: [`average`](average.md) without the division. It is the right combination when each replica's loss is a sum over its rows, so that the gradients of the shards add up to the gradient of the whole. Gradients are added in the order of the packs.

## Parameters

| Parameter | Meaning |
|---|---|
| `packs` | One pack per replica: the gradients of its parameters, in the same order in every pack. An undefined gradient (a parameter the replica's shard did not reach) counts as zero. |


## Returns

One gradient per parameter, detached from any graph. A parameter whose gradient is undefined in every pack is undefined in the result.

## Errors

Raises `pluss::Error` for the same reasons as [`average`](average.md): no packs, packs of different lengths, or gradients of one parameter that differ in shape, platform or type.

## Practical Examples

### Example 1

The gradients of a loss that is a sum over rows add up.

<!-- example: NodeK/reference/parallel/total_1.cpp -->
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
  // The gradients of a loss that is a sum over rows add up.
  const std::vector<std::vector<pluss::Series>> packs{{pluss::make_series(std::vector<double>{1.0, 2.0}, {2}, cfg)},
                                                      {pluss::make_series(std::vector<double>{3.0, 6.0}, {2}, cfg)},
                                                      {pluss::make_series(std::vector<double>{5.0, 10.0}, {2}, cfg)}};
  out.writeln("sum", par::total(packs)[0].items<double>(), "mean", par::average(packs)[0].items<double>());
}
```

Output

```text
sum [9.000000, 18.000000] mean [3.000000, 6.000000]
```
<!-- /example -->

### Example 2

An undefined gradient adds nothing; a parameter undefined in every pack stays undefined.

<!-- example: NodeK/reference/parallel/total_2.cpp -->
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
  // An undefined gradient adds nothing; a parameter undefined in every pack stays undefined.
  const std::vector<std::vector<pluss::Series>> packs{
      {pluss::make_series(std::vector<double>{1.0}, {1}, cfg), pluss::series::undefined()},
      {pluss::series::undefined(), pluss::series::undefined()},
      {pluss::make_series(std::vector<double>{2.0}, {1}, cfg), pluss::series::undefined()}};
  const auto sum = par::total(packs);
  out.writeln("first", sum[0].items<double>(), "second defined", sum[1].defined());
}
```

Output

```text
first [3.000000] second defined false
```
<!-- /example -->

### Example 3

No packs, or gradients of different shapes, cannot be added.

<!-- example: NodeK/reference/parallel/total_3.cpp -->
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
  // No packs, or gradients of different shapes, cannot be added.
  try {
    (void)par::total({});
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  try {
    (void)par::total({{pluss::series::ones({2}, cfg)}, {pluss::series::ones({3}, cfg)}});
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::nn::parallel::total: there are no gradient packs to combine
pluss::nn::parallel::total: gradient 0 of pack 1 differs in shape, platform or type from the same gradient of an earlier pack
```
<!-- /example -->

## See Also

- [`average`](average.md)
- [`DataParallelOptions`](DataParallelOptions.md)
