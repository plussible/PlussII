<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 53487a1f3e5f -->

# Catalog::contingency

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::contingency(std::string_view row_key, std::string_view column_key) const
pluss::kindle::Catalog pluss::kindle::Catalog::contingency(pluss::msharp::RangeView::Of<std::string_view> row_keys, pluss::msharp::RangeView::Of<std::string_view> column_keys) const
```

## What It Does

Counts how often each pair of a row value and a column value occurs: a table of counts, one row for every row value and one key for every column value.

## Parameters

| Parameter | Meaning |
|---|---|
| `row_key / row_keys` | The key, or keys, whose values form the rows. |
| `column_key / column_keys` | The key, or keys, whose values become the new keys. |

## Returns

A new `Catalog` of counts.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Counts of every pair of a row value and a column value.

<!-- example: kindle/reference/catalog/contingency_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.contingency("region", "q") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [region, q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
region                   | Note         | Note             | 2       | [N, S]                                           
q1                       | Series       | Series[int64]    | 2       | [1, 1]                                           
q2                       | Series       | Series[int64]    | 2       | [1, 1]                                           
========================================================================================================================
```
<!-- /example -->

### Example 2

The same with the keys as lists.

<!-- example: kindle/reference/catalog/contingency_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<std::string_view> rows = {"region"};
  const std::vector<std::string_view> columns = {"q"};
  std::cout << sales.contingency(rows, columns) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [region, q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
region                   | Note         | Note             | 2       | [N, S]                                           
q1                       | Series       | Series[int64]    | 2       | [1, 1]                                           
q2                       | Series       | Series[int64]    | 2       | [1, 1]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

A pair that never occurs counts zero.

<!-- example: kindle/reference/catalog/contingency_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1"}))},
  });
  std::cout << sales.contingency("region", "q") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [region, q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
region                   | Note         | Note             | 2       | [N, S]                                           
q1                       | Series       | Series[int64]    | 2       | [1, 1]                                           
q2                       | Series       | Series[int64]    | 2       | [1, 0]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a key must exist.

<!-- example: kindle/reference/catalog/contingency_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << sales.contingency("region", "zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contingency: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
contingency: Catalog::contingency: unknown key 'zzz'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/contingency_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.contingency("a", "b") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "contingency: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
contingency: Catalog::contingency: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`freq`](freq.md): count one key
- [`pivot_table`](pivot_table.md): combine values instead of counting

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="contains.html">
    <span class="label">Previous</span>
    <span class="title">contains</span>
  </a>
  <a class="next-link" href="copy.html">
    <span class="label">Next</span>
    <span class="title">copy</span>
  </a>
</div>
