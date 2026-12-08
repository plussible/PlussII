<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f004fe8a1772 -->
# `pluss::ai::ice::data::DataSet::source`

[Back to `pluss::ai::ice::data::DataSet`](../DataSet.md)

## Signature

```cpp
[[nodiscard]] std::unique_ptr<pluss::ai::ice::Source> pluss::ai::ice::data::DataSet::source() const;
[[nodiscard]] std::unique_ptr<pluss::ai::ice::Source> pluss::ai::ice::data::DataSet::source(
    const pluss::ai::ice::BatchPlan& learn_plan, const pluss::ai::ice::BatchPlan& eval_plan) const;
```

## What It Does

Builds a [`DataSetSource`](../../source/DataSetSource.md) over this
one `DataSet`, ready to hand to
[`Coach::learn`/`infer`/`assess`](../../coach/Coach.md). A single
`DataSet` carries no semantic train/valid/test split, so the same
materialized [`batch()`](batch.md) backs *three* of
[`Source`](../../source/Source.md)'s four roles at once --
[`learn_batches`](../../source/Source/learn_batches.md),
[`test_batches`](../../source/Source/test_batches.md), *and*
[`infer_batches`](../../source/Source/infer_batches.md) all read from
it -- while
[`valid_batches`](../../source/Source/valid_batches.md) is always
empty. For an explicit multi-split flow (separate train/valid/test/
infer `DataSet`s), construct a
[`DataSetSource`](../../source/DataSetSource.md) directly instead of
going through this convenience.

## Parameters

`const BatchPlan& learn_plan`
: Governs [`learn_batches`](../../source/Source/learn_batches.md)
  only. Defaults to `BatchPlan{}` (one batch, unshuffled) on the
  no-argument overload.

`const BatchPlan& eval_plan`
: Governs [`test_batches`](../../source/Source/test_batches.md) and
  [`infer_batches`](../../source/Source/infer_batches.md) alike (the
  two roles this `DataSet` backs besides `learn`).

## Returns

`std::unique_ptr<Source>` -- owning; the returned
[`DataSetSource`](../../source/DataSetSource.md) holds its own copy of
this `DataSet`, independent of the original object's lifetime.

## Errors

None directly -- whatever the constructed
[`DataSetSource`](../../source/DataSetSource.md)'s own
[`prepare`](../../source/Source/prepare.md) throws, later.

## Practical Examples

Three examples: the default no-argument overload's learn/test/infer-
from-one-batch, `valid_batches` staying empty, and `learn_plan`
chunking `learn_batches` independently of `eval_plan`.

### Example 1

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch raw(data::Layout::CrossSection);
  raw.set("features", pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f}, {2, 2}));
  raw.set_target(pluss::make_series({0.0f, 1.0f}, {2}));
  const auto dataset = data::DataSet::from_batch(raw);

  const auto source = dataset.source();
  source->prepare();
  std::cout << "learn_batches().size() = " << source->learn_batches().size() << "\n";
  std::cout << "test_batches().size() = " << source->test_batches().size() << "\n";
  std::cout << "infer_batches().size() = " << source->infer_batches().size() << "\n";

  return 0;
}
```

Output

```text
learn_batches().size() = 1
test_batches().size() = 1
infer_batches().size() = 1
```

### Example 2

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch raw(data::Layout::CrossSection);
  raw.set("features", pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f}, {2, 2}));
  raw.set_target(pluss::make_series({0.0f, 1.0f}, {2}));
  const auto dataset = data::DataSet::from_batch(raw);

  const auto source = dataset.source();
  source->prepare();
  // A single DataSet has no semantic validation split -- always empty.
  std::cout << "valid_batches().size() = " << source->valid_batches().size() << "\n";

  return 0;
}
```

Output

```text
valid_batches().size() = 0
```

### Example 3

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch raw(data::Layout::CrossSection);
  raw.set("features", pluss::make_series({1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f}, {3, 2}));
  raw.set_target(pluss::make_series({0.0f, 1.0f, 2.0f}, {3}));
  const auto dataset = data::DataSet::from_batch(raw);

  const auto source = dataset.source(ice::BatchPlan{.batch_size = 2}, ice::BatchPlan{});
  source->prepare();
  std::cout << "learn_batches().size() = " << source->learn_batches().size() << "\n";
  std::cout << "test_batches().size() = " << source->test_batches().size() << "\n";

  return 0;
}
```

Output

```text
learn_batches().size() = 2
test_batches().size() = 1
```

## See Also

- [`DataSetSource`](../../source/DataSetSource.md) -- what this
  constructs; construct one directly for an explicit multi-`DataSet`
  split.
- [`BatchPlan`](../../source/BatchPlan.md) -- the two arguments.
- [`Coach::learn`](../../coach/Coach/learn.md) -- the usual consumer of
  the returned `Source`.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="size.html">
    <span class="label">Previous</span>
    <span class="title">size</span>
  </a>
  <a class="next-link" href="vocabularies.html">
    <span class="label">Next</span>
    <span class="title">vocabularies</span>
  </a>
</div>
<!-- apiref:nav:end -->
