<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4ea09bb6d7ec -->

# ContingencyTable::freq

[Back to ContingencyTable API Reference](../../dataframe_contingency_accessor_api_reference)

## Signature

```cpp
ContingencyTable ContingencyTable::freq() const
```

## What It Does

Returns the same retained table in raw frequency space.

`freq()` does not rebuild the contingency table. It simply clears any active
share/conditioning state and keeps the same retained dimensions, levels, and
default render hints.

- `freq()` clears both global-share and conditional-share state.
- It does not change dimensions, levels, default row/column hints, or render options.
- Because the underlying count tensor was already retained, `freq()` is a cheap state
  switch, not a recomputation.

Example 2. `freq()` also clears conditional normalization.

```cpp
auto out = df.contingency("city", "channel")
             .condition({"city"})
             .freq()
             .to_frame();
std::cout << out;
```

### Output

```text
=======================
     | city  Card  Cash
-----------------------
0    | A     1     1
1    | B     1     2
-----------------------
[2 cs x 3 feat]
```

## Parameters

`None`

## Returns

`ContingencyTable`
    A new retained table whose values are raw counts again.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Convert a global-share table back to raw counts before rendering.

<!-- example: table/reference/dataframe_contingency/freq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });

  auto out = df.contingency("city", "channel")
               .share()
               .freq()
               .to_frame();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=======================
     | city  Card  Cash
-----------------------
0    | A     1     1   
1    | B     1     2   
-----------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_contingency/freq_2.cpp -->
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
    auto out = bad.contingency("city", "channel")
                 .share()
                 .freq()
                 .to_frame();
  } catch (const pluss::Error& e) {
    std::cout << "freq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
freq: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_contingency/freq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"B", "B", "B", "A", "A"}))},
      {"channel", Shelf(pluss::make_note({"Card", "Cash", "Cash", "Card", "Cash"}))},
  });

  auto out = df.contingency("city", "channel")
               .share()
               .freq()
               .to_frame();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=======================
     | city  Card  Cash
-----------------------
0    | A     1     1   
1    | B     1     2   
-----------------------
[2 cs x 3 feat]
```
<!-- /example -->

## See Also




