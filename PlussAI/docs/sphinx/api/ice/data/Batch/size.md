<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 98230480e789 -->
# `pluss::ai::ice::data::Batch::size`

[Back to `pluss::ai::ice::data::Batch`](../Batch.md)

## Signature

```cpp
[[nodiscard]] std::int64_t pluss::ai::ice::data::Batch::size() const noexcept;
```

## What It Does

Returns the row count -- the number of cross-section rows, or the
number of windows for a `Panel`/`TimeSeries` batch. Read off the first
set field's own leading axis if any field exists, falling back to
[`target`](target.md)'s leading axis otherwise; `0` on a batch with
neither.

## Parameters

None.

## Returns

`std::int64_t`.

## Errors

None.

## Practical Examples

Three examples: `0` on a freshly constructed batch, the row count after
[`set`](set.md), and the window count (not the raw row count) on a
`DataSet::from_frame`-materialized `TimeSeries` batch.

### Example 1

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch batch(data::Layout::CrossSection);
  std::cout << "size() before any field = " << batch.size() << "\n";

  return 0;
}
```

Output

```text
size() before any field = 0
```

### Example 2

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;

  data::Batch batch(data::Layout::CrossSection);
  batch.set("x", pluss::make_series({1.0f, 2.0f, 3.0f}, {3}));
  std::cout << "size() = " << batch.size() << "\n";

  return 0;
}
```

Output

```text
size() = 3
```

### Example 3

4 rows per group, `lookback + horizon = 4`, so each group contributes
exactly one window -- `size()` is the window count (`1`), not the raw
row count (`4`).

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ice.h>
#include <pluss/mic.h>

#include <iostream>

int main() {
  namespace ice = pluss::ai::ice;
  namespace data = ice::data;
  using pluss::ScalarType;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;

  const auto f32 = pluss::Config{}.with_dtype(ScalarType::Float32).with_platform(pluss::pCPU);
  const DataFrame df({
      {"group", Shelf(pluss::make_note({"g0", "g0", "g0", "g0"}))},
      {"t", Shelf(pluss::make_series({0.0, 1.0, 2.0, 3.0}, f32))},
      {"y", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}, f32))},
  });

  data::DataSpec spec{};
  spec.layout = data::Layout::TimeSeries;
  spec.time_key = "t";
  spec.group_keys = {"group"};
  spec.target = "y";
  spec.window = {.lookback = 2, .horizon = 2};
  spec.cfg = f32;

  const auto dataset = data::DataSet::from_frame(df, spec);
  std::cout << "size() = " << dataset.batch().size() << "\n";

  return 0;
}
```

Output

```text
size() = 1
```

## See Also

- [`DataSet::size`](../DataSet/size.md) -- forwards to this exactly.
- [`set`](set.md) -- what gives this a field to read from.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="set_target.html">
    <span class="label">Previous</span>
    <span class="title">set_target</span>
  </a>
  <a class="next-link" href="target.html">
    <span class="label">Next</span>
    <span class="title">target</span>
  </a>
</div>
<!-- apiref:nav:end -->
