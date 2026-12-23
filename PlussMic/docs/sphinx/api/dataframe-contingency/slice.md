<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1be63272371c -->

# ContingencyTable::slice

[Back to ContingencyTable API Reference](../../dataframe_contingency_accessor_api_reference)

## Signature

```cpp
ContingencyTable ContingencyTable::slice(std::string_view dim, std::string_view value) const
ContingencyTable ContingencyTable::slice(std::string_view dim, const char* value) const
ContingencyTable ContingencyTable::slice(std::string_view dim, bool value) const
ContingencyTable ContingencyTable::slice(std::string_view dim, std::int64_t value) const
ContingencyTable ContingencyTable::slice(std::string_view dim, double value) const
ContingencyTable ContingencyTable::slice(std::initializer_list<SliceSpec> specs) const
```

## What It Does

Fixes one or more dimensions at concrete levels, removes those dimensions from
the retained object, and keeps the remaining contingency tensor.

`slice(...)` is the explicit "condition on concrete level values first, render
later" step.

- Each slice removes the sliced dimension from the retained object.
- Slicing several dimensions is order-independent from the user's perspective; each
  named dimension is resolved on the current retained object as the slice proceeds.
- Unknown dimensions are rejected.
- Unknown levels inside a known dimension are rejected.
- If you want to keep all levels but change their weights, use `share()` or
  `condition(...)` instead. `slice(...)` is structural, not merely numeric.

## Parameters

**dim / value**

The one-dimension convenience overloads for string, boolean, integer, and double levels.

**specs**

One or more `SliceSpec` items, each pairing a retained dimension name with one concrete
level value.

## Returns

`ContingencyTable`
    A new retained table containing only the requested level slice, with the sliced
    dimensions removed from the object.

## Practical Examples

### Example 1

Fix one dimension and then render the remaining two-way table.

<!-- example: table/reference/dataframe_contingency/slice_1.cpp -->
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
1    | B     1     1   
-----------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 2

Slice more than one dimension and let the remaining dimension render against an implicit scalar value column.

<!-- example: table/reference/dataframe_contingency/slice_2.cpp -->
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
               .slice({{"city", "B"}, {"weekend", "yes"}})
               .to_frame({"channel"}, {});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
====================
     | channel  freq
--------------------
0    | Card     1   
1    | Cash     1   
--------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

Use the typed boolean overload instead of stringifying a logical level.

<!-- example: table/reference/dataframe_contingency/slice_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto flags = DataFrame({
      {"segment", Shelf(pluss::make_note({"A", "A", "B", "B"}))},
      {"active",  Shelf(pluss::make_series({true, false, true, false}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Cash", "Card", "Cash"}))},
  });

  auto out = flags.contingency({"segment", "active", "channel"})
               .slice("active", true)
               .to_frame({"segment"}, {"channel"});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | segment  Card  Cash
--------------------------
0    | A        0     1   
1    | B        1     0   
--------------------------
[2 cs x 3 feat]
```
<!-- /example -->

## See Also




