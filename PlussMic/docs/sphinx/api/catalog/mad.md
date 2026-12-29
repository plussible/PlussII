<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 99987a399cdf -->

# Catalog::mad

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::mad(pluss::kindle::Axis axis = pluss::kindle::Axis::Entry, bool skipnull = true) const
```

## What It Does

The median absolute deviation: the median of the distances of every present value from their median. It measures spread like `std`, but one extreme value cannot move it, because a median ignores how far the largest value lies. Missing values are left out first, as in `median`. The result is computed in `Float64`.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::Entry` (default) reduces each key; `Axis::Key` reduces across the keys at each entry. |
| `skipnull` | True (default) leaves missing values out; false makes the result missing wherever a missing value took part. |

## Returns

A `Stream` of `Float64`: one value for each number key with the default axis, one value for each entry with `Axis::Key`.

## Errors

Raises `pluss::Error` when the catalog has no number key, and when it was declared without a value.

## Practical Examples

Checklist: two number columns (Example 1), the other axis (Example 2), missing values with `skipnull` true and false (Example 3), the refused input (Example 4).

### Example 1

Two number keys: each is reduced to its median absolute deviation, and the outlier does not move the first.

<!-- example: kindle/reference/catalog/mad_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  out.writeln(data.mad());
  return 0;
}
```

Output

```text
a  1
b  10
ptype: Series
```
<!-- /example -->

### Example 2

With `Axis::Key` the deviation is taken across the keys at each entry.

<!-- example: kindle/reference/catalog/mad_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  out.writeln(data.mad(pluss::kindle::Axis::Key));
  return 0;
}
```

Output

```text
0  4.5
1  9
2  13.5
3  18
4  25
ptype: Series
```
<!-- /example -->

### Example 3

A missing value is skipped by default; with `skipnull` false it makes its result missing.

<!-- example: kindle/reference/catalog/mad_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}), pluss::make_series(std::vector<bool>{true, true, true, true, false}))},
  });
  out.writeln("skipped:");
  out.writeln(data.mad());
  out.writeln("kept:");
  out.writeln(data.mad(pluss::kindle::Axis::Entry, false));
  return 0;
}
```

Output

```text
skipped:
a  1
b  10
ptype: Series
kept:
a  1
b  NULL
ptype: Series
```
<!-- /example -->

### Example 4

An error: a catalog with no number key has nothing to reduce.

<!-- example: kindle/reference/catalog/mad_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"name", Stream(pluss::make_note({"a", "b"}))},
  });
  try {
    out.writeln(data.mad());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Catalog::mad: no numeric features
```
<!-- /example -->

## See Also

- [`median`](median.md): the middle value this one measures from.
- [`std`](std.md): the spread that extreme values do move.
