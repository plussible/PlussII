<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 57058e82e86f -->

# ContingencyTable::ndim

[Back to ContingencyTable API Reference](../../dataframe_contingency_accessor_api_reference)

## Signature

```cpp
std::int64_t ContingencyTable::ndim() const
```

## What It Does

Returns how many retained dimensions the contingency table currently has.

This is the N in the object's N-dimensional joint distribution. It changes
after `slice(...)` and `marginalize(...)` because those operations physically
remove dimensions from the retained object.

- `ndim()` counts retained dimensions, not rendered row/column sides.
- `condition(...)` and `share()` do not change `ndim()` because they only change value
  interpretation, not structure.

## Parameters

`None`

## Returns

`std::int64_t`
    The number of currently retained dimensions.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A classic two-way contingency table has two retained dimensions.

<!-- example: table/reference/dataframe_contingency/ndim_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });

  std::cout << df.contingency("city", "channel").ndim() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

Slicing one level out of a three-way table removes one retained dimension.

<!-- example: table/reference/dataframe_contingency/ndim_2.cpp -->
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

  auto ct = df.contingency({"city", "channel", "weekend"});
  std::cout << ct.ndim() << "\n";
  std::cout << ct.slice({{"weekend", "yes"}}).ndim() << "\n";
  return 0;
}
```

Output

```text
3
2
```
<!-- /example -->

### Example 3

If you slice away every dimension, the retained object becomes a scalar contingency with `0` dimensions.

<!-- example: table/reference/dataframe_contingency/ndim_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });
  auto scalar_ct = df.contingency({"city", "channel"})
                    .slice({{"city", "A"}, {"channel", "Card"}});
  std::cout << scalar_ct.ndim() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_contingency/ndim_4.cpp -->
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
    std::cout << bad.contingency("city", "channel").ndim() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ndim: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ndim: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also




