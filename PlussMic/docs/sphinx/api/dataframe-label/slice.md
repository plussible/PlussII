<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cfbb4a2e9310 -->

# DataFrameLabelAccessor::slice

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::slice(std::int64_t start, std::int64_t stop) const
Shelf DataFrameLabelAccessor::slice(std::string_view start, std::string_view stop) const
```

## What It Does

Two different slicing conventions:

- **`slice(int64_t, int64_t)`** is a plain **positional** slice of the case
  labels — `stop` is *exclusive*, standard half-open `[start, stop)` indexing.
- **`slice(string_view, string_view)`** is a **label-value** slice: `start`
  matches the case labels' *first* occurrence of that value, `stop` matches
  the *last* occurrence of its value — and the returned range is inclusive of
  both ends. If either value never occurs, or `start`'s position ends up after
  `stop`'s, it throws.

Both overloads return the sliced case-label **values** as a bare `Shelf` —
not a filtered `DataFrame`.

- The label-value overload's `stop` bound is the **last**, not first,
  occurrence of that value — a subtlety worth checking carefully when the
  slice value itself repeats, as in Example 2.
- Both overloads return values only, not a filtered frame — pair with
  [`pos()`](pos.md)/[`find()`](find.md) and
  [`DataFrame::take`](../dataframe/take.md) if you need the corresponding rows
  instead.

## Parameters

**start** / **stop** (`std::int64_t`, positional overload)

Positions bounding the slice; `stop` is exclusive.

**start** / **stop** (`std::string_view`, label-value overload)

Case-label values bounding the slice; the range runs from `start`'s first
occurrence through `stop`'s **last** occurrence, inclusive.

## Returns

`Shelf`
    The sliced case-label values, plain default integer index.

## Practical Examples

### Example 1

Positional slice — exclusive of `stop`.

<!-- example: table/reference/dataframe_label/slice_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  auto out = labeled.labels().slice(1, 3);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  west
1  east
ptype: Note
```
<!-- /example -->

### Example 2

Label-value slice — inclusive of `stop`'s *last* occurrence, which can include repeats you might not expect.

<!-- example: table/reference/dataframe_label/slice_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");
  auto out2 = labeled.labels().slice("east", "east");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  east
1  west
2  east
Name: slice, ptype: Note
```
<!-- /example -->

### Example 3

A `start` or `stop` value that doesn't occur throws, and so does a `start` that lands after `stop`.

<!-- example: table/reference/dataframe_label/slice_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");
  try {
    auto out = labeled.labels().slice("missing", "east");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }

  try {
    auto out = labeled.labels().slice("east", "missing");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }

  try {
    auto out = labeled.labels().slice("north", "east");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::label().slice: start label not found
Shelf::label().slice: stop label not found
Shelf::label().slice: start label occurs after stop label
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::pos`](pos.md),
  [`DataFrameLabelAccessor::find`](find.md): locate positions rather than slice
  a range.
- [`DataFrameLabelAccessor::take`](take.md): select arbitrary positions instead
  of a contiguous range.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="set.html">
    <span class="label">Previous</span>
    <span class="title">set</span>
  </a>
  <a class="next-link" href="sort.html">
    <span class="label">Next</span>
    <span class="title">sort</span>
  </a>
</div>

