<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: df7cf9eb4b95 -->

# Catalog::fold

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::fold(const std::function<pluss::kindle::Stream(const pluss::kindle::Catalog&)>& fn, pluss::table::ResultShape shape = pluss::table::ResultShape::Reduce) const
```

## What It Does

Gives your function the whole catalog and checks the shape of the stream it returns.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function of the whole catalog. |
| `shape` | `Reduce` (default, one value), `Preserve` (one per row), `Expand`, or `Infer`. |

## Returns

A `Stream`.

## Errors

Raises `pluss::Error` when the function is empty, or when the result does not have the shape asked for.

## Practical Examples

### Example 1

One value for each row.

<!-- example: kindle/reference/catalog/fold_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto total = [](const Catalog& all) { return all.keys("score").add(all.keys("visits")); };
  std::cout << data.fold(total, pluss::table::ResultShape::Preserve) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  34
3  41
4  55
Name: score, ptype: Series
```
<!-- /example -->

### Example 2

One value for the whole catalog.

<!-- example: kindle/reference/catalog/fold_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.fold([](const Catalog& all) { return Stream(pluss::make_series({all.keys("score").sum().to_dbl()})); }) << "\n";
  return 0;
}
```

Output

```text
0  14
ptype: Series
```
<!-- /example -->

### Example 3

Let the result decide.

<!-- example: kindle/reference/catalog/fold_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto total = [](const Catalog& all) { return all.keys("score").add(all.keys("visits")); };
  std::cout << data.fold(total, pluss::table::ResultShape::Infer) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  34
3  41
4  55
Name: score, ptype: Series
```
<!-- /example -->

### Example 4

An error: the shape asked for must be the shape returned.

<!-- example: kindle/reference/catalog/fold_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const auto total = [](const Catalog& all) { return all.keys("score").add(all.keys("visits")); };
  try {
    std::cout << data.fold(total, pluss::table::ResultShape::Reduce) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fold: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fold: Catalog::fold: Reduce requires one value
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/fold_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.fold([](const Catalog& all) { return all.keys("score"); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fold: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fold: Catalog::fold: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`flow`](flow.md): a catalog result without the check
- [`transform`](transform.md): apply a function to every key

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="flow.html">
    <span class="label">Previous</span>
    <span class="title">flow</span>
  </a>
  <a class="next-link" href="freq.html">
    <span class="label">Next</span>
    <span class="title">freq</span>
  </a>
</div>
