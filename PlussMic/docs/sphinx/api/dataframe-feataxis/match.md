<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 68116af436a6 -->

# DataFrameFeatureAxisAccessor::match

[Back to DataFrameFeatureAxisAccessor API Reference](../../dataframe_feataxis_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameFeatureAxisAccessor::match(std::string_view pattern) const
```

## What It Does

Selects every feature whose **name** matches `pattern`, an ECMAScript regular
expression, searched (not required to match the whole name) against each
feature name. Case labels and row order are preserved unchanged.

- Uses `std::regex_search`, not `std::regex_match` — the pattern only needs to
  be found somewhere in the name unless you anchor it yourself with `^`/`$`.
- An invalid regular expression throws immediately, before any matching is
  attempted.
- A `pattern` that matches nothing returns a frame with zero features but the
  same case labels and row count.

## Parameters

**pattern** (`std::string_view`)

An ECMAScript-flavored regular expression, checked against each feature name
with `std::regex_search` — a partial match anywhere in the name is enough
unless you anchor with `^`/`$` yourself.

## Returns

`DataFrame`
    A new frame with only the matching features; same case labels and rows as
    the source. Throws if `pattern` isn't a valid regular expression.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Select every feature whose name starts with `"sales_"`.

<!-- example: table/reference/dataframe_feataxis/match_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"sales_price", Shelf(pluss::make_series({1.5, 2.0, 1.8}))},
       {"city",        Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}});
  std::cout << orders; std::cout << "\n";

  auto out = orders.feataxis().match("^sales_");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=======================================
     | sales_units  sales_price  city  
---------------------------------------
0    | 100          1.5          Accra 
1    | 120          2            Tema  
2    | 90           1.8          Kumasi
---------------------------------------
[3 cs x 3 feat]
===============================
     | sales_units  sales_price
-------------------------------
0    | 100          1.5        
1    | 120          2          
2    | 90           1.8        
-------------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Match a name *ending* in a given character, something `like()`'s plain substring search can't express on its own.

<!-- example: table/reference/dataframe_feataxis/match_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"sales_price", Shelf(pluss::make_series({1.5, 2.0, 1.8}))},
       {"city",        Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}});

  auto out = orders.feataxis().match("e$");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | sales_price
------------------
0    | 1.5        
1    | 2          
2    | 1.8        
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

Pass an invalid regular expression to see the call throw.

<!-- example: table/reference/dataframe_feataxis/match_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))}});

  try {
    auto out = orders.feataxis().match("[");
  } catch (const pluss::Error& e) {
    std::cout << std::string(e.message()).substr(0, 46) << "...\n";
  }
  return 0;
}
```

Output

```text
DataFrame::feataxis().match: invalid regex '['...
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_feataxis/match_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"sales_price", Shelf(pluss::make_series({1.5, 2.0, 1.8}))},
       {"city",        Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}});
  DataFrame bad;
  try {
    auto out = bad.feataxis().match("^sales_");
  } catch (const pluss::Error& e) {
    std::cout << "match: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
match: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameFeatureAxisAccessor::like`](like.md): a simpler substring-only
  search, for when a full regex is more than you need.
- [`DataFrame::features`](../dataframe/features.md): select by exact name(s).

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="like.html">
    <span class="label">Previous</span>
    <span class="title">like</span>
  </a>
  <a class="next-link" href="note.html">
    <span class="label">Next</span>
    <span class="title">note</span>
  </a>
</div>

