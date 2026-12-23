<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a2b32cdeb6d2 -->

# ContingencyTable::share

[Back to ContingencyTable API Reference](../../dataframe_contingency_accessor_api_reference)

## Signature

```cpp
ContingencyTable ContingencyTable::share() const
```

## What It Does

Returns the same retained table in global-share space.

Every cell is divided by the grand total across the current retained table, so
the full rendered table sums to `1.0` when the table is non-empty.

- `share()` normalizes the **current retained table**. If you slice or marginalize
  first, the denominator changes accordingly.
- `share()` is different from `condition(...)`: global share asks "share of all cells";
  conditional share asks "share within these retained parent dimensions."
- Empty or all-zero retained tables render as zeros rather than undefined values.

## Parameters

`None`

## Returns

`ContingencyTable`
    A new retained table whose values are global proportions instead of counts.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Convert a two-way count table into global shares.

<!-- example: table/reference/dataframe_contingency/share_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });

  auto out = df.contingency("city", "channel").share().to_frame();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=======================
     | city  Card  Cash
-----------------------
0    | A     0.2   0.2 
1    | B     0.2   0.4 
-----------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 2

`share()` normalizes the current retained table, not necessarily the original unsliced one.

<!-- example: table/reference/dataframe_contingency/share_2.cpp -->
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

  auto out = df.contingency({"city", "channel", "weekend"})
               .slice({{"weekend", "yes"}})
               .share()
               .to_frame({"city"}, {"channel"});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=======================
     | city  Card  Cash
-----------------------
0    | A     0     0   
1    | B     0.5   0.5 
-----------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_contingency/share_3.cpp -->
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
    auto out = bad.contingency("city", "channel").share().to_frame();
  } catch (const pluss::Error& e) {
    std::cout << "share: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
share: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also




