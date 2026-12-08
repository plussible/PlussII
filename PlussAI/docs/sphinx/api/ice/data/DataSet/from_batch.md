<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4f5525fd2619 -->
# `pluss::ai::ice::data::DataSet::from_batch`

[Back to `pluss::ai::ice::data::DataSet`](../DataSet.md)

## Signature

```cpp
[[nodiscard]] static pluss::ai::ice::data::DataSet pluss::ai::ice::data::DataSet::from_batch(
    pluss::ai::ice::data::Batch batch, std::vector<pluss::ai::ice::data::CategoricalVocabulary> vocabularies = {});
```

## What It Does

Wraps an already-materialized [`data::Batch`](../Batch.md) as a
`DataSet` directly, with no `DataFrame`/`DataSpec` involved --
`TimeSeriesDataSet::from_series`'s own escape hatch for a caller that
windowed/encoded its data by some other means and just needs a
`DataSet` to call [`source`](source.md) on.

## Parameters

`Batch batch`
: An already-built batch -- hand-constructed, or produced by code
  outside this family entirely. Must have at least one row.

`std::vector<CategoricalVocabulary> vocabularies`
: Optional -- attach fitted vocabularies if the caller already has
  them (for example, carried over from whatever process built `batch`
  in the first place). Empty by default; [`vocabularies()`](vocabularies.md)
  then simply reports nothing.

## Returns

[`DataSet`](../DataSet.md).

## Errors

Throws if `batch.size()` is `0`.

## Practical Examples

Three examples: wrapping a hand-built batch directly, confirming
`vocabularies()` is empty unless explicitly provided, and the
empty-batch failure.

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
  std::cout << "size() = " << dataset.size() << "\n";

  return 0;
}
```

Output

```text
size() = 2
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
  std::cout << "vocabularies().empty() = " << dataset.vocabularies().empty() << "\n";

  return 0;
}
```

Output

```text
vocabularies().empty() = 1
```

### Example 3

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch empty_batch(data::Layout::CrossSection);
  bool threw = false;
  try {
    const auto bad = data::DataSet::from_batch(empty_batch);
    static_cast<void>(bad);
  } catch (const std::exception&) {
    threw = true;
  }
  std::cout << "from_batch(empty) threw: " << threw << "\n";

  return 0;
}
```

Output

```text
from_batch(empty) threw: 1
```

## See Also

- [`from_frame`](from_frame.md) -- the `DataFrame`-driven constructor.
- [`TimeSeriesDataSet::from_series`](../TimeSeriesDataSet/from_series.md)
  -- the windowed-layout equivalent.
- [`batch`](batch.md) -- reads back exactly what was passed in.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="batch.html">
    <span class="label">Previous</span>
    <span class="title">batch</span>
  </a>
  <a class="next-link" href="from_frame.html">
    <span class="label">Next</span>
    <span class="title">from_frame</span>
  </a>
</div>
<!-- apiref:nav:end -->
