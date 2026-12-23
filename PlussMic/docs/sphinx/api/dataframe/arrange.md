<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b17db301675f -->

# DataFrame::arrange

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::arrange(pluss::RangeView<DataFrame::ArrangeSpec> specs) const

DataFrame DataFrame::arrange(pluss::RangeView<std::string_view> features,
                             bool ascending = true,
                             bool nulls_last = true) const

template <class NameRange>
DataFrame DataFrame::arrange(const NameRange& features,
                             bool ascending = true,
                             bool nulls_last = true) const
```

## What It Does

Reorders the cases of a frame using one or more feature values as sort keys, and returns
the reordered frame. Every feature is carried along unchanged; only case order moves.

Two overloads cover the common shapes:

- The simple overload accepts feature names plus one shared direction and null-placement
  policy.
- The `ArrangeSpec` overload accepts per-feature direction and null-placement settings.

With more than one key, `arrange()` uses ordinary lexicographic / tuple ordering:
the first feature is primary, the second only breaks ties within equal first-feature
values, the third only breaks remaining ties, and so on.

- `arrange()` is the general row-ordering surface for `DataFrame`.
- `top()` and `bottom()` are shorthand for `arrange(...).head(...)`.
- `arrange()` does not deduplicate ties; equal-key rows keep their stable relative order.
- When you pass several feature names plus one `ascending` flag, that direction is
  shared by every key. Per-key direction requires `ArrangeSpec`.
- If you need to sort case labels rather than feature values, use [`label().sort()`](labels.md).

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="any.html">
    <span class="label">Previous</span>
    <span class="title">any</span>
  </a>
  <a class="next-link" href="assign.html">
    <span class="label">Next</span>
    <span class="title">assign</span>
  </a>
</div>

## Parameters

**specs** (`pluss::RangeView<ArrangeSpec>`)

An ordered collection of per-feature sort specifications. Earlier specs take priority
over later ones, the same way a SQL `ORDER BY a DESC, b ASC` works.

**features** (`pluss::RangeView<std::string_view>`)

Feature names to sort by, in priority order, for the simple overload. Any container of
`std::string_view`-convertible names (`std::vector<std::string>`, `std::set<std::string>`,
and similar) works too, via a generic template overload — not just a braced list or an
explicit `RangeView`.

**ascending** (`bool`, default `true`)

Applies to every key in the simple overload. `true` sorts smallest or earliest values
first; `false` reverses the order.

**nulls_last** (`bool`, default `true`)

Applies to every key in the simple overload. `true` places null-key rows after observed
values; `false` places them first.

## Returns

`DataFrame`
    A new frame with the same features and dtypes, reordered by the requested sort
    keys. Case labels travel with their row; only row position changes.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Sort by a single numeric feature, descending, with missing prices at the end.

<!-- example: table/reference/dataframe/arrange_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"product",    Shelf(pluss::make_note({"Laptop", "Headphones", "Laptop", "Monitor", "Headphones", "Monitor"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });

  auto by_price = orders.arrange({"unit_price"}, /*ascending=*/false, /*nulls_last=*/true);
  std::cout << by_price; std::cout << "\n";
  return 0;
}
```

Output

```text
================================================================
     | order_id  city    product     units  unit_price  discount
----------------------------------------------------------------
0    | 101       Accra   Laptop      2      1200        0.1     
2    | 103       Tema    Laptop      1      1150        NULL    
3    | 104       Tema    Monitor     3      320         0.08    
1    | 102       Accra   Headphones  5      45.5        0.05    
4    | 105       Kumasi  Headphones  4      42          0.05    
5    | 106       Kumasi  Monitor     2      NULL        0.12    
----------------------------------------------------------------
[6 cs x 6 feat]
```
<!-- /example -->

### Example 2

Sort by two keys with independent directions using `ArrangeSpec`.

<!-- example: table/reference/dataframe/arrange_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"product",    Shelf(pluss::make_note({"Laptop", "Headphones", "Laptop", "Monitor", "Headphones", "Monitor"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  auto by_city_then_price = orders.arrange({
      DataFrame::ArrangeSpec{.feature = "city", .ascending = true},
      DataFrame::ArrangeSpec{.feature = "unit_price", .ascending = false, .nulls_last = true},
  });
  std::cout << by_city_then_price << "\n";
  return 0;
}
```

Output

```text
================================================================
     | order_id  city    product     units  unit_price  discount
----------------------------------------------------------------
0    | 101       Accra   Laptop      2      1200        0.1     
1    | 102       Accra   Headphones  5      45.5        0.05    
4    | 105       Kumasi  Headphones  4      42          0.05    
5    | 106       Kumasi  Monitor     2      NULL        0.12    
2    | 103       Tema    Laptop      1      1150        NULL    
3    | 104       Tema    Monitor     3      320         0.08    
----------------------------------------------------------------
[6 cs x 6 feat]
```
<!-- /example -->

### Example 3

The simple overload applies one shared direction to every key.

<!-- example: table/reference/dataframe/arrange_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"product",    Shelf(pluss::make_note({"Laptop", "Headphones", "Laptop", "Monitor", "Headphones", "Monitor"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  auto uniform_desc = orders.arrange({"city", "unit_price"}, /*ascending=*/false, /*nulls_last=*/true);
  std::cout << uniform_desc; std::cout << "\n";
  return 0;
}
```

Output

```text
================================================================
     | order_id  city    product     units  unit_price  discount
----------------------------------------------------------------
2    | 103       Tema    Laptop      1      1150        NULL    
3    | 104       Tema    Monitor     3      320         0.08    
4    | 105       Kumasi  Headphones  4      42          0.05    
5    | 106       Kumasi  Monitor     2      NULL        0.12    
0    | 101       Accra   Laptop      2      1200        0.1     
1    | 102       Accra   Headphones  5      45.5        0.05    
----------------------------------------------------------------
[6 cs x 6 feat]
```
<!-- /example -->

### Example 4

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/arrange_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2.0, 5.0, 1.0}))},
  });
  auto other = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0}))},
      {"units", Shelf(pluss::make_series({9.0, 9.0}))},
  });
  try {
    auto r = df.arrange({"nope"});
    std::cout << "arrange: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::arrange: unknown feature 'nope'
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/arrange_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"product",    Shelf(pluss::make_note({"Laptop", "Headphones", "Laptop", "Monitor", "Headphones", "Monitor"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  DataFrame bad;
  try {
    auto uniform_desc = bad.arrange({"city", "unit_price"}, /*ascending=*/false, /*nulls_last=*/true);
  } catch (const pluss::Error& e) {
    std::cout << "arrange: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
arrange: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also



<div class="pluss-inline-prev-next">
  <a class="prev-link" href="any.html">
    <span class="label">Previous</span>
    <span class="title">any</span>
  </a>
  <a class="next-link" href="assign.html">
    <span class="label">Next</span>
    <span class="title">assign</span>
  </a>
</div>

