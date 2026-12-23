<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9cd814656cf4 -->

# DataFrame::set_

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame& DataFrame::set_(std::string_view name, const Shelf& value)
DataFrame& DataFrame::set_(std::string_view name, const Shelf& value, const AlignOptions& options)
DataFrame& DataFrame::set_(pluss::RangeView<std::string_view> names, pluss::RangeView<Shelf> values)
```

## What It Does

Creates or overwrites the named feature(s), mutating `*this` directly and returning
a reference to it. This is the direct in-place form when you do not want the
assignment-target style from [`set()`](set.md).

- `set_()` mutates and returns `*this` by reference.
- Any other `DataFrame` value that shares the same underlying columns (via a prior
  copy) does not see this mutation — `pluss::table::DataFrame`'s copies are
  value-like, not aliased references to shared state.
- See [`set()`](set.md) for the complete parameter breakdown and for the separate
  `LetSlot`/`LetSlots` builder style (`df.set(name) = value`), which also mutates in
  place but is a distinct code path from `set_()`.

## Parameters

**name** / **names**

The feature name (or names) to create or overwrite in place.

**value** / **values**

The replacement `Shelf` (or a matching range of `Shelf`s for the multi-name
overload).

**options** (`const AlignOptions&`, optional)

Controls how `value` is aligned to the frame's case axis when it doesn't already
match exactly, identical to [`set()`](set.md)'s `options`.

## Returns

`DataFrame&`
    A reference to `*this`, with the named feature(s) created or overwritten.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Overwrite an existing feature's values in place.

<!-- example: table/reference/dataframe/set__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  orders.set_("sales", Shelf(pluss::make_series({0.0, 0.0, 0.0})));
  std::cout << orders; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
0    | 1     0      Accra 
1    | 2     0      Tema  
2    | 3     0      Kumasi
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

Create a brand-new feature in place via the multi-name overload.

<!-- example: table/reference/dataframe/set__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::vector<std::string_view> names{"profit"};
  std::vector<Shelf> values{Shelf(pluss::make_series({40.0, 35.0, 30.0}))};
  orders.set_(names, values);
  std::cout << orders; std::cout << "\n";
  return 0;
}
```

Output

```text
==================================
     | id    sales  city    profit
----------------------------------
0    | 1     100    Accra   40    
1    | 2     120    Tema    35    
2    | 3     90     Kumasi  30    
----------------------------------
[3 cs x 4 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/set__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    bad.set_("sales", Shelf(pluss::make_series({0.0, 0.0, 0.0})));
  } catch (const pluss::Error& e) {
    std::cout << "set_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
set_: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::set`](set.md): the assignment-target builder style for in-place
  assignment via `operator=`.
- [`DataFrame::assign`](assign.md): derive new features from expressions evaluated
  against the frame, rather than assigning pre-built `Shelf`s.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="set.html">
    <span class="label">Previous</span>
    <span class="title">set</span>
  </a>
  <a class="next-link" href="shape.html">
    <span class="label">Next</span>
    <span class="title">shape</span>
  </a>
</div>

