<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 09195badbb06 -->

# ContingencyTable::shape

[Back to ContingencyTable API Reference](../../dataframe_contingency_accessor_api_reference)

## Signature

```cpp
std::vector<std::int64_t> ContingencyTable::shape() const
```

## What It Does

Returns the size of each retained dimension, in dimension order.

The output is aligned with `dims()`, so `shape()[i]` is the number of levels in
`dims()[i]`.

- `shape()` and `dims()` should be read together. `shape()[i]` is meaningful only with
  the corresponding `dims()[i]`.
- `share()` and `condition(...)` do not change `shape()` because they preserve the
  retained structure.

## Parameters

`None`

## Returns

`std::vector<std::int64_t>`
    One extent per retained dimension.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A two-way `city × channel` table with two sorted levels on each side has shape `[2, 2]`.

<!-- example: table/reference/dataframe_contingency/shape_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });

  const auto shape = df.contingency("city", "channel").shape();
  std::cout << "[" << shape[0] << ", " << shape[1] << "]\n";
  return 0;
}
```

Output

```text
[2, 2]
```
<!-- /example -->

### Example 2

A three-way table becomes smaller after marginalizing one dimension away.

<!-- example: table/reference/dataframe_contingency/shape_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });

  const auto full = df.contingency({"city", "channel", "weekend"}).shape();
  const auto collapsed = df.contingency({"city", "channel", "weekend"})
                             .marginalize({"weekend"})
                             .shape();

  std::cout << "[" << full[0] << ", " << full[1] << ", " << full[2] << "]\n";
  std::cout << "[" << collapsed[0] << ", " << collapsed[1] << "]\n";
  return 0;
}
```

Output

```text
[2, 2, 2]
[2, 2]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_contingency/shape_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });
  DataFrame bad;
  try {
    const auto shape = bad.contingency("city", "channel").shape();
  } catch (const pluss::Error& e) {
    std::cout << "shape: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shape: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also




