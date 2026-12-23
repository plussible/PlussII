<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6ee3752e6d17 -->

# Catalog::sum

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::sum() const
pluss::kindle::Stream pluss::kindle::Catalog::sum(pluss::kindle::Axis axis) const
pluss::kindle::Stream pluss::kindle::Catalog::sum(const pluss::kindle::CatalogReduceOptions& options) const
```

## What It Does

Adds up the numbers of each key, or of each entry across keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::Entry` (default) reduces each key; `Axis::Key` reduces across the keys at each entry. |
| `options` | The same choices and more, as the fields below |

### CatalogReduceOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `axis` | `Axis` | `Entry` | `Entry` gives one result per key; `Key` gives one result per entry, reducing across the keys. Change it to reduce the other way. |
| `align` | `Align` | `Outer` | Across keys, how unequal lengths are handled: `Outer` keeps the longest length, `Inner` trims to the shortest, `Strict` raises on unequal lengths. |
| `align_by` | `AlignBy` | `Pos` | Whether entries meet by position (`Pos`) or by label (`Label`); `Label` needs labelled keys. |
| `skipnull` | `bool` | `true` | True leaves missing values out; false makes a result missing wherever a missing value took part. |
| `fill_scalar` | `std::optional<double>` | `none` | A number that pads the entries a shorter key lacks, so that nothing is left out; unset means no padding. |
| `unbiased` | `bool` | `true` | For `var`, `std`, and the statistics built on them: true divides by n-1, false by n. |
| `ended` | `RaggedEnd` | `Skip` | Across keys, what a key that has run out means: `Skip` contributes nothing; `Null` makes the result missing wherever any key has run out. |
| `anchor` | `RaggedAnchor` | `Head` | Where keys line up: `Head` from the first entry; `Tail` from the last entry. |
| `min_streams` | `std::int64_t` | `1` | How many keys must report at an entry for it to have a result; fewer gives a missing value. |
| `ragged` | `std::optional<RaggedPolicy>` | `none` | A ragged policy that, when set, replaces `align`, `align_by`, `ended`, `anchor`, `min_streams` and `fill_scalar`. |

## Returns

A `Stream`: one value for each key with the default axis, one value for each entry with `Axis::Key`.

## Errors

Raises `pluss::Error` when `align` is `Strict` and the keys have different lengths, when `Label` alignment is asked for keys without labels, and when the catalog was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- The three overloads: default, with an axis, with options
- Every field of the options (see the table), one by one
- Missing values left out and kept
- A key that is not numbers (left out)
- An error and an undefined catalog

### Example 1

The sum of each key: one value for every key.

<!-- example: kindle/reference/catalog/sum_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sum() << "\n";
  return 0;
}
```

Output

```text
 score  10
visits  100
ptype: Series
```
<!-- /example -->

### Example 2

Across the keys: one value for every entry.

<!-- example: kindle/reference/catalog/sum_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sum(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  34
3  42
ptype: Series
```
<!-- /example -->

### Example 3

A key that is not numbers is left out of the result.

<!-- example: kindle/reference/catalog/sum_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  std::cout << data.sum() << "\n";
  return 0;
}
```

Output

```text
score  10
ptype: Series
```
<!-- /example -->

### Example 4

A key that is not numbers is left out across keys too.

<!-- example: kindle/reference/catalog/sum_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  std::cout << data.sum(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
3  2
ptype: Series
```
<!-- /example -->

### Example 5

A missing value is left out by default.

<!-- example: kindle/reference/catalog/sum_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sum() << "\n";
  return 0;
}
```

Output

```text
 score  9
visits  100
ptype: Series
```
<!-- /example -->

### Example 6

With `skipnull` false, a missing value makes the result missing.

<!-- example: kindle/reference/catalog/sum_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::kindle::CatalogReduceOptions options;
  options.skipnull = false;
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
 score  NULL
visits  100
ptype: Series
```
<!-- /example -->

### Example 7

Across keys of different lengths, each entry uses the keys that have it.

<!-- example: kindle/reference/catalog/sum_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.sum(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  4
3  2
ptype: Series
```
<!-- /example -->

### Example 8

`Inner` keeps only the entries every key has.

<!-- example: kindle/reference/catalog/sum_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.align = pluss::kindle::Align::Inner;
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
ptype: Series
```
<!-- /example -->

### Example 9

`fill_scalar` pads the shorter key, so every entry has every key.

<!-- example: kindle/reference/catalog/sum_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.fill_scalar = 0.0;
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  4
3  2
ptype: Series
```
<!-- /example -->

### Example 10

`Tail` lines the keys up from their last entries.

<!-- example: kindle/reference/catalog/sum_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.anchor = pluss::kindle::RaggedAnchor::Tail;
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  14
3  22
ptype: Series
```
<!-- /example -->

### Example 11

`ended = Null` makes the result missing where a key has run out.

<!-- example: kindle/reference/catalog/sum_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.ended = pluss::kindle::RaggedEnd::Null;
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  NULL
3  NULL
ptype: Series
```
<!-- /example -->

### Example 12

`min_streams` needs that many keys at an entry.

<!-- example: kindle/reference/catalog/sum_12.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.min_streams = 2;
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  NULL
3  NULL
ptype: Series
```
<!-- /example -->

### Example 13

An error: `Strict` refuses keys of different lengths.

<!-- example: kindle/reference/catalog/sum_13.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.align = pluss::kindle::Align::Strict;
  try {
    std::cout << data.sum(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sum: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sum: Catalog reduction: streams must have equal length but 'visits' has 2 records and 'score' has 4
```
<!-- /example -->

### Example 14

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/sum_14.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.sum() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sum: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sum: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`mean`](mean.md): a related reduction
- [`min`](min.md): a related reduction
- [`max`](max.md): a related reduction

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sub.html">
    <span class="label">Previous</span>
    <span class="title">sub</span>
  </a>
  <a class="next-link" href="tabelize.html">
    <span class="label">Next</span>
    <span class="title">tabelize</span>
  </a>
</div>
