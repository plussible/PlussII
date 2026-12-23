<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3267059ba9c9 -->

# DataFrame::length

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
std::int64_t DataFrame::length() const
```

## What It Does

Returns the total cell count of the frame: [`width()`](width.md) times
[`height()`](height.md) — equivalently, `nfeatures() * ncases()`. This is the
number of individual scalar cells across the whole frame, not a row or column
count on its own; a `10`-row, `4`-feature frame has a `length()` of `40`.

```{note} Not to be confused with DataFrameNoteAccessor::length()
`.nt().length()` is an entirely different method on a different class: a
per-cell text-length accessor reached through the [`nt()`](nt.md) accessor,
returning one integer per case for a given text feature. `DataFrame::length()`
(this page) is a single whole-frame scalar with no accessor involved.
```

- `length() == width() * height() == nfeatures() * ncases()` always; there is no
  separate stored count, it is computed fresh from the two dimensions each call.
- Not related to [`DataFrameNoteAccessor::length()`](../dataframe-note/length.md)
  (reached via `.nt().length()`), which reports a per-case text length for one
  `Note` feature rather than a single whole-frame total.
- A frame with `0` cases or `0` features has `length() == 0`, even if the other
  dimension is non-zero.

## Parameters

`None`

## Returns

`std::int64_t`
    `width() * height()` — the total number of cells in the frame.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Read the total cell count of a frame with several rows and columns.

<!-- example: table/reference/dataframe/length_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 20.0}))},
  });

  auto out = orders.length();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
24
```
<!-- /example -->

### Example 2

An empty slice of the frame still has its other dimension.

<!-- example: table/reference/dataframe/length_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  std::cout << frame << "\n";
  auto none = frame.slice(0, 0);
  std::cout << none.length() << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     2   
1    | 4     3   
2    | 9     5   
-----------------
[3 cs x 2 feat]
0
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/length_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  auto none = frame.slice(0, 0);
  DataFrame bad;
  try {
    std::cout << bad.length() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "length: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
length: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::width`](width.md) / [`DataFrame::height`](height.md): the two factors
  `length()` multiplies together.
- [`DataFrame::shape`](shape.md): the same two dimensions as a pair, without
  multiplying them.
- [`DataFrame::info`](info.md): a fuller structural report, including an estimated
  memory footprint that scales with `length()`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="le.html">
    <span class="label">Previous</span>
    <span class="title">le</span>
  </a>
  <a class="next-link" href="lengthen.html">
    <span class="label">Next</span>
    <span class="title">lengthen</span>
  </a>
</div>

