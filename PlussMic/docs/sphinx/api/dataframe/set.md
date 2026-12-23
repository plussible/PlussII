<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 11d46b75373e -->

# DataFrame::set

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame::LetSlot DataFrame::set(std::string_view name)
DataFrame::LetSlot DataFrame::set(std::string_view name, const AlignOptions& options)
DataFrame::LetSlots DataFrame::set(pluss::RangeView<std::string_view> names)
DataFrame::LetSlots DataFrame::set(pluss::RangeView<std::string_view> names, const AlignOptions& options)
DataFrame::LetSlots DataFrame::set(std::initializer_list<std::string_view> names)
DataFrame::LetSlots DataFrame::set(std::initializer_list<const char*> names)
```

## What It Does

Adds a new feature or replaces an existing one's values through assignment-target
helpers. `set(name)` returns a lightweight `LetSlot` proxy bound to `*this`;
assigning a `Shelf`, `ShelfValue`, `pluss::Series`/`Note`/`Timeline`/`TimeIndex`,
or a single-feature `DataFrame` to that proxy mutates the calling frame in place.
`set({"a", "b"}) = {...}` is the same idea for several features assigned together
in one batch. A `ShelfValue` right-hand side broadcasts a single scalar to every row.

[`set_(name, value)`](set_.md) is the direct one-line in-place counterpart when you
do not want assignment syntax at the call site.

- `set(...)` is assignment-target only. To mutate in one call without `=`, use
  [`set_()`](set_.md).
- Assigning a `ShelfValue` to a `LetSlot` broadcasts a single scalar to every row —
  useful for `df.set("flag") = ShelfValue(true)`-style constant columns.
- Batch-assigning with `set({"a", "b"}) = {...}` performs at most one schema
  reindex pass total, rather than one per feature — prefer it over several separate
  single-name assignments when setting many features at once.

## Parameters

**name** / **names**

The feature name (or names) to create or overwrite.

**value** / **values**

The replacement data: anything assignable to a `LetSlot` (`Shelf`, `ShelfValue`,
`pluss::Series`/`Note`/`Timeline`/`TimeIndex`, or a single-feature `DataFrame`).

**options** (`const AlignOptions&`, optional)

Controls how a right-hand `Shelf` is aligned to the frame's case axis when it
doesn't already match exactly.

## Returns

`LetSlot` / `LetSlots`
    A proxy bound to `*this`; assigning to it performs the mutation and creates or
    overwrites the named feature(s) in place.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The `df.set(name) = value` builder style, mutating the frame in place.

<!-- example: table/reference/dataframe/set_1.cpp -->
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

  orders.set("profit") = Shelf(pluss::make_series({40.0, 35.0, 30.0}));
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

### Example 2

Assign several new features together in one batch.

<!-- example: table/reference/dataframe/set_2.cpp -->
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
  orders.set({"cost", "region"}) = {
      Shelf(pluss::make_series({60.0, 85.0, 60.0})),
      Shelf(pluss::make_note({"South", "North", "South"})),
  };
  std::cout << orders; std::cout << "\n";
  return 0;
}
```

Output

```text
========================================
     | id    sales  city    cost  region
----------------------------------------
0    | 1     100    Accra   60    South 
1    | 2     120    Tema    85    North 
2    | 3     90     Kumasi  60    South 
----------------------------------------
[3 cs x 5 feat]
```
<!-- /example -->

### Example 3

Overwrite an existing feature from a derived single-feature frame.

<!-- example: table/reference/dataframe/set_3.cpp -->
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
  auto rebased = orders.features({"sales"}).div(10.0);
  orders.set("sales") = rebased;
  std::cout << orders; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
0    | 1     10     Accra 
1    | 2     12     Tema  
2    | 3     9      Kumasi
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/set_4.cpp -->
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
  auto rebased = orders.features({"sales"}).div(10.0);
  DataFrame bad;
  try {
    bad.set("sales") = rebased;
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
set: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::set_`](set_.md): the direct one-line in-place counterpart to this
  page's assignment-target form.
- [`DataFrame::assign`](assign.md): derive new features from expressions evaluated
  against the frame itself, rather than assigning pre-built `Shelf`s.
- [`DataFrame::insert`](insert.md), [`DataFrame::place`](place.md): position a new
  feature at a specific index or next to a named anchor, instead of appending it.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="select.html">
    <span class="label">Previous</span>
    <span class="title">select</span>
  </a>
  <a class="next-link" href="set_.html">
    <span class="label">Next</span>
    <span class="title">set_</span>
  </a>
</div>

