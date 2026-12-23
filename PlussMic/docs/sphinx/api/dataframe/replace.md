<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4709cc40a0b9 -->

# DataFrame::replace

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::replace(double from, double to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(double from, pluss::null_t to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(pluss::null_t from, double to, pluss::RangeView<std::string_view> features = {}) const

DataFrame DataFrame::replace(std::string_view from, std::string_view to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(std::string_view from, pluss::null_t to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(pluss::null_t from, std::string_view to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(const char* from, const char* to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(const char* from, pluss::null_t to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(pluss::null_t from, const char* to, pluss::RangeView<std::string_view> features = {}) const

DataFrame DataFrame::replace(const pluss::Series& from, const pluss::Series& to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(const pluss::Series& from, pluss::null_t to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(pluss::null_t from, const pluss::Series& to, pluss::RangeView<std::string_view> features = {}) const

DataFrame DataFrame::replace(const pluss::Note& from, const pluss::Note& to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(const pluss::Note& from, pluss::null_t to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(pluss::null_t from, const pluss::Note& to, pluss::RangeView<std::string_view> features = {}) const

DataFrame DataFrame::replace(const pluss::Timeline& from, const pluss::Timeline& to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(const pluss::Timeline& from, pluss::null_t to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(pluss::null_t from, const pluss::Timeline& to, pluss::RangeView<std::string_view> features = {}) const

DataFrame DataFrame::replace(const pluss::Duration& from, const pluss::Duration& to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(const pluss::Duration& from, pluss::null_t to, pluss::RangeView<std::string_view> features = {}) const
DataFrame DataFrame::replace(pluss::null_t from, const pluss::Duration& to, pluss::RangeView<std::string_view> features = {}) const
```

Every overload above except the two `const char*` overloads also has a template sibling
that swaps `pluss::RangeView<std::string_view> features` for `const NameRange& features`
(`template <class NameRange>`), accepting any container of
`std::string_view`-convertible names — a `std::vector<std::string>`, a
`std::set<std::string>`, and so on — directly, not just a braced list or an explicit
`RangeView`. These sibling overloads are omitted from the list above to keep it
readable; they do not change dispatch or behavior, only which container type `features`
accepts.

## What It Does

Finds a specific value (`from`) across compatible features and rewrites every matching
cell to a replacement value (`to`), returning the updated frame. The long overload list
looks intimidating, but it collapses into one rule: **the type of `from` decides which
feature kind participates**. Pass a `double` and only numeric `Series` features are
searched; pass a string and only `Note` features are searched; pass a `Timeline` and
only `Timeline` features are searched; pass a `Duration` and only `Duration` features
are searched. Features of any other kind are left completely alone, the same way
[`fillnull()`](fillnull.md) and [`astype()`](astype.md) restrict themselves by dtype.

The other half of the rule concerns `pluss::series::null` (of type `pluss::null_t`), the
project's null-sentinel constant: pass it as `to` to turn matched cells into missing
values instead of a replacement value, or pass it as `from` to replace **existing**
nulls with a concrete value (`replace(pluss::series::null, 0.0)` is a targeted, single-value
alternative to a broader [`fillnull(0.0)`](fillnull.md) call).

- `from`'s type is the whole dispatch rule: a `double` never touches `Note` features, a
  string never touches `Series` features, and so on, regardless of what `features` you
  pass.
- Passing `features` narrows the search further, but never widens it beyond what `from`'s
  type already allows.
- `replace()` matches values exactly. It has no tolerance, rounding, or pattern-matching
  behavior for numeric or string values — use [`query()`](query.md) or a mask built with
  [`filter()`](filter.md) for anything more elaborate than an exact-value swap.
- `replace()` is non-mutating; it always returns a new frame.

## Parameters

**from** (`double` / `std::string_view` / `const char*` / `const pluss::Series&` (one value) /
`const pluss::Note&` / `const pluss::Timeline&` / `const pluss::Duration&` /
`pluss::null_t`)

The value to search for. Its type selects which feature kind participates in the search;
`pluss::series::null` searches for existing missing values instead of a concrete value.

**to** (same family of types as `from`, or `pluss::null_t`)

The replacement value written wherever `from` matches. Pass `pluss::series::null` to turn
matches into missing values instead of a concrete replacement.

**features** (`pluss::RangeView<std::string_view>`, default empty)

Restricts the search to an explicit feature subset. Leave empty to search every
compatible feature (every feature whose kind matches `from`'s type).

## Returns

`DataFrame`
    A new frame with every matching cell rewritten to `to`. Features that don't match
    `from`'s type, and cells within compatible features that don't match `from`'s value,
    are left exactly as they were.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Replace a specific text value in one feature.

<!-- example: table/reference/dataframe/replace_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
  });

  auto out = orders.replace("Kumasi", "Kumasi City");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
============================
     | order_id  city       
----------------------------
0    | 101       Accra      
1    | 102       Accra      
2    | 103       Tema       
3    | 104       Tema       
4    | 105       Kumasi City
5    | 106       Kumasi City
----------------------------
[6 cs x 2 feat]
```
<!-- /example -->

### Example 2

Turn a specific sentinel value into a genuine null.

<!-- example: table/reference/dataframe/replace_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders_with_price = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 42.0, 1150.0, 320.0}))},
  });

  // Suppose 42.0 was actually a placeholder for "price not yet set" upstream.
  auto out = orders_with_price.replace(42.0, pluss::series::null);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | order_id  unit_price
---------------------------
0    | 101       1200      
1    | 102       NULL      
2    | 103       1150      
3    | 104       320       
---------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

Replace existing nulls with a concrete fallback in one named column.

<!-- example: table/reference/dataframe/replace_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders_with_price = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 42.0, 1150.0, 320.0}))},
  });
  auto out2 = orders_with_price.replace(42.0, pluss::series::null).replace(pluss::series::null, 0.0, {"unit_price"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | order_id  unit_price
---------------------------
0    | 101       1200      
1    | 102       0         
2    | 103       1150      
3    | 104       320       
---------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 4

The `Series` overload takes a single value: a one-element `Series` for `from` and for `to`.

<!-- example: table/reference/dataframe/replace_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ids = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 42.0, 1150.0, 320.0}))},
  });
  auto renumbered = ids.replace(
      pluss::make_series({101}),
      pluss::make_series({9101}),
      {"order_id"});
  std::cout << renumbered; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | order_id  unit_price
---------------------------
0    | 9101      1200      
1    | 102       42        
2    | 103       1150      
3    | 104       320       
---------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 5

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/replace_5.cpp -->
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
    auto r = df.replace(1.0, 2.0, {"nope"});
    std::cout << "replace: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::replace(double, double): unknown feature 'nope'
```
<!-- /example -->

### Example 6

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/replace_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto out = bad.replace("Kumasi", "Kumasi City");
  } catch (const pluss::Error& e) {
    std::cout << "replace: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
replace: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::fillnull`](fillnull.md): broader, dtype-driven null replacement, when you
  are not targeting one specific sentinel value.
- [`DataFrame::mask`](mask.md): replace values based on a boolean condition instead of an
  exact match.
- [`DataFrame::astype`](astype.md), [`DataFrame::cast`](cast.md): change a feature's
  dtype rather than individual values within it.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="repeated.html">
    <span class="label">Previous</span>
    <span class="title">repeated</span>
  </a>
  <a class="next-link" href="reshuffle.html">
    <span class="label">Next</span>
    <span class="title">reshuffle</span>
  </a>
</div>

