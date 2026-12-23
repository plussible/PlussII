# `pluss::ai::nn::parallel::split`

[Back to parallel](../parallel.md)

## Signature

```cpp
std::vector<pluss::Series> pluss::ai::nn::parallel::split(const pluss::Series& batch, std::int64_t parts)
```

## What It Does

Cuts a batch into `parts` shards along its first dimension, the way `DataParallel::step` cuts every tensor of a batch for its replicas. Shard sizes differ by at most one row, the larger ones first: ten rows in three parts give 4, 3 and 3. Every other dimension stays as it is, and a shard is a view of the batch, not a copy. Call it directly when you run replicas yourself and combine their gradients with [`average`](average.md).

## Parameters

| Parameter | Meaning |
|---|---|
| `batch` | The tensor to cut. It needs at least one dimension; the first is the rows. |
| `parts` | How many shards. At least 1; 1 returns the whole batch as one shard. It cannot exceed the number of rows. |


## Returns

A vector of `parts` tensors. Concatenated along the first dimension they are the batch.

## Errors

Raises `pluss::Error` when `batch` is undefined or has no dimension, when `parts` is below 1, and when there are fewer rows than parts, because a shard would be empty.

## Practical Examples

### Example 1

Ten rows over three shards: 4, 3, 3.

<!-- example: NodeK/reference/parallel/split_1.cpp -->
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
  // Ten rows over three shards: 4, 3, 3.
  const pluss::Series batch = pluss::series::arange(0, 10, cfg).reshape({10, 1});
  for (const pluss::Series& shard : par::split(batch, 3)) out.writeln("shard", shard.sizes(), "first value", shard.select(0, 0).items<double>());
}
```

Output

```text
shard [4, 1] first value [0.000000]
shard [3, 1] first value [4.000000]
shard [3, 1] first value [7.000000]
```
<!-- /example -->

### Example 2

Every dimension after the first stays as it is: eight pictures of one channel, 4 x 4 pixels.

<!-- example: NodeK/reference/parallel/split_2.cpp -->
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
  // Every dimension after the first stays as it is: eight pictures of one channel, 4 x 4 pixels.
  const pluss::Series pictures = pluss::series::randn({8, 1, 4, 4}, cfg, 1ULL);
  const auto shards = par::split(pictures, 2);
  out.writeln("first shard", shards[0].sizes(), "second shard", shards[1].sizes());
  out.writeln("shard 0 equals rows 0..3", shards[0].sub(pictures.slice(0, 0, 4)).abs().max().item<double>());
}
```

Output

```text
first shard [4, 1, 4, 4] second shard [4, 1, 4, 4]
shard 0 equals rows 0..3 0.000000
```
<!-- /example -->

### Example 3

One part is the whole batch.

<!-- example: NodeK/reference/parallel/split_3.cpp -->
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
  // One part is the whole batch.
  const pluss::Series batch = pluss::series::arange(0, 6, cfg).reshape({3, 2});
  const auto whole = par::split(batch, 1);
  out.writeln("shards", whole.size(), "rows", whole[0].sizes()[0]);
}
```

Output

```text
shards 1 rows 3
```
<!-- /example -->

### Example 4

Three rows cannot fill four shards.

<!-- example: NodeK/reference/parallel/split_4.cpp -->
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
  // Three rows cannot fill four shards.
  const pluss::Series batch = pluss::series::arange(0, 6, cfg).reshape({3, 2});
  try {
    (void)par::split(batch, 4);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
```

Output

```text
pluss::nn::parallel::split: 3 rows cannot fill 4 shards: a shard would be empty
```
<!-- /example -->

## See Also

- [`average`](average.md)
- [`DataParallel::step`](DataParallel/step.md)
